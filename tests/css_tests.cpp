#include "browser/css.hpp"

#include <cassert>

int main() {
    const auto rules = browser::parse_css("p { color: red; margin: 4px; } .intro { color: blue; } #main { color: green; } div > p { padding: 2px; }");
    assert(rules.size() == 4U);

    const auto parsed = browser::parse_html("<div id='main'><p class='intro' style='color: purple'>Hello</p><span>child</span></div>");
    const auto styles = browser::compute_styles(*parsed.document, rules);
    const auto* div = parsed.document->children[0].get();
    const auto* paragraph = div->children[0].get();
    const auto* span = div->children[1].get();
    assert(browser::matches_selector(rules[3].selector, *paragraph));
    assert(!browser::matches_selector(rules[3].selector, *span));
    assert(styles.at(div).color == "green");
    assert(styles.at(paragraph).color == "purple");
    assert(styles.at(paragraph).padding == "2px");
    assert(styles.at(paragraph).font_size == "16px");
    assert(styles.at(span).color == "green");

    const auto with_style = browser::parse_html("<style>h1 { color: orange; }</style><h1>Title</h1>");
    const auto with_style_map = browser::compute_styles(*with_style.document, {});
    assert(with_style_map.at(with_style.document->children[1].get()).color == "orange");
    const auto external = browser::parse_html("<link rel='stylesheet' href='theme.css'><p>External</p>");
    const auto hrefs = browser::stylesheet_hrefs(*external.document);
    assert(hrefs.size() == 1U && hrefs[0] == "theme.css");
    const auto links = browser::parse_html("<link rel='icon stylesheet' type='text/css' href='ok.css'><link rel='stylesheet' type='text/plain' href='no.css'><link rel='stylesheet' media='print' href='print.css'><link rel='stylesheet' disabled href='disabled.css'>");
    const auto filtered_hrefs = browser::stylesheet_hrefs(*links.document);
    assert(filtered_hrefs.size() == 1U && filtered_hrefs[0] == "ok.css");
    assert(browser::parse_css("/* reset */ p { color: red; /* keep */ margin: 2px; }").size() == 1U);
    return 0;
}
