#pragma once

#include "browser/config.hpp"

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>

namespace browser {

struct PrivacyPolicy {
    std::size_t max_cookie_bytes{4096U};
    std::size_t max_total_cookie_bytes{65536U};
    std::size_t max_storage_bytes{5U * 1024U * 1024U};
    bool allow_third_party_cookies{false};
    bool allow_persistent_storage{false};

    static PrivacyPolicy from_config(const BrowserConfig& config);
};

class CookieJar {
public:
    explicit CookieJar(PrivacyPolicy policy = {});
    bool set_cookie(const std::string& origin, const std::string& header, bool third_party,
                    std::string& error);
    std::string cookie_header(const std::string& origin) const;
    std::size_t total_bytes() const;

private:
    using CookieMap = std::map<std::string, std::string>;
    PrivacyPolicy policy_;
    std::unordered_map<std::string, CookieMap> cookies_;
};

class OriginStorage {
public:
    explicit OriginStorage(PrivacyPolicy policy = {});
    bool put(const std::string& origin, const std::string& key, const std::string& value,
             std::string& error);
    std::optional<std::string> get(const std::string& origin, const std::string& key) const;
    bool remove(const std::string& origin, const std::string& key);
    void clear(const std::string& origin);
    std::size_t bytes_for_origin(const std::string& origin) const;

private:
    using StorageMap = std::map<std::string, std::string>;
    PrivacyPolicy policy_;
    std::unordered_map<std::string, StorageMap> storage_;
};

} // namespace browser
