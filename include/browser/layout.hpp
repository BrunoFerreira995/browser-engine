#pragma once

#include "browser/css.hpp"

#include <memory>
#include <string>
#include <vector>

namespace browser {

struct Rect { int x{0}; int y{0}; int width{0}; int height{0}; };

struct LayoutBox {
    const DomNode* node{nullptr};
    ComputedStyle style;
    Rect rect;
    std::string text;
    std::vector<std::unique_ptr<LayoutBox>> children;
};

struct LayoutResult {
    std::unique_ptr<LayoutBox> root;
    int viewport_width{0};
};

enum class PaintType { background, border, text };

struct DisplayCommand {
    PaintType type{PaintType::background};
    Rect rect;
    std::string color;
    std::string text;
    int font_size{16};
};

LayoutResult layout_document(const DomNode& document, const StyleMap& styles, int viewport_width);
std::vector<DisplayCommand> build_display_list(const LayoutBox& root);
std::string dump_layout(const LayoutBox& root);
std::string dump_display_list(const std::vector<DisplayCommand>& commands);

} // namespace browser
