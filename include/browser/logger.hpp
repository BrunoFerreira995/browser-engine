#pragma once

#include <string_view>

namespace browser {

enum class LogLevel { debug, info, warning, error };

void set_log_level(LogLevel level);
void log(LogLevel level, std::string_view message);

} // namespace browser
