#import "overview-underlay.h"
#import <QuartzCore/QuartzCore.h>
#import <objc/message.h>

static CALayer *
find_backdrop(CALayer *layer)
{
	if ([NSStringFromClass(layer.class) isEqual:@"CABackdropLayer"])
		return layer;
	for (CALayer *child in layer.sublayers) {
		CALayer *found = find_backdrop(child);
		if (found)
			return found;
	}
	return nil;
}

@implementation MAK4OverviewUnderlay {
	NSMutableArray<NSPanel *> *_windows;
	BOOL _active;
}

- (instancetype)init
{
	if ((self = [super init]))
		_windows = [NSMutableArray new];
	return self;
}

- (void)dealloc
{
	[self stop];
}

- (void)stop
{
	for (NSPanel *w in _windows) {
		[w orderOut:nil];
		[w close];
	}
	[_windows removeAllObjects];
	_active = NO;
}

- (void)setActive:(BOOL)active color:(NSColor *)backgroundColor
{
	if (!active) {
		[self stop];
		return;
	}
	if (_active)
		return;
	_active = YES;
	NSColor *tint = backgroundColor ?: [NSColor colorWithSRGBRed:0.16 green:0.18 blue:0.20 alpha:1.0];
	Class filterClass = NSClassFromString(@"CAFilter");
	for (NSScreen *screen in NSScreen.screens) {
		NSPanel *w = [[NSPanel alloc]
		    initWithContentRect:screen.frame
		              styleMask:NSWindowStyleMaskBorderless | NSWindowStyleMaskNonactivatingPanel
		                backing:NSBackingStoreBuffered
		                  defer:NO];
		w.releasedWhenClosed = NO;
		w.opaque = NO;
		w.backgroundColor = NSColor.clearColor;
		w.hasShadow = NO;
		w.ignoresMouseEvents = YES;
		w.level = kCGDesktopWindowLevel + 1;
		w.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces |
		                       NSWindowCollectionBehaviorStationary |
		                       NSWindowCollectionBehaviorIgnoresCycle;
		NSRect bounds = NSMakeRect(0, 0, NSWidth(screen.frame), NSHeight(screen.frame));
		NSVisualEffectView *effect = [[NSVisualEffectView alloc] initWithFrame:bounds];
		effect.blendingMode = NSVisualEffectBlendingModeBehindWindow;
		effect.state = NSVisualEffectStateActive;
		effect.material = NSVisualEffectMaterialMenu;
		effect.wantsLayer = YES;
		w.contentView = effect;
		[w orderFrontRegardless];
		CALayer *backdrop = effect.layer ? find_backdrop(effect.layer) : nil;
		[CATransaction begin];
		[CATransaction setDisableActions:YES];
		if (backdrop && filterClass) {
			id blur = ((id (*)(Class, SEL, NSString *))objc_msgSend)(
			    filterClass, sel_registerName("filterWithType:"), @"gaussianBlur");
			[blur setValue:@32 forKey:@"inputRadius"];
			[blur setValue:@YES forKey:@"inputNormalizeEdges"];
			backdrop.filters = @[blur];
			for (CALayer *sibling in backdrop.superlayer.sublayers)
				if (sibling != backdrop)
					sibling.hidden = YES;
		}
		CALayer *underlay = [CALayer layer];
		underlay.frame = bounds;
		underlay.backgroundColor = tint.CGColor;
		underlay.opacity = 0.7f;
		[effect.layer addSublayer:underlay];
		[CATransaction commit];
		[_windows addObject:w];
	}
}

@end
