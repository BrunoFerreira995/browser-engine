#include "browser/layout.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace browser {
namespace {
int px(const std::string& value, int fallback) {
    try {
        std::size_t used = 0U; const int parsed = std::stoi(value, &used);
        if (used == 0U) return fallback;
        return std::max(0, parsed);
    } catch (...) { return fallback; }
}

int edge_value(const std::string& value) { return px(value, 0); }

std::string collapse_whitespace(const std::string& value) {
    std::string result; bool pending_space = false;
    for (const auto character : value) {
        if (std::isspace(static_cast<unsigned char>(character)) != 0) pending_space = true;
        else { if (pending_space && !result.empty()) result += ' '; result += character; pending_space = false; }
    }
    return result;
}

bool hidden_element(const DomNode& node, const ComputedStyle& style) {
    return style.display == "none" || node.name == "head" || node.name == "style" || node.name == "title" || node.name == "script";
}

std::unique_ptr<LayoutBox> make_box(const DomNode& node, const ComputedStyle& inherited, const StyleMap& styles, int x, int y, int available_width);

void layout_children(LayoutBox& parent, const DomNode& node, const StyleMap& styles, int content_x, int content_y, int content_width, int& used_height) {
    int cursor_y = content_y;
    int inline_x = content_x;
    int line_height = px(parent.style.font_size, 16) + 4;
    for (const auto& child : node.children) {
        const auto found = child->type == NodeType::element ? styles.find(child.get()) : styles.end();
        const auto child_style = found == styles.end() ? parent.style : found->second;
        if (child->type == NodeType::element && hidden_element(*child, child_style)) continue;
        const bool is_block = child->type == NodeType::element && child_style.display == "block";
        if (is_block) {
            if (inline_x != content_x) cursor_y += line_height;
            inline_x = content_x;
            auto box = make_box(*child, parent.style, styles, content_x, cursor_y, content_width);
            if (box != nullptr) {
                cursor_y += box->rect.height + edge_value(child_style.margin) * 2;
                parent.children.push_back(std::move(box));
            }
            line_height = px(parent.style.font_size, 16) + 4;
        } else {
            auto box = make_box(*child, parent.style, styles, inline_x, cursor_y, content_width - (inline_x - content_x));
            if (box == nullptr) continue;
            if (inline_x != content_x && box->rect.width > content_x + content_width - inline_x) { cursor_y += line_height; inline_x = content_x; box = make_box(*child, parent.style, styles, inline_x, cursor_y, content_width); }
            if (box == nullptr) continue;
            inline_x += box->rect.width; line_height = std::max(line_height, box->rect.height); parent.children.push_back(std::move(box));
        }
    }
    used_height = std::max(0, cursor_y - content_y + line_height);
}

std::unique_ptr<LayoutBox> make_box(const DomNode& node, const ComputedStyle& inherited, const StyleMap& styles, int x, int y, int available_width) {
    if (node.type == NodeType::text) {
        auto box = std::make_unique<LayoutBox>(); box->node = &node; box->style = inherited; box->text = collapse_whitespace(node.data);
        if (box->text.empty()) return nullptr;
        const int font_size = px(inherited.font_size, 16); const int char_width = std::max(1, font_size / 2); const int max_chars = std::max(1, available_width / char_width);
        const auto length = static_cast<int>(box->text.size()); box->rect = {x, y, std::min(available_width, std::max(char_width, length * char_width)), font_size + 4};
        if (length > max_chars) box->rect.height = ((length + max_chars - 1) / max_chars) * (font_size + 4);
        return box;
    }
    if (node.type != NodeType::element) return nullptr;
    const auto found = styles.find(&node); const auto style = found == styles.end() ? inherited : found->second;
    if (hidden_element(node, style)) return nullptr;
    auto box = std::make_unique<LayoutBox>(); box->node = &node; box->style = style;
    const int margin = edge_value(style.margin); const int padding = edge_value(style.padding);
    const bool inline_box = style.display != "block";
    const bool form_control = node.name == "input" || node.name == "button" || node.name == "select" || node.name == "textarea";
    const int default_control_width = node.name == "textarea" ? 300 : (node.name == "button" ? 80 : 180);
    const int default_control_height = node.name == "textarea" ? 80 : 24;
    const int width = form_control ? (style.width == "auto" ? default_control_width : px(style.width, default_control_width)) : (inline_box ? 0 : (style.width == "auto" ? std::max(0, available_width - 2 * margin) : std::min(available_width, px(style.width, available_width))));
    box->rect = {x + margin, y + margin, width, 0};
    int content_height = 0;
    const int child_width = inline_box ? available_width : std::max(0, width - 2 * padding);
    layout_children(*box, node, styles, box->rect.x + padding, box->rect.y + padding, child_width, content_height);
    if (inline_box && !form_control) {
        int right = box->rect.x + padding;
        for (const auto& child : box->children) right = std::max(right, child->rect.x + child->rect.width);
        box->rect.width = std::max(1, right - box->rect.x + padding);
    }
    box->rect.height = form_control && style.height == "auto" ? default_control_height : (style.height == "auto" ? content_height + 2 * padding : px(style.height, content_height + 2 * padding));
    if (box->rect.height == 0) box->rect.height = px(style.font_size, 16) + 4 + 2 * padding;
    return box;
}

void append_paint(const LayoutBox& box, std::vector<DisplayCommand>& commands) {
    if (box.node != nullptr && box.node->type == NodeType::element && box.style.background_color != "transparent") commands.push_back({PaintType::background, box.rect, box.style.background_color, {}});
    if (box.node != nullptr && box.node->type == NodeType::text && !box.text.empty()) commands.push_back({PaintType::text, box.rect, box.style.color, box.text, px(box.style.font_size, 16)});
    for (const auto& child : box.children) append_paint(*child, commands);
}

void dump_box(const LayoutBox& box, std::ostringstream& output, std::size_t depth) {
    output << std::string(depth * 2U, ' ');
    if (box.node == nullptr || box.node->type == NodeType::document) output << "#document";
    else if (box.node->type == NodeType::text) output << "#text";
    else output << '<' << box.node->name << '>';
    output << " x=" << box.rect.x << " y=" << box.rect.y << " w=" << box.rect.width << " h=" << box.rect.height << "\n";
    for (const auto& child : box.children) dump_box(*child, output, depth + 1U);
}
} // namespace

LayoutResult layout_document(const DomNode& document, const StyleMap& styles, int viewport_width) {
    auto root = std::make_unique<LayoutBox>(); root->node = &document; root->rect = {0, 0, viewport_width, 0}; root->style = ComputedStyle{};
    int height = 0; layout_children(*root, document, styles, 0, 0, viewport_width, height); root->rect.height = height;
    return {std::move(root), viewport_width};
}

std::vector<DisplayCommand> build_display_list(const LayoutBox& root) { std::vector<DisplayCommand> commands; append_paint(root, commands); return commands; }

std::string dump_layout(const LayoutBox& root) { std::ostringstream output; dump_box(root, output, 0U); return output.str(); }

std::string dump_display_list(const std::vector<DisplayCommand>& commands) {
    std::ostringstream output;
    for (const auto& command : commands) output << (command.type == PaintType::background ? "background" : command.type == PaintType::border ? "border" : "text") << " x=" << command.rect.x << " y=" << command.rect.y << " w=" << command.rect.width << " h=" << command.rect.height << " color=" << command.color << (command.text.empty() ? "" : " text=\"" + command.text + "\"") << "\n";
    return output.str();
}
} // namespace browser
