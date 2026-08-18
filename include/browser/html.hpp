#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace browser {

enum class TokenType { start_tag, end_tag, text, comment, end_of_file };

struct HtmlAttribute { std::string name; std::string value; };

struct HtmlToken {
    TokenType type{TokenType::text};
    std::string name;
    std::string data;
    std::vector<HtmlAttribute> attributes;
    bool self_closing{false};
    std::size_t offset{0};
};

std::vector<HtmlToken> tokenize_html(const std::string& source);

enum class NodeType { document, element, text, comment };

struct DomNode {
    NodeType type{NodeType::document};
    std::string name;
    std::string data;
    std::vector<HtmlAttribute> attributes;
    DomNode* parent{nullptr};
    std::vector<std::unique_ptr<DomNode>> children;
};

struct ParseIssue { std::size_t offset{0}; std::string message; };

struct ParseResult {
    std::unique_ptr<DomNode> document;
    std::vector<ParseIssue> issues;
};

ParseResult parse_html(const std::string& source);
std::string dump_dom(const DomNode& node);

} // namespace browser
