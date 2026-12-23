#include "core/cli.h"

#include <cstdlib>
#include <limits>
#include <sstream>
#include <vector>

namespace cc3k {

namespace {

bool parseSeedValue(const std::string &text, std::uint32_t &outSeed) {
    if (text.empty() || text[0] == '-' || text[0] == '+') {
        return false;
    }
    char *end = nullptr;
    unsigned long value = std::strtoul(text.c_str(), &end, 10);
    if (end == text.c_str() || *end != '\0' || value > std::numeric_limits<std::uint32_t>::max()) {
        return false;
    }
    outSeed = static_cast<std::uint32_t>(value);
    return true;
}

} // namespace

CliParseResult parseCliArgs(int argc, const char *const *argv) {
    CliParseResult result;
    std::vector<std::string> positional;
    bool stopFlags = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (!stopFlags && arg == "--") {
            stopFlags = true;
            continue;
        }
        if (!stopFlags && (arg == "-i" || arg == "--interactive")) {
            result.options.interactive = true;
            continue;
        }
        if (!stopFlags && (arg == "-h" || arg == "--help")) {
            result.options.showHelp = true;
            return result;
        }
        if (!stopFlags && arg == "--seed") {
            if (i + 1 >= argc) {
                result.ok = false;
                result.error = "Missing value for --seed";
                return result;
            }
            std::uint32_t seed = 0;
            if (!parseSeedValue(argv[++i], seed)) {
                result.ok = false;
                result.error = "Invalid seed value: " + std::string(argv[i]);
                return result;
            }
            result.options.hasSeed = true;
            result.options.seed = seed;
            continue;
        }
        if (!stopFlags && arg.compare(0, 7, "--seed=") == 0) {
            std::string val = arg.substr(7);
            std::uint32_t seed = 0;
            if (!parseSeedValue(val, seed)) {
                result.ok = false;
                result.error = "Invalid seed value: " + val;
                return result;
            }
            result.options.hasSeed = true;
            result.options.seed = seed;
            continue;
        }
        if (!stopFlags && arg.size() > 1 && arg[0] == '-') {
            result.ok = false;
            result.error = "Unknown option: " + arg;
            return result;
        }
        positional.emplace_back(std::move(arg));
    }

    if (positional.size() > 2) {
        result.ok = false;
        result.error = "Too many arguments";
        return result;
    }

    if (!positional.empty()) {
        result.options.mapPath = positional[0];
    }
    if (positional.size() == 2) {
        if (positional[1] != "read") {
            result.ok = false;
            result.error =
                "Expected 'read' as the second positional argument, got: " + positional[1];
            return result;
        }
        result.options.loadSave = true;
    }

    return result;
}

std::string cliUsage(const std::string &programName) {
    std::ostringstream out;
    out << "Usage: " << programName << " [-i|--interactive] [--seed N] [map [read]]\n"
        << "\nOptions:\n"
        << "  -i, --interactive   Overwrite the previous map in-place each turn\n"
        << "  --seed N            Seed the random number generator for reproducible runs\n"
        << "  -h, --help          Show this help message\n";
    return out.str();
}

} // namespace cc3k
