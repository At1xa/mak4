#pragma once
#include <algorithm>
#include <cmath>
#include "panel-geometry.h"

namespace kdePanel {
enum Border : unsigned { TopBorder = MAK4_PANEL_TOP, BottomBorder = MAK4_PANEL_BOTTOM,
  LeftBorder = MAK4_PANEL_LEFT, RightBorder = MAK4_PANEL_RIGHT, AllBorders = MAK4_PANEL_ALL_BORDERS };
enum class Location { Top, Bottom };
enum class Length { Fill, Fit, Custom };
enum class Align { Left, Center, Right };
using Rect = mak4_panel_rect;
using Insets = mak4_panel_insets;
using Size = mak4_panel_size;
using RectF = mak4_panel_rectf;
using Geometry = mak4_panel_geometry;
using ShadowTile = mak4_panel_shadow_tile;
using Shadow = mak4_panel_shadow;
enum ShadowElement { ShadowTop, ShadowTopRight, ShadowRight, ShadowBottomRight,
  ShadowBottom, ShadowBottomLeft, ShadowLeft, ShadowTopLeft };
constexpr int floatingGap = 8, largeSpacing = 8;
struct Config {
  Location location = Location::Top;
  int thickness = 24;
  Length length = Length::Fill;
  Align align = Align::Center;
  int offset = 0, minLength = 0, maxLength = 0;
  bool floating = false;
  double floatingness = 1;
};
inline Geometry layout(const Config &c, Rect screen, int contentLength,
    Insets fixed, int minimumDrawing = 0) {
  mak4_panel_config config{int(c.location),c.thickness,int(c.length),int(c.align),
    c.offset,c.minLength,c.maxLength,c.floating,c.floatingness};
  return mak4_panel_layout(config,screen,contentLength,fixed,minimumDrawing);
}
inline int popupEdge(const Config &c, const Geometry &g, bool floatingApplets) {
  return mak4_panel_geometry_popup_edge(int(c.location),g,floatingApplets);
}
inline Shadow shadow(const Geometry &g, const Size (&tiles)[8], Insets hints) {
  return mak4_panel_shadow_layout(g,tiles,hints);
}
struct FloatingAnimation : mak4_panel_motion {
  FloatingAnimation() : mak4_panel_motion{1,1,0} {}
  double value(double now) const { return mak4_panel_motion_value(*this,now); }
  void retarget(bool docked,double now) { mak4_panel_motion_retarget(this,docked,now); }
  bool active(double now) const { return mak4_panel_motion_active(*this,now); }
};
}
