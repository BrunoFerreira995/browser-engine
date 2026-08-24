#include "browser/url.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>

namespace browser {
namespace {
std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

std::string percent_decode(const std::string& value) {
    std::string result;
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '%' && i + 2U < value.size()) {
            try { result += static_cast<char>(std::stoi(value.substr(i + 1U, 2U), nullptr, 16)); i += 2U; continue; }
            catch (...) { }
        }
        result += value[i];
    }
    return result;
}
} // namespace

bool Url::parse(const std::string& input, Url& url, std::string& error) {
    if (input.empty()) { error = "URL is empty"; return false; }
    const auto scheme_end = input.find("://");
    if (scheme_end == std::string::npos) {
        const auto path = std::filesystem::absolute(input).lexically_normal();
        url = Url{"file", {}, 0, path.string(), {}};
        return true;
    }
    url = Url{};
    url.scheme = lower(input.substr(0, scheme_end));
    const auto authority_start = scheme_end + 3U;
    const auto path_start = input.find_first_of("/?#", authority_start);
    const auto authority = input.substr(authority_start, path_start == std::string::npos ? std::string::npos : path_start - authority_start);
    if (url.scheme == "file") {
        url.host = authority;
        const auto target = path_start == std::string::npos ? "/" : input.substr(path_start);
        const auto fragment_start = target.find('#');
        const auto without_fragment = target.substr(0, fragment_start);
        url.path = percent_decode(without_fragment.empty() || without_fragment.front() == '?' ? "/" : without_fragment.substr(0, without_fragment.find('?')));
        if (url.path.empty()) url.path = "/";
        return true;
    }
    if (authority.empty()) { error = "URL host is empty"; return false; }
    const auto port_start = authority.rfind(':');
    if (port_start != std::string::npos && authority.find(']') == std::string::npos) {
        url.host = authority.substr(0, port_start);
        try { url.port = static_cast<std::uint16_t>(std::stoul(authority.substr(port_start + 1U))); }
        catch (...) { error = "invalid URL port"; return false; }
    } else url.host = authority;
    if (url.host.empty()) { error = "URL host is empty"; return false; }
    const auto target = path_start == std::string::npos ? "/" : input.substr(path_start);
    const auto fragment_start = target.find('#');
    const auto without_fragment = target.substr(0, fragment_start);
    const auto query_start = without_fragment.find('?');
    url.path = query_start == std::string::npos ? without_fragment : without_fragment.substr(0, query_start);
    url.query = query_start == std::string::npos ? "" : without_fragment.substr(query_start + 1U);
    if (url.path.empty()) url.path = "/";
    if (url.port == 0) url.port = url.scheme == "https" ? 443 : 80;
    return true;
}

std::string Url::to_string() const {
    if (scheme == "file") return "file://" + path;
    std::string result = scheme + "://" + host;
    const auto default_port = scheme == "https" ? 443 : 80;
    if (port != default_port) result += ":" + std::to_string(port);
    result += path;
    if (!query.empty()) result += "?" + query;
    return result;
}
} // namespace browser
