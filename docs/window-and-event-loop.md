# Window and event loop

The browser now has a platform window boundary and event-loop entry point. On macOS it creates a native resizable Cocoa window and runs the application event loop. Other platforms currently use a clear headless fallback so CI and the command-line engine remain buildable.

## Run the native window

```sh
./build/browser-engine --window tests/fixtures/index.html
```

Close the window using its native close control. The macOS view loads the requested file or URL, parses HTML, applies inline and external CSS, computes layout, and draws the resulting backgrounds and text. The toolbar provides an address field plus back, forward, and reload controls. Resizing recomputes the display list for the new viewport width.

## Interface

`browser::Window` owns platform setup, while `WindowEvent` and `EventHandler` keep event delivery independent from Cocoa. Future backends can implement the same interface for Linux and Windows without changing navigation, layout, or paint code.

## Limitations

The macOS backend currently draws backgrounds and text only; links and form controls are not yet clickable in the native view. Non-macOS builds return a diagnostic from `--window` rather than pretending to provide a native surface.
