#include "browser/fixture_loader.hpp"

#include <fstream>
#include <sstream>

namespace browser {

bool load_fixture(const std::filesystem::path& path, Fixture& fixture, std::string& error) {
    std::ifstream input(path, std::ios::binary);
    if (!input) { error = "cannot open fixture: " + path.string(); return false; }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    if (!input.good() && !input.eof()) { error = "failed reading fixture: " + path.string(); return false; }
    fixture = Fixture{path, buffer.str()};
    return true;
}

} // namespace browser
