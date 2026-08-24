#pragma once

#include "browser/layout.hpp"
#include "browser/navigation.hpp"

#include <string>
#include <vector>

namespace browser {

struct InteractionState {
    int scroll_y{0};
    const LayoutBox* hovered{nullptr};
    const LayoutBox* focused{nullptr};
};

const LayoutBox* hit_test(const LayoutBox& root, int x, int viewport_y, int scroll_y = 0);
const LayoutBox* nearest_interactive(const LayoutBox* box);
std::string link_target(const LayoutBox* box);
bool activate_at(const LayoutBox& root, int x, int viewport_y, int scroll_y, Navigator& navigator, std::string& error);
int scroll_by(InteractionState& state, int delta, int viewport_height, int content_height);

struct FormField {
    std::string name;
    std::string type;
    std::string value;
    bool focusable{true};
    bool successful{true};
    bool readonly{false};
};

class FormSession {
public:
    static FormSession from_document(const DomNode& document);
    bool focus_next();
    bool insert_text(const std::string& text);
    bool backspace();
    bool submit(Navigator& navigator, std::string& error) const;
    [[nodiscard]] std::string dump() const;
    [[nodiscard]] bool empty() const { return fields_.empty(); }

private:
    std::string action_;
    std::string method_{"get"};
    std::vector<FormField> fields_;
    std::size_t focused_{0};
    bool has_focus_{false};
};

} // namespace browser
