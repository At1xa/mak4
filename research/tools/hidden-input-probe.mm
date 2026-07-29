// Does WindowServer route a click to a window whose alpha is 0? A source window placed at
// its panel slot could then take input natively while the panel shows it through its
// hosted context. An opaque catcher window of this process sits under the probe window,
// so the click lands on one of the two whatever the answer. Posts one click (needs
// Accessibility) and puts the cursor back. Usage: hidden-input-probe
#import <AppKit/AppKit.h>
#include <initializer_list>

@interface Counter : NSView
@property int downs;
@end
@implementation Counter
- (BOOL)acceptsFirstMouse:(NSEvent *)event { return YES; }
- (void)mouseDown:(NSEvent *)event { self.downs++; }
@end

static NSWindow *window(NSRect frame, NSInteger level, Counter **counter)
{
	NSWindow *w = [[NSWindow alloc] initWithContentRect:frame styleMask:NSWindowStyleMaskBorderless backing:NSBackingStoreBuffered defer:NO];
	w.releasedWhenClosed = NO;
	w.level = level;
	w.backgroundColor = NSColor.grayColor;
	*counter = [Counter new];
	w.contentView = *counter;
	[w orderFrontRegardless];
	return w;
}

static void pump(double seconds)
{
	NSDate *until = [NSDate dateWithTimeIntervalSinceNow:seconds];
	while ([until timeIntervalSinceNow] > 0) {
		NSEvent *e = [NSApp nextEventMatchingMask:NSEventMaskAny untilDate:until inMode:NSDefaultRunLoopMode dequeue:YES];
		if (e)
			[NSApp sendEvent:e];
	}
}

static void click(CGPoint p)
{
	for (CGEventType type : {kCGEventLeftMouseDown, kCGEventLeftMouseUp}) {
		CGEventRef e = CGEventCreateMouseEvent(nullptr, type, p, kCGMouseButtonLeft);
		CGEventPost(kCGHIDEventTap, e);
		CFRelease(e);
		usleep(30000);
	}
}

int main()
{
	@autoreleasepool {
		[NSApplication sharedApplication];
		[NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
		if (!CGPreflightPostEventAccess()) {
			fputs("hidden-input-probe: no permission to post events\n", stderr);
			return 3;
		}
		NSRect screen = NSScreen.mainScreen.frame, r = NSMakeRect(NSMidX(screen) - 60, NSMidY(screen) - 20, 120, 40);
		CGPoint p = CGPointMake(NSMidX(r), NSHeight(screen) - NSMidY(r));
		CGEventRef now = CGEventCreate(nullptr);
		CGPoint cursor = CGEventGetLocation(now);
		CFRelease(now);
		int status = 0;
		for (double alpha : {1.0, 0.0}) {
			Counter *catcher, *probe;
			NSWindow *c = window(r, NSStatusWindowLevel + 1, &catcher), *w = window(r, NSStatusWindowLevel + 2, &probe);
			w.alphaValue = alpha;
			pump(0.3);
			click(p);
			pump(0.4);
			printf("alpha %.0f: probe window %d click(s), catcher %d\n", alpha, probe.downs, catcher.downs);
			if (probe.downs + catcher.downs != 1)
				status = 1;
			[w close];
			[c close];
		}
		CGEventRef back = CGEventCreateMouseEvent(nullptr, kCGEventMouseMoved, cursor, kCGMouseButtonLeft);
		CGEventPost(kCGHIDEventTap, back);
		CFRelease(back);
		return status;
	}
}
