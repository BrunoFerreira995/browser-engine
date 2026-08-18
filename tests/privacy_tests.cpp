#include "browser/privacy.hpp"

#include <cassert>

int main() {
    browser::PrivacyPolicy policy;
    policy.max_cookie_bytes = 8U;
    policy.max_total_cookie_bytes = 10U;
    policy.max_storage_bytes = 9U;

    browser::CookieJar cookies(policy);
    std::string error;
    assert(cookies.set_cookie("https://example.test", "sid=abc; Secure", false, error));
    assert(cookies.cookie_header("https://example.test") == "sid=abc");
    assert(!cookies.set_cookie("https://other.test", "x=1", true, error));
    assert(!cookies.set_cookie("https://example.test", "large=123456", false, error));

    browser::OriginStorage storage(policy);
    assert(storage.put("https://example.test", "theme", "dark", error));
    assert(storage.get("https://example.test", "theme") == "dark");
    assert(!storage.get("https://other.test", "theme").has_value());
    assert(!storage.put("https://example.test", "large", "123456", error));
    assert(storage.remove("https://example.test", "theme"));
    return 0;
}
