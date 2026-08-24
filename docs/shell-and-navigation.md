# Shell and navigation

The shell is the first usable vertical slice. It can open local files, make basic HTTP requests, keep navigation history, and preview the response body. Rendering is intentionally not part of this phase.

## Commands

```sh
./build/browser-engine
browser> open tests/fixtures/index.html
browser> history
browser> back
browser> forward
browser> reload
browser> quit
```

For a one-shot load:

```sh
./build/browser-engine --open tests/fixtures/index.html
```

Paths without a scheme are converted to normalized `file:` URLs. Supported schemes are `file:`, plaintext `http:`, and `https:` when OpenSSL is available. HTTPS uses the system CA store, SNI, hostname verification, and mandatory peer verification; there is no certificate-bypass mode.

## Navigation behavior

- Opening a new URL appends a history entry and removes entries ahead of the current entry.
- Back and forward move through already loaded entries without refetching.
- Reload refetches the current URL.
- Resource size and request timeout limits come from `BrowserConfig`.
- HTTP responses are bounded and parsed as a status line plus body. The loader follows up to five redirects, resolves absolute and relative `Location` values, honors `Content-Length`, decodes chunked transfer bodies and trailers, handles interim/no-body statuses, and preserves `Content-Type`. When zlib is available it advertises and decodes gzip/deflate content; otherwise compressed responses fail explicitly.
- Starting a new navigation marks the previous load as canceled. File and socket reads check that token and canceled work cannot commit stale history.
- DNS uses `AI_ADDRCONFIG`, a deadline, an isolated resolver task, and categorized `[dns]`, `[timeout]`, and `[cancelled]` errors. Socket and TLS failures use corresponding `[connect]`, `[http]`, and `[tls]` categories.
- TLS tolerates the common HTTP pattern of ending a response with TCP close instead of TLS `close_notify`; incomplete framed responses still fail. Other TLS read diagnostics distinguish timeout and protocol errors. A real-site failure can still be caused by local DNS, firewall, proxy, or certificate-store configuration.

## Next work

Add cancellation and redirect handling, a deterministic local HTTP fixture server, content-type detection, and a proper navigation error page. Then connect the loaded response to the HTML tokenizer and DOM.
