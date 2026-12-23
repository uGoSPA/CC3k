#ifndef CC3K_GAME_GAME_H_
#define CC3K_GAME_GAME_H_

#include <cstdint>
#include <istream>
#include <ostream>
#include <string>
#include "core/types.h"
#include "io/renderer.h"

namespace cc3k {

struct GameConfig {
    bool interactive = false;
    bool useAltScreen = true;
    bool hasSeed = false;
    std::uint32_t seed = 0;
    std::string mapPath;
    bool loadSave = false;
    std::string defaultLayoutPath = kDefaultLayoutPath;
};

class Game {
    GameConfig config_;
    std::istream &in_;
    Renderer renderer_;

    bool promptRace(char &outRace, const std::string &banner);
    bool promptPlayAgain();

public:
    Game(GameConfig config, std::istream &in, std::ostream &out);

    void run();
};

} // namespace cc3k

#endif
