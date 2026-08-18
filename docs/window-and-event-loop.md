# Window and event loop

The browser now has a platform window boundary and event-loop entry point. On macOS it creates a native resizable Cocoa window and runs the application event loop. Other platforms currently use a clear headless fallback so CI and the command-line engine remain buildable.

## Run the native window

```sh
./build/browser-engine --window
```

Close the window using its native close control. The event handler currently reports expose, resize, and close events to the logger. The window is intentionally blank until the display-list renderer is connected.

## Interface

`browser::Window` owns platform setup, while `WindowEvent` and `EventHandler` keep event delivery independent from Cocoa. Future backends can implement the same interface for Linux and Windows without changing navigation, layout, or paint code.

## Limitations

The macOS backend does not yet draw the display list, forward mouse/keyboard events, or provide a browser toolbar. Non-macOS builds return a diagnostic from `--window` rather than pretending to provide a native surface.
