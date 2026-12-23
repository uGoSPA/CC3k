#ifndef CC3K_IO_SERIALIZER_H_
#define CC3K_IO_SERIALIZER_H_

#include <istream>
#include <ostream>
#include <string>

namespace cc3k {

class Grid;

struct SaveData {
    int level = 1;
    std::string race;
    float gold = 0.0f;
    int hp = 0;
    int atk = 0;
    int def = 0;
    bool barrierSuite = false;
};

std::string saveDataPath(const std::string &mapPath);

void writeSaveMap(const Grid &grid, std::ostream &mapOut);
void writeSaveData(const Grid &grid, std::ostream &dataOut);
SaveData readSaveData(std::istream &dataIn);

void saveGameFiles(const Grid &grid, const std::string &mapPath);
SaveData loadSaveDataFile(const std::string &mapPath);

} // namespace cc3k

#endif
