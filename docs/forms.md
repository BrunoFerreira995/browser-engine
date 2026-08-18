# Form layout

The layout engine now recognizes `form` as a block container and gives `input`, `button`, `select`, and `textarea` deterministic initial geometry. CSS `width`, `height`, margin, padding, and display rules can override those defaults.

The shell supports a basic editable form session:

```text
browser> form
browser> tab
browser> type browser engine
browser> backspace
browser> submit
```

Form controls are discovered from the current document, focus advances with `tab`, text is appended to the focused control, and `submit` performs URL-encoded `GET` navigation. `POST` is rejected until request bodies, origin policy, and privacy controls are implemented.

External stylesheets are loaded through the navigation resource policy before style computation. Missing or unsupported stylesheets produce a warning and do not abort the document layout.

Form submission, editable values, focus rings, keyboard events, labels, validation, and controls backed by native widgets remain future work.
