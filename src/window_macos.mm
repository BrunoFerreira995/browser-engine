#include "browser/window.hpp"

#import <Cocoa/Cocoa.h>

@interface BrowserWindowDelegate : NSObject <NSWindowDelegate>
@property(nonatomic, strong) NSWindow* window;
@property(nonatomic, copy) void (^eventBlock)(browser::WindowEvent);
@property(nonatomic, strong) NSObject* toolbarDelegate;
@end

@interface BrowserToolbarDelegate : NSObject
@property(nonatomic, copy) void (^actionBlock)(browser::WindowAction, NSString*);
@property(nonatomic, weak) NSTextField* addressField;
- (void)goBack:(id)sender;
- (void)goForward:(id)sender;
- (void)reload:(id)sender;
- (void)navigate:(id)sender;
@end

@interface BrowserContentView : NSView
@property(nonatomic, copy) NSArray* (^renderBlock)(NSInteger, NSInteger);
@end

@interface BrowserRootView : NSView
@property(nonatomic, weak) NSView* contentView;
@property(nonatomic, weak) NSView* toolbarView;
@end

@implementation BrowserRootView
- (BOOL)isFlipped { return YES; }
- (void)resizeSubviewsWithOldSize:(NSSize)oldSize {
    [super resizeSubviewsWithOldSize:oldSize];
    const CGFloat toolbarHeight = 44.0;
    self.toolbarView.frame = NSMakeRect(0, 0, self.bounds.size.width, toolbarHeight);
    self.contentView.frame = NSMakeRect(0, toolbarHeight, self.bounds.size.width, MAX(0.0, self.bounds.size.height - toolbarHeight));
}
@end

@implementation BrowserToolbarDelegate
- (void)goBack:(id)sender { if (self.actionBlock) self.actionBlock(browser::WindowAction::back, @""); }
- (void)goForward:(id)sender { if (self.actionBlock) self.actionBlock(browser::WindowAction::forward, @""); }
- (void)reload:(id)sender { if (self.actionBlock) self.actionBlock(browser::WindowAction::reload, @""); }
- (void)navigate:(id)sender { if (self.actionBlock) self.actionBlock(browser::WindowAction::navigate, self.addressField.stringValue); }
@end

static NSColor* BrowserColor(NSString* value) {
    if (value == nil) return [NSColor blackColor];
    if ([value isEqualToString:@"black"]) return [NSColor blackColor];
    if ([value isEqualToString:@"white"]) return [NSColor whiteColor];
    if ([value isEqualToString:@"red"]) return [NSColor redColor];
    if ([value isEqualToString:@"green"]) return [NSColor greenColor];
    if ([value isEqualToString:@"blue"]) return [NSColor blueColor];
    if ([value isEqualToString:@"navy"]) return [NSColor colorWithCalibratedRed:0.0 green:0.0 blue:0.5 alpha:1.0];
    if ([value isEqualToString:@"teal"]) return [NSColor colorWithCalibratedRed:0.0 green:0.5 blue:0.5 alpha:1.0];
    if ([value isEqualToString:@"yellow"]) return [NSColor yellowColor];
    if ([value isEqualToString:@"orange"]) return [NSColor orangeColor];
    if ([value isEqualToString:@"purple"]) return [NSColor purpleColor];
    if ([value hasPrefix:@"#"] && value.length == 7) {
        unsigned int red = 0, green = 0, blue = 0;
        NSScanner* scanner = [NSScanner scannerWithString:[value substringFromIndex:1]];
        unsigned int rgb = 0;
        if ([scanner scanHexInt:&rgb]) { red = (rgb >> 16) & 0xff; green = (rgb >> 8) & 0xff; blue = rgb & 0xff; return [NSColor colorWithCalibratedRed:red / 255.0 green:green / 255.0 blue:blue / 255.0 alpha:1.0]; }
    }
    return [NSColor blackColor];
}

@implementation BrowserContentView
- (BOOL)isFlipped { return YES; }
- (void)drawRect:(NSRect)dirtyRect {
    [super drawRect:dirtyRect];
    [[NSColor whiteColor] setFill]; NSRectFill(self.bounds);
    if (!self.renderBlock) return;
    NSArray* values = self.renderBlock((NSInteger)self.bounds.size.width, (NSInteger)self.bounds.size.height);
    for (NSDictionary* value in values) {
        const NSRect rect = NSMakeRect([value[@"x"] doubleValue], [value[@"y"] doubleValue], [value[@"w"] doubleValue], [value[@"h"] doubleValue]);
        const auto type = static_cast<browser::PaintType>([value[@"type"] integerValue]);
        NSString* color = value[@"color"];
        if (type == browser::PaintType::background) { [BrowserColor(color) setFill]; NSRectFill(rect); }
        else if (type == browser::PaintType::text) {
            NSDictionary* attributes = @{NSFontAttributeName: [NSFont systemFontOfSize:[value[@"font"] doubleValue]], NSForegroundColorAttributeName: BrowserColor(color)};
            [value[@"text"] drawInRect:rect withAttributes:attributes];
        }
    }
}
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

bool Window::run(const EventHandler& handler, const RenderHandler& render, const ActionHandler& action, const AddressHandler& address, std::string&) {
    @autoreleasepool {
        NSApplication* application = [NSApplication sharedApplication];
        [application setActivationPolicy:NSApplicationActivationPolicyRegular];
        BrowserWindowDelegate* delegate = [BrowserWindowDelegate new];
        delegate.eventBlock = ^(WindowEvent event) { handler(event); };
        const NSRect frame = NSMakeRect(0, 0, config_.width, config_.height);
        const NSUInteger style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskResizable;
        NSWindow* window = [[NSWindow alloc] initWithContentRect:frame styleMask:style backing:NSBackingStoreBuffered defer:NO];
        BrowserRootView* rootView = [[BrowserRootView alloc] initWithFrame:NSMakeRect(0, 0, config_.width, config_.height)];
        BrowserContentView* contentView = [[BrowserContentView alloc] initWithFrame:NSMakeRect(0, 44, config_.width, config_.height - 44)];
        contentView.renderBlock = ^NSArray*(NSInteger width, NSInteger height) {
            const auto commands = render(static_cast<int>(width), static_cast<int>(height));
            NSMutableArray* values = [NSMutableArray arrayWithCapacity:commands.size()];
            for (const auto& command : commands) {
                NSString* color = [NSString stringWithUTF8String:command.color.c_str()];
                NSString* text = [NSString stringWithUTF8String:command.text.c_str()];
                if (color == nil) color = @"black";
                if (text == nil) text = @"";
                [values addObject:@{@"type": @((NSInteger)command.type), @"x": @(command.rect.x), @"y": @(command.rect.y), @"w": @(command.rect.width), @"h": @(command.rect.height), @"font": @(command.font_size), @"color": color, @"text": text}];
            }
            return values;
        };
        BrowserToolbarDelegate* toolbarDelegate = [BrowserToolbarDelegate new];
        NSView* toolbarView = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, config_.width, 44)];
        NSTextField* addressField = [[NSTextField alloc] initWithFrame:NSMakeRect(120, 8, config_.width - 130, 28)];
        addressField.autoresizingMask = NSViewWidthSizable | NSViewMinYMargin;
        addressField.stringValue = [NSString stringWithUTF8String:address().c_str()];
        addressField.placeholderString = @"Enter URL or file path";
        toolbarDelegate.addressField = addressField;
        toolbarDelegate.actionBlock = ^(WindowAction windowAction, NSString* value) {
            std::string actionError;
            action(windowAction, value == nil ? "" : value.UTF8String, actionError);
            if (!actionError.empty()) NSLog(@"[navigation] %s", actionError.c_str());
            addressField.stringValue = [NSString stringWithUTF8String:address().c_str()];
            [contentView setNeedsDisplay:YES];
        };
        NSArray* titles = @[@"‹", @"›", @"↻"];
        SEL selectors[] = {@selector(goBack:), @selector(goForward:), @selector(reload:)};
        for (NSUInteger i = 0; i < titles.count; ++i) {
            NSButton* button = [[NSButton alloc] initWithFrame:NSMakeRect(8 + static_cast<CGFloat>(i) * 36, 8, 30, 28)];
            button.title = titles[i]; button.bezelStyle = NSBezelStyleTexturedRounded; button.target = toolbarDelegate; button.action = selectors[i];
            [toolbarView addSubview:button];
        }
        [toolbarView addSubview:addressField];
        rootView.contentView = contentView; rootView.toolbarView = toolbarView;
        [rootView addSubview:toolbarView]; [rootView addSubview:contentView];
        delegate.toolbarDelegate = toolbarDelegate;
        window.contentView = rootView;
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
