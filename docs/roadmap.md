# Browser development roadmap

The phases are ordered by dependency. Time estimates are deliberately omitted: use passing fixtures and stable interfaces as the exit criteria.

## Phase 0 — Foundation

Set up the project, test harness, logging, fixtures, window abstraction, and a deterministic fixture server. Decide whether the first rendering backend is a native 2D canvas, GPU API, or an existing platform surface.

Exit criteria: a blank window opens, tests run from a fresh checkout, and a fixture can be loaded as bytes.

## Phase 1 — First pixels

Implement a minimal HTML parser, DOM, style defaults, block layout, text measurement, and background/text painting.

Exit criteria: a local page containing headings, paragraphs, colors, margins, and links renders correctly in screenshot tests.

## Phase 2 — Navigation and interaction

Add URL parsing, HTTP loading, redirects, address-bar state, history, reload, cancellation, hit-testing, link clicks, scrolling, focus, and keyboard navigation.

Exit criteria: a local fixture site can be browsed with back/forward and does not freeze the event loop.

## Phase 3 — CSS and resource breadth

Add selector matching, cascade diagnostics, inline layout improvements, borders, images, fonts, overflow, and basic viewport behavior.

Exit criteria: representative fixtures exercise mixed block/inline content, images, wrapping, and overflow with stable geometry.

## Phase 4 — Forms and scripting

Add form controls and submission behavior. Then embed a JavaScript runtime behind explicit capability boundaries, with timers, DOM events, and a controlled task queue.

Exit criteria: scripted local fixtures work without allowing arbitrary native access; script failures are isolated and visible in diagnostics.

## Phase 5 — Browser product basics

Add tabs, bookmarks, downloads, permissions, storage, cookies, cache semantics, accessibility tree exposure, developer tools, and better error pages.

Exit criteria: common user workflows are testable, recoverable, and documented.

## Phase 6 — Hardening and standards

Add site/process isolation, sandboxing, TLS policy, content security controls, fuzzing, memory instrumentation, privacy controls, and standards-test coverage.

Exit criteria: security review findings are tracked, resource limits are enforced, and unsupported behavior is intentional and documented.

## Priority rule

Prefer work that improves the vertical path from input to pixels, removes nondeterminism, or makes failures observable. Delay broad API support until the existing path has fixtures and regression coverage.

## Product milestone: acessar o Google — em progresso

The first real-site milestone is documented in [Milestone: acessar o Google](milestones/access-google.md). It should be attempted only after HTTPS/TLS, external resources, form input, and the required script/runtime boundary are available. Real Google access is an optional integration check; deterministic local fixtures remain the source of truth for CI.
