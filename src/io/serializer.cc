#include "io/serializer.h"

#include <fstream>
#include <stdexcept>
#include "world/grid.h"

namespace cc3k {

std::string saveDataPath(const std::string &mapPath) {
    const auto separator = mapPath.find_last_of("/\\");
    const auto nameStart = separator == std::string::npos ? 0 : separator + 1;
    return mapPath.substr(0, nameStart) + "data_" + mapPath.substr(nameStart);
}

void writeSaveMap(const Grid &grid, std::ostream &mapOut) {
    std::string line;
    line.reserve(static_cast<std::size_t>(kFloorWidth) + 1);

    for (int r = 0; r < kFloorHeight; ++r) {
        line.clear();
        for (int c = 0; c < kFloorWidth; ++c) {
            const Cell &cell = grid.at(r, c);
            if (cell.player() != nullptr) {
                line += '@';
            } else if (cell.enemy() != nullptr) {
                line += cell.enemy()->symbol();
            } else if (cell.item() != nullptr) {
                line += cell.item()->saveCode();
            } else if (cell.isStair()) {
                line += '\\';
            } else {
                line += cell.baseTile();
            }
        }
        line += '\n';
        mapOut.write(line.data(), static_cast<std::streamsize>(line.size()));
    }
}

void writeSaveData(const Grid &grid, std::ostream &dataOut) {
    const Player *pc = grid.player();
    if (pc == nullptr) {
        throw std::runtime_error("Cannot save game: no player on grid.");
    }
    dataOut << grid.level() << '\n'
            << pc->race() << '\n'
            << pc->gold() << '\n'
            << pc->hp() << '\n'
            << pc->atk() << '\n'
            << pc->def() << '\n'
            << (pc->hasBarrierSuite() ? 1 : 0) << '\n';
}

SaveData readSaveData(std::istream &dataIn) {
    SaveData data;
    int barrierFlag = 0;
    if (!(dataIn >> data.level >> data.race >> data.gold >> data.hp >> data.atk >> data.def >>
          barrierFlag)) {
        throw std::runtime_error("Could not parse save data.");
    }
    if (data.level < 1 || data.level > kMaxFloor || data.race.empty()) {
        throw std::runtime_error("Invalid save data values.");
    }
    data.barrierSuite = (barrierFlag != 0);
    return data;
}

void saveGameFiles(const Grid &grid, const std::string &mapPath) {
    std::ofstream archive(mapPath);
    if (!archive) {
        throw std::runtime_error("Could not open save map for writing: " + mapPath);
    }
    const std::string dataPath = saveDataPath(mapPath);
    std::ofstream playerData(dataPath);
    if (!playerData) {
        throw std::runtime_error("Could not open save data for writing: " + dataPath);
    }

    writeSaveMap(grid, archive);
    writeSaveData(grid, playerData);

    archive.flush();
    playerData.flush();
    if (!archive) {
        throw std::runtime_error("Could not write save map: " + mapPath);
    }
    if (!playerData) {
        throw std::runtime_error("Could not write save data: " + dataPath);
    }
}

SaveData loadSaveDataFile(const std::string &mapPath) {
    const std::string dataPath = saveDataPath(mapPath);
    std::ifstream dataIn(dataPath);
    if (!dataIn) {
        throw std::runtime_error("Could not read save data: " + dataPath);
    }
    try {
        return readSaveData(dataIn);
    } catch (const std::runtime_error &) {
        throw std::runtime_error("Could not read save data: " + dataPath);
    }
}

} // namespace cc3k
