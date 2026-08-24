#include "browser/navigation.hpp"

#include "browser/fixture_loader.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <filesystem>
#include <netdb.h>
#include <sstream>
#include <condition_variable>
#include <chrono>
#include <cerrno>
#include <cstring>
#include <thread>
#include <unordered_map>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#if defined(BROWSER_ENGINE_HAS_ZLIB)
#include <zlib.h>
#endif

#if defined(BROWSER_ENGINE_HAS_OPENSSL)
#include <openssl/err.h>
#include <openssl/ssl.h>
#include <openssl/x509_vfy.h>
#endif

namespace browser {
namespace {
using HeaderMap = std::unordered_map<std::string, std::string>;

std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

std::string trim(std::string value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1U);
}

std::string url_encode(const std::string& value) {
    static constexpr char hex[] = "0123456789ABCDEF"; std::string encoded;
    for (const char character : value) {
        const auto byte = static_cast<unsigned char>(character);
        if (std::isalnum(byte) != 0 || character == '-' || character == '_' || character == '.' || character == '~') encoded += character;
        else if (character == ' ') encoded += '+';
        else { encoded += '%'; encoded += hex[byte >> 4U]; encoded += hex[byte & 0x0FU]; }
    }
    return encoded;
}

bool is_redirect(int status) { return status == 301 || status == 302 || status == 303 || status == 307 || status == 308; }

std::string categorized(const std::string& category, const std::string& message) {
    return "[" + category + "] " + message;
}

bool parse_size(const std::string& value, std::size_t& result, int base = 10) {
    try { std::size_t used = 0U; result = std::stoull(value, &used, base); return used == value.size(); }
    catch (...) { return false; }
}

struct ResolvedAddress {
    sockaddr_storage address{};
    socklen_t length{0};
    int family{0};
    int socktype{0};
    int protocol{0};
};

struct ResolverState {
    std::mutex mutex;
    std::condition_variable condition;
    bool done{false};
    int result{0};
    std::vector<ResolvedAddress> addresses;
};

bool resolve_addresses(const std::string& host, const std::string& port, int timeout_ms, const Navigator::CancellationToken& token, std::vector<ResolvedAddress>& addresses, std::string& error) {
    auto state = std::make_shared<ResolverState>();
    std::thread([state, host, port] {
        addrinfo hints{}; hints.ai_flags = AI_ADDRCONFIG; hints.ai_socktype = SOCK_STREAM; hints.ai_family = AF_UNSPEC;
        addrinfo* resolved = nullptr;
        state->result = getaddrinfo(host.c_str(), port.c_str(), &hints, &resolved);
        if (state->result == 0) {
            for (auto* address = resolved; address != nullptr; address = address->ai_next) {
                if (address->ai_addrlen > sizeof(sockaddr_storage)) continue;
                ResolvedAddress copy; copy.length = static_cast<socklen_t>(address->ai_addrlen); copy.family = address->ai_family; copy.socktype = address->ai_socktype; copy.protocol = address->ai_protocol;
                std::memcpy(&copy.address, address->ai_addr, address->ai_addrlen); state->addresses.push_back(copy);
            }
            freeaddrinfo(resolved);
        }
        { std::lock_guard lock(state->mutex); state->done = true; }
        state->condition.notify_one();
    }).detach();

    std::unique_lock lock(state->mutex);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
    while (!state->done) {
        if (token->load()) { error = "[cancelled] DNS resolution canceled"; return false; }
        if (state->condition.wait_until(lock, deadline) == std::cv_status::timeout && !state->done) { error = "[timeout] DNS resolution timed out for " + host; return false; }
    }
    if (state->result != 0 || state->addresses.empty()) { error = "[dns] resolution failed for " + host + ": " + gai_strerror(state->result); return false; }
    addresses = std::move(state->addresses);
    return true;
}

bool read_file(const Url& url, Resource& resource, std::size_t limit, const Navigator::CancellationToken& token, std::string& error) {
    if (!url.host.empty() && url.host != "localhost") { error = "file URL host must be empty or localhost"; return false; }
    std::ifstream input(url.path, std::ios::binary);
    if (!input) { error = "cannot open file: " + url.path; return false; }
    resource.body.clear(); char buffer[8192];
    while (input.read(buffer, sizeof(buffer)) || input.gcount() > 0) {
        if (token->load()) { error = "[cancelled] navigation canceled"; return false; }
        resource.body.append(buffer, static_cast<std::size_t>(input.gcount()));
        if (resource.body.size() > limit) { error = categorized("limit", "resource exceeds max_response_bytes"); return false; }
    }
    if (resource.body.size() > limit) { error = categorized("limit", "resource exceeds max_response_bytes"); return false; }
    resource.status = 200;
    resource.content_type = "text/html";
    return true;
}

bool read_http(const Url& url, int& status, HeaderMap& headers, std::string& body, const BrowserConfig& config, const Navigator::CancellationToken& token, std::string& error) {
    const bool secure = url.scheme == "https";
#if !defined(BROWSER_ENGINE_HAS_OPENSSL)
    if (secure) { error = categorized("tls", "HTTPS requires OpenSSL; no TLS backend is available"); return false; }
#endif
    const auto port = std::to_string(url.port);
    std::vector<ResolvedAddress> addresses;
    if (!resolve_addresses(url.host, port, config.request_timeout_ms, token, addresses, error)) return false;
    int socket_fd = -1;
    for (const auto& address : addresses) {
        if (token->load()) { error = "[cancelled] navigation canceled"; return false; }
        socket_fd = socket(address.family, address.socktype, address.protocol);
        if (socket_fd < 0) continue;
        timeval timeout{config.request_timeout_ms / 1000, (config.request_timeout_ms % 1000) * 1000};
        setsockopt(socket_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        setsockopt(socket_fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
        if (connect(socket_fd, reinterpret_cast<const sockaddr*>(&address.address), address.length) == 0) break;
        close(socket_fd); socket_fd = -1;
    }
    if (socket_fd < 0) { error = categorized("connect", "could not connect to " + url.host); return false; }
#if defined(BROWSER_ENGINE_HAS_OPENSSL)
    SSL_CTX* ssl_context = nullptr;
    SSL* ssl = nullptr;
    if (secure) {
        ssl_context = SSL_CTX_new(TLS_client_method());
        if (ssl_context == nullptr || SSL_CTX_set_default_verify_paths(ssl_context) != 1) { if (ssl_context != nullptr) SSL_CTX_free(ssl_context); close(socket_fd); error = categorized("tls", "certificate store is unavailable"); return false; }
        // HTTP commonly uses a TCP close as the response terminator without a TLS close_notify.
        // OpenSSL 3 otherwise reports that normal end-of-response as UNEXPECTED_EOF.
        SSL_CTX_set_options(ssl_context, SSL_OP_IGNORE_UNEXPECTED_EOF);
        SSL_CTX_set_verify(ssl_context, SSL_VERIFY_PEER, nullptr);
        ssl = SSL_new(ssl_context);
        X509_VERIFY_PARAM* verify_parameters = ssl == nullptr ? nullptr : SSL_get0_param(ssl);
        if (ssl == nullptr || SSL_set_tlsext_host_name(ssl, url.host.c_str()) != 1 || X509_VERIFY_PARAM_set1_host(verify_parameters, url.host.c_str(), 0) != 1 || SSL_set_fd(ssl, socket_fd) != 1 || SSL_connect(ssl) != 1) { if (ssl != nullptr) SSL_free(ssl); SSL_CTX_free(ssl_context); close(socket_fd); error = categorized("tls", "handshake failed"); return false; }
        if (SSL_get_verify_result(ssl) != X509_V_OK) { SSL_shutdown(ssl); SSL_free(ssl); SSL_CTX_free(ssl_context); close(socket_fd); error = categorized("tls", "certificate validation failed"); return false; }
    }
#endif
    std::string request = "GET " + url.path + (url.query.empty() ? "" : "?" + url.query) + " HTTP/1.1\r\nHost: " + url.host + "\r\nConnection: close\r\nUser-Agent: " + config.user_agent + "\r\n";
#if defined(BROWSER_ENGINE_HAS_ZLIB)
    request += "Accept-Encoding: gzip, deflate\r\n";
#endif
    request += "\r\n";
    std::size_t sent_total = 0U;
    while (sent_total < request.size()) {
        if (token->load()) {
#if defined(BROWSER_ENGINE_HAS_OPENSSL)
            if (ssl != nullptr) { SSL_free(ssl); SSL_CTX_free(ssl_context); }
#endif
            close(socket_fd); error = "[cancelled] navigation canceled"; return false;
        }
#if defined(BROWSER_ENGINE_HAS_OPENSSL)
        const auto sent = secure ? SSL_write(ssl, request.data() + sent_total, static_cast<int>(request.size() - sent_total)) : send(socket_fd, request.data() + sent_total, request.size() - sent_total, 0);
#else
        const auto sent = send(socket_fd, request.data() + sent_total, request.size() - sent_total, 0);
#endif
        if (sent <= 0) {
#if defined(BROWSER_ENGINE_HAS_OPENSSL)
            if (ssl != nullptr) SSL_free(ssl);
            if (ssl_context != nullptr) SSL_CTX_free(ssl_context);
#endif
            close(socket_fd); error = "[http] failed to send HTTP request"; return false;
        }
        sent_total += static_cast<std::size_t>(sent);
    }
    std::string response; char buffer[8192];
    while (true) {
        if (token->load()) {
#if defined(BROWSER_ENGINE_HAS_OPENSSL)
            if (ssl != nullptr) { SSL_free(ssl); SSL_CTX_free(ssl_context); }
#endif
            close(socket_fd); error = "[cancelled] navigation canceled"; return false;
        }
#if defined(BROWSER_ENGINE_HAS_OPENSSL)
        int received = secure ? SSL_read(ssl, buffer, sizeof(buffer)) : static_cast<int>(recv(socket_fd, buffer, sizeof(buffer), 0));
        if (secure && received <= 0) {
            const auto ssl_error = SSL_get_error(ssl, received);
            if (ssl_error == SSL_ERROR_ZERO_RETURN) break;
            const auto system_error = errno;
            std::string detail;
            const auto openssl_error = ERR_get_error();
            if (openssl_error != 0U) detail = ERR_error_string(openssl_error, nullptr);
            SSL_free(ssl); SSL_CTX_free(ssl_context); close(socket_fd);
            if (ssl_error == SSL_ERROR_SYSCALL && (system_error == EAGAIN || system_error == EWOULDBLOCK)) {
                error = "[timeout] TLS read timed out";
            } else if (ssl_error == SSL_ERROR_SYSCALL && system_error == 0) {
                error = "[tls] peer closed TLS connection without close_notify";
            } else {
                error = "[tls] TLS read failed (OpenSSL error " + std::to_string(ssl_error);
                if (!detail.empty()) error += ": " + detail;
                error += ")";
            }
            return false;
        }
#else
        const auto received = recv(socket_fd, buffer, sizeof(buffer), 0);
#endif
        if (received <= 0) break;
        response.append(buffer, static_cast<std::size_t>(received));
        if (response.size() > config.max_response_bytes && response.size() - config.max_response_bytes > 65536U) { close(socket_fd); error = categorized("limit", "HTTP response exceeds max_response_bytes"); return false; }
    }
#if defined(BROWSER_ENGINE_HAS_OPENSSL)
    if (ssl != nullptr) { SSL_shutdown(ssl); SSL_free(ssl); SSL_CTX_free(ssl_context); }
#endif
    close(socket_fd);
    std::size_t response_offset = 0U;
    std::size_t header_end = std::string::npos;
    std::size_t first_line_end = std::string::npos;
    while (true) {
        header_end = response.find("\r\n\r\n", response_offset);
        if (header_end == std::string::npos) break;
        first_line_end = response.find("\r\n", response_offset);
        if (first_line_end == std::string::npos || first_line_end > header_end) break;
        std::istringstream interim_status(response.substr(response_offset, first_line_end - response_offset));
        std::string interim_protocol; int interim_code = 0; interim_status >> interim_protocol >> interim_code;
        if (interim_code >= 100 && interim_code < 200 && interim_code != 101) { response_offset = header_end + 4U; continue; }
        break;
    }
    if (header_end == std::string::npos) { error = "malformed HTTP response"; return false; }
    std::istringstream status_line(response.substr(response_offset, first_line_end - response_offset));
    std::string protocol; status_line >> protocol >> status;
    if (status == 0) { error = "malformed HTTP status"; return false; }
    headers.clear();
    std::size_t header_cursor = first_line_end + 2U;
    while (header_cursor < header_end) {
        const auto line_end = response.find("\r\n", header_cursor);
        const auto colon = response.find(':', header_cursor);
        if (line_end == std::string::npos || colon == std::string::npos || colon > line_end) { error = "malformed HTTP header"; return false; }
        headers[lower(trim(response.substr(header_cursor, colon - header_cursor)))] = trim(response.substr(colon + 1U, line_end - colon - 1U));
        header_cursor = line_end + 2U;
    }
    body = response.substr(header_end + 4U);
    const bool no_body_status = (status >= 100 && status < 200) || status == 204 || status == 304;
    const auto transfer = lower(headers["transfer-encoding"]);
    if (no_body_status) body.clear();
    else if (!transfer.empty()) {
        std::size_t coding_start = 0U; bool chunked = false;
        while (coding_start < transfer.size()) {
            const auto comma = transfer.find(',', coding_start);
            const auto coding = trim(transfer.substr(coding_start, comma == std::string::npos ? std::string::npos : comma - coding_start));
            if (coding == "chunked") chunked = true;
            else if (coding != "identity") { error = "unsupported Transfer-Encoding: " + coding; return false; }
            if (comma == std::string::npos) break;
            coding_start = comma + 1U;
        }
        if (!chunked) { error = "HTTP Transfer-Encoding lacks chunked framing"; return false; }
        std::string decoded;
        if (!decode_chunked_body(body, decoded, error)) return false;
        body = std::move(decoded);
    } else if (headers.contains("content-length")) {
        std::size_t content_length = 0U;
        if (!parse_size(trim(headers["content-length"]), content_length) || content_length > body.size()) { error = "invalid or incomplete Content-Length"; return false; }
        body.resize(content_length);
    }
    const auto content_encoding = lower(trim(headers["content-encoding"]));
    if (!content_encoding.empty() && content_encoding != "identity") {
        std::string decoded;
        if (!decode_content_body(body, content_encoding, decoded, config.max_response_bytes, error)) return false;
        body = std::move(decoded);
    }
    if (body.size() > config.max_response_bytes) { error = categorized("limit", "resource exceeds max_response_bytes"); return false; }
    return true;
}

bool resolve_redirect(const Url& current, const std::string& location, Url& resolved, std::string& error) {
    const auto target = trim(location);
    if (target.empty()) { error = categorized("redirect", "Location is empty"); return false; }
    if (target.find("://") != std::string::npos || target.rfind("file:", 0U) == 0U) {
        if (!Url::parse(target, resolved, error)) { error = categorized("redirect", error); return false; }
        return true;
    }
    if (current.scheme == "file") { const auto base = std::filesystem::path(current.path).parent_path(); return Url::parse((base / location).lexically_normal().string(), resolved, error); }
    if (current.scheme != "http" && current.scheme != "https") { error = "relative redirect from non-HTTP URL"; return false; }
    std::string base = current.scheme + "://" + current.host;
    const auto default_port = current.scheme == "https" ? 443 : 80;
    if (current.port != default_port) base += ":" + std::to_string(current.port);
    if (target.rfind("//", 0U) == 0U) return Url::parse(current.scheme + ":" + target, resolved, error);
    if (target.front() == '/') return Url::parse(base + target, resolved, error);
    if (target.front() == '?') return Url::parse(base + current.path + target, resolved, error);
    if (target.front() == '#') {
        resolved = current;
        return true;
    }
    const auto slash = current.path.rfind('/');
    if (!Url::parse(base + (slash == std::string::npos ? "/" : current.path.substr(0, slash + 1U)) + target, resolved, error)) {
        error = categorized("redirect", error);
        return false;
    }
    return true;
}
} // namespace

bool decode_chunked_body(const std::string& encoded, std::string& decoded, std::string& error) {
    decoded.clear(); std::size_t cursor = 0U;
    while (cursor < encoded.size()) {
        const auto line_end = encoded.find("\r\n", cursor);
        if (line_end == std::string::npos) { error = "incomplete chunk size"; return false; }
        auto size_text = encoded.substr(cursor, line_end - cursor);
        const auto extension = size_text.find(';'); if (extension != std::string::npos) size_text.resize(extension);
        std::size_t chunk_size = 0U;
        if (!parse_size(trim(size_text), chunk_size, 16)) { error = "invalid chunk size"; return false; }
        cursor = line_end + 2U;
        if (chunk_size == 0U) {
            while (cursor < encoded.size()) {
                const auto trailer_end = encoded.find("\r\n", cursor);
                if (trailer_end == std::string::npos) { error = "incomplete chunk trailer"; return false; }
                if (trailer_end == cursor) return true;
                if (encoded.find(':', cursor) > trailer_end) { error = "malformed chunk trailer"; return false; }
                cursor = trailer_end + 2U;
            }
            error = "chunked body is missing the trailer terminator"; return false;
        }
        if (chunk_size > encoded.size() - cursor || encoded.size() - cursor - chunk_size < 2U) { error = "incomplete chunk data"; return false; }
        decoded.append(encoded, cursor, chunk_size); cursor += chunk_size;
        if (encoded.compare(cursor, 2U, "\r\n") != 0) { error = "chunk is missing terminator"; return false; }
        cursor += 2U;
    }
    error = "chunked body is missing the terminating chunk"; return false;
}

bool decode_content_body(const std::string& encoded, const std::string& content_encoding, std::string& decoded, std::size_t max_output_bytes, std::string& error) {
    const auto encoding = lower(trim(content_encoding));
    if (encoding.empty() || encoding == "identity") {
        if (encoded.size() > max_output_bytes) { error = categorized("limit", "decoded content exceeds max_response_bytes"); return false; }
        decoded = encoded;
        return true;
    }
#if defined(BROWSER_ENGINE_HAS_ZLIB)
    int window_bits = 0;
    if (encoding == "gzip") window_bits = 16 + MAX_WBITS;
    else if (encoding == "deflate") window_bits = MAX_WBITS;
    else { error = "unsupported Content-Encoding: " + encoding; return false; }
    z_stream stream{};
    stream.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(encoded.data()));
    stream.avail_in = static_cast<uInt>(encoded.size());
    if (inflateInit2(&stream, window_bits) != Z_OK) { error = "failed to initialize content decoder"; return false; }
    decoded.clear(); char buffer[8192]; int result = Z_OK;
    while (result == Z_OK) {
        stream.next_out = reinterpret_cast<Bytef*>(buffer); stream.avail_out = sizeof(buffer);
        result = inflate(&stream, Z_NO_FLUSH);
        const auto produced = sizeof(buffer) - stream.avail_out;
        if (decoded.size() + produced > max_output_bytes) { inflateEnd(&stream); error = categorized("limit", "decoded content exceeds max_response_bytes"); return false; }
        decoded.append(buffer, produced);
    }
    inflateEnd(&stream);
    if (result != Z_STREAM_END) { error = "invalid compressed content"; return false; }
    return true;
#else
    (void)encoded; (void)decoded; (void)max_output_bytes;
    error = "compressed content requires zlib: " + encoding; return false;
#endif
}

Navigator::Navigator(BrowserConfig config) : config_(std::move(config)) {}

Navigator::CancellationToken Navigator::begin_navigation() {
    auto token = std::make_shared<std::atomic_bool>(false);
    std::lock_guard lock(navigation_mutex_);
    if (active_navigation_ != nullptr) active_navigation_->store(true);
    active_navigation_ = token;
    return token;
}

void Navigator::finish_navigation(const CancellationToken& token) {
    std::lock_guard lock(navigation_mutex_);
    if (active_navigation_ == token) active_navigation_.reset();
}

bool Navigator::load(Url& url, Resource& resource, std::string& error, const CancellationToken& token) const {
    if (token->load()) { error = categorized("cancelled", "navigation canceled"); return false; }
    if (url.scheme == "file") {
        if (!config_.allow_file_urls) { error = categorized("policy", "file URLs are disabled"); return false; }
        if (!read_file(url, resource, config_.max_response_bytes, token, error)) {
            if (error.rfind("[", 0U) != 0U) error = categorized("file", error);
            return false;
        }
        return true;
    }
    if (url.scheme == "http" || url.scheme == "https") {
        for (std::size_t redirect_count = 0; redirect_count <= config_.max_redirects; ++redirect_count) {
            int status = 0; HeaderMap headers; std::string body;
            if (!read_http(url, status, headers, body, config_, token, error)) {
                if (error.rfind("[", 0U) != 0U) error = categorized("http", error);
                return false;
            }
            if (token->load()) { error = categorized("cancelled", "navigation canceled"); return false; }
            if (is_redirect(status)) {
                if (redirect_count == config_.max_redirects) { error = categorized("redirect", "too many HTTP redirects"); return false; }
                const auto location = headers.find("location");
                if (location == headers.end() || trim(location->second).empty()) { error = categorized("redirect", "redirect response is missing Location"); return false; }
                Url next;
                if (!resolve_redirect(url, location->second, next, error)) return false;
                url = std::move(next); continue;
            }
            resource.status = status;
            resource.body = std::move(body);
            const auto type = headers.find("content-type");
            resource.content_type = type == headers.end() ? "application/octet-stream" : type->second;
            return true;
        }
    }
    error = categorized("url", "unsupported URL scheme: " + url.scheme); return false;
}

bool Navigator::open(const std::string& input, std::string& error) {
    const auto token = begin_navigation();
    Url url; if (!Url::parse(input, url, error)) { error = categorized("url", error); finish_navigation(token); return false; }
    Resource resource; if (!load(url, resource, error, token)) { finish_navigation(token); return false; }
    std::lock_guard lock(navigation_mutex_);
    if (token->load()) { error = "navigation cancelled"; if (active_navigation_ == token) active_navigation_.reset(); return false; }
    if (!history_.empty() && index_ + 1U < history_.size()) history_.erase(history_.begin() + static_cast<std::ptrdiff_t>(index_ + 1U), history_.end());
    history_.push_back({std::move(url), std::move(resource)}); index_ = history_.size() - 1U;
    if (active_navigation_ == token) active_navigation_.reset();
    return true;
}

bool Navigator::open_relative(const std::string& target, std::string& error) {
    if (target.find("://") != std::string::npos || target.rfind("file:", 0U) == 0U) return open(target, error);
    const auto* page = current();
    if (page == nullptr) return open(target, error);
    if (!target.empty() && target.front() == '#') { error = "fragment navigation is not implemented"; return false; }
    if (page->url.scheme == "file") {
        const auto base = std::filesystem::path(page->url.path).parent_path();
        return open((base / target).lexically_normal().string(), error);
    }
    if (page->url.scheme == "http" || page->url.scheme == "https") {
        std::string base = page->url.scheme + "://" + page->url.host;
        const auto default_port = page->url.scheme == "https" ? 443 : 80;
        if (page->url.port != default_port) base += ":" + std::to_string(page->url.port);
        if (!target.empty() && target.front() == '/') return open(base + target, error);
        const auto slash = page->url.path.rfind('/');
        return open(base + (slash == std::string::npos ? "/" : page->url.path.substr(0, slash + 1U)) + target, error);
    }
    error = "cannot resolve link from this URL";
    return false;
}

bool Navigator::load_subresource(const std::string& target, Resource& resource, std::string& error) const {
    const auto* page = current();
    if (page == nullptr) { error = "[navigation] no document is open"; return false; }
    Url url;
    if (!resolve_redirect(page->url, target, url, error)) return false;
    const auto token = std::make_shared<std::atomic_bool>(false);
    return load(url, resource, error, token);
}

bool Navigator::submit_form(const std::string& action, const std::string& method, const std::vector<std::pair<std::string, std::string>>& fields, std::string& error) {
    if (lower(method.empty() ? "get" : method) != "get") { error = "[form] only GET form submission is supported"; return false; }
    const auto* page = current(); if (page == nullptr) { error = "[form] no document is open"; return false; }
    Url target;
    const auto destination = action.empty() ? page->url.to_string() : action;
    if (!resolve_redirect(page->url, destination, target, error)) return false;
    std::string query;
    for (const auto& [name, value] : fields) { if (!query.empty()) query += '&'; query += url_encode(name) + '=' + url_encode(value); }
    if (!query.empty()) target.query = target.query.empty() ? query : target.query + '&' + query;
    return open(target.to_string(), error);
}

bool Navigator::back(std::string& error) { if (history_.empty() || index_ == 0) { error = "no previous page"; return false; } --index_; return true; }
bool Navigator::forward(std::string& error) { if (history_.empty() || index_ + 1U >= history_.size()) { error = "no next page"; return false; } ++index_; return true; }
bool Navigator::reload(std::string& error) {
    const auto token = begin_navigation();
    if (history_.empty()) { error = "nothing to reload"; finish_navigation(token); return false; }
    Resource resource; auto url = history_[index_].url;
    if (!load(url, resource, error, token)) { finish_navigation(token); return false; }
    std::lock_guard lock(navigation_mutex_);
    if (token->load()) { error = "navigation cancelled"; if (active_navigation_ == token) active_navigation_.reset(); return false; }
    history_[index_].url = std::move(url); history_[index_].resource = std::move(resource);
    if (active_navigation_ == token) active_navigation_.reset();
    return true;
}
const NavigationEntry* Navigator::current() const { return history_.empty() ? nullptr : &history_[index_]; }
std::size_t Navigator::history_size() const { return history_.size(); }
std::size_t Navigator::history_index() const { return history_.empty() ? 0U : index_; }
const std::vector<NavigationEntry>& Navigator::history() const { return history_; }
} // namespace browser
