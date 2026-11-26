#import <AppKit/AppKit.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <stdio.h>

#include "status-slot.h"

static Class slotclass;
static unsigned long live;
static Ivar buttonivar, contentivar;

static BOOL
opaque(__unsafe_unretained id self, SEL selector)
{
	(void)self;
	(void)selector;
	return NO;
}

static NSView *
hit(__unsafe_unretained NSView *self, SEL selector, NSPoint point)
{
	NSButton *button;
	NSView *content, *view;
	NSPoint local;
	struct objc_super super = {self, NSView.class};

	local = [self convertPoint:point fromView:self.superview];
	button = object_getIvar(self, buttonivar);
	/* The native button's root can be shorter than the full panel slot. */
	if (button && !button.hidden && NSPointInRect(local, self.bounds))
		return button;
	content = object_getIvar(self, contentivar);
	/* Retired native custom roots can have a zero-height frame. */
	if (!button && content.window == self.window && content != self &&
	    NSPointInRect(local, self.bounds)) {
		view = [content hitTest:[content.superview convertPoint:point
		    fromView:self.superview]];
		if (view)
			return view;
	}
	return ((NSView *(*)(struct objc_super *, SEL, NSPoint))
	    objc_msgSendSuper)(&super, selector, point);
}

static void
destroy(__unsafe_unretained id self, SEL selector)
{
	struct objc_super super = {self, NSView.class};

	object_setIvar(self, buttonivar, nil);
	object_setIvar(self, contentivar, nil);
	live--;
	((void (*)(struct objc_super *, SEL))objc_msgSendSuper)(&super,
	    selector);
}

static int
add(Class type, const char *name, IMP implementation)
{
	SEL selector;
	Method method;

	selector = sel_registerName(name);
	method = class_getInstanceMethod(NSView.class, selector);
	return method && class_addMethod(type, selector, implementation,
	    method_getTypeEncoding(method));
}

static Class
createclass(void)
{
	Class type;
	char name[96];
	unsigned int suffix = 0;
	uint8_t alignment;
	/* Both local ivars are weak: skip zero pointers, scan two. */
	const uint8_t weak[] = {0x02, 0};

	do {
		snprintf(name, sizeof(name), "MAK4StatusSlot_%p_%u",
		    (void *)&slotclass, suffix++);
	} while (objc_lookUpClass(name));
	type = objc_allocateClassPair(NSView.class, name, 0);
	if (!type)
		return Nil;
	for (alignment = 0; ((size_t)1 << alignment) < sizeof(id); alignment++)
		;
	if (!class_addIvar(type, "button", sizeof(id), alignment, @encode(id)) ||
	    !class_addIvar(type, "content", sizeof(id), alignment, @encode(id)) ||
	    !add(type, "isOpaque", (IMP)opaque) ||
	    !add(type, "hitTest:", (IMP)hit) ||
	    !add(type, "dealloc", (IMP)destroy)) {
		objc_disposeClassPair(type);
		return Nil;
	}
	class_setWeakIvarLayout(type, weak);
	objc_registerClassPair(type);
	buttonivar = class_getInstanceVariable(type, "button");
	contentivar = class_getInstanceVariable(type, "content");
	return type;
}

NSView *
mak4_status_slot_create(NSRect frame, NSButton *button, NSView *content)
{
	NSView *view;

	if (!slotclass && !(slotclass = createclass()))
		return nil;
	view = [slotclass alloc];
	if (!view)
		return nil;
	live++;
	view = [view initWithFrame:frame];
	object_setIvar(view, buttonivar, button);
	object_setIvar(view, contentivar, content);
	return view;
}

int
mak4_status_slot_clear(void)
{
	if (live)
		return 0;
	if (slotclass)
		objc_disposeClassPair(slotclass);
	slotclass = Nil;
	buttonivar = contentivar = NULL;
	return 1;
}
