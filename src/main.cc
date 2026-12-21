#include <fstream>
#include <iostream>
#include <stdexcept>
#include "game.h"

int main(int argc, char *argv[]) {
    if (argc > 3) {
        std::cerr << "Usage: " << argv[0] << " [map [read]]\n";
        return 1;
    }

    try {
        Game game;
        if (argc == 1) {
            game.playGame();
        } else {
            std::ifstream map{argv[1]};
            if (!map) {
                std::cerr << "Could not open map: " << argv[1] << '\n';
                return 1;
            }

            if (argc == 2) {
                std::cout << "Loading map: " << argv[1] << '\n';
                game.playGame(map);
            } else {
                std::cout << "Loading save: " << argv[1] << '\n';
                game.playGame(map, argv[1]);
            }
        }
    } catch (const std::runtime_error &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    return 0;
}
