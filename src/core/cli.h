#ifndef CC3K_CORE_CLI_H_
#define CC3K_CORE_CLI_H_

#include <cstdint>
#include <string>

namespace cc3k {

struct CliOptions {
    bool interactive = false;
    bool showHelp = false;
    bool loadSave = false;
    bool hasSeed = false;
    std::uint32_t seed = 0;
    std::string mapPath;
};

struct CliParseResult {
    bool ok = true;
    CliOptions options;
    std::string error;
};

CliParseResult parseCliArgs(int argc, const char *const *argv);
std::string cliUsage(const std::string &programName);

} // namespace cc3k

#endif
