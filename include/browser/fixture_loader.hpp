#pragma once

#include <filesystem>
#include <string>

namespace browser {

struct Fixture {
    std::filesystem::path path;
    std::string contents;
};

bool load_fixture(const std::filesystem::path& path, Fixture& fixture, std::string& error);

} // namespace browser
