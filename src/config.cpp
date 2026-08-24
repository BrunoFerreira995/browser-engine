#include "browser/config.hpp"

#include <fstream>
#include <limits>
#include <sstream>

namespace browser {
namespace {

std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1U);
}

bool parse_size(const std::string& value, std::size_t& output) {
    try {
        std::size_t consumed = 0;
        const auto parsed = std::stoull(value, &consumed);
        if (consumed != value.size() || parsed > std::numeric_limits<std::size_t>::max()) return false;
        output = static_cast<std::size_t>(parsed);
        return true;
    } catch (...) {
        return false;
    }
}

} // namespace

BrowserConfig default_config() { return {}; }

bool validate_config(const BrowserConfig& config, std::string& error) {
    if (config.user_agent.empty()) { error = "user_agent must not be empty"; return false; }
    if (config.max_response_bytes == 0U) { error = "max_response_bytes must be greater than zero"; return false; }
    if (config.max_redirects > 100U) { error = "max_redirects must not exceed 100"; return false; }
    if (config.max_dom_depth == 0U) { error = "max_dom_depth must be greater than zero"; return false; }
    if (config.request_timeout_ms <= 0) { error = "request_timeout_ms must be greater than zero"; return false; }
    if (config.max_cookie_bytes == 0U) { error = "max_cookie_bytes must be greater than zero"; return false; }
    if (config.max_total_cookie_bytes == 0U) { error = "max_total_cookie_bytes must be greater than zero"; return false; }
    if (config.max_storage_bytes == 0U) { error = "max_storage_bytes must be greater than zero"; return false; }
    return true;
}

bool load_config(const std::filesystem::path& path, BrowserConfig& config, std::string& error) {
    std::ifstream input(path);
    if (!input) { error = "cannot open config: " + path.string(); return false; }

    config = default_config();
    std::string line;
    std::size_t line_number = 0U;
    while (std::getline(input, line)) {
        ++line_number;
        line = trim(line);
        if (line.empty() || line.front() == '#') continue;
        const auto separator = line.find('=');
        if (separator == std::string::npos) {
            error = "config line " + std::to_string(line_number) + " is missing '='";
            return false;
        }
        const auto key = trim(line.substr(0, separator));
        const auto value = trim(line.substr(separator + 1U));
        if (key == "user_agent") config.user_agent = value;
        else if (key == "max_response_bytes") {
            if (!parse_size(value, config.max_response_bytes)) error = "invalid max_response_bytes";
        } else if (key == "max_dom_depth") {
            if (!parse_size(value, config.max_dom_depth)) error = "invalid max_dom_depth";
        }
        else if (key == "max_redirects") {
            if (!parse_size(value, config.max_redirects)) error = "invalid max_redirects";
        }
        else if (key == "request_timeout_ms") {
            try { config.request_timeout_ms = std::stoi(value); } catch (...) { error = "invalid request_timeout_ms"; }
        } else if (key == "allow_file_urls") {
            if (value == "true") config.allow_file_urls = true;
            else if (value == "false") config.allow_file_urls = false;
            else error = "allow_file_urls must be true or false";
        } else if (key == "max_cookie_bytes") {
            if (!parse_size(value, config.max_cookie_bytes)) error = "invalid max_cookie_bytes";
        } else if (key == "max_total_cookie_bytes") {
            if (!parse_size(value, config.max_total_cookie_bytes)) error = "invalid max_total_cookie_bytes";
        } else if (key == "max_storage_bytes") {
            if (!parse_size(value, config.max_storage_bytes)) error = "invalid max_storage_bytes";
        } else if (key == "allow_third_party_cookies") {
            if (value == "true") config.allow_third_party_cookies = true;
            else if (value == "false") config.allow_third_party_cookies = false;
            else error = "allow_third_party_cookies must be true or false";
        } else if (key == "allow_persistent_storage") {
            if (value == "true") config.allow_persistent_storage = true;
            else if (value == "false") config.allow_persistent_storage = false;
            else error = "allow_persistent_storage must be true or false";
        } else error = "unknown config key: " + key;
        if (!error.empty()) return false;
    }
    return validate_config(config, error);
}

} // namespace browser
