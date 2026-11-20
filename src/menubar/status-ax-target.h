#ifndef MAK4_STATUS_AX_TARGET_H
#define MAK4_STATUS_AX_TARGET_H

/* Public own-process accessibility objects; main thread only. */
void *mak4_status_ax_target(void *root);
int mak4_status_ax_enabled(void *value);

#endif
