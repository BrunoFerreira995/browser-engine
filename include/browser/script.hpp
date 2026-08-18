#pragma once

#include "browser/html.hpp"
#include "browser/navigation.hpp"

#include <cstddef>
#include <string>

namespace browser {

struct ScriptResult {
    bool success{false};
    std::size_t executed_statements{0};
    std::string error;
};

ScriptResult run_script(const std::string& source, DomNode& document, Navigator& navigator);
ScriptResult execute_document_scripts(DomNode& document, Navigator& navigator);

} // namespace browser
