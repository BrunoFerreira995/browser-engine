#pragma once

#include <functional>
#include <string>

namespace browser {

struct WindowConfig {
    int width{1024};
    int height{768};
    std::string title{"Browser Engine"};
};

enum class WindowEventType { expose, resize, close };

struct WindowEvent {
    WindowEventType type{WindowEventType::expose};
    int width{0};
    int height{0};
};

using EventHandler = std::function<void(const WindowEvent&)>;

class Window {
public:
    explicit Window(WindowConfig config = {});
    bool run(const EventHandler& handler, std::string& error);
    void request_close();
    [[nodiscard]] bool native_available() const;

private:
    WindowConfig config_;
};

} // namespace browser
