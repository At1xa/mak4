#include <dispatch/dispatch.h>
#include <errno.h>
#include <mach/mach.h>
#include <sandbox.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../src/menubar/status-pixels.h"
#include "../src/menubar/status-transport.h"
#include "../src/menubar/status-offer.h"

extern char **environ;

static struct mak4_status_owner *owner;
static struct mak4_status_host *host;
static IOSurfaceRef surface, current[2];
static pid_t child;
static int inputfd, outputfd;
static unsigned bindings, frames, metadata, recoveries;
static unsigned layoutsent, layoutreceived, hostrecoveries, framerecoveries;
static unsigned hostepoch;
static mach_port_t returnedcontrol;
static int rejected;
static char ownername[128], service[128];
static mach_port_t offeredhost;

static void
require(int value, const char *message)
{
	if (value)
		return;
	fprintf(stderr, "status-transport: %s\n", message);
	if (child > 0 && waitpid(child, NULL, WNOHANG) == 0) {
		kill(child, SIGKILL);
		while (waitpid(child, NULL, 0) < 0 && errno == EINTR)
			;
	}
	exit(1);
}

static void
transfer(int fd, void *bytes, size_t size, int writing)
{
	ssize_t count;

	while (size) {
		if (writing)
			count = write(fd, bytes, size);
		else
			count = read(fd, bytes, size);
		if (count < 0 && errno == EINTR)
			continue;
		require(count > 0, "fixture pipe delivery");
		bytes = (char *)bytes + count;
		size -= count;
	}
}

static void bindowner(void);

static void
command(const char *verb, const char *argument)
{
	int published, index;
	unsigned i, refused = 0;
	kern_return_t result;

	require(mak4_status_owner_receiving(owner), "capability scope");
	if (!strcmp(verb, "block")) {
		usleep(100000);
		return;
	}
	if (!strcmp(verb, "remote-status-layout")) {
		char count[48];

		if (!strcmp(argument, "queue-layout")) {
			++layoutreceived;
			return;
		}
		require(!strcmp(argument, "geometry-retry"), "layout retry");
		snprintf(count, sizeof(count), "geometry/%u", layoutreceived);
		require(mak4_status_owner_message(owner, "tray", count) ==
		    KERN_SUCCESS, "layout recovery acknowledgement");
		return;
	}
	if (!strcmp(verb, "remote-pixels-retry-all")) {
		require(mak4_status_owner_message(owner, "tray",
		    "frame-retry") ==
		    KERN_SUCCESS, "frame retry acknowledgement");
		return;
	}

	if (!strcmp(verb, "pressure")) {
		for (i = 0; i < 32; i++) {
			result = mak4_status_owner_message(owner,
			    "tray", "pressure");
			if (result == MACH_SEND_TIMED_OUT)
				++refused;
			else
				require(result == KERN_SUCCESS, "send");
		}
		require(refused > 0, "full owner-to-host queue");
		return;
	}
	if (!strcmp(verb, "remote-transport-retry")) {
		result = mak4_status_owner_message(owner, "tray", "recovered");
		require(result == KERN_SUCCESS ||
		    result == MACH_SEND_TIMED_OUT,
		    "retry owner publication after queue pressure");
		return;
	}

	if (!strcmp(verb, "rebind")) {
		require(!mak4_status_owner_bind(offeredhost, "invalid.0",
		    ^(const char *a, const char *b){command(a, b);}),
		    "failed handshake does not replace the live session");
		bindowner();
		return;
	}
	if (!strcmp(verb, "finish")) {
		mak4_status_owner_stop(owner);
		owner = NULL;
		dispatch_async(dispatch_get_main_queue(), ^{exit(0);});
		return;
	}
	if (!strcmp(verb, "remote-pixels-retry")) {
		require(!strcmp(argument, "11"), "rejected frame identity");
		CFRelease(current[0]);
		current[0] = NULL;
		command("remote-layout", "[]");
		return;
	}
	index = !strcmp(verb, "remote-layout") ? 0 : 1;
	require(index ? !strcmp(verb, "remote-input") : 1,
	    "real layout/input command verbs");
	require(!strcmp(argument, index ? "77 1 3 4 5 0" : "[]"),
	    "layout/input payload preserved");
	require(mak4_status_owner_publish(owner, 11 + index, surface,
	    &current[index], &published) == KERN_SUCCESS && published,
	    "capability publication after control");
	require(mak4_status_owner_publish(owner, 11 + index, surface,
	    &current[index], &published) == KERN_SUCCESS && !published,
	    "unchanged session frame suppressed");
}

static void
bindowner(void)
{
	struct mak4_status_owner *next;
	mach_port_t offered;
	int result, i;

	transfer(inputfd, &offered, sizeof(offered), 0);
	next = mak4_status_owner_bind(offered, ownername,
	    ^(const char *verb, const char *argument){
		command(verb, argument);
	});
	result = next != NULL;
	if (next) {
		mak4_status_owner_stop(owner);
		owner = next;
		offeredhost = offered;
		for (i = 0; i < 2; i++) {
			if (current[i])
				CFRelease(current[i]);
			current[i] = NULL;
		}
		require(mak4_status_owner_message(owner, "status", "width") ==
		    KERN_SUCCESS, "direct owner width");
		require(mak4_status_owner_message(owner, "tray", "metadata") ==
		    KERN_SUCCESS, "direct owner metadata");
	}
	transfer(outputfd, &result, sizeof(result), 1);
	require(result, "owner capability handshake");
}

static int
runowner(int argc, char **argv)
{
	CGContextRef context;
	mach_port_t reserved;
	unsigned i;
	int ready = 1;

	require(argc == 5, "owner arguments");
	inputfd = atoi(argv[2]);
	outputfd = atoi(argv[3]);
	for (i = 0; i < 512; i++)
		require(mach_port_allocate(mach_task_self(),
		    MACH_PORT_RIGHT_RECEIVE, &reserved) == KERN_SUCCESS,
		    "occupied low port names");
	snprintf(ownername, sizeof(ownername), "org.mak4.fixture.%d",
	    getpid());
	surface = mak4_status_pixels_create(4, 4);
	require(surface != NULL, "owner surface");
	context = mak4_status_pixels_lock(surface);
	require(context != NULL, "owner context");
	CGContextSetRGBFillColor(context, 1, 0, 0, 1);
	CGContextFillRect(context, CGRectMake(0, 0, 4, 4));
	require(mak4_status_pixels_unlock(surface, context), "owner pixels");
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
	require(!sandbox_init("(version 1)(allow default)"
	    "(deny mach-lookup)(deny mach-register)", 0, NULL), "sandbox");
#pragma clang diagnostic pop
	require(mak4_status_pixels_denied(argv[4]), "host lookup denied");
	transfer(outputfd, &ready, sizeof(ready), 1);
	bindowner();
	dispatch_main();
}

static void
offer(void)
{
	dispatch_async(dispatch_get_global_queue(QOS_CLASS_DEFAULT, 0), ^{
		kern_return_t result;

		result = mak4_status_offer(child, service,
		    ^int(mach_port_t port){
			int accepted;

			transfer(outputfd, &port, sizeof(port), 1);
			transfer(inputfd, &accepted, sizeof(accepted), 0);
			return accepted;
		});
		if (result != KERN_SUCCESS)
			fprintf(stderr, "status offer: %s (%d)\n",
			    mach_error_string(result), result);
		require(result == KERN_SUCCESS, "task-inserted offer");
	});
}

static void
rebindwhenready(void)
{
	if (!hostrecoveries || !framerecoveries) {
		dispatch_after(dispatch_time(DISPATCH_TIME_NOW,
		    10 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
			rebindwhenready();
		});
		return;
	}
	require(mak4_status_host_command(host, ownername, "rebind", "") == 1,
	    "rebind after control recovery");
	offer();
}

static void
pressurehost(void)
{
	unsigned i, failed = 0;

	if (!recoveries) {
		dispatch_after(dispatch_time(DISPATCH_TIME_NOW,
		    10 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
			pressurehost();
		});
		return;
	}
	require(mak4_status_host_command(host, ownername, "block", "") == 1,
	    "block receiver");
	for (i = 0; i < 32; i++) {
		if (mak4_status_host_command_pid(host, child,
		    "remote-status-layout", "queue-layout") == 1)
			++layoutsent;
		else
			++failed;
	}
	require(failed > 0, "full host-to-owner queue");
	require(!mak4_status_host_retry(host, child, returnedcontrol, 11),
	    "defer frame rejection");
	rebindwhenready();
}

static void
finish(void)
{
	require(mak4_status_host_command(host, ownername, "finish", "") == 1,
	    "finish fixture owner");
	dispatch_async(dispatch_get_global_queue(QOS_CLASS_DEFAULT, 0), ^{
		int status;
		pid_t waited;

		do {
			waited = waitpid(child, &status, 0);
		} while (waited < 0 && errno == EINTR);
		require(waited == child && WIFEXITED(status) &&
		    !WEXITSTATUS(status), "owner clean exit");
		dispatch_async(dispatch_get_main_queue(), ^{
			require(metadata == 6, "owner metadata stream");
			mach_port_deallocate(mach_task_self(),
			    returnedcontrol);
			returnedcontrol = MACH_PORT_NULL;
			mak4_status_host_forget(host, child);
			require(mak4_status_host_command(host, ownername,
			    "remote-input", "") == -1, "endpoint absent");
			mak4_status_host_stop(host);
			dispatch_after(dispatch_time(DISPATCH_TIME_NOW,
			    50 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
				puts("PASS: status transport, queue recovery "
				    "in both directions and replacement");
				exit(0);
			});
		});
	});
}

static struct mak4_status_host *
starthost(mach_port_t pixels)
{
	unsigned epoch = ++hostepoch;

	return mak4_status_host_start(service, pixels,
	    ^(pid_t pid, const char *name){
		require(epoch == hostepoch, "no stopped host callbacks");
		require(pid == child, "authenticated owner PID");
		snprintf(ownername, sizeof(ownername), "%s", name);
		++bindings;
		require(mak4_status_host_command_pid(host, pid,
		    "remote-layout", "[]") == 1, "direct layout delivery");
		require(mak4_status_host_command(host, name, "remote-input",
		    "77 1 3 4 5 0") == 1, "direct input delivery");
	}, ^(pid_t pid, const char *verb, const char *argument){
		require(epoch == hostepoch, "no stopped host retry");
		require(pid == child, "authenticated metadata owner");
		if (!strcmp(verb, "retry")) {
			require(!strcmp(argument, ownername), "endpoint");
			mak4_status_host_command_pid(host, pid,
			    "remote-status-layout", "geometry-retry");
			return;
		}
		if (!strcmp(verb, "tray") &&
		    !strncmp(argument, "geometry/", 9)) {
			require(strtoul(argument + 9, NULL, 10) == layoutsent,
			    "failed control messages are not replayed");
			++hostrecoveries;
			return;
		}
		if (!strcmp(verb, "tray") &&
		    !strcmp(argument, "frame-retry")) {
			++framerecoveries;
			return;
		}
		if (!strcmp(verb, "tray") && !strcmp(argument, "pressure"))
			return;
		if (!strcmp(verb, "tray") && !strcmp(argument, "recovered")) {
			++recoveries;
			return;
		}
		require((!strcmp(verb, "status") &&
		    !strcmp(argument, "width")) ||
		    (!strcmp(verb, "tray") && !strcmp(argument, "metadata")),
		    "direct owner metadata payload");
		++metadata;
	});
}

int
main(int argc, char **argv)
{
	mach_port_t pixels;
	int tochild[2], fromchild[2], ready;
	char readarg[24], writearg[24];
	char *args[6];
	dispatch_source_t source;
	posix_spawn_file_actions_t actions;

	if (argc > 1 && !strcmp(argv[1], "--owner"))
		return runowner(argc, argv);
	snprintf(service, sizeof(service), "org.mak4.transport.%d", getpid());
	require(pipe(tochild) == 0 && pipe(fromchild) == 0, "fixture pipes");
	snprintf(readarg, sizeof(readarg), "%d", tochild[0]);
	snprintf(writearg, sizeof(writearg), "%d", fromchild[1]);
	args[0] = argv[0];args[1] = "--owner";args[2] = readarg;
	args[3] = writearg;args[4] = service;args[5] = NULL;
	posix_spawn_file_actions_init(&actions);
	posix_spawn_file_actions_addclose(&actions, tochild[1]);
	posix_spawn_file_actions_addclose(&actions, fromchild[0]);
	require(!posix_spawn(&child, argv[0], &actions, NULL, args, environ),
	    "spawn own-process sandbox fixture");
	posix_spawn_file_actions_destroy(&actions);
	close(tochild[0]);close(fromchild[1]);
	inputfd = fromchild[0];outputfd = tochild[1];
	transfer(inputfd, &ready, sizeof(ready), 0);
	require(ready == 1, "sandbox ready");
	require(mach_port_allocate(mach_task_self(), MACH_PORT_RIGHT_RECEIVE,
	    &pixels) == KERN_SUCCESS, "host pixels receiver");
	host = starthost(pixels);
	require(host != NULL, "host capability endpoint");
	source = dispatch_source_create(DISPATCH_SOURCE_TYPE_MACH_RECV, pixels,
	    0, dispatch_get_main_queue());
	require(source != NULL, "pixel event source");
	dispatch_source_set_event_handler(source, ^{
		pid_t pid;
		uint64_t identity;
		IOSurfaceRef frame;
		mach_port_t control;
		kern_return_t result;

		result = mak4_status_receive_pixels(pixels, 0, &pid, &identity,
		    &frame, &control);
		if (result == MACH_RCV_TIMED_OUT)
			return;
		require(result == KERN_SUCCESS && pid == child &&
		    (identity == 11 || identity == 12), "controlled pixels");
		require(mak4_status_host_accepts(host, pid, control),
		    "pixel-carried return capability matches current session");
		if (returnedcontrol)
			mach_port_deallocate(mach_task_self(),
			    returnedcontrol);
		returnedcontrol = control;
		require(mach_port_mod_refs(mach_task_self(), control,
		    MACH_PORT_RIGHT_SEND, 1) == KERN_SUCCESS, "hold control");
		if (!rejected && identity == 11) {
			rejected = 1;
			require(mak4_status_host_retry(host, pid, control,
			    identity), "retry before metadata");
			mach_port_deallocate(mach_task_self(), control);
			CFRelease(frame);
			return;
		}
		mach_port_deallocate(mach_task_self(), control);
		CFRelease(frame);
		++frames;
		if (frames == 2) {
			require(mak4_status_host_command(host, ownername,
			    "pressure", "") == 1, "request queue pressure");
			usleep(100000);
			pressurehost();
		} else if (frames == 4) {
			unsigned i, failed = 0;

			require(mak4_status_host_command(host, ownername,
			    "rebind", "") == 1,
			    "request runtime replacement");
			for (i = 0; i < 32; i++)
				if (!mak4_status_host_command_pid(host, child,
				    "remote-status-layout", "queue-layout"))
					++failed;
			require(failed > 0, "pending retired retry");
			mak4_status_host_stop(host);
			snprintf(service, sizeof(service),
			    "org.mak4.restarted.%d", getpid());
			host = starthost(pixels);
			require(host != NULL, "replacement host");
			offer();
		} else if (frames == 6) {
			require(bindings == 3, "runtime and host replacement");
			finish();
		}
	});
	dispatch_resume(source);
	dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 10 * NSEC_PER_SEC),
	    dispatch_get_main_queue(), ^{require(0, "fixture timeout");});
	offer();
	dispatch_main();
}
