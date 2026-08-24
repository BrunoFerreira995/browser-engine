#include "browser/interaction.hpp"

#include <algorithm>
#include <functional>
#include <sstream>

namespace browser {
namespace {
bool contains(const Rect& rect, int x, int y) { return x >= rect.x && x < rect.x + rect.width && y >= rect.y && y < rect.y + rect.height; }

const LayoutBox* hit_test_impl(const LayoutBox& box, int x, int y) {
    if (!contains(box.rect, x, y)) return nullptr;
    for (auto child = box.children.rbegin(); child != box.children.rend(); ++child) {
        if (const auto* hit = hit_test_impl(**child, x, y); hit != nullptr) return hit;
    }
    return &box;
}

std::string attribute_value(const DomNode& node, const std::string& name) {
    for (const auto& attribute : node.attributes) if (attribute.name == name) return attribute.value;
    return {};
}
}

const LayoutBox* hit_test(const LayoutBox& root, int x, int viewport_y, int scroll_y) { return hit_test_impl(root, x, viewport_y + scroll_y); }

const LayoutBox* nearest_interactive(const LayoutBox* box) {
    for (const auto* node = box == nullptr ? nullptr : box->node; node != nullptr; node = node->parent) {
        if (node->type == NodeType::element && (node->name == "a" || node->name == "button" || node->name == "input" || node->name == "select" || node->name == "textarea")) return box;
    }
    return nullptr;
}

std::string link_target(const LayoutBox* box) {
    if (box == nullptr) return {};
    const auto* node = box->node;
    while (node != nullptr) {
        if (node->type == NodeType::element && node->name == "a") return attribute_value(*node, "href");
        node = node->parent;
    }
    return {};
}

bool activate_at(const LayoutBox& root, int x, int viewport_y, int scroll_y, Navigator& navigator, std::string& error) {
    const auto* hit = hit_test(root, x, viewport_y, scroll_y);
    const auto target = link_target(hit);
    if (target.empty()) { error = "no link at that position"; return false; }
    return navigator.open_relative(target, error);
}

int scroll_by(InteractionState& state, int delta, int viewport_height, int content_height) {
    const int maximum = std::max(0, content_height - viewport_height);
    state.scroll_y = std::clamp(state.scroll_y + delta, 0, maximum);
    return state.scroll_y;
}

namespace {
std::string node_attribute(const DomNode& node, const std::string& name) {
    for (const auto& attribute : node.attributes) if (attribute.name == name) return attribute.value;
    return {};
}

bool has_attribute(const DomNode& node, const std::string& name) {
    return std::any_of(node.attributes.begin(), node.attributes.end(), [&](const HtmlAttribute& attribute) { return attribute.name == name; });
}

std::string selected_option(const DomNode& node) {
    const auto option_text = [](const DomNode& option) {
        std::string text;
        for (const auto& child : option.children) if (child->type == NodeType::text) text += child->data;
        return text;
    };
    for (const auto& child : node.children) {
        if (child->type != NodeType::element || child->name != "option") continue;
        const auto value = node_attribute(*child, "value");
        const auto selected = has_attribute(*child, "selected");
        if (selected) return value.empty() ? option_text(*child) : value;
    }
    for (const auto& child : node.children) {
        if (child->type == NodeType::element && child->name == "option") {
            const auto value = node_attribute(*child, "value");
            return value.empty() ? option_text(*child) : value;
        }
    }
    return {};
}
}

FormSession FormSession::from_document(const DomNode& document) {
    FormSession session;
    std::function<void(const DomNode&, bool)> collect = [&](const DomNode& node, bool inside_form) {
        const bool is_form = node.type == NodeType::element && node.name == "form";
        if (is_form && !inside_form) { session.action_ = node_attribute(node, "action"); session.method_ = node_attribute(node, "method"); if (session.method_.empty()) session.method_ = "get"; inside_form = true; }
        if (inside_form && node.type == NodeType::element && (node.name == "input" || node.name == "textarea" || node.name == "select")) {
            FormField field; field.name = node_attribute(node, "name"); field.type = node.name == "textarea" ? "textarea" : node.name == "select" ? "select" : node_attribute(node, "type"); if (field.type.empty()) field.type = "text"; field.value = node_attribute(node, "value");
            if (node.name == "textarea") for (const auto& child : node.children) if (child->type == NodeType::text) field.value += child->data;
            if (node.name == "select") field.value = selected_option(node);
            field.readonly = has_attribute(node, "readonly");
            field.focusable = !has_attribute(node, "disabled") && field.type != "hidden" && field.type != "button" && field.type != "submit" && field.type != "reset";
            field.successful = !has_attribute(node, "disabled") && !field.name.empty();
            if (field.type == "checkbox" || field.type == "radio") field.successful = field.successful && has_attribute(node, "checked");
            session.fields_.push_back(std::move(field));
        }
        for (const auto& child : node.children) collect(*child, inside_form);
    };
    collect(document, false);
    return session;
}

bool FormSession::focus_next() {
    if (fields_.empty()) return false;
    const auto start = has_focus_ ? (focused_ + 1U) % fields_.size() : 0U;
    for (std::size_t offset = 0U; offset < fields_.size(); ++offset) {
        const auto candidate = (start + offset) % fields_.size();
        if (fields_[candidate].focusable) { focused_ = candidate; has_focus_ = true; return true; }
    }
    return false;
}

bool FormSession::insert_text(const std::string& text) {
    if (!has_focus_ || focused_ >= fields_.size() || fields_[focused_].readonly) return false;
    const auto& type = fields_[focused_].type;
    if (type != "text" && type != "search" && type != "email" && type != "url" && type != "tel" && type != "password" && type != "textarea") return false;
    fields_[focused_].value += text;
    return true;
}

bool FormSession::backspace() {
    if (!has_focus_ || focused_ >= fields_.size() || fields_[focused_].readonly || fields_[focused_].value.empty()) return false;
    fields_[focused_].value.pop_back();
    return true;
}
bool FormSession::submit(Navigator& navigator, std::string& error) const {
    std::vector<std::pair<std::string, std::string>> values;
    for (const auto& field : fields_) if (field.successful && field.type != "submit" && field.type != "button" && field.type != "reset") values.emplace_back(field.name, field.value);
    return navigator.submit_form(action_, method_, values, error);
}

std::string FormSession::dump() const {
    std::ostringstream output;
    for (std::size_t i = 0; i < fields_.size(); ++i) output << (has_focus_ && i == focused_ ? "* " : "  ") << fields_[i].type << " name=" << fields_[i].name << " value=\"" << fields_[i].value << "\"\n";
    return output.str();
}

} // namespace browser
