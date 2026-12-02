#ifndef MAK4_PANEL_OVERVIEW_UNDERLAY_H
#define MAK4_PANEL_OVERVIEW_UNDERLAY_H

#import <AppKit/AppKit.h>

/* KDE Overview background model (kwin/src/plugins/overview/Main.qml:296-322):
 * blurs the desktop wallpaper (FastBlur radius: 64) beneath a 70% opacity
 * underlay tinted with the active theme's background color. */
@interface MAK4OverviewUnderlay : NSObject
- (void)setActive:(BOOL)active color:(NSColor *)backgroundColor;
- (void)stop;
@end

#endif
