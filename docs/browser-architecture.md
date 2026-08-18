# Browser architecture and implementation guide

## 1. Scope and principles

Build vertically: make one simple page work end to end before adding breadth. Keep each stage observable, deterministic, and independently testable. Treat malformed input as normal; real web content is not guaranteed to follow the specification.

The initial architecture is intentionally small:

```text
URL/input
  -> navigation + resource loading
  -> bytes / response metadata
  -> HTML tokenizer and parser
  -> DOM
  -> CSS tokenizer, parser, and cascade
  -> styled tree
  -> layout tree and geometry
  -> display list
  -> rasterizer / window surface
  -> input, hit-testing, and navigation
```

## 2. Core components

### Application shell

Own the window, event loop, viewport, address bar, history, and lifecycle. Keep UI controls separate from page content so navigation can be tested without a real window.

### Networking and navigation

Start with local files and HTTP `GET`. Parse URLs, follow redirects, decode common content types, enforce timeouts, and surface status/errors to the UI. Use a resource cache only after correctness is established.

### HTML

Implement tokenization for start tags, end tags, text, comments, and attributes. Build a DOM with document, element, text, and comment nodes. Add error recovery for omitted or mismatched tags and preserve source locations for diagnostics.

### CSS

Support stylesheets from `<style>`, inline `style`, and a small selector subset: universal, tag, class, ID, descendant, and child selectors. Implement the cascade, inheritance, and computed values for display, color, background, font, margin, padding, border, width, and height.

### Style and layout

Convert the DOM into a styled tree, omitting non-rendered nodes. Begin with normal flow: block boxes, inline runs, margins, padding, borders, line boxes, text measurement, and viewport-width wrapping. Add overflow and scrolling after the basic geometry is correct.

### Painting

Turn layout into a display list containing backgrounds, borders, text, and images. Paint in a stable order, clip to the viewport, and keep device-pixel scaling in one place. A display list makes screenshot tests and later compositing easier.

### Input and hit-testing

Map window coordinates to page coordinates, walk painted/layout objects in reverse paint order, and dispatch clicks to links and controls. Keep focus and keyboard input behind a small interface so they can evolve independently.

## 3. Recommended data flow

Use immutable or clearly versioned outputs between stages where practical:

- `Document`: parsed DOM plus source metadata.
- `Stylesheet`: rules, selectors, declarations, and source locations.
- `ComputedStyle`: resolved values per element.
- `LayoutBox`: bounds, margins, padding, borders, and children.
- `DisplayList`: ordered paint commands.
- `Frame`: display list plus viewport and scroll state.

Each stage should have a textual dump or debug view. For example, a failing layout test should be able to print the box tree without opening a GUI.

## 4. Testing strategy

Use small fixtures with one behavior each. Test every stage at its boundary:

- tokenizer token streams
- DOM trees for valid and malformed HTML
- selector matching and computed styles
- exact layout rectangles
- display-list command order
- screenshot comparisons with a small, documented tolerance
- navigation and hit-testing integration tests

Add a regression fixture whenever a bug is fixed. Keep network tests against local deterministic servers; never make the core test suite depend on the public internet.

## 5. Security and reliability baseline

Even a learning browser must avoid obvious unsafe defaults. Bound response sizes, recursion depth, nesting depth, image dimensions, and cache growth. Restrict local-file access deliberately, validate URLs, isolate parser failures from the UI loop, and never execute downloaded code in the MVP. Add process isolation and a stronger security model before treating the browser as safe for general browsing.

## 6. Suggested repository layout

```text
src/
  app/          window, event loop, browser chrome
  net/          URL parsing, requests, cache
  html/         tokenizer, parser, DOM
  css/          tokenizer, parser, selectors, cascade
  layout/       style tree, boxes, flow, text metrics
  paint/        display list, rasterization, compositing
  input/        events, focus, hit-testing
tests/
  fixtures/     local HTML, CSS, image, and navigation cases
  unit/
  integration/
docs/
```

## 7. Feature order after the MVP

Prioritize scrolling and viewport behavior, images and fonts, forms, JavaScript through a sandboxed runtime, accessibility semantics, tabs, process isolation, storage, HTTP cache semantics, and standards-test coverage. Each feature should come with fixtures, diagnostics, and a clear security review.
