#pragma once
#include "../menubar/remote-surface.hpp"

// A panel slot for an owner's source window. The source draws itself at the slot and
// takes its own clicks, so this view only holds the slot's geometry.
@interface MAK4RemoteSurfaceView : NSView
@property(nonatomic) pid_t owner;
@property(nonatomic) NSInteger sourceWindow;
@property(nonatomic,copy) NSString *port;
@property(nonatomic,strong) id pixels;
@property(nonatomic) CGFloat pixelsScale;
@end
@implementation MAK4RemoteSurfaceView
@synthesize pixels=_pixels;
- (void)setPixels:(id)pixels {
 if(_pixels==pixels)return;
 _pixels=pixels;
 if(pixels)self.wantsLayer=YES;
 self.layer.contents=pixels;
 self.layer.contentsGravity=kCAGravityResize;
 self.layer.contentsScale=self.pixelsScale>0?self.pixelsScale:1;
}
- (NSView *)hitTest:(NSPoint)point {(void)point;return nil;}
@end
