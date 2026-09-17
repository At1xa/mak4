/*
 * Loaded into Control Centre: detaches the inert clock status item from its
 * window for 70 s, across a minute change: both native item fields cleared,
 * the window closed and its backing terminated with the admitted
 * _termWindowIfOwner. Then restores the fields, wakes the same window again
 * with the admitted _commonAwake and restores its visibility. Reports to
 * /private/tmp/mak4-clock-detach.txt whether the window left the window list
 * and each exception. Usage: mak4-inject CONTROLCENTRE_PID
 * build/clock-detach-probe.dylib
 */
#import <AppKit/AppKit.h>
#include <CommonCrypto/CommonDigest.h>
#include <objc/runtime.h>
#include <ptrauth.h>
#include <string.h>
#include <stdio.h>

static FILE *report;
static NSStatusItem *item;
static NSWindow *window;
static id registration;
static BOOL visible;
static Ivar windowfield, cgsfield;

static int
listed(long number)
{
	CFArrayRef list;
	CFIndex i;
	long value;
	int found = 0;

	list = CGWindowListCopyWindowInfo(kCGWindowListOptionAll,
	    kCGNullWindowID);
	for (i = 0; list && i < CFArrayGetCount(list); i++) {
		CFNumberRef n = CFDictionaryGetValue(
		    CFArrayGetValueAtIndex(list, i), kCGWindowNumber);
		if (n && CFNumberGetValue(n, kCFNumberLongType, &value) &&
		    value == number)
			found = 1;
	}
	if (list)
		CFRelease(list);
	return found;
}

/* Whether NAME's code on the window's class hashes to EXPECTED (SIZE bytes). */
static int
admitted(const char *name, size_t size, const char *expected)
{
	unsigned char digest[CC_SHA256_DIGEST_LENGTH];
	char text[sizeof(digest) * 2 + 1];
	Method method;
	const void *code;
	size_t i;

	method = class_getInstanceMethod(object_getClass(window),
	    sel_registerName(name));
	if (!method || strcmp(method_getTypeEncoding(method), "v16@0:8"))
		return 0;
	code = ptrauth_strip((void *)method_getImplementation(method),
	    ptrauth_key_function_pointer);
	CC_SHA256(code, (CC_LONG)size, digest);
	for (i = 0; i < sizeof(digest); i++)
		snprintf(text + 2 * i, 3, "%02x", digest[i]);
	return !strcmp(text, expected);
}

static void
say(NSString *text)
{
	fprintf(report, "%.1f %s\n", NSProcessInfo.processInfo.systemUptime,
	    text.UTF8String);
	fflush(report);
}

static void
uncaught(NSException *exception)
{
	say([NSString stringWithFormat:@"EXCEPTION %@: %@", exception.name,
	    exception.reason]);
}

static void
restore(long number)
{
	@try {
		object_setIvarWithStrongDefault(item, windowfield, window);
		object_setIvarWithStrongDefault(item, cgsfield, registration);
		if (window.windowNumber < 0) {
			if (!admitted("_commonAwake", 0x6f8,
			    "9224ec5d8248fc3513fd2a2a42ca0ae4"
			    "673605b072b88f90bbd67385ccbf51c0")) {
				say(@"FAIL: _commonAwake not admitted");
				return;
			}
			[window performSelector:sel_registerName("_commonAwake")];
			number = window.windowNumber;
		}
		if (visible)
			[window orderFront:nil];
		say([NSString stringWithFormat:@"restored: window %ld listed=%d "
		    "visible=%d itemWindow=%d", number, listed(number),
		    window.visible, object_getIvar(item, windowfield) == window]);
	} @catch (NSException *exception) {
		uncaught(exception);
	}
	say(@"DONE");
	fclose(report);
}

static void
detach(void)
{
	long number;

	for (NSWindow *w in NSApp.windows) {
		if (![w isKindOfClass:objc_getClass("NSStatusBarWindow")] ||
		    ![w respondsToSelector:@selector(statusItem)])
			continue;
		NSStatusItem *s = [w performSelector:@selector(statusItem)];
		if ([s.autosaveName isEqual:@"Clock"]) {
			item = s;
			window = w;
		}
	}
	if (!item) {
		say(@"FAIL: no Clock status item");
		fclose(report);
		return;
	}
	windowfield = class_getInstanceVariable(NSStatusItem.class, "_fWindow");
	cgsfield = class_getInstanceVariable(NSStatusItem.class, "_cgsItem");
	if (!windowfield || !cgsfield || object_getIvar(item, windowfield) !=
	    window) {
		say(@"FAIL: unexpected NSStatusItem fields");
		fclose(report);
		return;
	}
	registration = object_getIvar(item, cgsfield);
	number = window.windowNumber;
	visible = window.visible;
	say([NSString stringWithFormat:@"clock %@ window %ld listed=%d "
	    "visible=%d view=%@", item.className, number, listed(number),
	    visible, item.view.className]);
	@try {
		window.releasedWhenClosed = NO;
		object_setIvarWithStrongDefault(item, windowfield, nil);
		object_setIvarWithStrongDefault(item, cgsfield, nil);
		[window close];
		if (!window.visible && admitted("_termWindowIfOwner", 0x10c,
		    "013562d2e3c61db3f58413a03c52f60b3"
		    "d71bd5057fe93a78fb00ed74a192b22"))
			[window performSelector:sel_registerName(
			    "_termWindowIfOwner")];
		else
			say(@"FAIL: backing not terminated");
	} @catch (NSException *exception) {
		uncaught(exception);
	}
	say([NSString stringWithFormat:@"detached: listed=%d windowNumber=%ld "
	    "viewWindow=%@", listed(number), (long)window.windowNumber,
	    item.view.window]);
	for (int t = 10; t <= 70; t += 10)
		dispatch_after(dispatch_time(DISPATCH_TIME_NOW,
		    (int64_t)t * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
			say([NSString stringWithFormat:@"t+%d listed=%d "
			    "viewWindow=%@ itemWindow=%@", t, listed(number),
			    item.view.window, object_getIvar(item,
			    windowfield)]);
			if (t == 70)
				restore(number);
		});
}

__attribute__((constructor)) static void
start(void)
{
	report = fopen("/private/tmp/mak4-clock-detach.txt", "w");
	if (!report)
		return;
	NSSetUncaughtExceptionHandler(uncaught);
	dispatch_async(dispatch_get_main_queue(), ^{ detach(); });
}
