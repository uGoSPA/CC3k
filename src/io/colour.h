#ifndef CC3K_IO_COLOUR_H_
#define CC3K_IO_COLOUR_H_

namespace cc3k {
namespace ansi {

// Foreground / background colors
constexpr char kYellow[] = "\033[33m";
constexpr char kGreen[] = "\033[32m";
constexpr char kRed[] = "\033[31m";
constexpr char kBlueBg[] = "\033[31;44m";
constexpr char kPlayer[] = "\033[31;35m";
constexpr char kCyanBright[] = "\033[1;36m";
constexpr char kBright[] = "\033[1m";
constexpr char kReset[] = "\033[0m";

// Terminal screen control (interactive mode)
constexpr char kEnterAltScreen[] = "\033[?1049h";
constexpr char kLeaveAltScreen[] = "\033[?1049l";
constexpr char kClearScreen[] = "\033[2J";
constexpr char kCursorHome[] = "\033[H";
constexpr char kClearToEol[] = "\033[K";
constexpr char kClearToEnd[] = "\033[J";

} // namespace ansi
} // namespace cc3k

#endif
