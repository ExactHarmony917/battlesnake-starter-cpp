#include "logic.h"
#include "battlesnake.h"
#include <cstdint>
#include <iostream>
#include <iomanip>
#include <ostream>

//TODO: "Safe" version that checks everything, including probabilities.
//TODO: Ensure moving into tail logic is correct
//TODO: Starved snake dies before collision check. Always move neckdive if guaranteed to lose next turn.

namespace logic {

    // #define MY_DEBUG
    // #define LOGGER

    #ifdef MY_DEBUG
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
    




    void make_board(battlesnake::Board b, BoardInfo &boardinfo, PlayerInfo &playerinfo, std::string you_id, size_t turn)
    {
        boardinfo.foodcount = (int)b.food.size();
        FBoard fboard;
        for (auto c: b.food)
        {
            fboard[Grid::pos(c.x,c.y)] = 1;
        }
        boardinfo.foodboard.from_fix(fboard);
        for (auto s: b.snakes)
        {
            int me = (s.id == you_id);
            size_t length = s.body.size();
            PlayerData &pdata = me ? playerinfo.player1data : playerinfo.player2data;

            pdata.known_length = s.body.size();
            pdata.body.tail_ind = 0;
            pdata.body.head_ind = s.body.size() - 1;

            for (size_t i = 0; i <length; i++)
            {
                uint8_t pos = Grid::pos(s.body[length-i-1].x, s.body[length-i-1].y);
                boardinfo.posboard[pos] = (2-me); //1 or 2
                pdata.body.body[i] = pos;
            }

            pdata.expected_food = 0;
            pdata.expected_length = 0;
            pdata.health = s.health;
        }
        // boardinfo.posboard.print(true);
        // boardinfo.foodboard.print();
        #ifdef MY_DEBUG
        #endif
    }

    //TODO
    float board_eval(const BoardInfo &boardinfo, const PlayerInfo &playerinfo)
    {
        float score_self = 0;
        float score_opp = 0;

        score_self += playerinfo.player1data.known_length + playerinfo.player1data.expected_length + playerinfo.player1data.expected_food.toFloat();
        score_opp += playerinfo.player2data.known_length + playerinfo.player2data.expected_length + playerinfo.player2data.expected_food.toFloat();

        return score_self - score_opp;
    }



    //TODO FLoat operations have errors. check equal to 1 and other conditions properly.
    //assume 11x11 board, assume move is valid.
    void applymove(BoardInfo &boardinfo, PlayerInfo &playerinfo, const uint8_t my_pos, const int move, const int actor, uint8_t &oldtail_pos, Fix &amt_eaten, const int &depth)//, bool &ate_food, uint8_t &oldtailpos_value)
    {
        assert(0 <= move && move <= 3);
        
        PlayerData &pdata = (actor == 0) ? playerinfo.player1data : playerinfo.player2data;

        uint8_t new_pos = my_pos + Grid::MOVE[move]; 
        pdata.no_food_prob = pdata.no_food_prob + boardinfo.foodboard.L_raw(new_pos);
        amt_eaten = boardinfo.foodboard.get(new_pos);
        
        bool food_eaten = ((amt_eaten + pdata.expected_food) >= 1);
        // ate_food = food_eaten;
        pdata.expected_food += amt_eaten - food_eaten;
        pdata.expected_length += food_eaten;
        
        oldtail_pos = pdata.body.add_val(new_pos,  food_eaten);

        // oldtailpos_value = boardinfo.posboard[oldtail_pos];
        if (oldtail_pos != pdata.body.tail_pos())
        {
            boardinfo.posboard[oldtail_pos] ^= (1<<actor);
        }
        boardinfo.posboard[new_pos] |= (1<<actor); //1 if self, 2 if opp 3 if both are here.

        boardinfo.foodcount -= amt_eaten;

        // for (auto i = pdata.body.begin(); i != pdata.body.end(); i++)
        // {
        //     if (!(boardinfo.posboard[*i] & (1<<actor)))
        //     {
        //         std::cout<<"Issue here"<<std::endl;
        //         pdata.body.print();
        //         boardinfo.posboard.print(true);
        //         std::cout<<"Actor "<<actor<<"\n";
        //         std::cout<<"ate food "<<food_eaten<<"\n";
        //         std::cout<<"new pos "<<(int) new_pos<<"\n";
        //         std::cout<<"oldtail_pos "<<(int) oldtail_pos<<"\n";
        //         std::cout<<"oldtailpos_value "<<(int) oldtailpos_value<<"\n";
        //         std::cout<<"boardinfo.posboard[new_pos] "<<(int) boardinfo.posboard[new_pos]<<"\n";
        //         std::cout<<"boardinfo.posboard[new_pos] | (1<<actor)"<<(int) (boardinfo.posboard[new_pos] | (1<<actor))<<"\n";
        //         throw "Bruhh";
        //     }
        // }

    }

    void revertmove(BoardInfo &boardinfo, PlayerInfo &playerinfo, const uint8_t my_pos, const int move, const int actor, uint8_t &oldtail_pos, Fix &amt_eaten)//, bool &ate_food, uint8_t &oldtailpos_value)
    {
        assert(0 <= move && move <= 3);
        PlayerData &pdata = (actor == 0) ? playerinfo.player1data : playerinfo.player2data;
        uint8_t new_pos = my_pos + Grid::MOVE[move]; 
        bool food_eaten = amt_eaten > pdata.expected_food;
        pdata.no_food_prob = pdata.no_food_prob - boardinfo.foodboard.L_raw(new_pos);
        // if (ate_food != food_eaten) throw "Food not matching";
        boardinfo.posboard[new_pos] ^= (1<<actor); //1 if self, 2 if opp 3 if both are here.
        if (oldtail_pos != pdata.body.tail_pos()) //NOTE Technically not necessary
        {
            boardinfo.posboard[oldtail_pos] |= (1<<actor);
        }
        // if (boardinfo.posboard[oldtail_pos] != oldtailpos_value) throw "Tail issue..";


        pdata.body.undo(food_eaten, oldtail_pos);
        pdata.expected_food += food_eaten - amt_eaten;
        pdata.expected_length -= food_eaten;

        boardinfo.foodcount += amt_eaten;
    }

    
    
    //TODO: Adjust score with depth. Snake Health. Pruning
    std::pair<float, int> scoremove(Stats &stats, const SearchConfig &config, BoardInfo &boardinfo, PlayerInfo &playerinfo,
        int my_pos, int opp_pos, int depth, int actor, float score_to_beat)
    {
        #ifdef LOGGER
        stats.num_entry_scoremove++;
        #endif

        static std::array<std::array<int, 4>, 40> move_orders;
        static bool first_call = true;

        if (first_call) {  //First call
            std::cout<<"FIRST CALL TO SCORE_MOVE"<<std::endl;
            for (int i = 0; i < move_orders.size(); i++) {
                move_orders[i] = {0,1,2,3};
            }
            first_call = false;
        }

        if (depth == 0)
        {
            #ifdef LOGGER
            stats.num_evals++;
            #endif
            float curr_eval = board_eval(boardinfo, playerinfo);
            // INDENT_BY_DEPTH;
            // debug<<"Depth 0 "<<curr_eval<<"\n";
            return {curr_eval, -1};
        }


        if (actor == 2)
        //Check head-head collision
        //Check head-tail collision
        //Populate Probabilities
        {
            bool can_starve = false;
            float p_notstarve_p1 = 1;
            if (playerinfo.player1data.health == config.max_depth-depth+1)
            {
                can_starve = true;
                p_notstarve_p1 = LazyFood::p_from_L(int32_t(std::min<int64_t>(playerinfo.player1data.no_food_prob, LazyFood::CAP))).toFloat(); //TODO: Check why we using int64_t conversion in min here
            }
            float p_notstarve_p2 = 1;
            if (playerinfo.player2data.health == config.max_depth-depth+1)
            {
                can_starve = true;
                p_notstarve_p2 = LazyFood::p_from_L(int32_t(std::min<int64_t>(playerinfo.player2data.no_food_prob, LazyFood::CAP))).toFloat(); //TODO: Check why we using int64_t conversion in min here
            }

            float score_by_starve = can_starve ? (p_notstarve_p1-p_notstarve_p2)*(WIN_SCORE+ depth) : 0; 
            if (p_notstarve_p1 == 0 || p_notstarve_p2 == 0)
            {
                return {score_by_starve, -1};
            }

            float player1_len = playerinfo.player1data.known_length + playerinfo.player1data.expected_length + playerinfo.player1data.expected_food.toFloat(); //TODO IMP NOTE: THIS MEANS THAT IT WOULD TRY TO HEAD BUTT EVEN IF THERE IS SLIGHT PROBABILITY OF WINNING OVER DRAW.
            float player2_len = playerinfo.player2data.known_length + playerinfo.player2data.expected_length + playerinfo.player2data.expected_food.toFloat();
            if (my_pos == opp_pos) //Head-Head collision
            {
                INDENT_BY_DEPTH;
                if (player1_len > player2_len) debug<<"HH "<<WIN_SCORE+ depth<<"\n";
                else if (player1_len < player2_len) debug<<"HH "<<-WIN_SCORE- depth<<"\n";
                else debug<<"HH "<<0<<"\n";
                
                if (player1_len > player2_len) return {WIN_SCORE+ depth, -1};
                else if (player1_len < player2_len) return {-WIN_SCORE- depth, -1};
                else return {0, -1};
            }
            

            if (playerinfo.player1data.body.head_pos() == playerinfo.player2data.body.tail_pos()) { //Head-Tail collision
                INDENT_BY_DEPTH;
                debug<<"HT "<<-WIN_SCORE- depth<<"\n";

                return {-WIN_SCORE- depth, -1};
            }
            
            // BoardInfo new_boardinfo = boardinfo;
            
            int32_t old_mypos_val = boardinfo.foodboard.reset(my_pos); //Set food at my pos to 0
            int32_t old_opppos_val = boardinfo.foodboard.reset(opp_pos); //Set food at opp pos to 0
            
            Fix avail_spaces = (121 - playerinfo.player1data.known_length - playerinfo.player1data.expected_length - playerinfo.player2data.known_length - playerinfo.player2data.expected_length) - boardinfo.foodcount; //foodcount was precalculated so no need to worry about change due to above 2 lines
            assert(avail_spaces >= 1);
            int addition_prob = config.foodspawnChance; //Probability is provided as integer out of 100
            if (boardinfo.foodcount < config.minfood) //Probability is certain if current food count is less than minfood, else use given probability
            {
                addition_prob = 100;
            }
            Fix foodcount_increase = Fix::ratio(addition_prob,100,1);
            boardinfo.foodcount += foodcount_increase; 
            
            Fix multiplier = Fix::ratio(addition_prob, 100, avail_spaces);
            const int32_t w = LazyFood::make_w(multiplier);
            boardinfo.foodboard.grow(w);

            uint8_t p1_tailpos = playerinfo.player1data.body.tail_pos();
            uint8_t p2_tailpos = playerinfo.player2data.body.tail_pos();
            int32_t old_p1tail_val = boardinfo.foodboard.reset(p1_tailpos); //Ensure that food was never inside body by clearing out at tail.
            int32_t old_p2tail_val = boardinfo.foodboard.reset(p2_tailpos);
            
            std::pair<float, int> score_move = scoremove(stats, config, boardinfo, playerinfo, my_pos,opp_pos, depth-1, 0, score_to_beat); 
            
            boardinfo.foodboard.restore(p2_tailpos, old_p2tail_val);
            boardinfo.foodboard.restore(p1_tailpos, old_p1tail_val);

            boardinfo.foodboard.ungrow(w);
            boardinfo.foodcount -= foodcount_increase;

            boardinfo.foodboard.restore(my_pos, old_mypos_val);
            boardinfo.foodboard.restore(opp_pos, old_opppos_val);

            if (can_starve)
            {
                score_move.first = score_move.first*(p_notstarve_p1*p_notstarve_p2) + score_by_starve;
            }
            return score_move;

        }
        else if (actor == 1) {
            std::swap(my_pos, opp_pos);
        }

        float best_score = -WIN_SCORE- depth;
        int best_move = 0;
        int best_move_ind = -1;
        if (actor == 1) best_score = WIN_SCORE+ depth;

        
        assert (depth*2 + actor < move_orders.size());
        int moveorder_pos = (((config.max_depth-depth)+config.turn_num)*2+actor)%move_orders.size();
        int eff_move_ind = 0; //FOR LOGGIN
        PlayerData &pdata = (actor == 0) ? playerinfo.player1data : playerinfo.player2data;
        uint8_t tail_pos = pdata.body.tail_pos();
        bool tail_coll_ok = true;
        bool bonus_coll_ok = true;
        if (tail_pos == pdata.body.body[pdata.body.tail_ind+1]) tail_coll_ok = false;
        uint8_t bonus_pos = (actor == 0) ?  playerinfo.player2data.body.tail_pos() : playerinfo.player1data.body.head_pos(); //player 1 can move into player2's tail. Player2 can move into player1's head
        if (actor == 0 && bonus_pos == playerinfo.player2data.body.body[playerinfo.player2data.body.tail_ind+1]) bonus_coll_ok = false;
        for (int move_ind = 0; move_ind<4; move_ind++)
        {
            int move = move_orders[moveorder_pos][move_ind];
            uint8_t new_pos = my_pos+Grid::MOVE[move];

            if (boardinfo.posboard[new_pos] == 0 || (tail_coll_ok && new_pos == tail_pos) || (bonus_coll_ok && new_pos == bonus_pos))
            {
                INDENT_BY_DEPTH;
                // if (depth == config.max_depth && actor == 0) std::cout<<"Trying move "<<move<<std::endl;
                // if (depth == config.max_depth && actor == 0) 
                // {
                //     std::cout<<"mypos"<<(int) my_pos <<" "<<(int) boardinfo.posboard[my_pos]<<"--\n";
                //     std::cout<<"newpos"<<(int) new_pos <<" "<<(int) boardinfo.posboard[new_pos]<<"--\n";
                // }
                uint8_t oldtail_pos;
                Fix amt_eaten;
                // bool food_eaten = false;
                // uint8_t oldtailpos_value;
                // Board boardcopy1 = boardinfo.posboard;
                applymove(boardinfo, playerinfo, my_pos, move, actor, oldtail_pos, amt_eaten, depth);//, food_eaten, oldtailpos_value);
                // Board boardcopy2 = boardinfo.posboard;
                // 
                // std::cout<<"Board after apply:\n";
                // boardinfo.posboard.print(true);
                
                
                std::pair<float, int> score_move;
                if (actor == 1) score_move = scoremove(stats, config, boardinfo, playerinfo, opp_pos, new_pos, depth, actor+1, best_score);
                else score_move = scoremove(stats, config, boardinfo, playerinfo, new_pos, opp_pos, depth, actor+1, best_score);
                // std::cout<<"Board after return:\n";
                // boardinfo.posboard.print(true);
                // for (int i = 0; i < boardinfo.posboard.SIZE; i++)
                // {
                //     if (boardcopy2.c[i] != boardinfo.posboard.c[i])
                //     {
                //         boardcopy2.print(true);
                //         boardinfo.posboard.print(true);
                //         std::cout<<"Bad at return";
                //         throw "At return";
                        
                //     }
                // }
                revertmove(boardinfo, playerinfo, my_pos, move, actor, oldtail_pos, amt_eaten);//, food_eaten, oldtailpos_value);
                // for (int i = 0; i < boardinfo.posboard.SIZE; i++)
                // {
                //     if (boardcopy1.c[i] != boardinfo.posboard.c[i])
                //     {
                //         std::cout<<(int) my_pos<<" "<<logic::Grid::x_of(my_pos)<<" "<<logic::Grid::y_of(my_pos)<<" "<<(int) opp_pos<<"\n";
                //         std::cout<<move<<"\n";
                //         std::cout<<"Correct:\n";
                //         boardcopy1.print(true);
                //         std::cout<<"After apply:\n";
                //         boardcopy2.print(true);
                //         std::cout<<"Current:\n";
                //         boardinfo.posboard.print(true);
                //         std::cout<<"Bad at revert\n";
                //         throw "At revert";
                //         // assert(false);
                //     }
                // }
                // std::cout<<"Board after revert:\n";
                // boardinfo.posboard.print(true);
                // if (depth == config.max_depth && actor == 0) boardinfo.posboard.print(true);
                INDENT_BY_DEPTH;
                // if (depth == config.max_depth && actor == 0) std::cout<<"Score "<<score_move.first<<std::endl;

                if ((actor == 0 && score_move.first >= score_to_beat) || (actor == 1 && score_move.first <= score_to_beat))
                {
                    if (move_ind != 0)
                    {
                        for (int i = 1; i <= move_ind; i++)
                        {
                            std::swap( move_orders[moveorder_pos][i],  move_orders[moveorder_pos][0]);
                        }
                    }
                    INDENT_BY_DEPTH;
                    // if (depth == config.max_depth && actor == 0) std::cout<<"Pruned return "<<score_move.first<<"\n";
                    #ifdef LOGGER
                    stats.num_prunes++;
                    stats.prunes[eff_move_ind]++;
                    stats.prunes_ply[(config.max_depth - depth)*2+actor][eff_move_ind]++;
                    #endif

                    return {score_move.first, move};
                }

                if ((actor == 0 && score_move.first > best_score) || (actor == 1 && score_move.first < best_score))
                {
                    best_score = score_move.first;
                    best_move = move;
                    best_move_ind = move_ind;
                }

                eff_move_ind++;
            }
            else {
                INDENT_BY_DEPTH;
                // if (depth == config.max_depth && actor == 0) std::cout<<"skip: new_x "<<Grid::x_of(new_pos) << " new_y "<<Grid::y_of(new_pos)<<" opp_x "<<Grid::x_of(opp_pos)<<" opp_y "<<Grid::y_of(opp_pos)<<" actor "<<actor<<" cell "<<(int) boardinfo.posboard[new_pos]<<"\n";
            }
        }
        if (best_move_ind != -1 && best_move_ind != 0)
        {
            for (int i = 1; i <= best_move_ind; i++)
            {
                std::swap( move_orders[moveorder_pos][i],  move_orders[moveorder_pos][0]);
            }
        }
        INDENT_BY_DEPTH;
        // if (depth == config.max_depth && actor == 0) std::cout<<"Returning "<<best_score<<"\n";
        #ifdef LOGGER
        stats.no_prunes++;
        stats.prunes_ply[(config.max_depth - depth)*2+actor][4]++;
        #endif

        return {best_score, best_move};
    }
}