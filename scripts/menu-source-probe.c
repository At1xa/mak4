#include <objc/message.h>
#include <objc/runtime.h>
#include <stdint.h>
#include <string.h>

#include "../src/menubar/appkit-method.h"

static Method method;
static IMP original;
static int forwarding;
static int calls;

static void
sources(id owner, SEL selector, uint32_t *ids, id host)
{
	++calls;
	memset(ids, 0, 4 * sizeof(*ids));
	if (forwarding)
		((void (*)(id, SEL, uint32_t *, id))original)(owner, selector,
		    ids, host);
}

int
mak4_menu_source_probe(int forward)
{
	if (forward == 2)
		return calls;
	if (forward < 0) {
		if (method && method_getImplementation(method) == (IMP)sources)
			method_setImplementation(method, original);
		method = NULL;
		return 0;
	}
	if (method)
		return 0;
	method = mak4_appkit_method(
	    objc_getClass("NSMenuBarPresentationInstance"),
	    "_replicantWindows:forHostingWindow:", "v32@0:8[4I]16@24", 0);
	if (!method)
		return -1;
	forwarding = forward;
	calls = 0;
	original = method_setImplementation(method, (IMP)sources);
	return 0;
}
