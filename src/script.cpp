#include "browser/script.hpp"

#include <algorithm>
#include <cctype>
#include <functional>
#include <sstream>

namespace browser {
namespace {
std::string lower(std::string value) { std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); }); return value; }
std::string trim(const std::string& value) { const auto first = value.find_first_not_of(" \t\r\n"); if (first == std::string::npos) return {}; const auto last = value.find_last_not_of(" \t\r\n"); return value.substr(first, last - first + 1U); }
std::string attr(const DomNode& node, const std::string& name) { for (const auto& item : node.attributes) if (item.name == name) return item.value; return {}; }
DomNode* find_selector(DomNode& node, const std::string& selector) {
    if (node.type == NodeType::element && ((selector.front() == '#' && attr(node, "id") == selector.substr(1U)) || (selector.front() == '.' && attr(node, "class").find(selector.substr(1U)) != std::string::npos) || (selector.front() != '#' && selector.front() != '.' && node.name == lower(selector)))) return &node;
    for (auto& child : node.children) if (auto* found = find_selector(*child, selector)) return found;
    return nullptr;
}
std::string quoted_value(const std::string& text, std::size_t start) {
    const auto quote_start = text.find_first_of("\"'", start); if (quote_start == std::string::npos) return {};
    const auto quote_end = text.find(text[quote_start], quote_start + 1U); return quote_end == std::string::npos ? std::string{} : text.substr(quote_start + 1U, quote_end - quote_start - 1U);
}
bool blocked_api(const std::string& source, std::string& error) {
    const auto code = lower(source);
    for (const auto& forbidden : {"eval(", "function ", "fetch(", "xmlhttprequest", "document.cookie", "webassembly", "require(", "import ", "process."}) if (code.find(forbidden) != std::string::npos) { error = "[script] blocked capability: " + std::string(forbidden); return true; }
    return false;
}
}

ScriptResult run_script(const std::string& source, DomNode& document, Navigator& navigator) {
    ScriptResult result{true, 0, {}}; std::string error;
    if (blocked_api(source, error)) return {false, 0, error};
    std::size_t start = 0U;
    while (start < source.size()) {
        const auto end = source.find(';', start); const auto statement = trim(source.substr(start, end == std::string::npos ? std::string::npos : end - start));
        if (!statement.empty() && statement.find("console.log(") != 0U) {
            if (statement.find("window.location") == 0U && statement.find('=') != std::string::npos) {
                const auto target = quoted_value(statement, statement.find('='));
                if (target.empty() || !navigator.open_relative(target, error)) return {false, result.executed_statements, "[script] navigation failed: " + error};
            } else if (statement.find("document.querySelector(") == 0U && statement.find(").value") != std::string::npos && statement.find('=') != std::string::npos) {
                const auto selector = quoted_value(statement, statement.find('(')); const auto value = quoted_value(statement, statement.find('=', statement.find(").value")));
                if (selector.empty() || value.empty()) return {false, result.executed_statements, "[script] invalid querySelector value assignment"};
                auto* node = find_selector(document, selector); if (node == nullptr) return {false, result.executed_statements, "[script] selector did not match: " + selector};
                bool replaced = false; for (auto& item : node->attributes) if (item.name == "value") { item.value = value; replaced = true; }
                if (!replaced) node->attributes.push_back({"value", value});
            } else return {false, result.executed_statements, "[script] unsupported statement: " + statement};
            ++result.executed_statements;
        }
        if (end == std::string::npos) break; start = end + 1U;
    }
    return result;
}

ScriptResult execute_document_scripts(DomNode& document, Navigator& navigator) {
    ScriptResult total{true, 0, {}};
    std::function<ScriptResult(DomNode&)> visit = [&](DomNode& node) {
        if (node.type == NodeType::element && node.name == "script") {
            std::string source; for (auto& child : node.children) if (child->type == NodeType::text) source += child->data;
            return run_script(source, document, navigator);
        }
        for (auto& child : node.children) { auto result = visit(*child); if (!result.success) return result; total.executed_statements += result.executed_statements; }
        return ScriptResult{true, 0, {}};
    };
    const auto result = visit(document); if (!result.success) return result; total.executed_statements += result.executed_statements; return total;
}
} // namespace browser
