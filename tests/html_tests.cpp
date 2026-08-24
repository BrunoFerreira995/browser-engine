#include "browser/html.hpp"

#include <cassert>

int main() {
    const auto tokens = browser::tokenize_html("<p class='intro'>A &amp; B</p><!-- note -->");
    assert(tokens.size() == 5U);
    assert(tokens[0].type == browser::TokenType::start_tag);
    assert(tokens[0].name == "p");
    assert(tokens[0].attributes[0].name == "class");
    assert(tokens[0].attributes[0].value == "intro");
    assert(tokens[1].data == "A & B");
    assert(tokens[2].type == browser::TokenType::end_tag);
    assert(tokens[3].type == browser::TokenType::comment);

    const auto references = browser::tokenize_html("<p title='&quot;ok&quot;'>&copy; &#169; &#x1F600; &unknown;</p>");
    assert(references[0].attributes[0].value == "\"ok\"");
    assert(references[1].data.find("\xC2\xA9") != std::string::npos);
    assert(references[1].data.find("\xF0\x9F\x98\x80") != std::string::npos);
    assert(references[1].data.find("&unknown;") != std::string::npos);

    const auto raw = browser::tokenize_html("<script>if (a < b) x++; </script><p>after</p>");
    assert(raw[1].type == browser::TokenType::text);
    assert(raw[1].data.find("a < b") != std::string::npos);

    const auto implied = browser::parse_html("<p>one<p>two<li>a<li>b");
    assert(implied.issues.size() >= 2U);

    const auto parsed = browser::parse_html("<html><body><p>Hello<br>world</body>");
    assert(parsed.document != nullptr);
    assert(!parsed.issues.empty());
    const auto tree = browser::dump_dom(*parsed.document);
    assert(tree.find("<html>") != std::string::npos);
    assert(tree.find("<br>") != std::string::npos);
    assert(tree.find("#text Hello") != std::string::npos);

    const auto malformed = browser::parse_html("<div><span>broken</div></span>");
    assert(!malformed.issues.empty());
    const auto semantics = browser::parse_html("<p>one<div>two</div><form><p>field<label>Name</label></form>");
    assert(semantics.issues.size() >= 2U);
    return 0;
}
