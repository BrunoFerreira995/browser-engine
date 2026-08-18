#pragma once

#include "browser/html.hpp"

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace browser {

struct CssDeclaration { std::string property; std::string value; };

struct SelectorPart {
    std::string tag;
    std::string id;
    std::vector<std::string> classes;
    char combinator{' '}; // Relationship from the preceding part: descendant or child.
};

struct CssSelector {
    std::string source;
    std::vector<SelectorPart> parts;
    int specificity{0};
};

struct CssRule {
    CssSelector selector;
    std::vector<CssDeclaration> declarations;
    std::size_t source_order{0};
};

struct ComputedStyle {
    std::string display{"inline"};
    std::string color{"black"};
    std::string background_color{"transparent"};
    std::string font_size{"16px"};
    std::string margin{"0"};
    std::string padding{"0"};
    std::string width{"auto"};
    std::string height{"auto"};
};

using StyleMap = std::unordered_map<const DomNode*, ComputedStyle>;

std::vector<CssRule> parse_css(const std::string& source);
std::vector<std::string> stylesheet_hrefs(const DomNode& document);
bool matches_selector(const CssSelector& selector, const DomNode& node);
StyleMap compute_styles(const DomNode& document, const std::vector<CssRule>& rules);
std::string dump_styles(const DomNode& node, const StyleMap& styles);

} // namespace browser
