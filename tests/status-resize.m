#import <AppKit/AppKit.h>
#include "../src/menubar/status-resize.h"

static unsigned native_calls, foreign_calls;
static IMP wrapped;

@interface DirtyFixture : NSView
@property unsigned invalidations;
@end
@implementation DirtyFixture
- (void)setNeedsDisplay:(BOOL)value
{
	if (value)
		self.invalidations++;
	[super setNeedsDisplay:value];
}
@end

@interface ResizeFixture : NSObject
@property DirtyFixture *view;
- (void)windowDidResize:(NSNotification *)notification;
@end

@implementation ResizeFixture
- (void)windowDidResize:(NSNotification *)notification
{
	(void)notification;
	native_calls++;
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
	[self.view lockFocus];
	[self.view unlockFocus];
#pragma clang diagnostic pop
}
@end

static void
foreign_resize(id object, SEL selector, id notification)
{
	foreign_calls++;
	((void (*)(id, SEL, id))wrapped)(object, selector, notification);
}

static int
throws_on_resize(ResizeFixture *item)
{
	@try {
		[item windowDidResize:nil];
	} @catch (NSException *exception) {
		return [exception.name isEqual:NSInternalInconsistencyException];
	}
	return 0;
}

#define CHECK(value) do { \
    if (!(value)) { \
        fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #value); \
        return 1; \
    } \
} while (0)

int
main(void)
{
	@autoreleasepool {
		ResizeFixture *item = [ResizeFixture new];
		ResizeFixture *other = [ResizeFixture new];
		Method method;
		IMP original;
		unsigned before;
		ResizeFixture *gone;
		__weak ResizeFixture *weak;

		[NSApplication sharedApplication];
		[NSApp setActivationPolicy:NSApplicationActivationPolicyProhibited];
		item.view = [[DirtyFixture alloc] initWithFrame:NSMakeRect(0, 0, 22, 48)];
		other.view = [[DirtyFixture alloc] initWithFrame:item.view.frame];
		method = class_getInstanceMethod(ResizeFixture.class,
		    @selector(windowDidResize:));
		original = method_getImplementation(method);
		CHECK(!mak4_status_resize_admit(method));
		CHECK(throws_on_resize(item) && native_calls == 1);
		[item.view setNeedsDisplay:NO];
		before = item.view.invalidations;
		CHECK(mak4_status_resize_bind(method, item, item.view));
		[item windowDidResize:nil];
		CHECK(native_calls == 1 && item.view.invalidations == before + 1);
		CHECK(throws_on_resize(other) && native_calls == 2);
		mak4_status_resize_unbind(item);
		CHECK(method_getImplementation(method) == original);
		CHECK(throws_on_resize(item) && native_calls == 3);
		CHECK(mak4_status_resize_bind(method, item, item.view));
		wrapped = method_setImplementation(method, (IMP)foreign_resize);
		mak4_status_resize_unbind(item);
		CHECK(method_getImplementation(method) == (IMP)foreign_resize);
		CHECK(throws_on_resize(item) && native_calls == 4 && foreign_calls == 1);
		method_setImplementation(method, original);
		gone = [ResizeFixture new];
		gone.view = [[DirtyFixture alloc] initWithFrame:item.view.frame];
		weak = gone;
		CHECK(mak4_status_resize_bind(method, gone, gone.view));
		gone = nil;
		CHECK(!weak);
		mak4_status_resize_unbind(nil);
		CHECK(method_getImplementation(method) == original);
		puts("PASS: C resize scope retires window-dependent drawing only for "
		    "bound views, rejects unknown builds, restores native callbacks "
		    "and preserves foreign wrappers");
		return 0;
	}
}
