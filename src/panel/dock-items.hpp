#pragma once
#import <AppKit/AppKit.h>

namespace panelDock {
// Immutable, serializable input/output for the panel's task applet. No Dock tile
// pointers or native rendering dependency crosses this boundary.
NSArray<NSDictionary *> *merge(NSDictionary *preferences, NSArray<NSDictionary *> *applications);
NSDictionary *preferences();
NSArray<NSDictionary *> *applications();
}

@interface MAK4DockItems : NSObject
@property(nonatomic, readonly) NSArray<NSDictionary *> *items;
@property(nonatomic, readonly) NSUInteger revision;
@property(nonatomic, copy) void (^changed)(NSArray<NSDictionary *> *items, NSUInteger revision);
- (void)start;
- (void)stop;
- (void)refresh;
// Activates an existing process, or opens the recorded URL through LaunchServices.
// No action is performed while collecting or watching the model.
- (void)openItem:(NSString *)identity completion:(void (^)(NSError *error))completion;
@end
