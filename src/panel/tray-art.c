/*
 * Oxygen tray artwork as the panel draws it: 22 and 44 px PNGs per icon, and
 * the brightened Icon.active variant of Kirigami's icon shader
 * (primitives/shaders/icon.frag, highlight_amount 0.7), which works on
 * premultiplied components and keeps alpha.
 */
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "tray-art.h"

#define ARTMAX 96

struct Art {
	char name[64];
	int retina, active;
	CGImageRef image;
};

static CGImageRef load(const char *name, int size);
static CGImageRef brighten(CGImageRef source);

static char root[PATH_MAX];
static struct Art cache[ARTMAX];
static int cached;

void
tray_art_root(const char *dir)
{
	int i;

	for (i = 0; i < cached; i++)
		CGImageRelease(cache[i].image);
	cached = 0;
	snprintf(root, sizeof(root), "%s", dir);
}

static CGImageRef
load(const char *name, int size)
{
	char path[PATH_MAX];
	CFURLRef url;
	CGImageSourceRef source;
	CGImageRef image = NULL;

	if (snprintf(path, sizeof(path), "%s/%s/%d.png", root, name, size) >=
	    (int)sizeof(path))
		return NULL;
	url = CFURLCreateFromFileSystemRepresentation(NULL,
	    (const UInt8 *)path, (CFIndex)strlen(path), 0);
	if (!url)
		return NULL;
	if ((source = CGImageSourceCreateWithURL(url, NULL))) {
		image = CGImageSourceCreateImageAtIndex(source, 0, NULL);
		CFRelease(source);
	}
	CFRelease(url);
	return image;
}

void
tray_art_highlight(unsigned char *rgba, size_t count, double amount)
{
	double alpha, value;
	size_t i;
	int c;

	for (i = 0; i < count; i++, rgba += 4) {
		if (!rgba[3])
			continue;
		alpha = rgba[3] / 255.0;
		for (c = 0; c < 3; c++) {
			value = pow(rgba[c] / 255.0,
			    1 / (2 * fmax(0.25, amount * alpha) + 0.5));
			rgba[c] = (unsigned char)lround(fmin(1, value) * 255);
		}
	}
}

static CGImageRef
brighten(CGImageRef source)
{
	size_t width, height;
	CGColorSpaceRef space;
	CGContextRef context;
	CGImageRef image;

	width = CGImageGetWidth(source);
	height = CGImageGetHeight(source);
	space = CGColorSpaceCreateDeviceRGB();
	context = CGBitmapContextCreate(NULL, width, height, 8, width * 4,
	    space, kCGImageAlphaPremultipliedLast);
	CGColorSpaceRelease(space);
	if (!context)
		return NULL;
	CGContextDrawImage(context, CGRectMake(0, 0, width, height), source);
	tray_art_highlight(CGBitmapContextGetData(context), width * height,
	    0.7);
	image = CGBitmapContextCreateImage(context);
	CGContextRelease(context);
	return image;
}

CGImageRef
tray_art(const char *name, int retina, int active)
{
	CGImageRef image, plain;
	int i;

	for (i = 0; i < cached; i++)
		if (cache[i].retina == retina && cache[i].active == active &&
		    !strcmp(cache[i].name, name))
			return cache[i].image;
	if (strlen(name) >= sizeof(cache[0].name) || cached == ARTMAX)
		return NULL;
	if (active) {
		if (!(plain = tray_art(name, retina, 0)))
			return NULL;
		image = brighten(plain);
	} else if (!(image = load(name, retina ? 44 : 22))) {
		image = load(name, retina ? 22 : 44);
	}
	if (!image)
		return NULL;
	snprintf(cache[cached].name, sizeof(cache[cached].name), "%s", name);
	cache[cached].retina = retina;
	cache[cached].active = active;
	cache[cached].image = image;
	return cache[cached++].image;
}
