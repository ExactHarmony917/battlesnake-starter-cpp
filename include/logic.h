
#ifndef LOGIC_H
#define LOGIC_H
#include "battlesnake.h"
#include <array>


namespace logic {

    //101 -> 199 for 1st snake and so on
    using Cell = unsigned int;
    using Board = std::array<std::array<Cell, 11>, 11>;
    const Cell FOOD_MASK =     0b1'0000000'0000000;
    const Cell PLAYER2_MASK =  0b0'1111111'0000000;
    const Cell PLAYER1_MASK =  0b0'0000000'1111111;

    const float WIN_SCORE = 1000;

    struct SearchConfig {
        int foodspawnChance; //0 to 100
        int minfood;
    };

    void make_board(battlesnake::Board b, Board &board, std::string you_id, size_t turn);
    int makemove(const SearchConfig &config, Board board, int food_count, int my_x, int my_y, int opp_x, int opp_y);


}


#endif //LOGIC_H