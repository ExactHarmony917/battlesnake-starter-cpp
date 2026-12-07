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
    #define INDENT_BY_DEPTH for (int i = 0; i < (7-depth); i++) { debug<<"\t";}
            // debug << std::setfill('0') << std::setw(1) << ((cell&FOOD_MASK)>>14) <<"_"<<std::setfill('0') << std::setw(3) << ((cell&PLAYER2_MASK)>>7) << "_" <<std::setfill('0') <<std::setw(3) << (cell&PLAYER1_MASK) <<" "; \
    //
    #define PRINT_BOARD(board) \
    for (const auto& row : board) { \
        for (const auto& cell : row) { \
            debug << cell <<" "; \
        } \
        debug << '\n'; \
    }
    




    void make_board(battlesnake::Board b, Board &board, BoardInfo &boardinfo, int &food_count, std::string you_id, size_t turn)
    {
        food_count = b.food.size()*MAX_AMT;
        for (auto c: b.food)
        {
            board[c.x][c.y] = AMT_MASK;
        }
        for (auto s: b.snakes)
        {
            bool me = (s.id == you_id);
            size_t length = s.body.size();
            if (me) boardinfo.player1data.known_length = s.body.size();
            else boardinfo.player2data.known_length = s.body.size();

            for (size_t i = 0; i <length; i++)
            {
                if (board[s.body[i].x][s.body[i].y] == 0)
                    board[s.body[i].x][s.body[i].y] = (length-i)<<(me ? 0 : 7);
            }
        }
        boardinfo.player1data.expected_food = 0;
        boardinfo.player1data.expected_length = 0;
        boardinfo.player2data.expected_food = 0;
        boardinfo.player2data.expected_length = 0;
        PRINT_BOARD(board);
    }

    //TODO
    float board_eval(const Board &board, const BoardInfo &boardinfo)
    {
        int score_self = 0;
        int score_opp = 0;
        // for (int x = 0; x < 11; x++)
        // {
        //     for (int y = 0; y < 11; y++)
        //     {
        //         score_self = std::max(score_self, PLAYER_VAL(board[x][y], 0));
        //         score_opp = std::max(score_opp, PLAYER_VAL(board[x][y], 1));
        //     }
        // }

        score_self += boardinfo.player1data.known_length*MAX_AMT + boardinfo.player1data.expected_food;
        score_opp += boardinfo.player2data.known_length*MAX_AMT + boardinfo.player2data.expected_food;

        // debug<<"this "<<score_self<<" "<<score_opp<<"\n";
        // PRINT_BOARD(board);
        return score_self - score_opp;
    }




    //assume 11x11 board, assume move is valid.
    int applymove(Board &board, BoardInfo &boardinfo, int &food_count, const int my_x, const int my_y, const int move, const int actor, int &oldtail_x, int &oldtail_y, int &amt_eaten)
    {
        unsigned int snake_len = 0;
        constexpr int del_x[4] = {1,-1,0,0};
        constexpr int del_y[4] = {0,0,1,-1};

        int new_x = my_x + del_x[move];
        int new_y = my_y + del_y[move];

        // bool has_food = (board[new_x][new_y] & FOOD_MASK);
        amt_eaten = (board[new_x][new_y]&AMT_MASK)>>15;

        food_count -= amt_eaten;

        int new_amt;
        if (actor == 0)
        {
            new_amt = boardinfo.player1data.expected_food + amt_eaten;
        }
        else {
            new_amt = boardinfo.player2data.expected_food + amt_eaten;
        }
        bool length_added = (new_amt >= MAX_AMT);
        new_amt %= MAX_AMT;
        if (actor == 0)
        {
            boardinfo.player1data.expected_food = new_amt;
            boardinfo.player1data.known_length += length_added;
            snake_len = boardinfo.player1data.known_length;
        }
        else {
            boardinfo.player2data.expected_food = new_amt;
            boardinfo.player2data.known_length += length_added;
            snake_len = boardinfo.player2data.known_length;
        }

        for (int x = 0; x < 11; x++)
        {
            for (int y = 0; y < 11; y++)
            {
                if (PLAYER_VAL(board[x][y], actor) != 0)
                {
                    if (PLAYER_VAL(board[x][y], actor) == 1) //For reverting later
                    {
                        oldtail_x = x;
                        oldtail_y = y;
                    }
                    if (!length_added || PLAYER_VAL(board[x][y], actor) == 1) board[x][y] -= 1<<(7*actor);
                }
            }
        }
        assert(PLAYER_VAL(board[new_x][new_y], actor) == 0);
        board[new_x][new_y] += (snake_len+length_added)<<(7*actor);

        return 0;
    }

    int revertmove(Board &board, BoardInfo &boardinfo, int &food_count, const int my_x, const int my_y, const int move, const int actor, int oldtail_x, int oldtail_y, int amt_eaten)
    {
        debug<<"revert " << oldtail_x <<" "<< oldtail_y <<" "<< amt_eaten <<std::endl;
        // assert(0 <= oldtail_x <= 10);
        // assert(0 <= oldtail_y <= 10);
        food_count += amt_eaten;

        constexpr int del_x[4] = {1,-1,0,0};  
        constexpr int del_y[4] = {0,0,1,-1};
        
        int new_x = my_x + del_x[move];
        int new_y = my_y + del_y[move];

        int new_amt;
        if (actor == 0)
        {
            new_amt = boardinfo.player1data.expected_food;
        }
        else {
            new_amt = boardinfo.player2data.expected_food;
        }
        bool length_added = amt_eaten > new_amt;
        int old_amt = (new_amt + MAX_AMT - amt_eaten) % MAX_AMT;
        if (actor == 0)
        {
            boardinfo.player1data.expected_food = old_amt;
            boardinfo.player1data.known_length -= length_added;
        }
        else {
            boardinfo.player2data.expected_food = new_amt;
            boardinfo.player2data.known_length -= length_added;
        }


        
        board[new_x][new_y] &= ~(PLAYER1_MASK<<(7*actor));
        if (!length_added)
        {
            for (int x = 0; x < 11; x++)
            {
                for (int y = 0; y < 11; y++)
                {
                    if (PLAYER_VAL(board[x][y], actor) != 0)
                    {
                        board[x][y] += 1<<(7*actor);
                    }
                }
            }
        }

        if (oldtail_x != -1)
        {
            board[oldtail_x][oldtail_y] = 1<<(7*actor); //Equal to is ok here cause there could not have been any food at the tail
        }

        
        // debug<<"revert done" <<std::endl;
        return 0;
    }
    
    //TODO: Adjust score with depth. Snake Health. Pruning
    float scoremove(const SearchConfig &config, Board &board, BoardInfo &boardinfo, int &food_count, int my_x, int my_y, int opp_x, int opp_y, int depth, int actor, float score_to_beat)
    {
        
        if (depth == 0)
        {
            float curr_eval = board_eval(board, boardinfo);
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

            int player1_len = boardinfo.player1data.known_length*MAX_AMT + boardinfo.player1data.expected_food; //TODO IMP NOTE: THIS MEANS THAT IT WOULD TRY TO HEAD BUTT EVEN IF THERE IS SLIGHT PROBABILITY OF WINNING OVER DRAW.
            int player2_len = boardinfo.player2data.known_length*MAX_AMT + boardinfo.player2data.expected_food;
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
            
            Board board2 = board;
            
            // Cell old_amt_my =  board[my_x][my_y] & AMT_MASK;
            // Cell old_amt_opp =  board[opp_x][opp_y] & AMT_MASK;
            board[my_x][my_y] &= ~AMT_MASK;
            board[opp_x][opp_y] &= ~AMT_MASK;
            
            int avail_spaces = (121 - boardinfo.player1data.known_length - boardinfo.player2data.known_length)*MAX_AMT - food_count;
            int addition_prob = config.foodspawnChance;
            if (food_count < config.minfood*MAX_AMT)
            {
                addition_prob = 100;
            }
            assert(avail_spaces > 1);
            for (int x = 0; x < 11; x++)
            {
                for (int y = 0; y < 11; y++)
                {
                    if ((board[x][y]&(PLAYER1_MASK | PLAYER2_MASK)) == 0)
                    {
                        board[x][y] += (((int) MAX_AMT - ((board[x][y]&AMT_MASK)>>15))*addition_prob/(avail_spaces*100))<<15;
                    }
                }
            }
            food_count += addition_prob*MAX_AMT/100;

            float score = scoremove(config, board, boardinfo, food_count, my_x, my_y, opp_x, opp_y, depth-1, 0, score_to_beat); //scoretobeat is 0 because it does not matter for actor 0
            
            food_count -= addition_prob*MAX_AMT/100;

            // for (int x = 0; x < 11; x++)
            // {
            //     for (int y = 0; y < 11; y++)
            //     {
            //         if ((board[x][y]&(PLAYER1_MASK | PLAYER2_MASK)) == 0)
            //         {
            //             Cell old_amt = ((((int) 100*avail_spaces*((board[x][y]&AMT_MASK)>>15) - (int) MAX_AMT*addition_prob)/(100*avail_spaces-addition_prob)))<<15;
            //             // if (old_amt > (MAX_AMT<<15)) old_amt = MAX_AMT<<15;
            //             board[x][y] &= ~AMT_MASK;
            //             board[x][y] |= old_amt;
                        
            //             // assert(board[x][y] == board2[x][y]);
            //         }
            //     }
            // }
            // PRINT_BOARD(board);
            // PRINT_BOARD(board2);
            // std::cout<<std::endl;
            // assert(board2 == board);
            
            // board[my_x][my_y] |= old_amt_my;
            // board[opp_x][opp_y] |= old_amt_opp;
            
            board = board2;
            

            INDENT_BY_DEPTH;
            debug<<"actor 2 score "<<score<<std::endl;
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
            if (!IN_WALL(new_x) && !IN_WALL(new_y) && ((board[new_x][new_y]&(PLAYER2_MASK | PLAYER1_MASK)) == 0
                 || (actor == 0 && (board[new_x][new_y] == (1<<7) || ((board[my_x][my_y]&PLAYER1_MASK) != 2 && board[new_x][new_y] == 1))) //Can move into tail if acting first
                 || (actor == 1 && ((new_x == opp_x && new_y == opp_y) || ((board[my_x][my_y]&PLAYER2_MASK) != (2<<7) && board[new_x][new_y] == (1<<7)))))) //Can move into head if acting second
            {
                INDENT_BY_DEPTH;
                debug<<"Trying move "<<move<<std::endl;
                int oldtail_x = -1;
                int oldtail_y = -1;
                int amt_eaten = 0;
                applymove(board, boardinfo, food_count, my_x, my_y, move, actor, oldtail_x, oldtail_y, amt_eaten);
                if (actor == 1) {
                    std::swap(new_x, opp_x);
                    std::swap(new_y, opp_y);
                }
                float score = scoremove(config, board, boardinfo, food_count, new_x, new_y, opp_x, opp_y, depth, actor+1, best_score);
                if (actor == 1) {
                    std::swap(new_x, opp_x);
                    std::swap(new_y, opp_y);
                }
                INDENT_BY_DEPTH;
                revertmove(board, boardinfo, food_count, my_x, my_y, move, actor, oldtail_x, oldtail_y, amt_eaten);
                INDENT_BY_DEPTH;
                debug<<"Score "<<score<<std::endl;

                if ((actor == 0 && score >= score_to_beat) || (actor == 1 && score <= score_to_beat))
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

    int makemove(const SearchConfig &config, Board board, BoardInfo boardinfo, int food_count, int my_x, int my_y, int opp_x, int opp_y)
    {
        
        constexpr int depth = 7;

        float best_score = -WIN_SCORE-depth-1;
        int best_move = 0;

        constexpr int del_x[4] = {1,-1,0,0};
        constexpr int del_y[4] = {0,0,1,-1};

        // static Board next_board;
        for (int move = 0; move<4; move++)
        {
            const int new_x = my_x+del_x[move];
            const int new_y = my_y+del_y[move];
            if (!IN_WALL(new_x) && !IN_WALL(new_y) && ((board[new_x][new_y]&(PLAYER2_MASK | PLAYER1_MASK)) == 0 || (board[new_x][new_y]&PLAYER2_MASK) == (1<<7) || ((board[my_x][my_y]&PLAYER1_MASK) != 2 && (board[new_x][new_y]&PLAYER1_MASK) == 1))) //cannot move into tail if length is 2
            {
                // PRINT_BOARD(board);
                std::cout<<"Trying move "<<move<<std::endl;
                int oldtail_x = -1;
                int oldtail_y = -1;
                int amt_eaten = 0;
                applymove(board, boardinfo, food_count, my_x, my_y, move, 0, oldtail_x, oldtail_y, amt_eaten);
                float score = scoremove(config, board, boardinfo, food_count, new_x, new_y, opp_x, opp_y, depth, 1, best_score);
                INDENT_BY_DEPTH;
                revertmove(board, boardinfo, food_count, my_x, my_y, move, 0, oldtail_x, oldtail_y, amt_eaten);
                // PRINT_BOARD(board);
                debug<<"Score "<<score<<std::endl;
                if (score > best_score)
                {
                    best_score = score;
                    best_move = move; 
                }
                debug<<"best_move "<<best_move<<std::endl;
            }
        }
        debug<<"returning move "<<best_move<<std::endl;
        return best_move;
    }
}