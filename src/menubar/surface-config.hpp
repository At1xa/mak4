// bar.json settings shared by the menu and status surfaces: validation, height and placement.
#pragma once
#import <AppKit/AppKit.h>
#include <algorithm>
#include <cmath>
namespace { namespace menuSurface {
// Present numeric keys must be finite numbers; only the menu surface reads fontSize.
bool validGeometry(NSDictionary *config,bool includesFontSize){
    for(NSString *key in @[@"height",@"fontSize",@"x",@"y",@"width"]){
        if(!includesFontSize && [key isEqual:@"fontSize"])continue;
        id value=config[key];
        if(value && (![value isKindOfClass:NSNumber.class] || !std::isfinite([value doubleValue])))return false;
    }
    return true;
}
bool validEdge(NSDictionary *config){
    return !config[@"edge"] || [@[@"top",@"bottom",@"floating"] containsObject:config[@"edge"]];
}
// 32 pt by default, clamped to [minimum, 96].
CGFloat height(NSDictionary *config,double minimum){
    double value=config[@"height"]?[config[@"height"] doubleValue]:32;
    return std::max(minimum,std::min(96.0,value));
}
// One display's surface: bottom by default, top, or floating at x/y with an optional width.
NSRect frame(NSDictionary *config,NSRect screen,CGFloat height){
    NSRect result=screen;result.size.height=height;
    NSString *edge=config[@"edge"] ?: @"bottom";
    if([edge isEqual:@"top"])result.origin.y=NSMaxY(screen)-height;
    else if([edge isEqual:@"floating"]){
        result.origin.x+=[config[@"x"] doubleValue];result.origin.y+=[config[@"y"] doubleValue];
        double width=[config[@"width"] doubleValue];if(width>0)result.size.width=std::min(width,(double)screen.size.width);
    }
    return result;
}
// An [r,g,b] array of finite sRGB components in [0,1], otherwise the fallback.
NSColor *color(id values,NSColor *fallback){
    if(![values isKindOfClass:NSArray.class] || [values count]!=3)return fallback;
    for(id value in values){
        if(![value isKindOfClass:NSNumber.class])return fallback;
        double component=[value doubleValue];
        if(!std::isfinite(component) || component<0 || component>1)return fallback;
    }
    return [NSColor colorWithSRGBRed:[values[0] doubleValue] green:[values[1] doubleValue] blue:[values[2] doubleValue] alpha:1];
}
}}
