#pragma once

#include <cstdint>
#include <string>

namespace browser {

struct Url {
    std::string scheme;
    std::string host;
    std::uint16_t port{0};
    std::string path{"/"};
    std::string query;

    static bool parse(const std::string& input, Url& url, std::string& error);
    [[nodiscard]] std::string to_string() const;
};

} // namespace browser
