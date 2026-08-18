#include "browser/privacy.hpp"

#include <sstream>

namespace browser {

PrivacyPolicy PrivacyPolicy::from_config(const BrowserConfig& config) {
    return {config.max_cookie_bytes, config.max_total_cookie_bytes, config.max_storage_bytes,
            config.allow_third_party_cookies, config.allow_persistent_storage};
}

CookieJar::CookieJar(PrivacyPolicy policy) : policy_(policy) {}

bool CookieJar::set_cookie(const std::string& origin, const std::string& header, const bool third_party,
                           std::string& error) {
    if (origin.empty()) { error = "cookie origin must not be empty"; return false; }
    if (third_party && !policy_.allow_third_party_cookies) {
        error = "third-party cookies are blocked by policy";
        return false;
    }
    const auto end = header.find(';');
    const auto pair = header.substr(0U, end);
    const auto separator = pair.find('=');
    if (separator == std::string::npos || separator == 0U) { error = "invalid cookie pair"; return false; }
    const auto name = pair.substr(0U, separator);
    const auto value = pair.substr(separator + 1U);
    const auto bytes = name.size() + value.size();
    if (bytes > policy_.max_cookie_bytes) { error = "cookie exceeds per-cookie limit"; return false; }
    auto& jar = cookies_[origin];
    const auto existing = jar.find(name);
    const auto current = existing == jar.end() ? 0U : existing->first.size() + existing->second.size();
    if (total_bytes() - current + bytes > policy_.max_total_cookie_bytes) {
        error = "origin cookies exceed total limit";
        return false;
    }
    jar[name] = value;
    return true;
}

std::string CookieJar::cookie_header(const std::string& origin) const {
    const auto found = cookies_.find(origin);
    if (found == cookies_.end()) return {};
    std::ostringstream output;
    bool first = true;
    for (const auto& [name, value] : found->second) {
        if (!first) output << "; ";
        output << name << '=' << value;
        first = false;
    }
    return output.str();
}

std::size_t CookieJar::total_bytes() const {
    std::size_t total = 0U;
    for (const auto& [origin, jar] : cookies_) {
        (void)origin;
        for (const auto& [name, value] : jar) total += name.size() + value.size();
    }
    return total;
}

OriginStorage::OriginStorage(PrivacyPolicy policy) : policy_(policy) {}

bool OriginStorage::put(const std::string& origin, const std::string& key, const std::string& value,
                        std::string& error) {
    if (origin.empty() || key.empty()) { error = "storage origin and key must not be empty"; return false; }
    auto& entries = storage_[origin];
    const auto existing = entries.find(key);
    const auto current = existing == entries.end() ? 0U : existing->first.size() + existing->second.size();
    if (bytes_for_origin(origin) - current + key.size() + value.size() > policy_.max_storage_bytes) {
        error = "origin storage exceeds limit";
        return false;
    }
    entries[key] = value;
    return true;
}

std::optional<std::string> OriginStorage::get(const std::string& origin, const std::string& key) const {
    const auto origin_found = storage_.find(origin);
    if (origin_found == storage_.end()) return std::nullopt;
    const auto found = origin_found->second.find(key);
    if (found == origin_found->second.end()) return std::nullopt;
    return found->second;
}

bool OriginStorage::remove(const std::string& origin, const std::string& key) {
    const auto found = storage_.find(origin);
    if (found == storage_.end()) return false;
    return found->second.erase(key) != 0U;
}

void OriginStorage::clear(const std::string& origin) { storage_.erase(origin); }

std::size_t OriginStorage::bytes_for_origin(const std::string& origin) const {
    const auto found = storage_.find(origin);
    if (found == storage_.end()) return 0U;
    std::size_t total = 0U;
    for (const auto& [key, value] : found->second) total += key.size() + value.size();
    return total;
}

} // namespace browser
