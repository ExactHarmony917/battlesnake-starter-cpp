#include "logic.h"
#include "battlesnake.h"
#include <iostream>
#include <iomanip>
#include <ostream>




namespace logic {

    // #define DEBUG

    #ifdef DEBUG
        #define debug std::cout
    #else
        #define debug if constexpr (true) {} else std::cout
    #endif

    #define IN_WALL(x_or_y) (x_or_y == -1 || x_or_y == 11)
    #define PLAYER_VAL(cell, actor) (actor == 0 ? cell & PLAYER1_MASK : (cell & PLAYER2_MASK) >> 7)
    #define INDENT_BY_DEPTH for (int i = 0; i < (5-depth); i++) { debug<<"\t";}
    #define PRINT_BOARD(board) \
    for (const auto& row : board) { \
        for (const auto& cell : row) { \
            debug << std::setfill('0') << std::setw(1) << ((cell&FOOD_MASK)>>14) <<"_"<<std::setfill('0') << std::setw(3) << ((cell&PLAYER2_MASK)>>7) << "_" <<std::setfill('0') <<std::setw(3) << (cell&PLAYER1_MASK) <<" "; \
        } \
        debug << '\n'; \
    }
    




    void make_board(battlesnake::Board b, Board &board, std::string you_id, size_t turn)
    {
        for (auto c: b.food)
        {
            board[c.x][c.y] = FOOD_MASK;
        }
        for (auto s: b.snakes)
        {
            bool me = (s.id == you_id);
            size_t length = s.body.size();
            for (size_t i = 0; i <length; i++)
            {
                if (board[s.body[i].x][s.body[i].y] == 0)
                    board[s.body[i].x][s.body[i].y] = (length-i)<<(me ? 0 : 7);
            }
        }
        PRINT_BOARD(board);
    }

    float board_eval(const Board &board)
    {
        unsigned int score_self = 0;
        unsigned int score_opp = 0;
        for (int x = 0; x < 11; x++)
        {
            for (int y = 0; y < 11; y++)
            {
                score_self = std::max(score_self, PLAYER_VAL(board[x][y], 0));
                score_opp = std::max(score_opp, PLAYER_VAL(board[x][y], 1));
            }
        }
        // debug<<"this "<<score_self<<" "<<score_opp<<"\n";
        // PRINT_BOARD(board);
        return (float) score_self - (float) score_opp;
    }




    //assume 11x11 board, assume move is valid.
    int applymove(Board &board, const int my_x, const int my_y, const int move, const int actor, int &oldtail_x, int &oldtail_y, bool &ate_food)
    {
        unsigned int snake_len = 0;
        constexpr int del_x[4] = {1,-1,0,0};
        constexpr int del_y[4] = {0,0,1,-1};

        int new_x = my_x + del_x[move];
        int new_y = my_y + del_y[move];

        bool has_food = (board[new_x][new_y] & FOOD_MASK);
        ate_food = has_food; //For reverting later

        for (int x = 0; x < 11; x++)
        {
            for (int y = 0; y < 11; y++)
            {
                if (PLAYER_VAL(board[x][y], actor) != 0)
                {
                    snake_len = std::max(snake_len, PLAYER_VAL(board[x][y], actor));
                    if (PLAYER_VAL(board[x][y], actor) == 1) //For reverting later
                    {
                        oldtail_x = x;
                        oldtail_y = y;
                    }
                    if (!has_food || PLAYER_VAL(board[x][y], actor) == 1) board[x][y] -= 1<<(7*actor);
                }
            }
        }
        assert(PLAYER_VAL(board[new_x][new_y], actor) == 0);
        board[new_x][new_y] += (snake_len+has_food)<<(7*actor);
        if (actor == 1 && has_food) board[new_x][new_y] ^= FOOD_MASK;

        return 0;
    }

    int revertmove(Board &board, const int my_x, const int my_y, const int move, const int actor, const int oldtail_x, const int oldtail_y, bool ate_food)
    {
        debug<<"revert " << oldtail_x << oldtail_y << ate_food <<std::endl;
        // assert(0 <= oldtail_x <= 10);
        // assert(0 <= oldtail_y <= 10);
        unsigned int snake_len = 0;
        constexpr int del_x[4] = {1,-1,0,0};  
        constexpr int del_y[4] = {0,0,1,-1};
        
        int new_x = my_x + del_x[move];
        int new_y = my_y + del_y[move];
        
        board[new_x][new_y] &= ~(PLAYER1_MASK<<(7*actor));
        if (actor == 1 && ate_food) board[new_x][new_y] |= FOOD_MASK; //Adds the food back, which was only removed if actor was 1
        
        for (int x = 0; x < 11; x++)
        {
            for (int y = 0; y < 11; y++)
            {
                if (PLAYER_VAL(board[x][y], actor) != 0)
                {
                    snake_len = std::max(snake_len, PLAYER_VAL(board[x][y], actor));
                    if (!ate_food) board[x][y] += 1<<(7*actor);
                }
            }
        }
        
        if (oldtail_x != -1)
        {
            board[oldtail_x][oldtail_y] = 1<<(7*actor);
        }
        
        // debug<<"revert done" <<std::endl;
        return 0;
    }
    
    //TODO: Adjust score with depth. Snake Health. Pruning
    float scoremove(const SearchConfig &config, Board &board, const int &food_count, int my_x, int my_y, int opp_x, int opp_y, int depth, int actor, float score_to_beat)
    {

        
        if (depth == 0)
        {
            float curr_eval = board_eval(board);
            // INDENT_BY_DEPTH;
            // debug<<"Depth 0 "<<curr_eval<<"\n";
            return curr_eval;
        }
        // static Board next_boards[10];
        // Board &next_board = next_boards[(depth-1)*3 + actor];

        if (actor == 2)
        {
            //Check head-head collision
            //Check head-tail collision
            //Call food spawner
            //repeat for each

            int player1_len = board[my_x][my_y]&PLAYER1_MASK;
            int player2_len = (board[opp_x][opp_y]&PLAYER2_MASK) >> 7;
            if (my_x == opp_x && my_y == opp_y) //Head-Head collision
            {
                INDENT_BY_DEPTH;
                if (player1_len > player2_len) debug<<"HH "<<WIN_SCORE+ depth<<"\n";
                else if (player1_len < player2_len) debug<<"HH "<<-WIN_SCORE- depth<<"\n";
                else debug<<"HH "<<0<<"\n";
                
                if (player1_len > player2_len) return WIN_SCORE+ depth;
                else if (player1_len < player2_len) return -WIN_SCORE- depth;
                else return 0;
            }
            

            if ((board[my_x][my_y]&PLAYER2_MASK) != 0) { //Head-Tail collision
                INDENT_BY_DEPTH;
                debug<<"HT "<<-WIN_SCORE- depth<<"\n";
                return -WIN_SCORE- depth;
            }
            // int empty_cell_count = 121 - player1_len - player2_len - food_count;
            float score = 0;
            int empty_cell_count = 0;
            for (int x = 0; x < 11; x++)
            {
                for (int y = 0; y < 11; y++)
                {
                    if (board[x][y] == 0)
                    {
                        empty_cell_count++;
                        board[x][y] = FOOD_MASK;
                        // INDENT_BY_DEPTH;
                        // debug<<"Changed board" <<x <<" "<<y<<"\n";
                        score += scoremove(config, board, food_count, my_x, my_y, opp_x, opp_y, depth-1, 0, 0); //scoretobeat is 0 because it does not matter for actor 0
                        // INDENT_BY_DEPTH;
                        // debug<<"Back\n";
                        board[x][y] = 0;
                        // INDENT_BY_DEPTH;
                        // debug<<"Reverting board"<<std::endl;
                    }
                }
            }
            
            score /= (float) empty_cell_count;
            INDENT_BY_DEPTH;
            debug<<"actor 2 score "<<score<<"empty_cell_count "<<empty_cell_count<<std::endl;
            return score;

        }
        else if (actor == 1) {
            std::swap(my_x, opp_x);
            std::swap(my_y, opp_y);
        }

        float best_score = -WIN_SCORE- depth;
        if (actor == 1) best_score = WIN_SCORE+ depth;

        constexpr int del_x[4] = {1,-1,0,0};
        constexpr int del_y[4] = {0,0,1,-1};

        

        for (int move = 0; move<4; move++)
        {
            int new_x = my_x+del_x[move];
            int new_y = my_y+del_y[move];
            if (!IN_WALL(new_x) && !IN_WALL(new_y) && (board[new_x][new_y] == 0 || board[new_x][new_y] == FOOD_MASK
                 || (actor == 0 && (board[new_x][new_y] == 1<<7 || ((board[my_x][my_y]&PLAYER1_MASK) != 2 && board[new_x][new_y] == 1))) //Can move into tail if acting first
                 || (actor == 1 && ((new_x == opp_x && new_y == opp_y) || ((board[my_x][my_y]&PLAYER2_MASK) != 2<<7 && board[new_x][new_y] == 1<<7))))) //Can move into head if acting second
            {
                INDENT_BY_DEPTH;
                debug<<"Trying move "<<move<<std::endl;
                int oldtail_x = -1;
                int oldtail_y = -1;
                bool ate_food = 0;
                applymove(board, my_x, my_y, move, actor, oldtail_x, oldtail_y, ate_food);
                if (actor == 1) {
                    std::swap(new_x, opp_x);
                    std::swap(new_y, opp_y);
                }
                float score = scoremove(config, board, food_count, new_x, new_y, opp_x, opp_y, depth, actor+1, best_score);
                if (actor == 1) {
                    std::swap(new_x, opp_x);
                    std::swap(new_y, opp_y);
                }
                INDENT_BY_DEPTH;
                revertmove(board, my_x, my_y, move, actor, oldtail_x, oldtail_y, ate_food);
                INDENT_BY_DEPTH;
                debug<<"Score "<<score<<std::endl;

                if ((actor == 1 && score <= score_to_beat))
                {
                    INDENT_BY_DEPTH;
                    debug<<"Pruned return "<<score<<"\n";
                    return score;
                }


                if ((actor == 0 && score > best_score) || (actor == 1 && score < best_score))
                {
                    best_score = score;
                }
            }
            else {
                INDENT_BY_DEPTH;
                debug<<"skip: new_x "<<new_x << " new_y "<<new_y<<" opp_x "<<opp_x<<" opp_y "<<opp_y<<" actor "<<actor<<" cell "<<board[new_x][new_y]<<"\n";
            }
        }
        INDENT_BY_DEPTH;
        debug<<"Returning "<<best_score<<"\n";
        return best_score;
    }

    int makemove(const SearchConfig &config, Board board, int food_count, int my_x, int my_y, int opp_x, int opp_y)
    {
        
        constexpr int depth = 3;

        float best_score = -WIN_SCORE-depth-1;
        int best_move = 0;

        constexpr int del_x[4] = {1,-1,0,0};
        constexpr int del_y[4] = {0,0,1,-1};

        // static Board next_board;
        for (int move = 0; move<4; move++)
        {
            const int new_x = my_x+del_x[move];
            const int new_y = my_y+del_y[move];
            if (!IN_WALL(new_x) && !IN_WALL(new_y) && (board[new_x][new_y] == 0 || board[new_x][new_y] == FOOD_MASK || board[new_x][new_y] == 1<<7 || ((board[my_x][my_y]&PLAYER1_MASK) != 2 && board[new_x][new_y] == 1))) //cannot move into tail if length is 2
            {
                std::cout<<"Trying move "<<move<<std::endl;
                
                int oldtail_x = -1;
                int oldtail_y = -1;
                bool ate_food = 0;
                applymove(board, my_x, my_y, move, 0, oldtail_x, oldtail_y, ate_food);
                float score = scoremove(config, board, food_count, new_x, new_y, opp_x, opp_y, depth, 1, best_score);
                INDENT_BY_DEPTH;
                revertmove(board, my_x, my_y, move, 0, oldtail_x, oldtail_y, ate_food);
                debug<<"Score "<<score<<std::endl;
                if (score > best_score)
                {
                    best_score = score;
                    best_move = move; 
                }
                debug<<"nest_move"<<best_move<<std::endl;
            }
        }
        debug<<"returning move "<<best_move<<std::endl;
        return best_move;
    }
}