#include "io/renderer.h"

#include <algorithm>
#include <csignal>
#include <cstring>
#include <iostream>
#include <sstream>
#include <unistd.h>
#include "io/colour.h"
#include "world/grid.h"

namespace cc3k {

namespace {

volatile sig_atomic_t gInteractiveAltScreenActive = 0;

void restoreTerminalOnSignal(int sig) {
    if (gInteractiveAltScreenActive) {
        const ssize_t ignored =
            ::write(STDOUT_FILENO, ansi::kLeaveAltScreen, std::strlen(ansi::kLeaveAltScreen));
        (void)ignored;
        gInteractiveAltScreenActive = 0;
    }
    std::signal(sig, SIG_DFL);
    std::raise(sig);
}

std::string formatGold(float gold) {
    std::ostringstream oss;
    oss << gold;
    return oss.str();
}

} // namespace

Renderer::SessionGuard::SessionGuard(Renderer &renderer) : renderer_(renderer) {
    renderer_.beginSession();
}

Renderer::SessionGuard::~SessionGuard() {
    renderer_.endSession();
}

Renderer::Renderer(std::ostream &out, bool interactive, bool useAltScreen)
    : out_(out), interactive_(interactive), useAltScreen_(useAltScreen) {}

Renderer::~Renderer() {
    endSession();
}

void Renderer::beginSession() {
    if (!interactive_ || inSession_) return;
    inSession_ = true;

    std::string init;
    if (useAltScreen_) {
        init += ansi::kEnterAltScreen;
        if (&out_ == &std::cout && ::isatty(STDOUT_FILENO)) {
            gInteractiveAltScreenActive = 1;
            std::signal(SIGINT, restoreTerminalOnSignal);
            std::signal(SIGTERM, restoreTerminalOnSignal);
            signalGuardInstalled_ = true;
        }
    }
    init += ansi::kClearScreen;
    init += ansi::kCursorHome;
    out_.write(init.data(), static_cast<std::streamsize>(init.size()));
    out_.flush();
}

void Renderer::endSession() {
    if (!inSession_) return;
    inSession_ = false;

    if (useAltScreen_) {
        out_.write(ansi::kLeaveAltScreen,
                   static_cast<std::streamsize>(std::strlen(ansi::kLeaveAltScreen)));
        out_.flush();
    }
    if (signalGuardInstalled_) {
        gInteractiveAltScreenActive = 0;
        std::signal(SIGINT, SIG_DFL);
        std::signal(SIGTERM, SIG_DFL);
        signalGuardInstalled_ = false;
    }
}

std::string Renderer::formatFrame(const Grid &grid, const std::string &notice,
                                  bool includePrompt) const {
    std::string frame;
    frame.reserve(4096);

    if (interactive_) {
        // Move cursor to top-left without blanking the whole screen first to avoid flicker.
        frame += ansi::kCursorHome;
    }

    for (int r = 0; r < kFloorHeight; ++r) {
        for (int c = 0; c < kFloorWidth; ++c) {
            const Cell &cell = grid.at(r, c);
            const char ch = cell.displayChar();
            const CellOccupant occ = cell.occupant();

            if (occ == CellOccupant::Player) {
                frame += ansi::kPlayer;
                frame += ch;
                frame += ansi::kReset;
            } else if (occ == CellOccupant::Enemy) {
                frame += ansi::kRed;
                frame += ch;
                frame += ansi::kReset;
            } else if (ch == 'G') {
                frame += ansi::kYellow;
                frame += ch;
                frame += ansi::kReset;
            } else if (ch == 'P') {
                frame += ansi::kGreen;
                frame += ch;
                frame += ansi::kReset;
            } else if (ch == 'B') {
                frame += ansi::kBlueBg;
                frame += ch;
                frame += ansi::kReset;
            } else if (cell.isStair() && cell.isStairRevealed()) {
                frame += ansi::kCyanBright;
                frame += ch;
                frame += ansi::kReset;
            } else {
                frame += ch;
            }
        }
        if (interactive_) {
            frame += ansi::kClearToEol;
        }
        frame += '\n';
    }

    const Player *pc = grid.player();
    if (pc != nullptr) {
        std::string left = "Race: " + pc->race() + " Gold: " + formatGold(pc->gold());
        std::string right = "Floor: " + std::to_string(grid.level());
        frame += left;
        const int pad = std::max(1, kFloorWidth - static_cast<int>(left.size() + right.size()));
        frame.append(static_cast<std::size_t>(pad), ' ');
        frame += right;
        if (interactive_) frame += ansi::kClearToEol;
        frame += '\n';

        frame += "HP: ";
        frame += std::to_string(pc->hp());
        if (interactive_) frame += ansi::kClearToEol;
        frame += '\n';

        frame += "Atk: ";
        frame += std::to_string(pc->atk());
        if (interactive_) frame += ansi::kClearToEol;
        frame += '\n';

        frame += "Def: ";
        frame += std::to_string(pc->def());
        if (interactive_) frame += ansi::kClearToEol;
        frame += '\n';

        frame += "Action: ";
        frame += grid.action();
        if (interactive_) frame += ansi::kClearToEol;
        frame += '\n';
    }

    if (!notice.empty()) {
        frame += notice;
        if (interactive_) frame += ansi::kClearToEol;
        frame += '\n';
    }

    if (includePrompt) {
        frame += "Command: ";
        if (interactive_) {
            frame += ansi::kClearToEnd;
        }
    } else if (interactive_) {
        frame += ansi::kClearToEnd;
    }

    return frame;
}

void Renderer::renderFrame(const Grid &grid, const std::string &notice, bool includePrompt) {
    const std::string frame = formatFrame(grid, notice, includePrompt);
    out_.write(frame.data(), static_cast<std::streamsize>(frame.size()));
    out_.flush();
}

void Renderer::renderScreen(const std::string &content, bool trailingNewline) {
    if (!interactive_) {
        out_.write(content.data(), static_cast<std::streamsize>(content.size()));
        if (trailingNewline) out_.put('\n');
        out_.flush();
        return;
    }

    std::string buf;
    buf.reserve(content.size() + 128);
    buf += ansi::kCursorHome;
    for (char ch : content) {
        if (ch == '\n') {
            buf += ansi::kClearToEol;
        }
        buf += ch;
    }
    if (trailingNewline) {
        buf += ansi::kClearToEol;
        buf += '\n';
    }
    buf += ansi::kClearToEnd;
    out_.write(buf.data(), static_cast<std::streamsize>(buf.size()));
    out_.flush();
}

void Renderer::writeRaw(const std::string &content) {
    out_.write(content.data(), static_cast<std::streamsize>(content.size()));
    out_.flush();
}

} // namespace cc3k
