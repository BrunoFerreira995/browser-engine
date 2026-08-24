#pragma once

#include "browser/layout.hpp"

#include <functional>
#include <string>
#include <vector>

namespace browser {

struct WindowConfig {
    int width{1024};
    int height{768};
    std::string title{"Browser Engine"};
};

enum class WindowEventType { expose, resize, close };
enum class WindowAction { navigate, back, forward, reload };

struct WindowEvent {
    WindowEventType type{WindowEventType::expose};
    int width{0};
    int height{0};
};

using EventHandler = std::function<void(const WindowEvent&)>;
using RenderHandler = std::function<std::vector<DisplayCommand>(int width, int height)>;
using ActionHandler = std::function<void(WindowAction action, const std::string& value, std::string& error)>;
using AddressHandler = std::function<std::string()>;

class Window {
public:
    explicit Window(WindowConfig config = {});
    bool run(const EventHandler& handler, const RenderHandler& render, const ActionHandler& action, const AddressHandler& address, std::string& error);
    void request_close();
    [[nodiscard]] bool native_available() const;

private:
    WindowConfig config_;
};

} // namespace browser
