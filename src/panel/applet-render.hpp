#pragma once
#import "task-applet.hpp"
#include "../menubar/panel-image.hpp"
#include "../menubar/panel-geometry.hpp"
#include "../dock/frame.hpp"
#include "clock-renderer.hpp"
#include "row-geometry.hpp"
// Offscreen artwork check. No window is ordered front, no app is activated and
// no native UI/service is disabled. The result retains Oxygen's transparency.
inline void renderTaskApplet(NSString *root,NSString *output,int height){
    need(height>=20 && height<=256,"Task render height must be 20..256 points");
    [NSApplication sharedApplication];[NSApp setActivationPolicy:NSApplicationActivationPolicyProhibited];
    MAK4DockItems *model=[MAK4DockItems new];[model refresh];
    NSString *directory=[root stringByAppendingPathComponent:@"assets/oxygen-tasks"];
    MAK4TaskApplet *view=[[MAK4TaskApplet alloc] initWithAssets:directory model:model];
    view.finderIcon=[[NSImage alloc] initWithContentsOfFile:[root stringByAppendingPathComponent:@"assets/oxygen/apps/kde/256.png"]];
    view.items=model.items;
    std::string panel=[root stringByAppendingPathComponent:@"assets/oxygen-panel"].UTF8String,error;double fixed[4];
    need(menuPanel::margins(panel,"top",fixed,error),error);
    kdePanel::Config config;config.thickness=height;
    auto margins=kdePanel::Insets{(int)std::lround(fixed[0]),(int)std::lround(fixed[1]),(int)std::lround(fixed[2]),(int)std::lround(fixed[3])};
    auto measure=kdePanel::layout(config,{0,0,4096,900},0,margins);
    int contentHeight=height-measure.content.top-measure.content.bottom;
    view.frame=NSMakeRect(0,0,1,contentHeight);
    panelClock::Renderer clock;clock.enabled=true;clock.font=[NSFont menuBarFontOfSize:14];clock.foreground=NSColor.whiteColor;
    clock.contentHeight=contentHeight;clock.contentBottom=measure.content.bottom;clock.build();
    const double tasksWidth=view.intrinsicContentSize.width;
    auto intrinsic=panelRow::layout(8192,{0,tasksWidth,0,clock.content.width});
    int width=(int)std::ceil(intrinsic.required)+measure.content.left+measure.content.right;
    need(width>0 && width<=8192,"Task snapshot is too wide");
    auto geometry=kdePanel::layout(config,{0,0,width,900},0,margins);
    const int scale=2;
    oxygenPanel::Owned<CGImageRef,CGImageRelease> frame(menuPanel::image(panel,"top",geometry.borders,width,height,scale,error));need(frame,error);
    oxygenPanel::Owned<CGContextRef,CGContextRelease> context(oxygenPanel::context(width*scale,height*scale));
    CGContextDrawImage(context,CGRectMake(0,0,width*scale,height*scale),frame);
    auto allocation=panelRow::layout(width-geometry.content.left-geometry.content.right,{0,tasksWidth,0,clock.content.width});
    need(allocation.fits,"Task and clock allocation overflow");
    view.frame=NSMakeRect(geometry.content.left+allocation.tasks.x,geometry.content.bottom,allocation.tasks.width,contentHeight);
    NSWindow *window=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,width,height) styleMask:NSWindowStyleMaskBorderless backing:NSBackingStoreBuffered defer:YES];
    window.releasedWhenClosed=NO;[window.contentView addSubview:view];[view layoutSubtreeIfNeeded];
    CGContextSaveGState(context);CGContextScaleCTM(context,scale,scale);CGContextTranslateCTM(context,view.frame.origin.x,view.frame.origin.y);
    NSGraphicsContext *graphics=[NSGraphicsContext graphicsContextWithCGContext:context flipped:NO];
    [view displayRectIgnoringOpacity:view.bounds inContext:graphics];CGContextRestoreGState(context);
    CGContextSaveGState(context);CGContextScaleCTM(context,scale,scale);
    clock.draw(context,NSMakeRect(0,0,width,height),NSMakeRect(0,0,width,height),geometry.content.right);
    CGContextRestoreGState(context);
    oxygenPanel::Owned<CGImageRef,CGImageRelease> rendered(CGBitmapContextCreateImage(context));
    oxygenPanel::save(rendered,output.fileSystemRepresentation);[window close];menuPanel::clear();
}
