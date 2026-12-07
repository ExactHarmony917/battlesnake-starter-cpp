
#ifndef LOGIC_H
#define LOGIC_H
#include "battlesnake.h"
#include <array>


namespace logic {

    //101 -> 199 for 1st snake and so on
    using Cell = unsigned int;
    using Board = std::array<std::array<Cell, 11>, 11>;
    const Cell AMT_MASK =      0b1111111111'0'0000000'0000000;
    const Cell FOOD_MASK =     0b0000000000'1'0000000'0000000; //DEPRECATED
    const Cell PLAYER2_MASK =  0b0000000000'0'1111111'0000000;
    const Cell PLAYER1_MASK =  0b0000000000'0'0000000'1111111;

    const int MAX_AMT = 1023; //10 bits

    const float WIN_SCORE = 1000*MAX_AMT;

    struct SearchConfig {
        int foodspawnChance; //0 to 100
        int minfood;
        int max_depth;
        int turn_num;
    };

    struct PlayerData {
        int expected_food;
        int known_length;
        int expected_length;
    };

    struct BoardInfo {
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


    void make_board(battlesnake::Board b, Board &board, BoardInfo &boardinfo, int &food_count, std::string you_id, size_t turn);
    // int makemove(Stats &stats, const SearchConfig &config, Board board, BoardInfo boardinfo, int food_count, int my_x, int my_y, int opp_x, int opp_y);
    std::pair<float, int> scoremove(Stats &stats, const SearchConfig &config, Board &board, BoardInfo &boardinfo, int &food_count,
        int my_x, int my_y, int opp_x, int opp_y, int depth, int actor, float score_to_beat);

}


#endif //LOGIC_H