#import <AppKit/AppKit.h>
#import <objc/runtime.h>

#include "status-accessibility.h"
#include "status-ax-target.h"

NSDictionary *
mak4_status_accessibility(NSView *view, int menu)
{
	NSString *label;
	id target;

	@try {
		target = (__bridge id)mak4_status_ax_target((__bridge void *)view);
		label = view.accessibilityLabel;
		if (!label.length)
			label = [target accessibilityLabel];
		if (!label.length && [view isKindOfClass:NSButton.class])
			label = [(NSButton *)view title];
		if (!label.length)
			label = view.toolTip;
		if (!label.length)
			label = NSProcessInfo.processInfo.processName;
		return @{ @"axLabel": label ?: @"",
		    @"axEnabled": @(mak4_status_ax_enabled((__bridge void *)view) &&
		        (menu || (target && mak4_status_ax_enabled(
		            (__bridge void *)target)))) };
	} @catch (NSException *exception) {
		(void)exception;
		return @{ @"axLabel": @"", @"axEnabled": @NO };
	}
}

int
mak4_status_accessibility_press(NSView *view)
{
	NSButton *button;
	id target;

	@try {
		target = (__bridge id)mak4_status_ax_target((__bridge void *)view);
		if (!mak4_status_ax_enabled((__bridge void *)view) ||
		    !mak4_status_ax_enabled((__bridge void *)target))
			return 0;
		/* AppKit refuses AX press on a windowless NSStatusBarButton. */
		if ([target isKindOfClass:NSButton.class]) {
			button = (NSButton *)target;
			return button.action && [button sendAction:button.action
			    to:button.target];
		}
		return [target accessibilityPerformPress];
	} @catch (NSException *exception) {
		(void)exception;
		return 0;
	}
}

int
mak4_status_accessibility_activate(NSView *view, int menu,
    BOOL (^present)(void))
{
	@try {
		if (![mak4_status_accessibility(view, menu)[@"axEnabled"] boolValue])
			return 0;
		return (menu && present && present()) ||
		    mak4_status_accessibility_press(view);
	} @catch (NSException *exception) {
		(void)exception;
		return 0;
	}
}

int
mak4_status_accessibility_activate_context(NSView *view, int menu,
    NSInteger window, void (^set_event)(NSEvent *), BOOL (^present)(void))
{
	NSEvent *previous, *event;
	NSPoint point;

	if (!view || !set_event)
		return 0;
	previous = NSApp.currentEvent;
	point = NSMakePoint(NSMidX(view.bounds), NSMidY(view.bounds));
	event = [NSEvent mouseEventWithType:NSEventTypeLeftMouseDown
	    location:point modifierFlags:0
	    timestamp:NSProcessInfo.processInfo.systemUptime
	    windowNumber:window
	    context:nil eventNumber:0 clickCount:1 pressure:1];
	@try {
		set_event(event);
		return mak4_status_accessibility_activate(view, menu, present);
	} @finally {
		set_event(previous);
	}
}
