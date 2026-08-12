/*
 * System applets the panel draws itself from system state, as Plasma's
 * applets draw from theirs. Their owner (Control Center) only opens its
 * module on a press.
 */
#include <CoreGraphics/CoreGraphics.h>
#include <stddef.h>
#include <string.h>

#include "tray-applets.h"
#include "tray-art.h"
#include "tray-battery.h"
#include "tray-playing.h"
#include "tray-sound.h"

enum {
	BATTERY,
	PLAYING,
	SOUND
};

typedef struct {
	const char *name;
	char icon[32];
	char label[16];
} Applet;

static Applet *find(const char *name);
static void set(Applet *a, const char *icon, const char *label);
static void batterychanged(const char *icon, const char *label,
    void *context);
static void playingchanged(const char *icon, void *context);
static void soundchanged(const char *icon, void *context);

static Applet applets[] = {
	[BATTERY] = { "battery", "", "" },
	[PLAYING] = { "nowplaying", "", "" },
	[SOUND] = { "sound", "", "" }
};
static void (*notify)(void *);
static void *notifycontext;

static Applet *
find(const char *name)
{
	size_t i;

	for (i = 0; name && i < sizeof(applets) / sizeof(applets[0]); i++)
		if (!strcmp(name, applets[i].name))
			return &applets[i];
	return NULL;
}

static void
set(Applet *a, const char *icon, const char *label)
{
	if (!strcmp(icon, a->icon) && !strcmp(label, a->label))
		return;
	strlcpy(a->icon, icon, sizeof(a->icon));
	strlcpy(a->label, label, sizeof(a->label));
	if (notify)
		notify(notifycontext);
}

static void
batterychanged(const char *icon, const char *label, void *context)
{
	(void)context;
	set(&applets[BATTERY], icon, label);
}

static void
playingchanged(const char *icon, void *context)
{
	(void)context;
	set(&applets[PLAYING], icon, "");
}

static void
soundchanged(const char *icon, void *context)
{
	(void)context;
	set(&applets[SOUND], icon, "");
}

int
tray_applets_known(const char *applet)
{
	return find(applet) != NULL;
}

const char *
tray_applets_icon(const char *applet)
{
	Applet *a;

	return (a = find(applet)) ? a->icon : "";
}

void
tray_applets_watch(const char *artdir, void (*changed)(void *),
    void *context)
{
	Applet *a;

	tray_art_root(artdir);
	notify = changed;
	notifycontext = context;
	a = &applets[BATTERY];
	tray_battery_read(a->icon, sizeof(a->icon), a->label,
	    sizeof(a->label));
	tray_battery_start(batterychanged, NULL);
	tray_playing_start(playingchanged, NULL);
	tray_sound_start(soundchanged, NULL);
}

void
tray_applets_unwatch(void)
{
	tray_battery_stop();
	tray_playing_stop();
	tray_sound_stop();
	notify = NULL;
}

CGImageRef
tray_applets_create_image(const char *applet, double width, double height,
    double scale, int hovered, CGColorRef color)
{
	Applet *a;

	if (!(a = find(applet)) || !*a->icon)
		return NULL;
	return tray_art_create_cell(width, height, scale,
	    tray_art(a->icon, scale > 1, hovered), a->label, color);
}
