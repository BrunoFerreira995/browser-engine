#pragma once

#include <cstddef>
#include <filesystem>
#include <string>

namespace browser {

struct BrowserConfig {
    std::string user_agent{"browser-engine/0.1"};
    std::size_t max_response_bytes{4U * 1024U * 1024U};
    std::size_t max_redirects{5U};
    std::size_t max_dom_depth{256U};
    int request_timeout_ms{5000};
    bool allow_file_urls{true};
    std::size_t max_cookie_bytes{4096U};
    std::size_t max_total_cookie_bytes{65536U};
    std::size_t max_storage_bytes{5U * 1024U * 1024U};
    bool allow_third_party_cookies{false};
    bool allow_persistent_storage{false};
};

BrowserConfig default_config();
bool validate_config(const BrowserConfig& config, std::string& error);
bool load_config(const std::filesystem::path& path, BrowserConfig& config, std::string& error);

} // namespace browser
