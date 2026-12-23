#ifndef CC3K_IO_RENDERER_H_
#define CC3K_IO_RENDERER_H_

#include <ostream>
#include <string>

namespace cc3k {

class Grid;

class Renderer {
    std::ostream &out_;
    bool interactive_;
    bool useAltScreen_;
    bool inSession_ = false;
    bool signalGuardInstalled_ = false;

public:
    class SessionGuard {
        Renderer &renderer_;

    public:
        explicit SessionGuard(Renderer &renderer);
        ~SessionGuard();
        SessionGuard(const SessionGuard &) = delete;
        SessionGuard &operator=(const SessionGuard &) = delete;
    };

    Renderer(std::ostream &out, bool interactive = false, bool useAltScreen = true);
    ~Renderer();

    bool isInteractive() const { return interactive_; }
    bool inSession() const { return inSession_; }

    void beginSession();
    void endSession();

    std::string formatFrame(const Grid &grid, const std::string &notice = "",
                            bool includePrompt = false) const;
    void renderFrame(const Grid &grid, const std::string &notice = "", bool includePrompt = false);
    void renderScreen(const std::string &content, bool trailingNewline = false);
    void writeRaw(const std::string &content);
};

} // namespace cc3k

#endif
