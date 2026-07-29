// A hosted source window over its slot, as option 2 places them: the source draws a red
// box with a white bar at alpha 0, tagged with bit 61 (mak4 menubar input-on); the slot
// window below shows the source's context through a CALayerHost. For ten seconds the
// screen centre should show the box once, from the slot; clicks on it are counted for
// the source, which takes them, and the slot, which should get none.
// Usage: hidden-mirror-probe
#import <AppKit/AppKit.h>
#import <QuartzCore/QuartzCore.h>
extern "C" int SLSMainConnectionID(void);
extern "C" int SLSSetWindowTags(int, int, uint64_t *, int);

@interface Counter : NSView
@property int downs;
@end
@implementation Counter
- (BOOL)acceptsFirstMouse:(NSEvent *)event { return YES; }
- (void)mouseDown:(NSEvent *)event { self.downs++; }
@end

int main()
{
	@autoreleasepool {
		[NSApplication sharedApplication];
		[NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
		NSRect screen = NSScreen.mainScreen.frame, r = NSMakeRect(NSMidX(screen) - 100, NSMidY(screen) - 30, 200, 60);
		NSWindow *slot = [[NSWindow alloc] initWithContentRect:r styleMask:NSWindowStyleMaskBorderless backing:NSBackingStoreBuffered defer:NO];
		NSWindow *source = [[NSWindow alloc] initWithContentRect:r styleMask:NSWindowStyleMaskBorderless backing:NSBackingStoreBuffered defer:NO];
		slot.releasedWhenClosed = source.releasedWhenClosed = NO;
		slot.level = NSStatusWindowLevel + 1;
		source.level = NSStatusWindowLevel + 2;
		slot.backgroundColor = NSColor.clearColor;
		slot.opaque = NO;
		Counter *slotView = [Counter new], *sourceView = [Counter new];
		slot.contentView = slotView;
		source.contentView = sourceView;
		sourceView.wantsLayer = YES;
		sourceView.layer.backgroundColor = NSColor.redColor.CGColor;
		CALayer *bar = [CALayer layer];
		bar.frame = CGRectMake(20, 25, 160, 10);
		bar.backgroundColor = NSColor.whiteColor.CGColor;
		[sourceView.layer addSublayer:bar];
		[source orderFrontRegardless];
		[slot orderFrontRegardless];
		[source orderFrontRegardless];
		[sourceView displayIfNeeded];
		[CATransaction flush];
		uint32_t context = [[[sourceView.layer valueForKey:@"context"] valueForKey:@"contextId"] unsignedIntValue];
		if (!context) // the window's own context when the view has none
			context = [[[source.contentView.superview.layer valueForKey:@"context"] valueForKey:@"contextId"] unsignedIntValue];
		slotView.wantsLayer = YES;
		CALayer *host = [NSClassFromString(@"CALayerHost") layer];
		[host setValue:@(context) forKey:@"contextId"];
		host.frame = slotView.bounds;
		slotView.layer.sublayers = @[host];
		source.alphaValue = 0;
		uint64_t tags[2] = {1ull << 61, 0};
		SLSSetWindowTags(SLSMainConnectionID(), (int)source.windowNumber, tags, 64);
		printf("context %u; showing for 10 s\n", context);
		NSDate *until = [NSDate dateWithTimeIntervalSinceNow:10];
		while ([until timeIntervalSinceNow] > 0) {
			NSEvent *e = [NSApp nextEventMatchingMask:NSEventMaskAny untilDate:until inMode:NSDefaultRunLoopMode dequeue:YES];
			if (e)
				[NSApp sendEvent:e];
		}
		printf("clicks: source %d, slot %d\n", sourceView.downs, slotView.downs);
		return 0;
	}
}
