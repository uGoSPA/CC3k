#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include "io/serializer.h"
#include "test_framework.h"
#include "world/grid.h"

using namespace cc3k;

TEST(SerializerTest, SaveDataPathFormatting) {
    EXPECT_EQ(saveDataPath("run.txt"), std::string("data_run.txt"));
    EXPECT_EQ(saveDataPath("examples/saves/save.txt"), std::string("examples/saves/data_save.txt"));
    EXPECT_EQ(saveDataPath("/tmp/my_save.txt"), std::string("/tmp/data_my_save.txt"));
}

TEST(SerializerTest, RoundTripMapAndPlayerData) {
    Grid original(42);
    original.setLevel(3);
    original.initFloor('d', true);
    original.player()->setHP(85);
    original.player()->setAtk(25);
    original.player()->setDef(35);
    original.player()->setGold(42.0f);
    original.player()->setBarrierSuite(true);

    std::ostringstream mapOut;
    std::ostringstream dataOut;
    writeSaveMap(original, mapOut);
    writeSaveData(original, dataOut);

    std::istringstream dataIn(dataOut.str());
    const SaveData loadedData = readSaveData(dataIn);
    EXPECT_EQ(loadedData.level, 3);
    EXPECT_EQ(loadedData.race, std::string("Dwarf"));
    EXPECT_NEAR(loadedData.gold, 42.0f, 1e-5);
    EXPECT_EQ(loadedData.hp, 85);
    EXPECT_EQ(loadedData.atk, 25);
    EXPECT_EQ(loadedData.def, 35);
    EXPECT_TRUE(loadedData.barrierSuite);

    std::istringstream mapIn(mapOut.str());
    Grid restored(99);
    EXPECT_TRUE(restored.loadFloorFromStream(mapIn, 'd'));
    EXPECT_EQ(restored.playerPos().r, original.playerPos().r);
    EXPECT_EQ(restored.playerPos().c, original.playerPos().c);
    EXPECT_EQ(restored.stairPos().r, original.stairPos().r);
    EXPECT_EQ(restored.stairPos().c, original.stairPos().c);
}

TEST(SerializerTest, LoadMultiFloorExampleMapAndExampleSave) {
    std::ifstream mapFile("examples/maps/layout1.txt");
    EXPECT_TRUE(static_cast<bool>(mapFile));

    Grid grid(10);
    EXPECT_TRUE(grid.loadFloorFromStream(mapFile, 'h'));
    EXPECT_EQ(grid.playerPos().r, 3);
    EXPECT_EQ(grid.playerPos().c, 10);

    auto carried = grid.takePlayer();
    EXPECT_TRUE(grid.loadFloorFromStream(mapFile, 'h', &carried));
    EXPECT_EQ(grid.playerPos().r, 17);
    EXPECT_EQ(grid.playerPos().c, 6);

    // Third read cleanly hits EOF and returns false without losing carried player.
    auto carriedAfter = grid.takePlayer();
    EXPECT_FALSE(grid.loadFloorFromStream(mapFile, 'h', &carriedAfter));
    EXPECT_TRUE(carriedAfter != nullptr);

    // Example save data loads cleanly.
    const SaveData exampleSave = loadSaveDataFile("examples/saves/save.txt");
    EXPECT_EQ(exampleSave.level, 1);
    EXPECT_EQ(exampleSave.race, std::string("Human"));
    EXPECT_EQ(exampleSave.hp, 140);
}

TEST(SerializerTest, MalformedInputsThrow) {
    std::istringstream badMap("short line\n");
    Grid grid(1);
    EXPECT_THROWS(grid.loadFloorFromStream(badMap, 'h'), std::runtime_error);

    std::istringstream badSave("not valid data");
    EXPECT_THROWS(readSaveData(badSave), std::runtime_error);

    // Out-of-range level throws.
    std::istringstream badLevel("9 Human 0 140 20 20 0\n");
    EXPECT_THROWS(readSaveData(badLevel), std::runtime_error);

    // Writing save data from an empty grid (no player) throws.
    Grid emptyGrid;
    std::ostringstream sink;
    EXPECT_THROWS(writeSaveData(emptyGrid, sink), std::runtime_error);

    // Saving to an unwritable path and loading missing/corrupt save files throw.
    grid.initFloor('h');
    EXPECT_THROWS(saveGameFiles(grid, "/tmp/cc3k_no_such_dir_xyz/save.txt"), std::runtime_error);
    EXPECT_THROWS(loadSaveDataFile("/tmp/cc3k_nonexistent_save.txt"), std::runtime_error);

    const std::string corruptMap = "/tmp/cc3k_corrupt_save.txt";
    const std::string corruptData = saveDataPath(corruptMap);
    {
        std::ofstream df(corruptData);
        df << "corrupt\n";
    }
    EXPECT_THROWS(loadSaveDataFile(corruptMap), std::runtime_error);
    std::remove(corruptData.c_str());
}
