#ifndef MAK4_STATUS_RESIZE_H
#define MAK4_STATUS_RESIZE_H

#include <objc/runtime.h>

#ifdef __cplusplus
extern "C" {
#endif

int mak4_status_resize_admit(Method method);
/* Bind only a verified windowDidResize: method, on the main thread. */
int mak4_status_resize_bind(Method method, id item, id view);
/* One unbind per successful bind; nil is allowed after item deallocation. */
void mak4_status_resize_unbind(id item);

#ifdef __cplusplus
}
#endif
#endif
