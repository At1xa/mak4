/* Temporary display-mode round trip with application frame restoration. */
#include <ApplicationServices/ApplicationServices.h>
#include <errno.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "display-window-state.h"

extern char **environ;
static volatile sig_atomic_t interrupted;

static CGDirectDisplayID display;
static CGDisplayModeRef original;

static int
apply(CGDisplayModeRef mode)
{
	CGDisplayConfigRef config;

	if (CGBeginDisplayConfiguration(&config))
		return -1;
	if (CGConfigureDisplayWithDisplayMode(config, display, mode, NULL)) {
		CGCancelDisplayConfiguration(config);
		return -1;
	}
	return CGCompleteDisplayConfiguration(config, kCGConfigureForSession) ?
	    -1 : 0;
}

static void
stop(int sig)
{
	interrupted = sig;
}

static void
settle(double seconds, int cancellable)
{
	struct timespec delay;

	if (cancellable && interrupted)
		return;
	delay.tv_sec = (time_t)seconds;
	delay.tv_nsec = (long)((seconds - delay.tv_sec) * 1000000000);
	while (nanosleep(&delay, &delay) < 0 && errno == EINTR)
		if (cancellable && interrupted)
			break;
}

/* Nearest usable mode with a different point width. */
static CGDisplayModeRef
other(void)
{
	CFDictionaryRef options;
	CFArrayRef modes;
	CGDisplayModeRef best = NULL, mode;
	const void *keys[] = {kCGDisplayShowDuplicateLowResolutionModes};
	const void *values[] = {kCFBooleanTrue};
	size_t width = CGDisplayModeGetWidth(original), d, bestd = 0;
	CFIndex i;

	options = CFDictionaryCreate(NULL, keys, values, 1,
	    &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
	modes = CGDisplayCopyAllDisplayModes(display, options);
	CFRelease(options);
	if (!modes)
		return NULL;
	for (i = 0; i < CFArrayGetCount(modes); i++) {
		mode = (CGDisplayModeRef)CFArrayGetValueAtIndex(modes, i);
		if (!CGDisplayModeIsUsableForDesktopGUI(mode) ||
		    CGDisplayModeGetWidth(mode) == width ||
		    CGDisplayModeGetRefreshRate(mode) !=
		    CGDisplayModeGetRefreshRate(original))
			continue;
		d = CGDisplayModeGetWidth(mode) > width ?
		    CGDisplayModeGetWidth(mode) - width :
		    width - CGDisplayModeGetWidth(mode);
		if (!best || d < bestd) {
			best = mode;
			bestd = d;
		}
	}
	if (best)
		CGDisplayModeRetain(best);
	CFRelease(modes);
	return best;
}

int
main(int argc, char **argv)
{
	struct display_windows *windows;
	struct sigaction action = {0};
	CGDisplayModeRef mode, current;
	posix_spawnattr_t attributes;
	sigset_t defaults;
	char *end;
	unsigned long delay;
	pid_t pid, waited;
	int status = 1, code, attempt;

	if (argc == 2 && !strcmp(argv[1], "--check")) {
		windows = display_windows_save();
		if (!windows)
			return 1;
		display_windows_free(windows);
		return 0;
	}
	if (argc < 3) {
		fputs("usage: display-mode-probe SECONDS COMMAND [ARG...]\n"
		    "       display-mode-probe --check\n", stderr);
		return 2;
	}
	errno = 0;
	delay = strtoul(argv[1], &end, 10);
	if (errno || !*argv[1] || *end || delay > 30) {
		fputs("display-mode-probe: delay must be 0..30 seconds\n",
		    stderr);
		return 2;
	}
	display = CGMainDisplayID();
	original = CGDisplayCopyDisplayMode(display);
	if (!original || !(mode = other())) {
		if (original)
			CFRelease(original);
		fputs("display-mode-probe: no other usable mode\n", stderr);
		return 1;
	}
	action.sa_handler = stop;
	sigemptyset(&action.sa_mask);
	sigaction(SIGINT, &action, NULL);
	sigaction(SIGTERM, &action, NULL);
	sigaction(SIGHUP, &action, NULL);
	windows = display_windows_save();
	if (!windows) {
		CFRelease(mode);
		CFRelease(original);
		return 1;
	}
	printf("mode %zux%zu -> %zux%zu\n", CGDisplayModeGetWidth(original),
	    CGDisplayModeGetHeight(original), CGDisplayModeGetWidth(mode),
	    CGDisplayModeGetHeight(mode));
	fflush(stdout);
	if (interrupted)
		goto cleanup;
	if (apply(mode)) {
		fputs("display-mode-probe: mode change failed\n", stderr);
		goto restore;
	}
	settle((double)delay, 1);
	if (interrupted)
		goto restore;
	posix_spawnattr_init(&attributes);
	sigemptyset(&defaults);
	sigaddset(&defaults, SIGINT);
	sigaddset(&defaults, SIGTERM);
	sigaddset(&defaults, SIGHUP);
	posix_spawnattr_setsigdefault(&attributes, &defaults);
	posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETSIGDEF);
	code = posix_spawnp(&pid, argv[2], NULL, &attributes, argv + 2,
	    environ);
	posix_spawnattr_destroy(&attributes);
	if (code) {
		fprintf(stderr, "display-mode-probe: spawn: %s\n",
		    strerror(code));
		goto restore;
	}
	for (;;) {
		waited = waitpid(pid, &code, WNOHANG);
		if (waited < 0 && errno == EINTR)
			continue;
		if (waited != 0)
			break;
		if (interrupted) {
			kill(pid, SIGTERM);
			for (attempt = 0; attempt < 30; attempt++) {
				if (waitpid(pid, &code, WNOHANG) != 0)
					break;
				usleep(100000);
			}
			if (attempt == 30) {
				kill(pid, SIGKILL);
				while (waitpid(pid, &code, 0) < 0 &&
				    errno == EINTR)
					;
			}
			goto restore;
		}
		settle(0.1, 1);
	}
	if (waited == pid)
		status = WIFEXITED(code) ? WEXITSTATUS(code) : 1;
restore:
	if (apply(original)) {
		fputs("display-mode-probe: mode restore failed\n", stderr);
		status = 1;
	}
	/* Restoration must run even when a signal interrupted the command. */
	settle(0.5, 0);
	current = CGDisplayCopyDisplayMode(display);
	if (!current || CGDisplayModeGetIODisplayModeID(current) !=
	    CGDisplayModeGetIODisplayModeID(original)) {
		fputs("display-mode-probe: mode verification failed\n",
		    stderr);
		status = 1;
	} else {
		printf("mode restored %zux%zu\n",
		    CGDisplayModeGetWidth(current),
		    CGDisplayModeGetHeight(current));
	}
	if (current)
		CFRelease(current);
	if (!display_windows_restore(windows))
		status = 1;
cleanup:
	display_windows_free(windows);
	CFRelease(mode);
	CFRelease(original);
	return interrupted ? 128 + interrupted : status;
}
