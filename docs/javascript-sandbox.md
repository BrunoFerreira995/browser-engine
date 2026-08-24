# JavaScript sandbox

The browser runs page scripts in an optional Node.js/V8 child process when Node.js is available. This provides standard JavaScript language semantics without placing the runtime in the browser process. Builds without Node.js retain the restricted fallback interpreter.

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

The child runtime receives only `document.querySelector`, `window.location`, and `console.log` capabilities. DOM mutations and navigations are returned over a narrow parent-process protocol; native pointers and the `Navigator` object never cross the boundary. The parent rejects network, filesystem, process, module, dynamic-code, and WebAssembly capabilities before execution. Each script runs in a fresh process with a one-second VM budget and a three-second parent timeout. Scripts are not executed automatically during navigation yet.

## Limitations

The browser API surface is intentionally much smaller than a full web platform: there are no DOM creation APIs, event handlers, timers, promises, storage, or layout hooks. Native platform sandboxing and site isolation remain future hardening work.
