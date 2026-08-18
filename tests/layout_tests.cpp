#include "browser/css.hpp"
#include "browser/layout.hpp"

#include <cassert>

int main() {
    const auto parsed = browser::parse_html("<div style='background: yellow; padding: 10px'><p>Hello world</p><p style='margin: 4px'>Second</p></div>");
    const auto styles = browser::compute_styles(*parsed.document, {});
    const auto result = browser::layout_document(*parsed.document, styles, 300);
    assert(result.root != nullptr);
    assert(result.root->rect.width == 300);
    assert(result.root->rect.height > 0);
    assert(!result.root->children.empty());
    const auto commands = browser::build_display_list(*result.root);
    assert(!commands.empty());
    assert(commands[0].type == browser::PaintType::background);
    const auto layout_dump = browser::dump_layout(*result.root);
    assert(layout_dump.find("w=300") != std::string::npos);
    const auto paint_dump = browser::dump_display_list(commands);
    assert(paint_dump.find("background") != std::string::npos);
    assert(paint_dump.find("text=\"Hello world\"") != std::string::npos);

    const auto form_document = browser::parse_html("<form><label>Name</label><input><button>Send</button><textarea></textarea></form>");
    const auto form_styles = browser::compute_styles(*form_document.document, {});
    const auto form_layout = browser::layout_document(*form_document.document, form_styles, 400);
    const auto form_dump = browser::dump_layout(*form_layout.root);
    assert(form_dump.find("<form>") != std::string::npos);
    assert(form_dump.find("w=180 h=24") != std::string::npos);
    assert(form_dump.find("w=300 h=80") != std::string::npos);
    return 0;
}
