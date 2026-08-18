# Errors and fixes

Use this as a triage guide. Record the fixture, expected result, actual result, and the regression test added for each fix.

| Symptom | Likely cause | Fix and diagnostic |
|---|---|---|
| Blank window | Event loop exits, paint callback is not scheduled, or display list is empty | Log window creation, frame scheduling, display-list length, and present calls. Render a known solid background first. |
| Page loads but nothing is visible | DOM nodes were not styled, or layout produced zero-size boxes | Dump DOM, computed styles, and layout rectangles. Check default `display`, containing-block width, and text metrics. |
| Text is clipped or overlaps | Incorrect font metrics, line height, or inline-run width | Log ascent, descent, baseline, measured width, and line breaks. Add a fixture with mixed font sizes and long words. |
| Margins look doubled | Margin collapsing is missing or applied twice | Make ownership of adjacent margins explicit. Add tests for parent/child and sibling margins. |
| CSS rule is ignored | Tokenizer, selector matcher, specificity, or source-order logic is wrong | Print matched rules and winning declarations. Test tag/class/ID combinations independently. |
| Malformed HTML crashes the parser | Recursive descent assumes valid nesting or input termination | Add bounds checks, an explicit recovery state, and fuzz/property tests for arbitrary byte strings. |
| Links click at the wrong place | Hit-testing uses window coordinates or stale layout geometry | Apply scroll/device-scale transforms once and test nested boxes plus scrolled pages. |
| Back button returns to the wrong document | History stores mutable page state or records redirects incorrectly | Store immutable navigation entries and define whether redirects create entries. Test back/forward sequences. |
| UI freezes while loading | Network or decoding work runs on the UI thread | Move blocking work to a worker, post results to the event loop, and support cancellation. |
| Page is partially rendered after reload | Old frame or resource callbacks race with the new navigation | Assign every navigation a generation ID and ignore stale results. |
| Image causes memory spike | Dimensions or decoded buffer size are unbounded | Validate dimensions before allocation, cap decoded bytes, and evict or downsample under pressure. |
| Screenshots differ across machines | Font availability, device scale, antialiasing, or timing differs | Use bundled test fonts, fixed viewport/scale, deterministic fixtures, and compare display lists where pixels are unstable. |
| Infinite layout or paint loop | Layout mutates inputs while traversing or invalidation never settles | Separate measure from mutation, cap passes, and log invalidation reasons and pass counts. |
| HTTPS fails unexpectedly | TLS validation, certificate store, SNI, or unsupported protocol issue | Show the exact error category; use a local test certificate and never disable validation globally. |
| JavaScript freezes the browser | Unbounded script, microtask, or layout feedback loop | Use execution budgets, task cancellation, re-entrancy guards, and a separate script error channel. |
| Local files expose private data | File navigation has overly broad access | Restrict allowed roots, isolate origins, and make file access policy explicit before enabling general file browsing. |

## Debugging sequence

1. Reproduce with the smallest local fixture.
2. Identify the first incorrect stage: bytes, tokens, DOM, styles, layout, display list, or input coordinates.
3. Dump that stage and compare it with the expected fixture output.
4. Fix the earliest incorrect representation rather than compensating downstream.
5. Add a focused regression test and rerun the full suite.

## Error-reporting requirements

Errors should include a category, human-readable message, URL or fixture name, source offset when available, and whether recovery continued. Do not expose raw network credentials, cookies, or response bodies in normal logs.
