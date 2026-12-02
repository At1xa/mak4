#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <dispatch/dispatch.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <stdbool.h>
#include <string.h>

#include "../inject/calls.h"
#include "../objc.h"
#include "overview-blur.h"

static Method blur_method;
static IMP orig_set_blurred;
static Ivar container_ivar, layer_ivar;
static double tint_r = 0.16, tint_g = 0.18, tint_b = 0.20;

static id
wallpaper_layer(id window)
{
	id container, layer;
	if (!window || !container_ivar || !layer_ivar)
		return nil;
	container = object_getIvar(window, container_ivar);
	if (!container)
		return nil;
	layer = object_getIvar(container, layer_ivar);
	if (!layer || !MSG1(bool, layer, "isKindOfClass:", id, CLS("CALayer")))
		return nil;
	return layer;
}

static void
remove_underlay(id layer)
{
	id subs = MSG(id, layer, "sublayers");
	unsigned long i, n = subs ? MSG(unsigned long, subs, "count") : 0;
	for (i = n; i > 0; --i) {
		id sub = MSG1(id, subs, "objectAtIndex:", unsigned long, i - 1);
		id name = MSG(id, sub, "name");
		char buf[64];
		if (name && CFGetTypeID((CFTypeRef)name) == CFStringGetTypeID() &&
		    CFStringGetCString((CFStringRef)name, buf, sizeof(buf), kCFStringEncodingUTF8) &&
		    strcmp(buf, "mak4-overview-underlay") == 0) {
			MSG(void, sub, "removeFromSuperlayer");
		}
	}
}

static void
apply_kde_overview(id layer, bool blurred)
{
	MSG(void, CLS("CATransaction"), "begin");
	MSG1(void, CLS("CATransaction"), "setDisableActions:", bool, true);
	remove_underlay(layer);
	if (blurred) {
		id filter = MSG1(id, CLS("CAFilter"), "filterWithType:", id, STR("gaussianBlur"));
		if (filter) {
			id radius = MSG1(id, CLS("NSNumber"), "numberWithDouble:", double, 32.0);
			id yes = MSG1(id, CLS("NSNumber"), "numberWithBool:", bool, true);
			id arr;
			MSG2(void, filter, "setValue:forKey:", id, radius, id, STR("inputRadius"));
			MSG2(void, filter, "setValue:forKey:", id, yes, id, STR("inputNormalizeEdges"));
			arr = MSG1(id, CLS("NSArray"), "arrayWithObject:", id, filter);
			MSG1(void, layer, "setFilters:", id, arr);
		}
		{
			id underlay = MSG(id, CLS("CALayer"), "layer");
			CGRect bounds = MSG(CGRect, layer, "bounds");
			CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
			CGFloat comps[4] = { tint_r, tint_g, tint_b, 1.0 };
			CGColorRef color = cs ? CGColorCreate(cs, comps) : NULL;
			if (cs)
				CGColorSpaceRelease(cs);
			MSG1(void, underlay, "setName:", id, STR("mak4-overview-underlay"));
			MSG1(void, underlay, "setFrame:", CGRect, bounds);
			MSG1(void, underlay, "setOpacity:", float, 0.7f);
			if (color) {
				MSG1(void, underlay, "setBackgroundColor:", CGColorRef, color);
				CGColorRelease(color);
			}
			MSG1(void, layer, "addSublayer:", id, underlay);
		}
	} else {
		MSG1(void, layer, "setFilters:", id, nil);
	}
	MSG(void, CLS("CATransaction"), "commit");
}

static void
hook_set_blurred(id self, SEL cmd, bool blurred)
{
	id layer;
	dispatch_group_enter(mak4_calls());
	((void (*)(id, SEL, bool))orig_set_blurred)(self, cmd, blurred);
	layer = wallpaper_layer(self);
	if (layer)
		apply_kde_overview(layer, blurred);
	dispatch_group_leave(mak4_calls());
}

int
mak4_overview_blur_install(double r, double g, double b)
{
	Class win_cls, container_cls;
	Method m;

	tint_r = r;
	tint_g = g;
	tint_b = b;
	if (blur_method && method_getImplementation(blur_method) == (IMP)hook_set_blurred)
		return 1;
	win_cls = objc_getClass("_TtC4Dock22DesktopWallpaperWindow");
	if (!win_cls)
		win_cls = objc_getClass("Dock.DesktopWallpaperWindow");
	container_cls = objc_getClass("_TtC4Dock23WallpaperLayerContainer");
	if (!container_cls)
		container_cls = objc_getClass("Dock.WallpaperLayerContainer");
	if (!win_cls || !container_cls)
		return 0;
	container_ivar = class_getInstanceVariable(win_cls, "wallpaperLayerContainer");
	layer_ivar = class_getInstanceVariable(container_cls, "layer");
	m = class_getInstanceMethod(win_cls, sel_registerName("setBlurredForExpose:"));
	if (!container_ivar || !layer_ivar || !m)
		return 0;
	blur_method = m;
	orig_set_blurred = method_setImplementation(m, (IMP)hook_set_blurred);
	return 1;
}

void
mak4_overview_blur_remove(void)
{
	if (blur_method && method_getImplementation(blur_method) == (IMP)hook_set_blurred)
		method_setImplementation(blur_method, orig_set_blurred);
	blur_method = NULL;
	orig_set_blurred = NULL;
}

int
mak4_overview_blur_hooked(void)
{
	return blur_method && method_getImplementation(blur_method) == (IMP)hook_set_blurred;
}
