# CSS and style

The CSS phase parses rules and computes a style for each DOM element. It does not lay out or paint yet; computed styles are the input contract for the layout phase.

## Inspect computed styles

```sh
./build/browser-engine --style tests/fixtures/index.html
```

In the interactive shell:

```text
browser> open tests/fixtures/index.html
browser> style
```

## Current support

- Stylesheets inside `<style>` elements and external `<link rel="stylesheet">` resources
- Inline `style` attributes
- Tag, class, ID, universal, descendant, and child selectors
- Selector specificity and source-order cascade
- Inheritance for color and font size
- `display`, `color`, `background`, `background-color`, `font-size`, `margin`, `padding`, `width`, and `height`
- Basic block defaults for common structural elements

The style map is keyed by DOM node address. This keeps the DOM representation independent from presentation and gives layout a direct, testable input.

## Limitations

There is no shorthand expansion beyond whole-value margin/padding, no `!important`, pseudo-classes, media queries, custom properties, units evaluation, or CSS-wide keywords yet. Unsupported declarations are ignored rather than treated as layout behavior.

## Next work

Add external stylesheet loading, a fuller selector parser, CSS value types, inheritance and initial-value tables, media-query context, and a cascade diagnostic that reports the winning declaration for each property.
