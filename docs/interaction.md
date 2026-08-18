# Interaction

The interaction phase connects input coordinates to the layout tree. It supports hit-testing, link activation, basic hover/focus reporting, and bounded scrolling in the command-line shell.

## Commands

```text
browser> open tests/fixtures/index.html
browser> hover 20 20
browser> focus 20 20
browser> click 20 20
browser> scroll 300
```

Coordinates are viewport coordinates. The layout tree uses document coordinates; hit-testing applies the current vertical scroll offset before walking children in reverse paint order.

## Current behavior

- Hit-testing returns the deepest layout box under a point.
- Links are found through the hit node’s DOM ancestors.
- Relative links resolve against the current `file:` or `http:` URL.
- Back/forward history receives a new entry after successful link activation.
- Scroll is clamped between zero and document height minus viewport height.
- Focus identifies links, buttons, and inputs for the current interaction pass.

## Limitations

There is no native window event backend, pointer capture, keyboard event queue, form activation, tab order, focus ring, horizontal scrolling, or persistent hover state across rendered frames. Fragment navigation and JavaScript event handlers are also deferred.

## Next work

Add a platform event adapter, keyboard navigation and tab order, focus/hover style state, form controls, scrolling display transforms, and accessibility-facing interaction semantics.
