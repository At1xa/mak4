#include <dlfcn.h>
#include <mach-o/loader.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <ptrauth.h>
#include <stdint.h>
#include <string.h>

#include "status-resize.h"

static Method resize_method;
static IMP resize_original;
static unsigned resize_users;

static const void *
resize_key(void)
{
	return sel_registerName("mak4WindowlessStatusResize");
}

static void
resize_view(id item, SEL selector, id notification)
{
	id view;
	IMP original = resize_original;

	view = objc_getAssociatedObject(item, resize_key());
	if (view) {
		((void (*)(id, SEL, BOOL))objc_msgSend)(view,
		    sel_registerName("setNeedsDisplay:"), (BOOL)1);
		return;
	}
	((void (*)(id, SEL, id))original)(item, selector, notification);
}

int
mak4_status_resize_admit(Method method)
{
	static const unsigned char expected[] = {
		0x22, 0x2b, 0xb8, 0x87, 0x2e, 0x44, 0x3d, 0x95,
		0xbe, 0xd5, 0x81, 0xf8, 0xc8, 0x0d, 0x88, 0x05
	};
	static const uint32_t words[] = {
		0xd503237f, 0xa9bc5ff8, 0xa90157f6, 0xa9024ff4
	};
	IMP implementation;
	const void *address;
	Dl_info info;
	const struct mach_header_64 *header;
	const struct load_command *command;
	const struct uuid_command *uuid = NULL;
	uint32_t i;

	if (!method || method_getName(method) !=
	    sel_registerName("windowDidResize:") ||
	    strcmp(method_getTypeEncoding(method), "v24@0:8@16"))
		return 0;
	implementation = method_getImplementation(method);
	if (method == resize_method && implementation == (IMP)resize_view)
		implementation = resize_original;
	address = ptrauth_strip((void *)implementation,
	    ptrauth_key_function_pointer);
	if (!dladdr(address, &info) || (uintptr_t)address -
	    (uintptr_t)info.dli_fbase != 0x350540)
		return 0;
	header = info.dli_fbase;
	if (!header || header->magic != MH_MAGIC_64)
		return 0;
	command = (const struct load_command *)(header + 1);
	for (i = 0; i < header->ncmds; i++) {
		if (command->cmd == LC_UUID)
			uuid = (const struct uuid_command *)command;
		command = (const struct load_command *)
		    ((const char *)command + command->cmdsize);
	}
	return uuid && !memcmp(uuid->uuid, expected, sizeof(expected)) &&
	    !memcmp(address, words, sizeof(words));
}

int
mak4_status_resize_bind(Method method, id item, id view)
{
	IMP current;

	if (!method || !item || !view || method_getName(method) !=
	    sel_registerName("windowDidResize:") ||
	    strcmp(method_getTypeEncoding(method), "v24@0:8@16"))
		return 0;
	if (objc_getAssociatedObject(item, resize_key()))
		return 0;
	if (resize_method && resize_method != method)
		return 0;
	current = method_getImplementation(method);
	if (!resize_users) {
		if (resize_method && current != resize_original)
			return 0;
		resize_method = method;
		resize_original = current;
		method_setImplementation(method, (IMP)resize_view);
	} else if (current != (IMP)resize_view) {
		return 0;
	}
	objc_setAssociatedObject(item, resize_key(), view,
	    OBJC_ASSOCIATION_RETAIN_NONATOMIC);
	resize_users++;
	return 1;
}

void
mak4_status_resize_unbind(id item)
{
	if (item) {
		if (!objc_getAssociatedObject(item, resize_key()))
			return;
		objc_setAssociatedObject(item, resize_key(), nil,
		    OBJC_ASSOCIATION_RETAIN_NONATOMIC);
	}
	if (resize_users)
		resize_users--;
	if (!resize_users && resize_method &&
	    method_getImplementation(resize_method) == (IMP)resize_view)
		method_setImplementation(resize_method, resize_original);
}
