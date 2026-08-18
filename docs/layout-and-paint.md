# Layout and paint

The layout phase turns the DOM and computed styles into deterministic geometry. The paint phase converts that geometry into an ordered display list. A graphics backend can consume the display list later without changing layout tests.

## Inspect layout and paint

```sh
./build/browser-engine --layout tests/fixtures/index.html
./build/browser-engine --paint tests/fixtures/index.html
```

In the shell:

```text
browser> open tests/fixtures/index.html
browser> layout
browser> paint
```

## Current support

- Viewport-width root box
- Block flow for common structural elements
- Basic inline text flow and line wrapping
- Integer pixel margins, padding, width, and height
- Simple font-size-based text metrics
- `display: none` omission
- Background and text display commands
- Stable pre-order paint output

The engine uses deterministic approximate text metrics until a graphics/font backend is selected. Layout output is therefore suitable for geometry and display-list tests, but not yet for pixel-accurate browser screenshots.

## Display-list contract

Each command contains a type, rectangle, color, and optional text. Backgrounds are emitted before descendants, and text is emitted at its layout rectangle. Borders and images remain reserved command types for upcoming phases.

## Limitations

There is no full inline formatting context, margin collapsing, border geometry, floats, positioned layout, replaced elements, device-pixel scaling, font shaping, scrolling, or rasterization yet.

## Next work

Select a graphics backend, replace approximate text metrics, add borders and images, implement overflow and scrolling, and add screenshot tests once rendering is deterministic on the supported platform.
