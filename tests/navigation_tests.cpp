#include "browser/navigation.hpp"
#include "browser/url.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>

int main() {
    std::string error;
    std::string decoded;
    assert(browser::decode_chunked_body("4\r\nWiki\r\n5\r\npedia\r\n0\r\n\r\n", decoded, error));
    assert(decoded == "Wikipedia");
    assert(!browser::decode_chunked_body("4\r\nno", decoded, error));
#ifdef BROWSER_ENGINE_HAS_ZLIB
    const std::string gzip_hello("\x1f\x8b\x08\x00\x00\x00\x00\x00\x00\x03\xcb\x48\xcd\xc9\xc9\x07\x00\x86\xa6\x10\x36\x05\x00\x00\x00", 25);
    assert(browser::decode_content_body(gzip_hello, "gzip", decoded, 1024, error));
    assert(decoded == "hello");
#else
    assert(!browser::decode_content_body("compressed", "gzip", decoded, 1024, error));
#endif

    browser::Url url;
    assert(browser::Url::parse("http://example.test:8080/path?q=1", url, error));
    assert(url.scheme == "http");
    assert(url.host == "example.test");
    assert(url.port == 8080);
    assert(url.to_string() == "http://example.test:8080/path?q=1");
    assert(browser::Url::parse("https://example.test?redirect=1#fragment", url, error));
    assert(url.host == "example.test");
    assert(url.path == "/");
    assert(url.query == "redirect=1");
    assert(browser::Url::parse("file:///tmp/example.html", url, error));
    assert(url.scheme == "file");
    assert(url.path == "/tmp/example.html");

    const auto first = std::filesystem::temp_directory_path() / "browser-engine-nav-one.html";
    const auto second = std::filesystem::temp_directory_path() / "browser-engine-nav-two.html";
    const auto stylesheet = std::filesystem::temp_directory_path() / "browser-engine-nav-style.css";
    { std::ofstream(first) << "<link rel='stylesheet' href='" << stylesheet.filename().string() << "'>one"; std::ofstream(second) << "two"; std::ofstream(stylesheet) << "p { color: red; }"; }
    browser::Navigator navigator(browser::default_config());
    assert(navigator.open(first.string(), error));
    browser::Resource css_resource;
    assert(navigator.load_subresource(stylesheet.filename().string(), css_resource, error));
    assert(css_resource.body.find("color: red") != std::string::npos);
    assert(navigator.open(second.string(), error));
    assert(navigator.history_size() == 2U);
    assert(navigator.back(error));
    assert(navigator.current()->resource.body.find(">one") != std::string::npos);
    assert(navigator.forward(error));
    assert(navigator.current()->resource.body == "two");
    assert(navigator.reload(error));
    assert(navigator.back(error));
    std::filesystem::remove(first);
    std::filesystem::remove(second);
    std::filesystem::remove(stylesheet);
    return 0;
}
