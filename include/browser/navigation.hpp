#pragma once

#include "browser/config.hpp"
#include "browser/url.hpp"

#include <cstddef>
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include <utility>

namespace browser {

struct Resource {
    int status{0};
    std::string content_type;
    std::string body;
};

struct NavigationEntry {
    Url url;
    Resource resource;
};

bool decode_chunked_body(const std::string& encoded, std::string& decoded, std::string& error);
bool decode_content_body(const std::string& encoded, const std::string& content_encoding, std::string& decoded, std::size_t max_output_bytes, std::string& error);

class Navigator {
public:
    using CancellationToken = std::shared_ptr<std::atomic_bool>;

    explicit Navigator(BrowserConfig config);

    bool open(const std::string& input, std::string& error);
    bool open_relative(const std::string& target, std::string& error);
    bool load_subresource(const std::string& target, Resource& resource, std::string& error) const;
    bool submit_form(const std::string& action, const std::string& method, const std::vector<std::pair<std::string, std::string>>& fields, std::string& error);
    bool back(std::string& error);
    bool forward(std::string& error);
    bool reload(std::string& error);
    [[nodiscard]] const NavigationEntry* current() const;
    [[nodiscard]] std::size_t history_size() const;
    [[nodiscard]] std::size_t history_index() const;
    [[nodiscard]] const std::vector<NavigationEntry>& history() const;

private:
    CancellationToken begin_navigation();
    void finish_navigation(const CancellationToken& token);
    bool load(Url& url, Resource& resource, std::string& error, const CancellationToken& token) const;
    BrowserConfig config_;
    std::vector<NavigationEntry> history_;
    std::size_t index_{0};
    mutable std::mutex navigation_mutex_;
    CancellationToken active_navigation_;
};

} // namespace browser
