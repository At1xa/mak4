#ifndef MAK4_TRAY_ART_H
#define MAK4_TRAY_ART_H

/* Requires CoreGraphics/CoreGraphics.h. */

#ifdef __cplusplus
extern "C" {
#endif
/* Artwork root holding NAME/22.png and NAME/44.png; drops cached images. */
void tray_art_root(const char *dir);
/* The named Oxygen tray icon, cached; NULL when missing. Not retained. */
CGImageRef tray_art(const char *name, int retina, int active);
/* Kirigami Icon.active on premultiplied RGBA pixels. */
void tray_art_highlight(unsigned char *rgba, size_t count, double amount);
#ifdef __cplusplus
}
#endif
#endif
