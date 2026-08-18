# JavaScript sandbox

The browser includes a restricted script sandbox for the controlled Google milestone. It is not a general JavaScript engine.

## Supported operations

```js
document.querySelector("#query").value = "browser";
window.location = "/search";
console.log("diagnostic");
```

Run scripts explicitly:

```sh
./build/browser-engine --script tests/fixtures/script.html
```

In the shell:

```text
browser> script
```

## Security boundary

Scripts cannot access native APIs, filesystem, cookies, network primitives, `fetch`, `XMLHttpRequest`, `eval`, modules, `require`, process APIs, or WebAssembly. Unsupported statements fail with a categorized `[script]` error. Scripts are not executed automatically during navigation yet.

## Limitations

There are no general expressions, functions, event handlers, timers, promises, DOM creation, or full JavaScript semantics. Replace this restricted interpreter with a maintained standards-compliant runtime only after defining a stronger process and capability sandbox.
