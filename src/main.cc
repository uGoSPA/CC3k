#include <exception>
#include <iostream>
#include "core/cli.h"
#include "game/game.h"

int main(int argc, char *argv[]) {
    const auto parsed = cc3k::parseCliArgs(argc, argv);
    if (!parsed.ok) {
        std::cerr << parsed.error << '\n' << cc3k::cliUsage(argv[0]);
        return 1;
    }
    if (parsed.options.showHelp) {
        std::cout << cc3k::cliUsage(argv[0]);
        return 0;
    }

    try {
        cc3k::GameConfig config;
        config.interactive = parsed.options.interactive;
        config.hasSeed = parsed.options.hasSeed;
        config.seed = parsed.options.seed;
        config.mapPath = parsed.options.mapPath;
        config.loadSave = parsed.options.loadSave;

        cc3k::Game game(config, std::cin, std::cout);
        game.run();
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    return 0;
}
