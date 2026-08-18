# HTML and DOM

The HTML phase turns response bytes into an inspectable document tree. It is intentionally tolerant: malformed markup produces a tree plus warnings instead of crashing the browser.

## Inspect a document

```sh
./build/browser-engine --parse tests/fixtures/index.html
```

In the interactive shell:

```text
browser> open tests/fixtures/index.html
browser> tree
```

## Current support

- Start tags, end tags, text, comments, and EOF tokens
- Quoted and unquoted attributes
- Boolean attributes
- Broad common named entities plus decimal and hexadecimal numeric references
- Character-reference decoding in text and attribute values, with UTF-8 output and invalid-code-point replacement
- Void elements such as `br`, `img`, `meta`, and `input`
- Core insertion-mode state transitions: initial, before/inside head, after head, in body, and after body
- Raw-text handling for `script`, `style`, and `textarea`
- Implied closing for repeated `p` and `li` elements
- Lower-cased HTML names
- Recovery from unmatched closing tags and unclosed elements
- Source offsets in parser warnings

The DOM currently contains document, element, text, and comment nodes. Parent pointers make later style and event traversal possible. `dump_dom` is a debugging boundary and a stable target for parser tests.

## Deliberate limitations

The parser now covers the core insertion-mode and character-reference paths, but is not yet a complete HTML Living Standard implementation. It does not implement every specialized insertion mode, scripting behavior, document fragments, or the HTML adoption agency algorithm.

## Next work

Add the remaining specialized modes, `<template>` handling, source-location ranges, DOM mutation APIs, and standards-test fixtures. Then connect stylesheets and computed styles to the DOM.
