# Browser build checklist

Mark an item complete only when it has both an implementation and a regression test.

## Project foundation

- [x] Choose C++20 for the engine and Prolog for declarative policy rules.
- [x] Add a CMake build, compiler warnings, unit tests, and CTest integration.
- [x] Define logging levels and a reproducible debug configuration.
- [x] Create a local HTML fixture.
- [ ] Add a deterministic HTTP fixture server.
- [x] Define response-size, DOM-depth, and request-timeout limits in C++ and Prolog.
- [x] Add `.clang-format`, `.clang-tidy`, CMake format/lint targets, and GitHub Actions CI.

## Shell and navigation

- [x] Create a native macOS window and event loop with a headless fallback elsewhere.
- [x] Add a command-line shell and URL parsing.
- [x] Load local `file:` paths and fixtures.
- [x] Add basic HTTP `GET` and status handling.
- [x] Add bounded redirects, `Content-Length`, chunked transfer decoding, and content-type extraction.
- [x] Add optional zlib gzip/deflate decoding and broader HTTP transfer semantics.
- [x] Implement loading and error diagnostics.
- [x] Implement back, forward, reload, and history entries.
- [x] Cancel active file/HTTP navigation cooperatively when a new navigation starts.

## HTML and DOM

- [x] Tokenize tags, attributes, text, comments, raw-text elements, and character references.
- [x] Build document, element, text, and comment nodes.
- [x] Recover from mismatched, unclosed, and implied-end-tag cases.
- [x] Preserve source offsets in parser warnings.
- [x] Add DOM tree dumps and parser unit tests.
- [x] Implement core insertion modes and broad named/numeric character-reference coverage.
- [ ] Complete all specialized HTML Living Standard insertion modes and adoption-agency behavior.

## CSS and style

- [x] Parse declarations and basic rule blocks.
- [x] Support tag, class, ID, descendant, child, and universal selectors.
- [x] Implement specificity and source-order precedence.
- [x] Implement inline styles and `<style>` elements.
- [x] Implement basic inheritance and initial values.
- [x] Add computed-style dumps and cascade tests.
- [x] Add external stylesheet loading and basic form-control styles/layout.
- [ ] Add media queries, pseudo-classes, and CSS value types.

## Layout and paint

- [x] Build layout boxes from computed styles and omit `display: none` nodes.
- [x] Implement basic block flow and inline text runs.
- [x] Implement integer margins, padding, width, and height.
- [x] Implement deterministic approximate text measurement and wrapping.
- [x] Generate a display list with stable paint order.
- [x] Paint backgrounds and text; reserve border/image command types.
- [x] Add deterministic layout and display-list tests.
- [ ] Add a graphics backend, borders, images, scrolling, and screenshot tests.

## Interaction

- [x] Convert viewport coordinates into document coordinates.
- [x] Implement hit-testing in reverse paint order.
- [x] Follow links and update history.
- [x] Add basic hover, focus, and bounded scrolling commands.
- [x] Show link targets and navigation errors to the user.
- [x] Add CLI text input, focus traversal, keyboard-like editing, and GET form submission.
- [ ] Add native events, focus rings, POST forms, validation, and fragment navigation.

## Reliability and security

- [x] Prevent parser crashes on malformed HTML through recovery tests.
- [x] Bound response sizes, DOM depth, and request timeouts.
- [x] Restrict file URL hosts and validate supported navigation schemes.
- [x] Define bounded, origin-isolated in-memory cookies and storage; block third-party cookies by default.
- [ ] Connect the policy to Set-Cookie/request headers and page storage APIs.
- [ ] Keep network operations off the UI thread.
- [ ] Add crash logging and a minimal diagnostic report.
- [x] Document unsupported features instead of silently pretending to support them.

## Release gate

- [ ] Core fixtures pass on every supported platform.
- [ ] No known UI-thread blocking on navigation or painting.
- [ ] Fresh checkout builds using documented commands.
- [x] README and documentation describe current limitations.
- [ ] A regression test exists for every fixed bug.

## Google access milestone

- [x] Implement validated HTTPS/TLS with CA and hostname verification.
- [ ] Load HTTPS resources with redirects, limits, and categorized errors.
- [ ] Support external CSS and the required HTML semantics.
- [ ] Add focus, keyboard input, forms, and submit navigation.
- [x] Add a restricted JavaScript sandbox for the selected controlled flow.
- [ ] Add a standards-compliant JavaScript runtime with process/capability isolation.
- [ ] Verify `https://www.google.com` manually or in an explicitly optional network test.
- [ ] Keep CI independent of Google and the public Internet.
