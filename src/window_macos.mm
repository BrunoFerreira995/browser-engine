#include "browser/window.hpp"

#import <Cocoa/Cocoa.h>

@interface BrowserWindowDelegate : NSObject <NSWindowDelegate>
@property(nonatomic, strong) NSWindow* window;
@property(nonatomic, copy) void (^eventBlock)(browser::WindowEvent);
@end

@implementation BrowserWindowDelegate
- (void)windowDidResize:(NSNotification*)notification {
    NSRect frame = self.window.contentView.bounds;
    if (self.eventBlock) self.eventBlock(browser::WindowEvent{browser::WindowEventType::resize, static_cast<int>(frame.size.width), static_cast<int>(frame.size.height)});
}

- (void)windowWillClose:(NSNotification*)notification {
    if (self.eventBlock) self.eventBlock(browser::WindowEvent{browser::WindowEventType::close, 0, 0});
    [NSApp stop:nil];
}
@end

namespace browser {

Window::Window(WindowConfig config) : config_(std::move(config)) {}

bool Window::run(const EventHandler& handler, std::string&) {
    @autoreleasepool {
        NSApplication* application = [NSApplication sharedApplication];
        [application setActivationPolicy:NSApplicationActivationPolicyRegular];
        BrowserWindowDelegate* delegate = [BrowserWindowDelegate new];
        delegate.eventBlock = ^(WindowEvent event) { handler(event); };
        const NSRect frame = NSMakeRect(0, 0, config_.width, config_.height);
        const NSUInteger style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskResizable;
        NSWindow* window = [[NSWindow alloc] initWithContentRect:frame styleMask:style backing:NSBackingStoreBuffered defer:NO];
        window.title = [NSString stringWithUTF8String:config_.title.c_str()];
        window.backgroundColor = [NSColor whiteColor];
        window.delegate = delegate;
        [window center];
        [window makeKeyAndOrderFront:nil];
        [application activateIgnoringOtherApps:YES];
        handler(WindowEvent{WindowEventType::expose, config_.width, config_.height});
        [application run];
    }
    return true;
}

void Window::request_close() { [NSApp terminate:nil]; }
bool Window::native_available() const { return true; }

} // namespace browser
