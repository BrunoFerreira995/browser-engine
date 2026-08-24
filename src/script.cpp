#include "browser/script.hpp"

#include <algorithm>
#include <cctype>
#include <functional>
#include <sstream>
#include <ctime>

#if defined(BROWSER_ENGINE_NODE_EXECUTABLE) && (defined(__APPLE__) || defined(__linux__))
#include <cerrno>
#include <csignal>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace browser {
namespace {
std::string lower(std::string value) { std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); }); return value; }
[[maybe_unused]] std::string trim(const std::string& value) { const auto first = value.find_first_not_of(" \t\r\n"); if (first == std::string::npos) return {}; const auto last = value.find_last_not_of(" \t\r\n"); return value.substr(first, last - first + 1U); }
std::string attr(const DomNode& node, const std::string& name) { for (const auto& item : node.attributes) if (item.name == name) return item.value; return {}; }
DomNode* find_selector(DomNode& node, const std::string& selector) {
    if (node.type == NodeType::element && ((selector.front() == '#' && attr(node, "id") == selector.substr(1U)) || (selector.front() == '.' && attr(node, "class").find(selector.substr(1U)) != std::string::npos) || (selector.front() != '#' && selector.front() != '.' && node.name == lower(selector)))) return &node;
    for (auto& child : node.children) if (auto* found = find_selector(*child, selector)) return found;
    return nullptr;
}
[[maybe_unused]] std::string quoted_value(const std::string& text, std::size_t start) {
    const auto quote_start = text.find_first_of("\"'", start); if (quote_start == std::string::npos) return {};
    const auto quote_end = text.find(text[quote_start], quote_start + 1U); return quote_end == std::string::npos ? std::string{} : text.substr(quote_start + 1U, quote_end - quote_start - 1U);
}
bool blocked_api(const std::string& source, std::string& error) {
    const auto code = lower(source);
    for (const auto& forbidden : {"eval(", "function ", "fetch(", "xmlhttprequest", "document.cookie", "webassembly", "require(", "import ", "process."}) if (code.find(forbidden) != std::string::npos) { error = "[script] blocked capability: " + std::string(forbidden); return true; }
    return false;
}

#if defined(BROWSER_ENGINE_NODE_EXECUTABLE) && (defined(__APPLE__) || defined(__linux__))
std::string decode_hex(const std::string& value) {
    std::string result;
    for (std::size_t i = 0U; i + 1U < value.size(); i += 2U) {
        try { result += static_cast<char>(std::stoi(value.substr(i, 2U), nullptr, 16)); }
        catch (...) { return {}; }
    }
    return result;
}

bool run_node(const std::string& source, std::vector<std::string>& commands, std::string& error) {
    static constexpr char wrapper[] = R"JS(
const fs = require('fs');
const vm = require('vm');
const source = fs.readFileSync(0, 'utf8');
const commands = [];
const hex = value => Array.from(new TextEncoder().encode(String(value))).map(byte => byte.toString(16).padStart(2, '0')).join('');
const document = { querySelector(selector) {
  return { get value() { return ''; }, set value(value) { commands.push('V ' + hex(selector) + ' ' + hex(value)); } };
} };
const window = {}; Object.defineProperty(window, 'location', { set(value) { commands.push('N ' + hex(value)); } });
const console = { log(...values) { commands.push('L ' + hex(values.join(' '))); } };
try {
  vm.runInNewContext(source, { document, window, console }, { timeout: 1000, codeGeneration: { strings: false, wasm: false } });
  process.stdout.write(commands.join('\n'));
} catch (error) {
  process.stderr.write(String(error && error.message ? error.message : error));
  process.exitCode = 1;
}
)JS";
    int input_pipe[2]{}; int output_pipe[2]{}; int error_pipe[2]{};
    if (pipe(input_pipe) != 0 || pipe(output_pipe) != 0 || pipe(error_pipe) != 0) { error = "[script-runtime] cannot create IPC pipes"; return false; }
    const auto child = fork();
    if (child < 0) { error = "[script-runtime] cannot create runtime process"; return false; }
    if (child == 0) {
        dup2(input_pipe[0], STDIN_FILENO); dup2(output_pipe[1], STDOUT_FILENO); dup2(error_pipe[1], STDERR_FILENO);
        close(input_pipe[0]); close(input_pipe[1]); close(output_pipe[0]); close(output_pipe[1]); close(error_pipe[0]); close(error_pipe[1]);
        execl(BROWSER_ENGINE_NODE_EXECUTABLE, BROWSER_ENGINE_NODE_EXECUTABLE, "--no-addons", "--disallow-code-generation-from-strings", "-e", wrapper, static_cast<char*>(nullptr));
        _exit(127);
    }
    close(input_pipe[0]); close(output_pipe[1]); close(error_pipe[1]);
    std::size_t sent = 0U;
    while (sent < source.size()) {
        const auto count = write(input_pipe[1], source.data() + sent, source.size() - sent);
        if (count <= 0) break;
        sent += static_cast<std::size_t>(count);
    }
    close(input_pipe[1]);
    std::string output; char buffer[4096];
    while (true) { const auto count = read(output_pipe[0], buffer, sizeof(buffer)); if (count <= 0) break; output.append(buffer, static_cast<std::size_t>(count)); if (output.size() > 256U * 1024U) { kill(child, SIGKILL); break; } }
    close(output_pipe[0]);
    std::string diagnostics; while (true) { const auto count = read(error_pipe[0], buffer, sizeof(buffer)); if (count <= 0) break; diagnostics.append(buffer, static_cast<std::size_t>(count)); }
    close(error_pipe[0]);
    int status = 0; const auto deadline = time(nullptr) + 3;
    while (waitpid(child, &status, WNOHANG) == 0) { if (time(nullptr) >= deadline) { kill(child, SIGKILL); waitpid(child, &status, 0); error = "[script-runtime] execution timed out"; return false; } usleep(10000); }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) { error = "[script-runtime] " + (diagnostics.empty() ? "JavaScript execution failed" : diagnostics); return false; }
    std::size_t start = 0U;
    while (start <= output.size()) { const auto end = output.find('\n', start); const auto line = output.substr(start, end == std::string::npos ? std::string::npos : end - start); if (!line.empty()) commands.push_back(line); if (end == std::string::npos) break; start = end + 1U; }
    return true;
}
#endif
}

ScriptResult run_script(const std::string& source, DomNode& document, Navigator& navigator) {
    ScriptResult result{true, 0, {}}; std::string error;
    if (blocked_api(source, error)) return {false, 0, error};
#if defined(BROWSER_ENGINE_NODE_EXECUTABLE) && (defined(__APPLE__) || defined(__linux__))
    std::vector<std::string> commands;
    if (run_node(source, commands, error)) {
        for (const auto& command : commands) {
            std::istringstream line(command); std::string type; std::string first; std::string second; line >> type >> first >> second;
            if (type == "V") {
                const auto selector = decode_hex(first); const auto value = decode_hex(second); auto* node = find_selector(document, selector);
                if (node == nullptr) return {false, result.executed_statements, "[script] selector did not match: " + selector};
                bool replaced = false; for (auto& item : node->attributes) if (item.name == "value") { item.value = value; replaced = true; }
                if (!replaced) node->attributes.push_back({"value", value});
                ++result.executed_statements;
            } else if (type == "N") {
                if (!navigator.open_relative(decode_hex(first), error)) return {false, result.executed_statements, "[script] navigation failed: " + error};
                ++result.executed_statements;
            }
        }
        return result;
    }
    return {false, 0, error};
#else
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
#endif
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
