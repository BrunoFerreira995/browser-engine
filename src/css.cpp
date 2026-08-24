#include "browser/css.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace browser {
namespace {
std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1U);
}

std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

std::vector<std::string> split_whitespace(const std::string& value) {
    std::istringstream stream(value); std::vector<std::string> parts; std::string part;
    while (stream >> part) parts.push_back(part);
    return parts;
}

std::string strip_comments(const std::string& source) {
    std::string result;
    std::size_t cursor = 0U;
    while (cursor < source.size()) {
        if (cursor + 1U < source.size() && source[cursor] == '/' && source[cursor + 1U] == '*') {
            const auto end = source.find("*/", cursor + 2U);
            cursor = end == std::string::npos ? source.size() : end + 2U;
        } else {
            result += source[cursor++];
        }
    }
    return result;
}

CssSelector parse_selector(const std::string& source) {
    CssSelector selector; selector.source = trim(source);
    std::string simple; char pending = ' '; bool saw_space = false;
    auto finish = [&]() {
        simple = trim(simple); if (simple.empty()) return;
        SelectorPart part; std::size_t cursor = 0U; part.combinator = selector.parts.empty() ? ' ' : pending;
        while (cursor < simple.size()) {
            if (simple[cursor] == '#') { ++cursor; while (cursor < simple.size() && simple[cursor] != '.' && simple[cursor] != '#') part.id += simple[cursor++]; selector.specificity += 100; }
            else if (simple[cursor] == '.') { ++cursor; std::string class_name; while (cursor < simple.size() && simple[cursor] != '.' && simple[cursor] != '#') class_name += simple[cursor++]; if (!class_name.empty()) part.classes.push_back(lower(class_name)); selector.specificity += 10; }
            else { while (cursor < simple.size() && simple[cursor] != '.' && simple[cursor] != '#') part.tag += static_cast<char>(std::tolower(static_cast<unsigned char>(simple[cursor++]))); if (!part.tag.empty() && part.tag != "*") selector.specificity += 1; }
        }
        selector.parts.push_back(std::move(part)); simple.clear(); pending = saw_space ? ' ' : '>'; saw_space = false;
    };
    for (const char character : selector.source) {
        if (character == '>') { finish(); pending = '>'; saw_space = false; }
        else if (std::isspace(static_cast<unsigned char>(character)) != 0) { if (!simple.empty()) finish(); saw_space = true; }
        else { if (saw_space && !simple.empty()) finish(); simple += character; }
    }
    finish();
    return selector;
}

std::vector<CssDeclaration> parse_declarations(const std::string& block) {
    std::vector<CssDeclaration> declarations;
    std::size_t start = 0U;
    while (start < block.size()) {
        const auto end = block.find(';', start);
        const auto part = block.substr(start, end == std::string::npos ? std::string::npos : end - start);
        const auto colon = part.find(':');
        if (colon != std::string::npos) {
            const auto property = lower(trim(part.substr(0, colon)));
            const auto value = trim(part.substr(colon + 1U));
            if (!property.empty() && !value.empty()) declarations.push_back({property, value});
        }
        if (end == std::string::npos) break;
        start = end + 1U;
    }
    return declarations;
}

bool has_class(const DomNode& node, const std::string& wanted) {
    for (const auto& attribute : node.attributes) if (attribute.name == "class") for (const auto& value : split_whitespace(attribute.value)) if (value == wanted) return true;
    return false;
}

std::string attribute_value(const DomNode& node, const std::string& name) {
    for (const auto& attribute : node.attributes) if (attribute.name == name) return attribute.value;
    return {};
}

bool has_attribute(const DomNode& node, const std::string& name) {
    return std::any_of(node.attributes.begin(), node.attributes.end(), [&](const HtmlAttribute& attribute) { return attribute.name == name; });
}

bool matches_part(const SelectorPart& part, const DomNode& node) {
    if (node.type != NodeType::element) return false;
    return (part.tag.empty() || part.tag == "*" || part.tag == node.name) && (part.id.empty() || part.id == attribute_value(node, "id")) && std::all_of(part.classes.begin(), part.classes.end(), [&](const std::string& value) { return has_class(node, value); });
}

bool matches_at(const std::vector<SelectorPart>& parts, std::size_t index, const DomNode* node) {
    if (node == nullptr || !matches_part(parts[index], *node)) return false;
    if (index == 0U) return true;
    if (parts[index].combinator == '>') return matches_at(parts, index - 1U, node->parent);
    for (auto* parent = node->parent; parent != nullptr; parent = parent->parent) if (matches_at(parts, index - 1U, parent)) return true;
    return false;
}

void collect_style_rules(const DomNode& node, std::vector<CssRule>& rules, std::size_t& order) {
    if (node.type == NodeType::element && node.name == "style") {
        std::string source; for (const auto& child : node.children) if (child->type == NodeType::text) source += child->data;
        auto inline_rules = parse_css(source); for (auto& rule : inline_rules) rule.source_order += order, ++order, rules.push_back(std::move(rule));
    }
    for (const auto& child : node.children) collect_style_rules(*child, rules, order);
}

void collect_stylesheet_hrefs(const DomNode& node, std::vector<std::string>& hrefs) {
    if (node.type == NodeType::element && node.name == "link") {
        const auto rel = split_whitespace(lower(attribute_value(node, "rel")));
        const auto type = lower(trim(attribute_value(node, "type")));
        const auto media = lower(trim(attribute_value(node, "media")));
        const auto disabled = has_attribute(node, "disabled");
        const bool css_type = type.empty() || type == "text/css";
        const bool applicable_media = media.empty() || media == "all" || media == "screen";
        if (std::find(rel.begin(), rel.end(), "stylesheet") != rel.end() && css_type && applicable_media && !disabled) {
            const auto href = attribute_value(node, "href");
            if (!href.empty()) hrefs.push_back(href);
        }
    }
    for (const auto& child : node.children) collect_stylesheet_hrefs(*child, hrefs);
}

void apply_property(ComputedStyle& style, const std::string& property, const std::string& value) {
    if (property == "display") style.display = value;
    else if (property == "color") style.color = value;
    else if (property == "background" || property == "background-color") style.background_color = value;
    else if (property == "font-size") style.font_size = value;
    else if (property == "margin") style.margin = value;
    else if (property == "padding") style.padding = value;
    else if (property == "width") style.width = value;
    else if (property == "height") style.height = value;
}

void compute_node(const DomNode& node, const ComputedStyle& parent, const std::vector<CssRule>& rules, StyleMap& styles) {
    if (node.type != NodeType::element) { for (const auto& child : node.children) compute_node(*child, parent, rules, styles); return; }
    ComputedStyle style = parent;
    style.display = (node.name == "html" || node.name == "body" || node.name == "div" || node.name == "p" || node.name == "h1" || node.name == "h2" || node.name == "section" || node.name == "header" || node.name == "footer" || node.name == "form") ? "block" : "inline";
    struct Winner { int specificity{-1}; std::size_t order{0}; std::string value; };
    std::unordered_map<std::string, Winner> winners;
    for (const auto& rule : rules) if (matches_selector(rule.selector, node)) for (const auto& declaration : rule.declarations) {
        auto& winner = winners[declaration.property];
        if (rule.selector.specificity > winner.specificity || (rule.selector.specificity == winner.specificity && rule.source_order >= winner.order)) winner = {rule.selector.specificity, rule.source_order, declaration.value};
    }
    const auto inline_style = attribute_value(node, "style");
    for (const auto& declaration : parse_declarations(inline_style)) winners[declaration.property] = {1000, static_cast<std::size_t>(-1), declaration.value};
    for (const auto& [property, winner] : winners) apply_property(style, property, winner.value);
    styles[&node] = style;
    for (const auto& child : node.children) compute_node(*child, style, rules, styles);
}

void dump_style_node(const DomNode& node, const StyleMap& styles, std::ostringstream& output, std::size_t depth) {
    if (node.type == NodeType::element) {
        const auto found = styles.find(&node);
        if (found != styles.end()) output << std::string(depth * 2U, ' ') << '<' << node.name << "> display=" << found->second.display << " color=" << found->second.color << " background=" << found->second.background_color << " font-size=" << found->second.font_size << " margin=" << found->second.margin << " padding=" << found->second.padding << "\n";
    }
    for (const auto& child : node.children) dump_style_node(*child, styles, output, depth + (node.type == NodeType::element ? 1U : 0U));
}
} // namespace

std::vector<CssRule> parse_css(const std::string& source) {
    const auto clean_source = strip_comments(source);
    std::vector<CssRule> rules; std::size_t cursor = 0U; std::size_t order = 0U;
    while (cursor < clean_source.size()) {
        const auto open = clean_source.find('{', cursor); if (open == std::string::npos) break;
        const auto close = clean_source.find('}', open + 1U); if (close == std::string::npos) break;
        auto selector_text = trim(clean_source.substr(cursor, open - cursor));
        if (selector_text.rfind("@", 0U) == 0U) { cursor = close + 1U; continue; }
        std::size_t start = 0U;
        while (start < selector_text.size()) {
            const auto comma = selector_text.find(',', start); const auto part = selector_text.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
            auto selector = parse_selector(part); if (!selector.parts.empty()) rules.push_back({std::move(selector), parse_declarations(clean_source.substr(open + 1U, close - open - 1U)), order++});
            if (comma == std::string::npos) break; start = comma + 1U;
        }
        cursor = close + 1U;
    }
    return rules;
}

std::vector<std::string> stylesheet_hrefs(const DomNode& document) { std::vector<std::string> hrefs; collect_stylesheet_hrefs(document, hrefs); return hrefs; }

bool matches_selector(const CssSelector& selector, const DomNode& node) { return !selector.parts.empty() && matches_at(selector.parts, selector.parts.size() - 1U, &node); }

StyleMap compute_styles(const DomNode& document, const std::vector<CssRule>& input_rules) {
    auto rules = input_rules; std::size_t order = rules.size(); collect_style_rules(document, rules, order);
    StyleMap styles; compute_node(document, ComputedStyle{}, rules, styles); return styles;
}

std::string dump_styles(const DomNode& node, const StyleMap& styles) { std::ostringstream output; dump_style_node(node, styles, output, 0U); return output.str(); }
} // namespace browser
