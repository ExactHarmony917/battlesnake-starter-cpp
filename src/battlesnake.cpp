
#include "battlesnake.h"
#include "logic.h"
#include <utility>
#include <iostream>

namespace battlesnake {
    BattleSnake::BattleSnake() {
        Info const i{};
        info = i;
    }

    std::string BattleSnake::GetInfo() const {
        return info.GetInfo();
    }

    std::string BattleSnake::End() {
        return "End";
    }

    std::string BattleSnake::Move(json state) {
        auto const gameState = GameState(std::move(state));

        //TODO: Decide how to move
        logic::Board board = {};
        logic::BoardInfo boardinfo = {};
        int food_count;
        logic::make_board(gameState.board, board, boardinfo, food_count,gameState.you.id, gameState.turn);
        bool flag = (gameState.you.id == gameState.board.snakes[0].id);
        int my_x = gameState.board.snakes[1-flag].body[0].x;
        int my_y = gameState.board.snakes[1-flag].body[0].y;
        int opp_x = gameState.board.snakes[flag].body[0].x;
        int opp_y = gameState.board.snakes[flag].body[0].y;

        const logic::SearchConfig config {
            .foodspawnChance = gameState.game.ruleset.settings.foodspawnChance,
            .minfood = gameState.game.ruleset.settings.minimumFood,
            .max_depth = 9,
            .turn_num = gameState.turn
        };

        if (true) //Do only one turn for debugging purposes
        {


        std::cout<<my_x<<" "<<my_y<<" "<<opp_x<<" "<<opp_y<<std::endl;
        for (int x = 0; x < 11; x++)
        {
            for (int y = 0; y < 11; y++)
            {
                std::cout<<board[x][y]<<" ";
            }
            std::cout<<std::endl;
        }

        logic::Stats stats;

        int move = logic::scoremove(stats, config, board, boardinfo, food_count, my_x, my_y, opp_x, opp_y,config.max_depth,0, logic::WIN_SCORE+config.max_depth).second;

        std::cout <<
        "\nno_prunes " << stats.no_prunes <<
        "\nnum_prunes " << stats.num_prunes <<
        "\nnum_entry_scoremove " << stats.num_entry_scoremove <<
        "\nnum_evals " << stats.num_evals <<
        "\nprunes at first,second,third,fourth move" << stats.prunes[0] << " " << stats.prunes[1] <<" " << stats.prunes[2] <<" " << stats.prunes[3] << std::endl;
        std::cout<<"no_prune + prune "<<stats.no_prunes+stats.num_prunes<<"\n";
        std::cout<<"First prunes ratio "<< (float) stats.prunes[0] / stats.num_prunes <<std::endl;

        for (int i = 0; i < 30; i++)
        {
            for (int j = 0; j < 5; j++)
            {
                std::cout<<stats.prunes_ply[i][j]<<" ";
            }
            std::cout<<"\n";
        }
        // Create response object
        std::cout<<"move "<<move<<std::endl;
        json response{};
        if (move == 0) response["move"] = "right";
        if (move == 1) response["move"] = "left";
        if (move == 2) response["move"] = "up";
        if (move == 3) response["move"] = "down";
        response["shout"] = "Just going up";

        return response.dump();
        }
        else 
        {
            json response{};

            response["move"] = "right";
            response["shout"] = "Just going up";
            return response.dump();

        }
    }

    std::string BattleSnake::Start() {
        return "";
    }


    Coord::Coord(json coord): x(coord["x"]), y(coord["y"]) {
    }

    Board::Board(json board): height(board["height"]), width(board["width"]) {
        for (const auto &foodCoordinates: board["food"]) {
            food.emplace_back(foodCoordinates);
        }
        for (const auto &hazardCoordinates: board["hazards"]) {
            hazards.emplace_back(hazardCoordinates);
        }
        for (const auto &snake: board["snakes"]) {
            snakes.emplace_back(snake);
        }
    }

    Snake::Snake(json snake): head(snake["head"]), customizations(snake["customizations"]) {
        id = snake["id"];
        name = snake["name"];
        health = snake["health"];
        for (const auto &snakeBody: snake["body"]) {
            body.emplace_back(snakeBody);
        }
        length = snake["length"];
        shout = snake["shout"];

        // The implementation varies, sometime it is an int sometimes a string
        if(snake["latency"].is_string()) {
            try {
                latency = std::stoi(snake["latency"].get<std::string>());
            } catch (...) {
                // Not a valid number
                latency = 0;
            }
        } else if(snake["latency"].is_number()) {
            latency = snake["latency"];
        }
    }

    RulesetSettings::RulesetSettings(json rulesetSettings): foodspawnChance(rulesetSettings["foodSpawnChance"]),
                                                            minimumFood(rulesetSettings["minimumFood"]) {
        if(rulesetSettings.contains("hazardDamagePerTurn")) {
            hazardDamagePerTurn = rulesetSettings["hazardDamagePerTurn"];
        } else {
            hazardDamagePerTurn = 0;
        }
    }

    Ruleset::Ruleset(json ruleset): settings(ruleset["settings"]) {
        name = ruleset["name"];
        version = ruleset["version"];
    }

    Game::Game(json game): ruleset(game["ruleset"]) {
        id = game["id"];
        map = game["map"];
        source = game["source"];
        timeout = game["timeout"];
    }

    GameState::GameState(json state): game(state["game"]), board(state["board"]), you(Snake{state["you"]}) {
        turn = state["turn"];
    }

    Customizations::Customizations(json customizations) {
        color = customizations["color"];
        head = customizations["head"];
        tail = customizations["tail"];
    }

    Info::Info() {
        info["APIVersion"] = "1";
        info["Author"] = "C++";
        info["Color"] = "#c0ffee";
        info["Head"] = "default";
        info["Tail"] = "default";
    }

    Info::Info(const std::string &apiVersion, const std::string &author, const std::string &color,
               const std::string &head, const std::string &tail) {
        info["APIVersion"] = apiVersion;
        info["Author"] = author;
        info["Color"] = color;
        info["Head"] = head;
        info["Tail"] = tail;
    }

    std::string Info::GetInfo() const {
        return info.dump();
    }
} // battlesnake
