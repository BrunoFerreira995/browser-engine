#include "browser/script.hpp"

#include <cassert>

int main() {
    auto parsed = browser::parse_html("<form><input id='q' name='q'></form><script>document.querySelector('#q').value = 'google'; console.log('ok');</script>");
    browser::Navigator navigator(browser::default_config());
    const auto result = browser::execute_document_scripts(*parsed.document, navigator);
    assert(result.success);
    assert(result.executed_statements == 1U);
    bool value_updated = false;
    for (const auto& attribute : parsed.document->children[0]->children[0]->attributes) if (attribute.name == "value" && attribute.value == "google") value_updated = true;
    assert(value_updated);

    auto blocked = browser::parse_html("<script>fetch('https://example.com')</script>");
    const auto blocked_result = browser::execute_document_scripts(*blocked.document, navigator);
    assert(!blocked_result.success);
    assert(blocked_result.error.find("blocked capability") != std::string::npos);
    return 0;
}
