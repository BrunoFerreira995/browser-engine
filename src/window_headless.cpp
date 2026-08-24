#include "browser/window.hpp"

#include <utility>

namespace browser {

Window::Window(WindowConfig config) : config_(std::move(config)) {}

bool Window::run(const EventHandler&, const RenderHandler&, const ActionHandler&, const AddressHandler&, std::string& error) {
    error = "native window support is unavailable on this platform; use the shell or add a platform backend";
    return false;
}

void Window::request_close() {}
bool Window::native_available() const { return false; }

} // namespace browser
