
#ifndef LOGIC_H
#define LOGIC_H
#include "battlesnake.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <iostream>
#include <cstdio>

namespace logic {

    //101 -> 199 for 1st snake and so on
    // using Cell = unsigned int;
    // using Board = std::array<std::array<Cell, 11>, 11>;
    // const Cell AMT_MASK =      0b1111111111'0'0000000'0000000;
    // const Cell FOOD_MASK =     0b0000000000'1'0000000'0000000; //DEPRECATED
    // const Cell PLAYER2_MASK =  0b0000000000'0'1111111'0000000;
    // const Cell PLAYER1_MASK =  0b0000000000'0'0000000'1111111;

    // Thank you claude

    struct Grid {
        static constexpr int N    = 11;
        static constexpr int W    = N + 2;      // 13, includes border
        static constexpr int SIZE = W * W;      // 169

        static constexpr int UP = -W, DOWN = W, LEFT = -1, RIGHT = 1;
        static constexpr int MOVE[4] = {DOWN, UP, RIGHT, LEFT};

        static constexpr int pos(int x, int y) { return (x + 1) * W + (y + 1); }
        static constexpr int x_of(int p)       { return p / W - 1; }
        static constexpr int y_of(int p)       { return p % W - 1; }
    };



    struct alignas(64) Board : Grid {
        static constexpr uint8_t OFF = 7;
        uint8_t c[SIZE];

        Board() {
            for (int p = 0; p < SIZE; p++) c[p] = OFF;
            for (int x = 0; x < N; x++)
                for (int y = 0; y < N; y++) c[pos(x, y)] = 0;
        }
        uint8_t&       operator[](int p)       { return c[p]; }
        const uint8_t& operator[](int p) const { return c[p]; }

        // Prints interior cells; row x=0 at the top. show_border also prints the OFF cells.
        void print(bool show_border = false) const {
            const int lo = show_border ? -1 : 0;
            const int hi = show_border ? N + 1 : N;
            for (int x = lo; x < hi; x++) {
                for (int y = lo; y < hi; y++)
                    std::printf("%2d ", c[pos(x, y)]);
                std::printf("\n");
            }
        }
    };

    // Fixed-point value: v / 2^K. Add/sub are exact integer ops; 0 and 1 are exact.
    struct Fix {
        static constexpr int     K   = 24;           // fractional bits (range about +-127)
        static constexpr int32_t ONE = int32_t(1) << K;

        int32_t v = 0;

        constexpr Fix() = default;
        constexpr Fix(int i)    : v(i * ONE) {}                    // Fix(1) == exactly 1.0
        constexpr Fix(float f)  : v(round_(double(f) * ONE)) {}
        constexpr Fix(double d) : v(round_(d * ONE)) {}

        static constexpr Fix raw(int32_t r) { Fix f; f.v = r; return f; }

        constexpr float  toFloat()  const { return float(v) / float(ONE); }
        constexpr double toDouble() const { return double(v) / ONE; }
        explicit constexpr operator float()  const { return toFloat(); }
        explicit constexpr operator double() const { return toDouble(); }

        // arithmetic
        friend constexpr Fix operator+(Fix a, Fix b) { return raw(a.v + b.v); }
        friend constexpr Fix operator-(Fix a, Fix b) { return raw(a.v - b.v); }
        constexpr Fix operator-() const              { return raw(-v); }
        constexpr Fix operator+() const              { return *this; }

        friend constexpr Fix operator*(Fix a, Fix b) {
            int64_t p = int64_t(a.v) * b.v;
            return raw(int32_t((p + (int64_t(1) << (K - 1))) >> K));   // round to nearest
        }

        friend constexpr Fix operator/(Fix a, Fix b) {                 // b must be nonzero
            int64_t n = int64_t(a.v) << K;
            int64_t d = b.v;
            bool neg = (n < 0) != (d < 0);
            uint64_t an = n < 0 ? uint64_t(-n) : uint64_t(n);
            uint64_t ad = d < 0 ? uint64_t(-d) : uint64_t(d);
            int64_t q = int64_t((an + ad / 2) / ad);                   // round to nearest
            return raw(int32_t(neg ? -q : q));
        }

        constexpr Fix& operator+=(Fix o) { return *this = *this + o; }
        constexpr Fix& operator-=(Fix o) { return *this = *this - o; }
        constexpr Fix& operator*=(Fix o) { return *this = *this * o; }
        constexpr Fix& operator/=(Fix o) { return *this = *this / o; }

        // comparisons (exact, safe to use ==)
        friend constexpr bool operator==(Fix a, Fix b) { return a.v == b.v; }
        friend constexpr bool operator!=(Fix a, Fix b) { return a.v != b.v; }
        friend constexpr bool operator< (Fix a, Fix b) { return a.v <  b.v; }
        friend constexpr bool operator> (Fix a, Fix b) { return a.v >  b.v; }
        friend constexpr bool operator<=(Fix a, Fix b) { return a.v <= b.v; }
        friend constexpr bool operator>=(Fix a, Fix b) { return a.v >= b.v; }

        // inside struct Fix
    // Computes num / (scale * den) as a Fix. den > 0, and the result must fit in range.
    // num must be small (|num| < 2^15 for K = 24) so num << 2K fits in int64.
    static constexpr Fix ratio(int64_t num, int64_t scale, Fix den) {
        int64_t n = num << (2 * K);
        int64_t d = scale * int64_t(den.v);
        return raw(int32_t((n + d / 2) / d));          // round to nearest
    }

    private:
        static constexpr int32_t round_(double x) {
            return int32_t(x >= 0 ? x + 0.5 : x - 0.5);
        }
    };

    constexpr Fix abs(Fix a) { return a.v < 0 ? -a : a; }

    static_assert(sizeof(Fix) == 4);
    static_assert(std::is_trivially_copyable_v<Fix>);


    struct alignas(64) FBoard : Grid {
        static constexpr int PAD = 176;
        std::array<Fix, PAD> v{};

        Fix&       operator[](int p)       { return v[p]; }
        const Fix& operator[](int p) const { return v[p]; }

        void print(bool show_border = false, int precision = 2) const {
            const int lo = show_border ? -1 : 0;
            const int hi = show_border ? N + 1 : N;
            for (int x = lo; x < hi; x++) {
                for (int y = lo; y < hi; y++)
                    std::printf("%*.*f ", precision + 4, precision, v[pos(x, y)].toFloat());
                std::printf("\n");
            }
        }
    };

    struct alignas(64) LazyFood {
    // ---------- constants ----------
    static constexpr int     PAD       = 176;
    static constexpr int     F         = 20;                   // fractional bits of L
    static constexpr int32_t CAP       = 17 << F;              // L >= CAP reads as exactly 1
    static constexpr int32_t BIG       = 1 << 30;              // stored value for "certain" cells
    static constexpr int     EXP_SHIFT = 12;                   // table step = 2^-8 in L
    static constexpr int     EXP_N     = 17 * 256 + 2;

    static_assert(PAD == FBoard::PAD);
    static_assert(EXP_SHIFT == F - 8);

    // ---------- exp(-L) table, built automatically at program start ----------
    struct ExpTable {
        int32_t t[EXP_N];
        ExpTable() {
            for (int i = 0; i < EXP_N; i++)
                t[i] = int32_t(std::llround(std::exp(-i / 256.0) * Fix::ONE));
        }
    };
    static inline const ExpTable EXP{};

    // ---------- data ----------
    int32_t stored[PAD] = {};   // L - G
    int32_t G = 0;

    // // ---------- rate -> w ----------
    // static int32_t make_w(double rate) {
    //     if (rate >= 1.0) return CAP;
    //     int64_t w = std::llround(-std::log1p(-rate) * (1 << F));
    //     return int32_t(std::min<int64_t>(w, CAP));
    // }

    // ---------- whole-grid update ----------
    void grow(int32_t w)   { G += w; assert(G < (1 << 28) || w == CAP); }
    void ungrow(int32_t w) { G -= w; }                  // exact undo

    // ---------- single-cell edits (return old value for the undo record) ----------
    int32_t reset(int pos)   { int32_t o = stored[pos]; stored[pos] = -G;  return o; }  // p = 0
    int32_t certain(int pos) { int32_t o = stored[pos]; stored[pos] = BIG; return o; }  // p = 1
    void    restore(int pos, int32_t old) { stored[pos] = old; }

    // arbitrary p (rare): stores the L that makes get() return ~p
    int32_t set(int pos, Fix p) {
        int32_t o = stored[pos];
        if (p.v <= 0)               stored[pos] = -G;
        else if (p.v >= Fix::ONE)   stored[pos] = BIG;
        else {
            double L = -std::log1p(-p.toDouble()) * (1 << F);
            stored[pos] = (L >= CAP) ? BIG : int32_t(std::llround(L)) - G;
        }
        return o;
    }

    // ---------- read ----------
    // Fix get(int pos) const {
    //     int32_t L = stored[pos] + G;
    //     if (L <= 0)   return Fix(0);                    // exact 0
    //     if (L >= CAP) return Fix(1);                    // exact 1
    //     int32_t i = L >> EXP_SHIFT;
    //     int32_t f = L & ((1 << EXP_SHIFT) - 1);
    //     int32_t a = EXP.t[i], b = EXP.t[i + 1];
    //     int32_t e = a + int32_t((int64_t(b - a) * f) >> EXP_SHIFT);   // linear interpolation
    //     return Fix::raw(Fix::ONE - e);
    // }


    // L = -ln(1 - p), F fractional bits, always >= 0.
    int32_t L_raw(int pos) const {
        int32_t L = stored[pos] + G;
        return L > 0 ? L : 0;          // p == 0 -> L == 0 exactly
    }

    bool is_certain(int pos) const { return stored[pos] + G >= CAP; }   // reads as exactly p == 1

    // Convert an accumulated L (e.g. a sum over several cells) back to a probability.
    static Fix p_from_L(int32_t L) {
        if (L <= 0)   return Fix(0);
        if (L >= CAP) return Fix(1);
        int32_t i = L >> EXP_SHIFT, f = L & ((1 << EXP_SHIFT) - 1);
        int32_t a = EXP.t[i], b = EXP.t[i + 1];
        return Fix::raw(Fix::ONE - (a + int32_t((int64_t(b - a) * f) >> EXP_SHIFT)));
    }

    Fix get(int pos) const { return p_from_L(stored[pos] + G); }   // get() now shares the code

    // Fix operator[](int pos) const { return get(pos); }   // read-only, so old read code keeps compiling

    // ---------- conversion ----------
    void from_fix(const FBoard& fb) {                    // root setup / renormalise
        G = 0;
        for (int pos = 0; pos < PAD; pos++) {
            Fix p = fb[pos];
            if (p.v <= 0)             stored[pos] = 0;
            else if (p.v >= Fix::ONE) stored[pos] = BIG;
            else {
                double L = -std::log1p(-p.toDouble()) * (1 << F);
                stored[pos] = (L >= CAP) ? BIG : int32_t(std::llround(L));
            }
        }
    }
    FBoard to_fix() const {                              // materialise, for print/debug/full-grid readers
        FBoard out;
        for (int pos = 0; pos < PAD; pos++) out[pos] = get(pos);
        return out;
    }

    // ---------- w table: w(rate) for rate in [0, 0.5), indexed by Fix raw bits ----------
    static constexpr int W_SHIFT = Fix::K - 1 - 12;          // 4096 steps over [0, 0.5) -> 11 bits of fraction
    static constexpr int W_N     = (1 << 12) + 2;

    struct WTable {
        int32_t t[W_N];
        WTable() {
            for (int i = 0; i < W_N; i++) {
                double r = double(int64_t(i) << W_SHIFT) / Fix::ONE;
                t[i] = int32_t(std::llround(-std::log1p(-r) * (1 << F)));
            }
        }
    };
    static inline const WTable WT{};

    [[gnu::noinline, gnu::cold]] static int32_t make_w_slow(Fix rate) {
        if (rate.v >= Fix::ONE) return CAP;                       // exactly 1 -> certain
        double r = rate.toDouble();
        int64_t w = std::llround(-std::log1p(-r) * (1 << F));
        return int32_t(std::min<int64_t>(w, CAP));
    }

    static int32_t make_w(Fix rate) {
        if (__builtin_expect(rate.v >= Fix::ONE / 2, 0)) return make_w_slow(rate);
        int32_t i = rate.v >> W_SHIFT;
        int32_t f = rate.v & ((1 << W_SHIFT) - 1);
        int32_t a = WT.t[i], b = WT.t[i + 1];
        return a + int32_t((int64_t(b - a) * f) >> W_SHIFT);
    }
};

    static_assert(std::is_trivially_copyable_v<LazyFood>);

    static_assert(std::is_trivially_copyable_v<Board>);
    static_assert(std::is_trivially_copyable_v<FBoard>);
    static_assert(sizeof(FBoard) == 704);

    static_assert(Fix::K == 24, "EXP table and CAP assume K = 24"); 

    //Claude thankyou ends here

    struct SnakeBody
    {
        static constexpr int MAXLEN = 120; //20 depth + 100 snake length

        std::array<uint8_t, MAXLEN> body;
        int tail_ind = 0;
        int head_ind = 0;

        uint8_t add_val(uint8_t new_val, bool ate_food)
        {
            head_ind = (head_ind + 1);
            body[head_ind] = new_val;
            uint8_t old_tail = body[tail_ind];
            if (ate_food) body[tail_ind] = body[tail_ind+1];
            else tail_ind = (tail_ind + 1);
            return old_tail;
        }

        void undo(bool ate_food, uint8_t old_tail)
        {
            head_ind = head_ind - 1;
            if (ate_food)
            {
                body[tail_ind] = old_tail;
            }
            else tail_ind = tail_ind - 1;
        }
        uint8_t tail_pos()
        {
            return body[tail_ind];
        }
        uint8_t head_pos()
        {
            return body[head_ind];
        }
        const uint8_t* begin() const { return body.data() + tail_ind; }
        const uint8_t* end()   const { return body.data() + head_ind + 1; }

        void print()
        {
            for (auto i = begin(); i != end(); i++) {
                std::cout<<(int) *i<<"("<<Grid::x_of(*i)<<","<<Grid::y_of(*i)<<") ";
            }
            std::cout<<"\n";
        }
    };


    const float WIN_SCORE = 1000;

    struct SearchConfig {
        int foodspawnChance; //0 to 100
        int minfood;
        int max_depth;
        int turn_num;
    };

    //Only foodboard would need copying
    struct BoardInfo {
        Board &posboard;
        LazyFood foodboard;
        Fix foodcount {0};
    };

    //Stuff that would only be modified during search not copied
    struct PlayerData {
        SnakeBody body;
        Fix expected_food;
        int known_length;
        int expected_length;
        int32_t no_food_prob; //This stores -log(1-p)
        int health;
    };

    struct PlayerInfo {
        PlayerData player1data;
        PlayerData player2data;
    };

    struct Stats
    {
        int num_entry_scoremove {0};
        int num_evals {0};
        int num_prunes {0};
        int prunes[4] {0,0,0,0};
        int prunes_ply[30][5] = {};
        int no_prunes {0};
    };


    void make_board(battlesnake::Board b, BoardInfo &boardinfo, PlayerInfo &playerinfo, std::string you_id, size_t turn);
    // int makemove(Stats &stats, const SearchConfig &config, Board board, BoardInfo boardinfo, int food_count, int my_x, int my_y, int opp_x, int opp_y);
    std::pair<float, int> scoremove(Stats &stats, const SearchConfig &config, BoardInfo &boardinfo, PlayerInfo &playerinfo,
        int my_pos, int opp_pos, int depth, int actor, float score_to_beat);

}


#endif //LOGIC_H