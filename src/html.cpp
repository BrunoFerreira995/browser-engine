#include "browser/html.hpp"

#include <algorithm>
#include <cctype>
#include <set>
#include <sstream>
#include <unordered_map>

namespace browser {
namespace {
std::string decode_entities(const std::string& value) {
    static const std::unordered_map<std::string, std::string> named{
        {"amp", "&"}, {"lt", "<"}, {"gt", ">"}, {"quot", "\""}, {"apos", "'"}, {"nbsp", "\xC2\xA0"},
        {"copy", "\xC2\xA9"}, {"reg", "\xC2\xAE"}, {"trade", "\xE2\x84\xA2"}, {"euro", "\xE2\x82\xAC"},
        {"cent", "\xC2\xA2"}, {"pound", "\xC2\xA3"}, {"yen", "\xC2\xA5"}, {"sect", "\xC2\xA7"},
        {"para", "\xC2\xB6"}, {"middot", "\xC2\xB7"}, {"plusmn", "\xC2\xB1"}, {"times", "\xC3\x97"},
        {"divide", "\xC3\xB7"}, {"ndash", "\xE2\x80\x93"}, {"mdash", "\xE2\x80\x94"}, {"hellip", "\xE2\x80\xA6"},
        {"lsquo", "\xE2\x80\x98"}, {"rsquo", "\xE2\x80\x99"}, {"ldquo", "\xE2\x80\x9C"}, {"rdquo", "\xE2\x80\x9D"},
        {"laquo", "\xC2\xAB"}, {"raquo", "\xC2\xBB"}, {"micro", "\xC2\xB5"}, {"alpha", "\xCE\xB1"},
        {"beta", "\xCE\xB2"}, {"gamma", "\xCE\xB3"}, {"pi", "\xCF\x80"}, {"sigma", "\xCF\x83"}, {"omega", "\xCF\x89"}
    };
    const auto append_codepoint = [](std::string& output, unsigned int codepoint) {
        if (codepoint > 0x10FFFFU || (codepoint >= 0xD800U && codepoint <= 0xDFFFU)) codepoint = 0xFFFDU;
        if (codepoint <= 0x7FU) output += static_cast<char>(codepoint);
        else if (codepoint <= 0x7FFU) { output += static_cast<char>(0xC0U | (codepoint >> 6U)); output += static_cast<char>(0x80U | (codepoint & 0x3FU)); }
        else if (codepoint <= 0xFFFFU) { output += static_cast<char>(0xE0U | (codepoint >> 12U)); output += static_cast<char>(0x80U | ((codepoint >> 6U) & 0x3FU)); output += static_cast<char>(0x80U | (codepoint & 0x3FU)); }
        else { output += static_cast<char>(0xF0U | (codepoint >> 18U)); output += static_cast<char>(0x80U | ((codepoint >> 12U) & 0x3FU)); output += static_cast<char>(0x80U | ((codepoint >> 6U) & 0x3FU)); output += static_cast<char>(0x80U | (codepoint & 0x3FU)); }
    };
    std::string result;
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] != '&') { result += value[i]; continue; }
        const auto end = value.find(';', i + 1U);
        if (end == std::string::npos || end - i > 32U) { result += value[i]; continue; }
        const auto entity = value.substr(i + 1U, end - i - 1U);
        if (entity.size() > 1U && entity.front() == '#') {
            try { const int base = entity.size() > 2U && (entity[1] == 'x' || entity[1] == 'X') ? 16 : 10; const auto start = base == 16 ? 2U : 1U; append_codepoint(result, static_cast<unsigned int>(std::stoul(entity.substr(start), nullptr, base))); i = end; continue; }
            catch (...) { }
        }
        const auto found = named.find(entity);
        if (found != named.end()) { result += found->second; i = end; continue; }
        result += '&'; continue;
    }
    return result;
}

void skip_space(const std::string& source, std::size_t& cursor) {
    while (cursor < source.size() && std::isspace(static_cast<unsigned char>(source[cursor])) != 0) ++cursor;
}

HtmlToken parse_tag(const std::string& source, std::size_t start, std::size_t end) {
    HtmlToken token; token.offset = start;
    std::size_t cursor = start + 1U;
    if (cursor < end && source[cursor] == '/') {
        token.type = TokenType::end_tag; ++cursor; skip_space(source, cursor);
        while (cursor < end && std::isalnum(static_cast<unsigned char>(source[cursor])) != 0) token.name += static_cast<char>(std::tolower(static_cast<unsigned char>(source[cursor++])));
        return token;
    }
    token.type = TokenType::start_tag;
    skip_space(source, cursor);
    while (cursor < end && (std::isalnum(static_cast<unsigned char>(source[cursor])) != 0 || source[cursor] == '-' || source[cursor] == ':')) token.name += static_cast<char>(std::tolower(static_cast<unsigned char>(source[cursor++])));
    while (cursor < end && !token.name.empty()) {
        skip_space(source, cursor);
        if (cursor >= end) break;
        if (source[cursor] == '/') { token.self_closing = true; break; }
        HtmlAttribute attribute;
        while (cursor < end && !std::isspace(static_cast<unsigned char>(source[cursor])) && source[cursor] != '=' && source[cursor] != '/') attribute.name += static_cast<char>(std::tolower(static_cast<unsigned char>(source[cursor++])));
        if (attribute.name.empty()) { ++cursor; continue; }
        skip_space(source, cursor);
        if (cursor < end && source[cursor] == '=') {
            ++cursor; skip_space(source, cursor);
            if (cursor < end && (source[cursor] == '\'' || source[cursor] == '"')) {
                const char quote = source[cursor++];
                while (cursor < end && source[cursor] != quote) attribute.value += source[cursor++];
                if (cursor < end) ++cursor;
            } else while (cursor < end && !std::isspace(static_cast<unsigned char>(source[cursor])) && source[cursor] != '/') attribute.value += source[cursor++];
        }
        attribute.value = decode_entities(attribute.value);
        token.attributes.push_back(std::move(attribute));
    }
    return token;
}

bool is_void_element(const std::string& name) {
    static const std::set<std::string> void_elements{"area", "base", "br", "embed", "hr", "img", "input", "link", "meta", "source", "track", "wbr"};
    return void_elements.contains(name);
}

bool is_raw_text_element(const std::string& name) { return name == "script" || name == "style" || name == "textarea"; }

bool closes_paragraph(const std::string& name) {
    static const std::set<std::string> paragraph_closers{
        "address", "article", "aside", "blockquote", "div", "dl", "fieldset", "footer", "form", "h1", "h2", "h3", "h4", "h5", "h6", "header", "hr", "menu", "nav", "ol", "p", "pre", "section", "table", "ul"
    };
    return paragraph_closers.contains(name);
}

std::size_t find_closing_tag(const std::string& source, std::size_t start, const std::string& name) {
    for (std::size_t cursor = start; cursor + name.size() + 2U <= source.size(); ++cursor) {
        if (source[cursor] != '<' || source[cursor + 1U] != '/') continue;
        bool matches = true;
        for (std::size_t i = 0; i < name.size(); ++i) if (static_cast<char>(std::tolower(static_cast<unsigned char>(source[cursor + 2U + i]))) != name[i]) { matches = false; break; }
        if (matches) return cursor;
    }
    return std::string::npos;
}

void dump_node(const DomNode& node, std::ostringstream& output, std::size_t depth) {
    output << std::string(depth * 2U, ' ');
    if (node.type == NodeType::document) output << "#document\n";
    else if (node.type == NodeType::text) output << "#text " << node.data << "\n";
    else if (node.type == NodeType::comment) output << "#comment " << node.data << "\n";
    else {
        output << '<' << node.name;
        for (const auto& attribute : node.attributes) output << ' ' << attribute.name << "=\"" << attribute.value << '\"';
        output << ">\n";
    }
    for (const auto& child : node.children) dump_node(*child, output, depth + 1U);
}
} // namespace

std::vector<HtmlToken> tokenize_html(const std::string& source) {
    std::vector<HtmlToken> tokens;
    std::size_t cursor = 0U;
    std::string raw_tag;
    while (cursor < source.size()) {
        if (!raw_tag.empty()) {
            const auto close = find_closing_tag(source, cursor, raw_tag);
            if (close == std::string::npos) { tokens.push_back({TokenType::text, {}, source.substr(cursor), {}, false, cursor}); break; }
            if (close > cursor) tokens.push_back({TokenType::text, {}, source.substr(cursor, close - cursor), {}, false, cursor});
            cursor = close; raw_tag.clear();
        } else if (source.compare(cursor, 4U, "<!--") == 0) {
            const auto end = source.find("-->", cursor + 4U);
            const auto content_end = end == std::string::npos ? source.size() : end;
            tokens.push_back({TokenType::comment, {}, source.substr(cursor + 4U, content_end - cursor - 4U), {}, false, cursor});
            cursor = end == std::string::npos ? source.size() : end + 3U;
        } else if (source[cursor] == '<') {
            const auto end = source.find('>', cursor + 1U);
            if (end == std::string::npos) { tokens.push_back({TokenType::text, {}, source.substr(cursor), {}, false, cursor}); break; }
            auto token = parse_tag(source, cursor, end);
            if (token.type == TokenType::start_tag && is_raw_text_element(token.name) && !token.self_closing) raw_tag = token.name;
            tokens.push_back(std::move(token)); cursor = end + 1U;
        } else {
            const auto end = source.find('<', cursor);
            const auto text_end = end == std::string::npos ? source.size() : end;
            tokens.push_back({TokenType::text, {}, decode_entities(source.substr(cursor, text_end - cursor)), {}, false, cursor});
            cursor = text_end;
        }
    }
    tokens.push_back({TokenType::end_of_file, {}, {}, {}, false, source.size()});
    return tokens;
}

ParseResult parse_html(const std::string& source) {
    enum class InsertionMode { initial, before_html, before_head, in_head, after_head, in_body, after_body };
    ParseResult result;
    result.document = std::make_unique<DomNode>();
    std::vector<DomNode*> open_elements{result.document.get()};
    InsertionMode mode = InsertionMode::initial;
    for (const auto& token : tokenize_html(source)) {
        if (token.type == TokenType::end_of_file) break;
        if (mode == InsertionMode::initial) mode = InsertionMode::before_html;
        if (mode == InsertionMode::before_html && token.type == TokenType::start_tag && token.name == "html") mode = InsertionMode::before_head;
        else if (mode == InsertionMode::before_html && token.type != TokenType::text) mode = InsertionMode::before_head;
        if (mode == InsertionMode::before_head && token.type == TokenType::start_tag && token.name == "head") mode = InsertionMode::in_head;
        else if (mode == InsertionMode::before_head && !(token.type == TokenType::text && token.data.find_first_not_of(" \t\r\n") == std::string::npos)) mode = InsertionMode::after_head;
        if (mode == InsertionMode::in_head && token.type == TokenType::end_tag && token.name == "head") mode = InsertionMode::after_head;
        if (mode == InsertionMode::after_head && token.type == TokenType::start_tag && token.name == "body") mode = InsertionMode::in_body;
        else if (mode == InsertionMode::after_head && token.type != TokenType::text) mode = InsertionMode::in_body;
        if (mode == InsertionMode::in_body && token.type == TokenType::end_tag && token.name == "html") mode = InsertionMode::after_body;
        if (mode == InsertionMode::after_body && token.type != TokenType::text) mode = InsertionMode::in_body;
        DomNode* parent = open_elements.back();
        if (token.type == TokenType::text && !token.data.empty()) {
            parent->children.push_back(std::make_unique<DomNode>(DomNode{NodeType::text, {}, token.data, {}, parent, {}}));
        } else if (token.type == TokenType::comment) {
            parent->children.push_back(std::make_unique<DomNode>(DomNode{NodeType::comment, {}, token.data, {}, parent, {}}));
        } else if (token.type == TokenType::start_tag) {
            if (token.name.empty()) continue; // Doctype and unsupported declarations do not create DOM elements.
            if (parent->name == "p" && closes_paragraph(token.name)) {
                open_elements.pop_back();
                parent = open_elements.back();
                result.issues.push_back({token.offset, "implicitly closed p before " + token.name});
            }
            if (token.name == "li" && parent->name == "li") { open_elements.pop_back(); parent = open_elements.back(); result.issues.push_back({token.offset, "implicitly closed li before li"}); }
            if ((token.name == "dt" || token.name == "dd") && (parent->name == "dt" || parent->name == "dd")) { open_elements.pop_back(); parent = open_elements.back(); result.issues.push_back({token.offset, "implicitly closed definition item before " + token.name}); }
            if (token.name == "option" && parent->name == "option") { open_elements.pop_back(); parent = open_elements.back(); result.issues.push_back({token.offset, "implicitly closed option before option"}); }
            if (token.name == "tr" && parent->name == "tr") { open_elements.pop_back(); parent = open_elements.back(); result.issues.push_back({token.offset, "implicitly closed tr before tr"}); }
            if ((token.name == "td" || token.name == "th") && (parent->name == "td" || parent->name == "th")) { open_elements.pop_back(); parent = open_elements.back(); result.issues.push_back({token.offset, "implicitly closed table cell before " + token.name}); }
            auto node = std::make_unique<DomNode>(DomNode{NodeType::element, token.name, {}, token.attributes, parent, {}});
            DomNode* node_ptr = node.get(); parent->children.push_back(std::move(node));
            if (!token.self_closing && !is_void_element(token.name)) open_elements.push_back(node_ptr);
        } else if (token.type == TokenType::end_tag) {
            auto match = std::find_if(open_elements.rbegin(), open_elements.rend(), [&token](const DomNode* node) { return node->name == token.name; });
            if (match == open_elements.rend()) result.issues.push_back({token.offset, "unmatched closing tag: " + token.name});
            else {
                const auto count = static_cast<std::size_t>(std::distance(open_elements.rbegin(), match)) + 1U;
                if (count > 1U) result.issues.push_back({token.offset, "implicitly closed element before: " + token.name});
                open_elements.resize(open_elements.size() - count);
            }
        }
    }
    if (open_elements.size() > 1U) result.issues.push_back({source.size(), "unclosed element: " + open_elements.back()->name});
    return result;
}

std::string dump_dom(const DomNode& node) { std::ostringstream output; dump_node(node, output, 0U); return output.str(); }
} // namespace browser
