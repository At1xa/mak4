#include <CommonCrypto/CommonDigest.h>
#include <CoreGraphics/CoreGraphics.h>
#include <errno.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <ptrauth.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../src/menubar/status-contract.h"

#ifndef MAK4_SWIFT_STATUS_OUTPUT
#error "Define MAK4_SWIFT_STATUS_OUTPUT under build/probe"
#endif

static id
object(id value, const char *name)
{
	return ((id (*)(id, SEL))objc_msgSend)(value, sel_registerName(name));
}

#ifdef MAK4_SWIFT_STATUS_MAIN
static volatile sig_atomic_t interrupted, child;

static void
stop(int signal)
{
	interrupted = signal;
	if (child > 0)
		kill(child, SIGTERM);
}

int
main(int argc, char **argv)
{
	struct sigaction action = {0};
	id previous, workspace;
	char line[1024];
	FILE *file;
	int status, passed = 0;
	pid_t waited;

	if (argc != 4) {
		fputs("usage: status-swiftui-dispose-probe "
		    "DYLIB FIXTURE JSON\n",
		    stderr);
		return 2;
	}
	workspace = object((id)objc_getClass("NSWorkspace"),
	    "sharedWorkspace");
	previous = object(object(workspace, "frontmostApplication"), "retain");
	action.sa_handler = stop;
	sigemptyset(&action.sa_mask);
	sigaction(SIGINT, &action, NULL);
	sigaction(SIGTERM, &action, NULL);
	sigaction(SIGHUP, &action, NULL);
	unlink(MAK4_SWIFT_STATUS_OUTPUT);
	child = fork();
	if (!child) {
		signal(SIGINT, SIG_DFL);
		signal(SIGTERM, SIG_DFL);
		signal(SIGHUP, SIG_DFL);
		alarm(30);
		setenv("DYLD_INSERT_LIBRARIES", argv[1], 1);
		execl(argv[2], argv[2], argv[3], (char *)NULL);
		_exit(127);
	}
	do {
		waited = child > 0 ? waitpid(child, &status, 0) : -1;
	} while (waited < 0 && errno == EINTR);
	((signed char (*)(id, SEL, unsigned long))objc_msgSend)(previous,
	    sel_registerName("activateWithOptions:"), 0);
	((void (*)(id, SEL))objc_msgSend)(previous,
	    sel_registerName("release"));
	if ((file = fopen(MAK4_SWIFT_STATUS_OUTPUT, "r"))) {
		while (fgets(line, sizeof(line), file)) {
			fputs(line, stdout);
			if (!strncmp(line, "PASS:", 5))
				passed = 1;
		}
		fclose(file);
	}
	return interrupted ? 128 + interrupted :
	    waited > 0 && WIFEXITED(status) && !WEXITSTATUS(status) && passed
	        ? 0 : 1;
}
#else
extern void *objc_autoreleasePoolPush(void);
extern void objc_autoreleasePoolPop(void *);

static FILE *report;
static id pauseditem, pausedwindow;
static IMP wake, metrics, replicas, awake;
static IMP removeitem, finishlaunch, closepanel;
static void *fixturepool;
static id stateview, stateparent, statehost, stateitem, statewindow;
static id stateconstraints;
static IMP frontpanel, fitting;
static Method fittingmethod;
static CGSize initialsize;
static int statemode, statephase;
static unsigned fitcalls;
static CFRunLoopTimerRef statetimer;
static uint64_t pixelhash, initialhash;
static CFAbsoluteTime statestart;
static unsigned blocked, resized;
static int tested;

static long
number(id value, const char *name)
{
	return ((long (*)(id, SEL))objc_msgSend)(value,
	    sel_registerName(name));
}

static void
check(int value, const char *expression, int line)
{
	if (value)
		return;
	fprintf(report, "FAIL: %d %s\n", line, expression);
	fflush(report);
	exit(1);
}

#define CHECK(e) check(!!(e), #e, __LINE__)

static void
perform(id value, const char *name)
{
	((void (*)(id, SEL))objc_msgSend)(value, sel_registerName(name));
}

static Method
method(const char *class, const char *name, const char *encoding)
{
	Method method;

	method = class_getInstanceMethod(objc_getClass(class),
	    sel_registerName(name));
	CHECK(method && !strcmp(method_getTypeEncoding(method), encoding));
	return method;
}

static void
hash(const char *name, size_t count, const char *expected)
{
	unsigned char digest[CC_SHA256_DIGEST_LENGTH];
	char text[sizeof(digest) * 2 + 1];
	const void *code;
	size_t i;

	code = ptrauth_strip((void *)method_getImplementation(
	    method("NSWindow", name, "v16@0:8")),
	    ptrauth_key_function_pointer);
	CC_SHA256(code, (CC_LONG)count, digest);
	for (i = 0; i < sizeof(digest); i++)
		snprintf(text + 2 * i, 3, "%02x", digest[i]);
	CHECK(!strcmp(text, expected));
	fprintf(report, "method=%s bytes=%zu sha256=%s\n", name, count, text);
}

static int
listed(long number)
{
	CFArrayRef windows;
	CFDictionaryRef window;
	CFIndex i;
	long candidate;
	int found = 0;

	windows = CGWindowListCopyWindowInfo(kCGWindowListOptionAll,
	    kCGNullWindowID);
	CHECK(windows);
	for (i = 0; i < CFArrayGetCount(windows); i++) {
		window = CFArrayGetValueAtIndex(windows, i);
		if (CFNumberGetValue(CFDictionaryGetValue(window,
		    kCGWindowNumber), kCFNumberLongType, &candidate) &&
		    candidate == number)
			found = 1;
	}
	CFRelease(windows);
	return found;
}

static unsigned
statuswindows(void)
{
	CFArrayRef windows;
	CFDictionaryRef window;
	CFIndex i;
	int owner, layer;
	unsigned count = 0;

	windows = CGWindowListCopyWindowInfo(kCGWindowListOptionAll,
	    kCGNullWindowID);
	CHECK(windows);
	for (i = 0; i < CFArrayGetCount(windows); i++) {
		window = CFArrayGetValueAtIndex(windows, i);
		CHECK(CFNumberGetValue(CFDictionaryGetValue(window,
		    kCGWindowOwnerPID), kCFNumberIntType, &owner));
		CHECK(CFNumberGetValue(CFDictionaryGetValue(window,
		    kCGWindowLayer), kCFNumberIntType, &layer));
		count += owner == getpid() && layer == 25;
	}
	CFRelease(windows);
	return count;
}

static void
gatewake(id self, SEL selector)
{
	if (self == pauseditem)
		++blocked;
	else
		((void (*)(id, SEL))wake)(self, selector);
}

static void
gatemetrics(id self, SEL selector, id value)
{
	if (self == pauseditem)
		++blocked;
	else
		((void (*)(id, SEL, id))metrics)(self, selector, value);
}

static void
gatereplicas(id self, SEL selector)
{
	if (self == pauseditem)
		++blocked;
	else
		((void (*)(id, SEL))replicas)(self, selector);
}

static void
gateawake(id self, SEL selector)
{
	if (self == pausedwindow || (statephase != 2 && self == statehost))
		++blocked;
	else
		((void (*)(id, SEL))awake)(self, selector);
}

static unsigned long
pixels(id view)
{
	void *pool;
	CGRect bounds;
	id bitmap;
	unsigned char *bytes;
	unsigned long length, i, count = 0;
	unsigned long stride, pixelbytes;

	pool = objc_autoreleasePoolPush();
	bounds = ((CGRect (*)(id, SEL))objc_msgSend)(view,
	    sel_registerName("bounds"));
	bitmap = ((id (*)(id, SEL, CGRect))objc_msgSend)(view,
	    sel_registerName("bitmapImageRepForCachingDisplayInRect:"),
	    bounds);
	CHECK(bitmap);
	((void (*)(id, SEL, CGRect, id))objc_msgSend)(view,
	    sel_registerName("cacheDisplayInRect:toBitmapImageRep:"),
	    bounds, bitmap);
	bytes = ((unsigned char *(*)(id, SEL))objc_msgSend)(bitmap,
	    sel_registerName("bitmapData"));
	length = number(bitmap, "bytesPerRow") * number(bitmap, "pixelsHigh");
	stride = number(bitmap, "bytesPerRow");
	pixelbytes = number(bitmap, "pixelsWide") *
	    number(bitmap, "bitsPerPixel") / 8;
	CHECK(stride && pixelbytes <= stride);
	pixelhash = UINT64_C(14695981039346656037);
	for (i = 0; bytes && i < length; i++) {
		count += bytes[i] != 0;
		if (i % stride < pixelbytes) {
			pixelhash ^= bytes[i];
			pixelhash *= UINT64_C(1099511628211);
		}
	}
	objc_autoreleasePoolPop(pool);
	return count;
}

static void
experiment(id item)
{
	id window, view, registration, center, observer;
	Ivar windowfield, cgsfield;
	void *pool;
	CGRect frame, moved;
	long original, restored;
	unsigned i;
	unsigned long before, after;

	CHECK(mak4_status_contract());
	hash("_termWindowIfOwner", 0x10c,
	    "013562d2e3c61db3f58413a03c52f60b3"
	    "d71bd5057fe93a78fb00ed74a192b22");
	hash("_commonAwake", 0x6f8,
	    "9224ec5d8248fc3513fd2a2a42ca0ae4"
	    "673605b072b88f90bbd67385ccbf51c0");
	windowfield = class_getInstanceVariable(objc_getClass("NSStatusItem"),
	    "_fWindow");
	cgsfield = class_getInstanceVariable(objc_getClass("NSStatusItem"),
	    "_cgsItem");
	window = object(object_getIvar(item, windowfield), "retain");
	view = object(object(item, "view"), "retain");
	CHECK(window && view);
	original = number(window, "windowNumber");
	CHECK(original > 0 && listed(original));
	frame = ((CGRect (*)(id, SEL))objc_msgSend)(window,
	    sel_registerName("frame"));
	before = pixels(view);
	CHECK(before);
	center = object((id)objc_getClass("NSNotificationCenter"),
	    "defaultCenter");
	observer = ((id (*)(id, SEL, id, id, id, void (^)(id)))objc_msgSend)(
	    center,
	    sel_registerName("addObserverForName:object:queue:usingBlock:"),
	    (id)CFSTR("NSWindowDidResizeNotification"), window, nil,
	    ^(id note){ (void)note; ++resized; });
	wake = method_setImplementation(method("NSStatusItem",
	    "_wakeStatusItem", "v16@0:8"), (IMP)gatewake);
	metrics = method_setImplementation(method("NSStatusItem",
	    "_updateItemForMetrics:", "v24@0:8@16"), (IMP)gatemetrics);
	replicas = method_setImplementation(method("NSStatusItem",
	    "_updateReplicants", "v16@0:8"), (IMP)gatereplicas);
	awake = method_setImplementation(method("NSWindow", "_commonAwake",
	    "v16@0:8"), (IMP)gateawake);
	pauseditem = item;
	pausedwindow = window;
	pool = objc_autoreleasePoolPush();
	registration = object_getIvar(item, cgsfield);
	((void (*)(id, SEL, signed char))objc_msgSend)(registration,
	    sel_registerName("setInstalled:"), 0);
	perform(item, "_removeAllReplicants");
	((void (*)(id, SEL, id))objc_msgSend)(window,
	    sel_registerName("setStatusBarView:"), nil);
	object_setIvarWithStrongDefault(item, windowfield, nil);
	object_setIvarWithStrongDefault(item, cgsfield, nil);
	perform(window, "close");
	perform(window, "_termWindowIfOwner");
	objc_autoreleasePoolPop(pool);
	for (i = 0; i < 20 && listed(original); i++)
		CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.01, 0);
	fprintf(report, "suspended=%ld listed=%d viewWindow=%p\n",
	    number(window, "windowNumber"), listed(original),
	    (void *)object(view, "window"));
	CHECK(number(window, "windowNumber") == -1 && !listed(original));
	CHECK(!statuswindows());
	CHECK(!object(view, "window"));
	for (i = 0; i < 8; i++) {
		perform(item, "_wakeStatusItem");
		perform(item, "_updateReplicants");
		perform(window, "_commonAwake");
		((void (*)(id, SEL, id))objc_msgSend)(item,
		    sel_registerName("_updateItemForMetrics:"), nil);
		CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.01, 0);
		CHECK(pixels(view));
		CHECK(number(window, "windowNumber") == -1 &&
		    !listed(original));
		CHECK(!statuswindows());
	}
	CHECK(!object_getIvar(item, windowfield));
	CHECK(!object_getIvar(item, cgsfield) && !listed(original));
	object_setIvarWithStrongDefault(item, windowfield, window);
	((void (*)(id, SEL))awake)(window, sel_registerName("_commonAwake"));
	((void (*)(id, SEL, id))objc_msgSend)(window,
	    sel_registerName("setStatusBarView:"), view);
	pauseditem = pausedwindow = nil;
	perform(item, "_wakeStatusItem");
	restored = number(window, "windowNumber");
	CHECK(restored > 0 && restored != original && listed(restored));
	CHECK(object_getIvar(item, cgsfield));
	CHECK(object(item, "view") == view &&
	    object(view, "window") == window);
	after = pixels(view);
	CHECK(after);
	moved = frame;
	moved.size.width += 1;
	((void (*)(id, SEL, CGRect, signed char))objc_msgSend)(window,
	    sel_registerName("setFrame:display:"), moved, 0);
	((void (*)(id, SEL, CGRect, signed char))objc_msgSend)(window,
	    sel_registerName("setFrame:display:"), frame, 0);
	CHECK(resized);
	((void (*)(id, SEL, id))objc_msgSend)(center,
	    sel_registerName("removeObserver:"), observer);
	method_setImplementation(method("NSStatusItem", "_wakeStatusItem",
	    "v16@0:8"), wake);
	method_setImplementation(method("NSStatusItem",
	    "_updateItemForMetrics:",
	    "v24@0:8@16"), metrics);
	method_setImplementation(method("NSStatusItem", "_updateReplicants",
	    "v16@0:8"), replicas);
	method_setImplementation(method("NSWindow", "_commonAwake", "v16@0:8"),
	    awake);
	fprintf(report, "restored=%ld blocked=%u resized=%u "
	    "beforePixels=%lu afterPixels=%lu\n", restored, blocked, resized,
	    before, after);
	perform(view, "release");
	perform(window, "release");
	fputs("PASS: SwiftUI backing removed and the same model restored.\n",
	    report);
	fflush(report);
}

static void
staterestore(void)
{
	Ivar windowfield;

	statephase = 2;
	CFRunLoopTimerInvalidate(statetimer);
	CFRelease(statetimer);
	statetimer = NULL;
	windowfield = class_getInstanceVariable(objc_getClass("NSStatusItem"),
	    "_fWindow");
	object_setIvarWithStrongDefault(stateitem, windowfield, statewindow);
	((void (*)(id, SEL))awake)(statewindow,
	    sel_registerName("_commonAwake"));
	((void (*)(id, SEL))awake)(statehost,
	    sel_registerName("_commonAwake"));
	((void (*)(id, SEL, id))objc_msgSend)(stateparent,
	    sel_registerName("addSubview:"), stateview);
	((void (*)(id, SEL, id))objc_msgSend)(
	    (id)objc_getClass("NSLayoutConstraint"),
	    sel_registerName("activateConstraints:"), stateconstraints);
	pauseditem = pausedwindow = nil;
	perform(stateitem, "_wakeStatusItem");
	((void (*)(id, SEL))frontpanel)(statehost,
	    sel_registerName("orderFrontRegardless"));
}

static CGSize
fits(id self, SEL selector)
{
	CGSize size;

	size = ((CGSize (*)(id, SEL))fitting)(self, selector);
	fitcalls++;
	if (self == stateview && statephase == 1 &&
	    size.width > initialsize.width + 10) {
		CHECK(object(stateview, "window") ==
		    (statemode == 2 ? statewindow : nil));
		CHECK(!statuswindows());
		CHECK(pixels(stateview) && pixelhash != initialhash);
		CHECK(!statuswindows());
		CHECK(number(statewindow, "windowNumber") == -1 &&
		    number(statehost, "windowNumber") == -1);
		CHECK(!object_getIvar(stateitem, class_getInstanceVariable(
		    objc_getClass("NSStatusItem"), "_fWindow")));
		CHECK(!object_getIvar(stateitem, class_getInstanceVariable(
		    objc_getClass("NSStatusItem"), "_cgsItem")));
		fprintf(report, "stateWidth=%.3f initialWidth=%.3f "
		    "stateUpdateMs=%.3f windowContext=%s\n",
		    size.width, initialsize.width,
		    1000 * (CFAbsoluteTimeGetCurrent() - statestart),
		    statemode == 2 ? "unbacked-model" : "none");
		fflush(report);
		staterestore();
	}
	return size;
}

static void
statepoll(CFRunLoopTimerRef timer, void *context)
{
	(void)timer;
	(void)context;
	if (statephase == 1)
		fits(stateview, sel_registerName("fittingSize"));
}

static id
hosting(id view)
{
	Class class;
	CFArrayRef children;
	CFIndex i;
	id found;

	for (class = object_getClass(view); class;
	    class = class_getSuperclass(class))
		if (strstr(class_getName(class), "NSHostingView"))
			return view;
	children = (CFArrayRef)object(view, "subviews");
	for (i = 0; children && i < CFArrayGetCount(children); i++) {
		found = hosting((id)CFArrayGetValueAtIndex(children, i));
		if (found)
			return found;
	}
	return nil;
}

static void
fronted(id self, SEL selector)
{
	CFArrayRef windows;
	CFIndex i;
	id candidate, item;
	Ivar windowfield, cgsfield;
	void *pool;

	if (statehost || statephase ||
	    object_getClass(self) != objc_getClass("NSPanel") ||
	    !(stateview = hosting(object(self, "contentView")))) {
		((void (*)(id, SEL))frontpanel)(self, selector);
		return;
	}
	CHECK(mak4_status_contract());
	hash("_termWindowIfOwner", 0x10c,
	    "013562d2e3c61db3f58413a03c52f60b3"
	    "d71bd5057fe93a78fb00ed74a192b22");
	hash("_commonAwake", 0x6f8,
	    "9224ec5d8248fc3513fd2a2a42ca0ae4"
	    "673605b072b88f90bbd67385ccbf51c0");
	windows = (CFArrayRef)object(object((id)objc_getClass("NSApplication"),
	    "sharedApplication"), "windows");
	for (i = 0; i < CFArrayGetCount(windows); i++) {
		candidate = (id)CFArrayGetValueAtIndex(windows, i);
		if (!class_getInstanceMethod(object_getClass(candidate),
		    sel_registerName("statusItem")))
			continue;
		item = object(candidate, "statusItem");
		if (object(item, "view") == stateview) {
			stateitem = object(item, "retain");
			statewindow = object(candidate, "retain");
			break;
		}
	}
	CHECK(stateitem && statewindow);
	statehost = object(self, "retain");
	stateview = object(stateview, "retain");
	stateparent = object(object(stateview, "superview"), "retain");
	stateconstraints = object(object(stateparent, "constraints"), "copy");
	fittingmethod = class_getInstanceMethod(object_getClass(stateview),
	    sel_registerName("fittingSize"));
	CHECK(fittingmethod);
	fitting = method_getImplementation(fittingmethod);
	initialsize = ((CGSize (*)(id, SEL))fitting)(stateview,
	    sel_registerName("fittingSize"));
	objc_autoreleasePoolPop(fixturepool);
	fixturepool = NULL;
	wake = method_setImplementation(method("NSStatusItem",
	    "_wakeStatusItem", "v16@0:8"), (IMP)gatewake);
	metrics = method_setImplementation(method("NSStatusItem",
	    "_updateItemForMetrics:", "v24@0:8@16"), (IMP)gatemetrics);
	replicas = method_setImplementation(method("NSStatusItem",
	    "_updateReplicants", "v16@0:8"), (IMP)gatereplicas);
	awake = method_setImplementation(method("NSWindow", "_commonAwake",
	    "v16@0:8"), (IMP)gateawake);
	pauseditem = stateitem;
	pausedwindow = statewindow;
	windowfield = class_getInstanceVariable(objc_getClass("NSStatusItem"),
	    "_fWindow");
	cgsfield = class_getInstanceVariable(objc_getClass("NSStatusItem"),
	    "_cgsItem");
	pool = objc_autoreleasePoolPush();
	((void (*)(id, SEL, signed char))objc_msgSend)(
	    object_getIvar(stateitem, cgsfield),
	    sel_registerName("setInstalled:"), 0);
	perform(stateitem, "_removeAllReplicants");
	perform(stateview, "removeFromSuperview");
	object_setIvarWithStrongDefault(stateitem, windowfield, nil);
	object_setIvarWithStrongDefault(stateitem, cgsfield, nil);
	perform(statewindow, "close");
	perform(statewindow, "_termWindowIfOwner");
	perform(statehost, "_termWindowIfOwner");
	objc_autoreleasePoolPop(pool);
	for (i = 0; i < 20 && statuswindows(); i++)
		CFRunLoopRunInMode(kCFRunLoopDefaultMode, .01, 0);
	CHECK(!statuswindows() && !object(stateview, "window"));
	if (statemode == 2)
		((void (*)(id, SEL, id))objc_msgSend)(
		    object(statewindow, "contentView"),
		    sel_registerName("addSubview:"), stateview);
	CHECK(pixels(stateview));
	initialhash = pixelhash;
	statephase = 1;
	statestart = CFAbsoluteTimeGetCurrent();
	statetimer = CFRunLoopTimerCreate(NULL, statestart + .005,
	    .005, 0, 0, statepoll, NULL);
	CHECK(statetimer);
	CFRunLoopAddTimer(CFRunLoopGetMain(), statetimer,
	    kCFRunLoopCommonModes);
	fputs("SwiftUI state mutation starts without native windows.\n",
	    report);
	fflush(report);
}

static void
removed(id self, SEL selector, id item)
{
	id view;
	Class class;

	if (statemode) {
		if (item != stateitem) {
			((void (*)(id, SEL, id))removeitem)(self, selector,
			    item);
			return;
		}
		fprintf(report, "statePhase=%d polls=%u finalWidth=%.3f "
		    "initialWidth=%.3f\n", statephase, fitcalls,
		    ((CGSize (*)(id, SEL))fitting)(stateview,
		        sel_registerName("fittingSize")).width,
		    initialsize.width);
		CHECK(statephase == 2);
		fputs("PASS: SwiftUI state updates without server windows "
		    "and native restoration.\n",
		    report);
		fflush(report);
		method_setImplementation(method("NSStatusItem",
		    "_wakeStatusItem", "v16@0:8"), wake);
		method_setImplementation(method("NSStatusItem",
		    "_updateItemForMetrics:", "v24@0:8@16"), metrics);
		method_setImplementation(method("NSStatusItem",
		    "_updateReplicants", "v16@0:8"), replicas);
		method_setImplementation(method("NSWindow", "_commonAwake",
		    "v16@0:8"), awake);
		method_setImplementation(method("NSPanel",
		    "orderFrontRegardless", "v16@0:8"), frontpanel);
		((void (*)(id, SEL, id))removeitem)(self, selector, item);
		perform(stateconstraints, "release");
		perform(stateparent, "release");
		perform(stateview, "release");
		perform(statehost, "release");
		perform(statewindow, "release");
		perform(stateitem, "release");
		return;
	}

	view = object(item, "view");
	for (class = object_getClass(view); class && !tested;
	    class = class_getSuperclass(class)) {
		if (!strstr(class_getName(class), "NSHostingView"))
			continue;
		tested = 1;
		if (fixturepool) {
			objc_autoreleasePoolPop(fixturepool);
			fixturepool = NULL;
		}
		experiment(item);
	}
	((void (*)(id, SEL, id))removeitem)(self, selector, item);
}

static void
launched(id self, SEL selector)
{
	((void (*)(id, SEL))finishlaunch)(self, selector);
	/* The synchronous fixture does not drain app event pools. */
	fixturepool = objc_autoreleasePoolPush();
}

static void
closed(id self, SEL selector)
{
	((void (*)(id, SEL))closepanel)(self, selector);
	/* The fixture has finished using its retained rehosting panel. */
	CHECK(mak4_status_contract());
	hash("_termWindowIfOwner", 0x10c,
	    "013562d2e3c61db3f58413a03c52f60b3"
	    "d71bd5057fe93a78fb00ed74a192b22");
	perform(self, "_termWindowIfOwner");
}

__attribute__((constructor)) static void
start(void)
{
	Method method;

	if (!(report = fopen(MAK4_SWIFT_STATUS_OUTPUT, "w")))
		return;
	method = class_getInstanceMethod(objc_getClass("NSStatusBar"),
	    sel_registerName("removeStatusItem:"));
	if (!method || strcmp(method_getTypeEncoding(method), "v24@0:8@16"))
		return;
	removeitem = method_setImplementation(method, (IMP)removed);
	method = class_getInstanceMethod(objc_getClass("NSApplication"),
	    sel_registerName("finishLaunching"));
	if (!method || strcmp(method_getTypeEncoding(method), "v16@0:8"))
		return;
	finishlaunch = method_setImplementation(method, (IMP)launched);
	method = class_getInstanceMethod(objc_getClass("NSPanel"),
	    sel_registerName("close"));
	if (!method || strcmp(method_getTypeEncoding(method), "v16@0:8"))
		return;
	closepanel = method_getImplementation(method);
	class_replaceMethod(objc_getClass("NSPanel"),
	    sel_registerName("close"), (IMP)closed, "v16@0:8");
	statemode = getenv("MAK4_SWIFT_STATUS_STATE") &&
	    *getenv("MAK4_SWIFT_STATUS_STATE");
	if (statemode &&
	    !strcmp(getenv("MAK4_SWIFT_STATUS_STATE"), "attached"))
		statemode = 2;
	if (statemode) {
		method = class_getInstanceMethod(objc_getClass("NSPanel"),
		    sel_registerName("orderFrontRegardless"));
		CHECK(method);
		frontpanel = method_getImplementation(method);
		class_replaceMethod(objc_getClass("NSPanel"),
		    sel_registerName("orderFrontRegardless"), (IMP)fronted,
		    method_getTypeEncoding(method));
	}
}
#endif
