#include "browser/config.hpp"
#include "browser/fixture_loader.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>

int main() {
    std::string error;
    auto config = browser::default_config();
    assert(browser::validate_config(config, error));

    config.max_redirects = 101;
    assert(!browser::validate_config(config, error));
    config.max_redirects = 5;

    config.request_timeout_ms = 0;
    assert(!browser::validate_config(config, error));

    const auto fixture_path = std::filesystem::temp_directory_path() / "browser-engine-foundation.html";
    { std::ofstream output(fixture_path); output << "<h1>fixture</h1>"; }
    browser::Fixture fixture;
    assert(browser::load_fixture(fixture_path, fixture, error));
    assert(fixture.contents == "<h1>fixture</h1>");
    std::filesystem::remove(fixture_path);
    return 0;
}
