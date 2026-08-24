# Browser Engine Project

This repository is a learning-oriented plan for building a small, usable web browser from first principles. The recommended first target is a desktop browser that can load local HTML and a limited set of web pages, render them in a window, follow links, and expose basic developer diagnostics.

The foundation uses C++20 for the executable and core libraries, with Prolog for declarative policy validation. The current executable is a dependency-light command-line shell while rendering and navigation are built incrementally.

## Development script

Use `scripts/browser.sh` for the common workflow:

```sh
scripts/browser.sh build
scripts/browser.sh test
scripts/browser.sh google
scripts/browser.sh youtube
```

The `google` and `youtube` commands are optional real-network checks. They require DNS, a working network and a trusted system CA store; they never disable TLS validation. `scripts/browser.sh all` runs the deterministic tests and then attempts both sites.

CI runs the `test` path only; it does not invoke `google` or `all`, so builds and tests remain independent of Google and the public Internet.

## Documentation

- [Browser architecture and implementation guide](docs/browser-architecture.md)
- [Build checklist](docs/checklist.md)
- [Development roadmap](docs/roadmap.md)
- [Errors and fixes](docs/errors-and-fixes.md)
- [Project foundation](docs/project-foundation.md)
- [Shell and navigation](docs/shell-and-navigation.md)
- [HTML and DOM](docs/html-and-dom.md)
- [CSS and style](docs/css-and-style.md)
- [Forms](docs/forms.md)
- [JavaScript sandbox](docs/javascript-sandbox.md)
- [Privacy, cookies and storage](docs/privacy.md)
- [Layout and paint](docs/layout-and-paint.md)
- [Interaction](docs/interaction.md)
- [Window and event loop](docs/window-and-event-loop.md)
- [Milestones](docs/milestones/README.md)
- [Milestone: acessar o Google](docs/milestones/access-google.md)

## Suggested MVP

The first release should support:

- HTML parsing for common document elements
- CSS selectors and a small set of visual properties
- Block and inline layout
- Text and basic box painting
- Mouse hit-testing and link navigation
- Back, forward, reload, and an address bar
- A simple single-process event loop
- Clear logging and a small regression-test suite

Defer JavaScript, tabs, extensions, standards-complete CSS, site isolation, and production-grade security until the core pipeline is stable.

## Definition of done for the MVP

The browser can load a local fixture and a small set of controlled HTTP fixtures, render deterministic screenshots, navigate between links, recover from malformed markup, and pass the checklist’s core parser, layout, paint, and interaction tests.
