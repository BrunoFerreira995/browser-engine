#include "browser/css.hpp"
#include "browser/interaction.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>

int main() {
    const auto destination = std::filesystem::temp_directory_path() / "browser-engine-interaction-target.html";
    std::ofstream(destination) << "<p>target</p>";
    const auto source = std::filesystem::temp_directory_path() / "browser-engine-interaction-source.html";
    std::ofstream(source) << "<a href='" << destination.string() << "'>open target</a><div>lower</div>";
    const auto parsed = browser::parse_html(source.string());
    (void)parsed;
    browser::Navigator navigator(browser::default_config());
    std::string error;
    assert(navigator.open(source.string(), error));
    const auto document = browser::parse_html(navigator.current()->resource.body);
    const auto styles = browser::compute_styles(*document.document, {});
    const auto layout = browser::layout_document(*document.document, styles, 300);
    const auto* hit = browser::hit_test(*layout.root, 20, 10);
    assert(!browser::link_target(hit).empty());
    assert(browser::activate_at(*layout.root, 20, 10, 0, navigator, error));
    assert(navigator.current()->url.path == destination.string());
    browser::InteractionState state;
    assert(browser::scroll_by(state, 500, 100, 300) == 200);
    assert(browser::scroll_by(state, -500, 100, 300) == 0);

    const auto form_document = browser::parse_html("<form method='post'><input name='q' value='hello'></form>");
    auto form = browser::FormSession::from_document(*form_document.document);
    assert(!form.empty());
    assert(form.insert_text(" world"));
    assert(form.backspace());
    assert(form.focus_next());
    assert(!form.submit(navigator, error));
    assert(error.find("GET") != std::string::npos);
    std::filesystem::remove(source);
    std::filesystem::remove(destination);
    return 0;
}
