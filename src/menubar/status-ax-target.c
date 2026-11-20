#include <CoreFoundation/CoreFoundation.h>
#include <objc/message.h>
#include <objc/runtime.h>

#include "status-ax-target.h"

static int
responds(id value, const char *name)
{
	return ((signed char (*)(id, SEL, SEL))objc_msgSend)(value,
	    sel_registerName("respondsToSelector:"), sel_registerName(name));
}

static id
object(id value, const char *name)
{
	return ((id (*)(id, SEL))objc_msgSend)(value, sel_registerName(name));
}

int
mak4_status_ax_enabled(void *value)
{
	id item = value;

	if (!item)
		return 0;
	if (((signed char (*)(id, SEL, Class))objc_msgSend)(item,
	    sel_registerName("isKindOfClass:"), objc_getClass("NSView")))
		return !responds(item, "isEnabled") ||
		    ((signed char (*)(id, SEL))objc_msgSend)(item,
		        sel_registerName("isEnabled"));
	if (responds(item, "isEnabled") &&
	    !((signed char (*)(id, SEL))objc_msgSend)(item,
	        sel_registerName("isEnabled")))
		return 0;
	return !responds(item, "isAccessibilityEnabled") ||
	    ((signed char (*)(id, SEL))objc_msgSend)(item,
	        sel_registerName("isAccessibilityEnabled"));
}

static int
actionable(id value)
{
	id role;
	Class class = object_getClass(value);
	SEL press = sel_registerName("accessibilityPerformPress");

	if (responds(value, "action"))
		return object(value, "action") != nil;
	if (!responds(value, "accessibilityPerformPress"))
		return 0;
	if (responds(value, "accessibilityRole")) {
		role = object(value, "accessibilityRole");
		if (((signed char (*)(id, SEL, id))objc_msgSend)(role,
		    sel_registerName("isEqualToString:"),
		    (id)CFSTR("AXButton")))
			return 1;
	}
	return ((signed char (*)(id, SEL, Class))objc_msgSend)(value,
	    sel_registerName("isKindOfClass:"), objc_getClass("NSView")) &&
	    class_getMethodImplementation(class, press) !=
	    class_getMethodImplementation(objc_getClass("NSView"), press);
}

static int
find(id value, unsigned depth, unsigned *budget, id *target)
{
	CFArrayRef children;
	CFIndex i;

	if (!value || !*budget || depth > 16)
		return 0;
	--*budget;
	if (actionable(value)) {
		if (*target && *target != value)
			return 0;
		*target = value;
		return 1;
	}
	if (!responds(value, "accessibilityChildren"))
		return 1;
	children = (CFArrayRef)object(value, "accessibilityChildren");
	for (i = 0; children && i < CFArrayGetCount(children); i++)
		if (!find((id)CFArrayGetValueAtIndex(children, i), depth + 1,
		    budget, target))
			return 0;
	return 1;
}

void *
mak4_status_ax_target(void *root)
{
	id target = nil;
	unsigned budget = 256;

	return find(root, 0, &budget, &target) ? target : nil;
}
