#include "core/cli.h"
#include "test_framework.h"

using namespace cc3k;

TEST(CliTest, DefaultNoArgs) {
    const char *argv[] = {"./cc3k"};
    const auto res = parseCliArgs(1, argv);
    EXPECT_TRUE(res.ok);
    EXPECT_FALSE(res.options.interactive);
    EXPECT_FALSE(res.options.showHelp);
    EXPECT_FALSE(res.options.loadSave);
    EXPECT_FALSE(res.options.hasSeed);
    EXPECT_EQ(res.options.mapPath, std::string(""));
}

TEST(CliTest, ShortAndLongInteractiveFlag) {
    {
        const char *argv[] = {"./cc3k", "-i"};
        const auto res = parseCliArgs(2, argv);
        EXPECT_TRUE(res.ok);
        EXPECT_TRUE(res.options.interactive);
    }
    {
        const char *argv[] = {"./cc3k", "--interactive"};
        const auto res = parseCliArgs(2, argv);
        EXPECT_TRUE(res.ok);
        EXPECT_TRUE(res.options.interactive);
    }
}

TEST(CliTest, InteractiveCombinedWithMapAndSave) {
    {
        const char *argv[] = {"./cc3k", "-i", "examples/maps/layout1.txt"};
        const auto res = parseCliArgs(3, argv);
        EXPECT_TRUE(res.ok);
        EXPECT_TRUE(res.options.interactive);
        EXPECT_EQ(res.options.mapPath, std::string("examples/maps/layout1.txt"));
        EXPECT_FALSE(res.options.loadSave);
    }
    {
        const char *argv[] = {"./cc3k", "examples/saves/save.txt", "read", "--interactive"};
        const auto res = parseCliArgs(4, argv);
        EXPECT_TRUE(res.ok);
        EXPECT_TRUE(res.options.interactive);
        EXPECT_EQ(res.options.mapPath, std::string("examples/saves/save.txt"));
        EXPECT_TRUE(res.options.loadSave);
    }
}

TEST(CliTest, SeedParsingAndValidation) {
    {
        const char *argv[] = {"./cc3k", "--seed", "12345"};
        const auto res = parseCliArgs(3, argv);
        EXPECT_TRUE(res.ok);
        EXPECT_TRUE(res.options.hasSeed);
        EXPECT_EQ(res.options.seed, 12345u);
    }
    {
        const char *argv[] = {"./cc3k", "--seed=99"};
        const auto res = parseCliArgs(2, argv);
        EXPECT_TRUE(res.ok);
        EXPECT_TRUE(res.options.hasSeed);
        EXPECT_EQ(res.options.seed, 99u);
    }
    {
        const char *argv[] = {"./cc3k", "--seed", "-5"};
        const auto res = parseCliArgs(3, argv);
        EXPECT_FALSE(res.ok);
    }
    {
        const char *argv[] = {"./cc3k", "--seed"};
        const auto res = parseCliArgs(2, argv);
        EXPECT_FALSE(res.ok);
    }
    {
        const char *argv[] = {"./cc3k", "--seed=abc"};
        const auto res = parseCliArgs(2, argv);
        EXPECT_FALSE(res.ok);
    }
    {
        const char *argv[] = {"./cc3k", "--seed="};
        const auto res = parseCliArgs(2, argv);
        EXPECT_FALSE(res.ok);
    }
    {
        const char *argv[] = {"./cc3k", "--seed", "+10"};
        const auto res = parseCliArgs(3, argv);
        EXPECT_FALSE(res.ok);
    }
}

TEST(CliTest, DoubleDashSeparatorAndUsageText) {
    const char *argv[] = {"./cc3k", "--", "-weird-map.txt"};
    const auto res = parseCliArgs(3, argv);
    EXPECT_TRUE(res.ok);
    EXPECT_EQ(res.options.mapPath, std::string("-weird-map.txt"));

    const std::string usage = cliUsage("./cc3k");
    EXPECT_CONTAINS(usage, "Usage: ./cc3k");
    EXPECT_CONTAINS(usage, "-i, --interactive");
    EXPECT_CONTAINS(usage, "--seed");
}

TEST(CliTest, HelpAndErrorCases) {
    {
        const char *argv[] = {"./cc3k", "--help"};
        const auto res = parseCliArgs(2, argv);
        EXPECT_TRUE(res.ok);
        EXPECT_TRUE(res.options.showHelp);
    }
    {
        const char *argv[] = {"./cc3k", "--unknown"};
        const auto res = parseCliArgs(2, argv);
        EXPECT_FALSE(res.ok);
    }
    {
        const char *argv[] = {"./cc3k", "map.txt", "invalid"};
        const auto res = parseCliArgs(3, argv);
        EXPECT_FALSE(res.ok);
    }
    {
        const char *argv[] = {"./cc3k", "a", "read", "extra"};
        const auto res = parseCliArgs(4, argv);
        EXPECT_FALSE(res.ok);
    }
}
