# Project foundation

## Technology choices

- C++20 owns the executable, core data structures, and future rendering pipeline.
- CMake owns configuration and the build graph.
- Prolog owns small declarative policy sets, beginning with URL schemes and resource-limit validation.
- CTest runs the C++ smoke test and runs Prolog validation when SWI-Prolog is installed.

## Build

From the repository root:

```sh
cmake -S . -B build -DBROWSER_ENGINE_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
cmake --build build --target format-check
cmake --build build --target lint
```

SWI-Prolog is optional for the C++ build. If installed, the `prolog-policy-validation` test is enabled automatically.

OpenSSL is used for HTTPS when available and is required by the CI environment. The HTTPS path validates the system CA chain, SNI, and the requested hostname; certificate verification cannot be disabled through configuration.

## Smoke commands

```sh
./build/browser-engine --version
./build/browser-engine --check-config config/browser.conf
./build/browser-engine --fixture tests/fixtures/index.html
```

The shell loads and previews resources, while the macOS window path renders parsed HTML through the CSS, layout, and display-list pipeline. The navigation layer reuses the configuration boundary and keeps resource loading separate from platform drawing.

## Boundaries

`BrowserConfig` is the single C++ representation of safe runtime limits. `prolog/browser_policy.pl` expresses the allowed policy space independently, making policy rules easy to inspect and test. Keep parsing and I/O in C++; keep rules that describe valid combinations or supported capabilities in Prolog.

## Quality checks

`.clang-format` defines the repository formatting policy and `.clang-tidy` defines the enabled static-analysis checks. CMake provides `format`, `format-check`, and `lint` targets. The GitHub Actions workflow runs all of them on pushes and pull requests.

## Next foundation tasks

- Add a deterministic local HTTP fixture server for repeatable network tests.
- Replace the fixture smoke shell with HTML tokenizer tests.
