#include "browser/config.hpp"
#include "browser/css.hpp"
#include "browser/html.hpp"
#include "browser/interaction.hpp"
#include "browser/logger.hpp"
#include "browser/layout.hpp"
#include "browser/navigation.hpp"
#include "browser/script.hpp"
#include "browser/window.hpp"

#include <algorithm>
#include <iostream>
#include <iterator>
#include <memory>
#include <optional>
#include <sstream>

namespace {
void print_page(const browser::Navigator& navigator) {
    const auto* page = navigator.current();
    if (page == nullptr) return;
    std::cout << "[" << page->resource.status << "] " << page->url.to_string() << " (" << page->resource.body.size() << " bytes)\n";
    const auto preview_size = std::min<std::size_t>(page->resource.body.size(), 512U);
    std::cout << page->resource.body.substr(0, preview_size);
    if (preview_size < page->resource.body.size()) std::cout << "\n... [preview truncated]";
    std::cout << "\n";
}

void print_help() {
    std::cout << "Commands: open <url-or-file>, tree, style, layout, paint, script, form, tab, type <text>, backspace, submit, back, forward, reload, history, help, quit\n";
}

bool run_current_scripts(browser::Navigator& navigator, std::string& error) {
    const auto* page = navigator.current();
    if (page == nullptr) { error = "nothing is open"; return false; }
    auto parsed = browser::parse_html(page->resource.body);
    const auto result = browser::execute_document_scripts(*parsed.document, navigator);
    if (!result.success) { error = result.error; return false; }
    std::cout << "executed " << result.executed_statements << " sandboxed script statement(s)\n";
    return true;
}

std::vector<browser::CssRule> page_styles(const browser::Navigator& navigator, const browser::DomNode& document) {
    std::vector<browser::CssRule> rules;
    for (const auto& href : browser::stylesheet_hrefs(document)) {
        browser::Resource resource; std::string error;
        if (!navigator.load_subresource(href, resource, error)) { browser::log(browser::LogLevel::warning, "stylesheet " + href + ": " + error); continue; }
        auto external = browser::parse_css(resource.body); rules.insert(rules.end(), std::make_move_iterator(external.begin()), std::make_move_iterator(external.end()));
    }
    return rules;
}

void inspect_layout(const browser::Navigator& navigator, bool paint) {
    const auto* page = navigator.current();
    if (page == nullptr) { browser::log(browser::LogLevel::error, "nothing is open"); return; }
    const auto parsed = browser::parse_html(page->resource.body);
    const auto styles = browser::compute_styles(*parsed.document, page_styles(navigator, *parsed.document));
    const auto layout = browser::layout_document(*parsed.document, styles, 800);
    if (paint) std::cout << browser::dump_display_list(browser::build_display_list(*layout.root));
    else std::cout << browser::dump_layout(*layout.root);
}

struct CurrentView {
    std::unique_ptr<browser::DomNode> document;
    std::unique_ptr<browser::LayoutBox> layout;
};

CurrentView current_layout(const browser::Navigator& navigator) {
    const auto* page = navigator.current();
    if (page == nullptr) return {};
    auto parsed = browser::parse_html(page->resource.body);
    const auto styles = browser::compute_styles(*parsed.document, page_styles(navigator, *parsed.document));
    auto result = browser::layout_document(*parsed.document, styles, 800);
    return {std::move(parsed.document), std::move(result.root)};
}

int run_shell(browser::Navigator& navigator) {
    print_help();
    std::string line;
    browser::InteractionState interaction;
    std::optional<browser::FormSession> form;
    while (std::cout << "browser> " && std::getline(std::cin, line)) {
        std::istringstream command(line);
        std::string operation; command >> operation;
        if (operation.empty()) continue;
        if (operation == "quit" || operation == "exit") return 0;
        if (operation == "help") { print_help(); continue; }
        std::string error;
        if (operation == "open") {
            std::string target; command >> target;
            if (target.empty() || !navigator.open(target, error)) { browser::log(browser::LogLevel::error, target.empty() ? "usage: open <url-or-file>" : error); continue; }
            form.reset();
            print_page(navigator);
        } else if (operation == "tree") {
            const auto* page = navigator.current();
            if (page == nullptr) { browser::log(browser::LogLevel::error, "nothing is open"); continue; }
            const auto parsed = browser::parse_html(page->resource.body);
            std::cout << browser::dump_dom(*parsed.document);
            for (const auto& issue : parsed.issues) std::cout << "[parse warning at " << issue.offset << "] " << issue.message << "\n";
        } else if (operation == "style") {
            const auto* page = navigator.current();
            if (page == nullptr) { browser::log(browser::LogLevel::error, "nothing is open"); continue; }
            const auto parsed = browser::parse_html(page->resource.body);
            const auto styles = browser::compute_styles(*parsed.document, page_styles(navigator, *parsed.document));
            std::cout << browser::dump_styles(*parsed.document, styles);
        } else if (operation == "layout") inspect_layout(navigator, false);
        else if (operation == "paint") inspect_layout(navigator, true);
        else if (operation == "hover" || operation == "focus" || operation == "click") {
            int x = 0; int y = 0; command >> x >> y;
            const auto layout = current_layout(navigator);
            if (layout.layout == nullptr) { browser::log(browser::LogLevel::error, "nothing is open"); continue; }
            const auto* hit = browser::hit_test(*layout.layout, x, y, interaction.scroll_y);
            if (operation == "hover") { interaction.hovered = hit; std::cout << (browser::link_target(hit).empty() ? "no link" : "link: " + browser::link_target(hit)) << "\n"; }
            else if (operation == "focus") { interaction.focused = browser::nearest_interactive(hit); std::cout << (interaction.focused == nullptr ? "nothing focusable" : "focused interactive element") << "\n"; }
            else if (!browser::activate_at(*layout.layout, x, y, interaction.scroll_y, navigator, error)) browser::log(browser::LogLevel::error, error);
            else { interaction.scroll_y = 0; print_page(navigator); }
        } else if (operation == "scroll") {
            int delta = 0; command >> delta;
            const auto layout = current_layout(navigator);
            if (layout.layout == nullptr) { browser::log(browser::LogLevel::error, "nothing is open"); continue; }
            interaction.scroll_y = browser::scroll_by(interaction, delta, 600, layout.layout->rect.height);
            std::cout << "scroll-y=" << interaction.scroll_y << "\n";
        } else if (operation == "script") {
            if (!run_current_scripts(navigator, error)) browser::log(browser::LogLevel::error, error);
            else print_page(navigator);
        } else if (operation == "form") {
            const auto* page = navigator.current();
            if (page == nullptr) { browser::log(browser::LogLevel::error, "nothing is open"); continue; }
            const auto parsed = browser::parse_html(page->resource.body);
            form = browser::FormSession::from_document(*parsed.document);
            if (form->empty()) browser::log(browser::LogLevel::warning, "no form controls found");
            else std::cout << form->dump();
        } else if (operation == "tab" || operation == "type" || operation == "backspace" || operation == "submit") {
            if (!form.has_value()) { browser::log(browser::LogLevel::error, "run form first"); continue; }
            if (operation == "tab") { if (!form->focus_next()) browser::log(browser::LogLevel::error, "no form controls"); else std::cout << form->dump(); }
            else if (operation == "type") { std::string text; std::getline(command >> std::ws, text); if (!form->insert_text(text)) browser::log(browser::LogLevel::error, "no focused text control"); else std::cout << form->dump(); }
            else if (operation == "backspace") { if (!form->backspace()) browser::log(browser::LogLevel::error, "focused control is empty"); else std::cout << form->dump(); }
            else if (!form->submit(navigator, error)) browser::log(browser::LogLevel::error, error); else { form.reset(); print_page(navigator); }
        }
        else if (operation == "back" && navigator.back(error)) print_page(navigator);
        else if (operation == "forward" && navigator.forward(error)) print_page(navigator);
        else if (operation == "reload" && navigator.reload(error)) print_page(navigator);
        else if (operation == "history") {
            for (std::size_t i = 0; i < navigator.history().size(); ++i) std::cout << (i == navigator.history_index() ? "* " : "  ") << i << " " << navigator.history()[i].url.to_string() << "\n";
        } else browser::log(browser::LogLevel::error, error.empty() ? "unknown command; type help" : error);
    }
    return 0;
}
} // namespace

int main(int argc, char** argv) {
    browser::set_log_level(browser::LogLevel::info);
    browser::BrowserConfig config = browser::default_config();
    std::string error;

    if (argc > 1 && std::string_view(argv[1]) == "--version") {
        std::cout << "browser-engine " << "0.1.0" << " (C++20 + Prolog policy)\n";
        return 0;
    }
    if (argc > 1 && std::string_view(argv[1]) == "--window") {
        if (argc != 3) { browser::log(browser::LogLevel::error, "usage: --window <url-or-file>"); return 2; }
        browser::Navigator navigator(config);
        if (!navigator.open(argv[2], error)) { browser::log(browser::LogLevel::error, error); return 1; }
        browser::Window window;
        if (!window.run([](const browser::WindowEvent& event) {
            if (event.type == browser::WindowEventType::expose) browser::log(browser::LogLevel::info, "window exposed");
            else if (event.type == browser::WindowEventType::resize) browser::log(browser::LogLevel::debug, "window resized");
            else if (event.type == browser::WindowEventType::close) browser::log(browser::LogLevel::info, "window closed");
        }, [&navigator](int width, int) {
            const auto* page = navigator.current();
            if (page == nullptr) return std::vector<browser::DisplayCommand>{};
            const auto parsed = browser::parse_html(page->resource.body);
            const auto styles = browser::compute_styles(*parsed.document, page_styles(navigator, *parsed.document));
            const auto layout = browser::layout_document(*parsed.document, styles, width);
            return browser::build_display_list(*layout.root);
        }, [&navigator](browser::WindowAction action, const std::string& value, std::string& action_error) {
            if (action == browser::WindowAction::navigate) navigator.open(value, action_error);
            else if (action == browser::WindowAction::back) navigator.back(action_error);
            else if (action == browser::WindowAction::forward) navigator.forward(action_error);
            else if (action == browser::WindowAction::reload) navigator.reload(action_error);
        }, [&navigator]() { const auto* page = navigator.current(); return page == nullptr ? std::string{} : page->url.to_string(); }, error)) {
            browser::log(browser::LogLevel::error, error);
            return 1;
        }
        return 0;
    }
    if (argc > 1 && std::string_view(argv[1]) == "--check-config") {
        if (argc != 3 || !browser::load_config(argv[2], config, error)) {
            browser::log(browser::LogLevel::error, error.empty() ? "usage: --check-config <file>" : error);
            return 2;
        }
        std::cout << "configuration is valid\n";
        return 0;
    }
    if (argc > 1 && (std::string_view(argv[1]) == "--open" || std::string_view(argv[1]) == "--fixture")) {
        if (argc != 3) { browser::log(browser::LogLevel::error, "usage: --open <url-or-file>"); return 2; }
        browser::Navigator navigator(config);
        if (!navigator.open(argv[2], error)) { browser::log(browser::LogLevel::error, error); return 1; }
        print_page(navigator);
        return 0;
    }
    if (argc > 1 && std::string_view(argv[1]) == "--parse") {
        if (argc != 3) { browser::log(browser::LogLevel::error, "usage: --parse <url-or-file>"); return 2; }
        browser::Navigator navigator(config);
        if (!navigator.open(argv[2], error)) { browser::log(browser::LogLevel::error, error); return 1; }
        const auto* page = navigator.current();
        const auto parsed = browser::parse_html(page->resource.body);
        std::cout << browser::dump_dom(*parsed.document);
        for (const auto& issue : parsed.issues) std::cout << "[parse warning at " << issue.offset << "] " << issue.message << "\n";
        return 0;
    }
    if (argc > 1 && std::string_view(argv[1]) == "--style") {
        if (argc != 3) { browser::log(browser::LogLevel::error, "usage: --style <url-or-file>"); return 2; }
        browser::Navigator navigator(config);
        if (!navigator.open(argv[2], error)) { browser::log(browser::LogLevel::error, error); return 1; }
        const auto parsed = browser::parse_html(navigator.current()->resource.body);
        const auto styles = browser::compute_styles(*parsed.document, page_styles(navigator, *parsed.document));
        std::cout << browser::dump_styles(*parsed.document, styles);
        return 0;
    }
    if (argc > 1 && std::string_view(argv[1]) == "--script") {
        if (argc != 3) { browser::log(browser::LogLevel::error, "usage: --script <url-or-file>"); return 2; }
        browser::Navigator navigator(config);
        if (!navigator.open(argv[2], error) || !run_current_scripts(navigator, error)) { browser::log(browser::LogLevel::error, error); return 1; }
        return 0;
    }
    if (argc > 1 && (std::string_view(argv[1]) == "--layout" || std::string_view(argv[1]) == "--paint")) {
        if (argc != 3) { browser::log(browser::LogLevel::error, "usage: --layout|--paint <url-or-file>"); return 2; }
        browser::Navigator navigator(config);
        if (!navigator.open(argv[2], error)) { browser::log(browser::LogLevel::error, error); return 1; }
        inspect_layout(navigator, std::string_view(argv[1]) == "--paint");
        return 0;
    }
    if (argc > 1) { browser::log(browser::LogLevel::error, "unknown option; use --version, --check-config, --open, --parse, --style, --layout, --paint, or no option for the shell"); return 2; }
    browser::Navigator navigator(config);
    return run_shell(navigator);
}
