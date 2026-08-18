#include "browser/logger.hpp"

#include <iostream>
#include <mutex>

namespace browser {
namespace {
LogLevel current_level = LogLevel::info;
std::mutex log_mutex;

const char* label(LogLevel level) {
    switch (level) { case LogLevel::debug: return "DEBUG"; case LogLevel::info: return "INFO"; case LogLevel::warning: return "WARN"; case LogLevel::error: return "ERROR"; }
    return "UNKNOWN";
}
} // namespace

void set_log_level(LogLevel level) { current_level = level; }

void log(LogLevel level, std::string_view message) {
    if (static_cast<int>(level) < static_cast<int>(current_level)) return;
    std::lock_guard lock(log_mutex);
    std::cerr << '[' << label(level) << "] " << message << '\n';
}
} // namespace browser
