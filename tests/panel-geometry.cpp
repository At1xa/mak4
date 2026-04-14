// Plasma 6.4.6 panel geometry rules (panelview.cpp, Panel.qml, containments/panel main.qml).
#include "../src/menubar/panel-geometry.hpp"
#include <cstdio>
#include <cstdlib>
using namespace kdePanel;
static int failures = 0;
static void expect(bool ok, const char *what) { if (!ok) { printf("FAIL: %s\n", what); ++failures; } }
static bool same(Rect a, Rect b) { return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h; }
static bool same(Insets a, Insets b) { return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom; }
int main() {
  const Rect screen{0, 0, 1440, 900};
  const Insets oxygen{6, 6, 6, 6}; // north/south fixed margins exported from Oxygen
  Config c;
  auto g = layout(c, screen, 0, oxygen);
  expect(same(g.window, {0, 0, 1440, 24}) && same(g.frame, {0, 0, 1440, 24}), "docked top fill fills the top edge");
  expect(g.borders == BottomBorder, "docked full-width top panel paints only its desktop-facing border");
  expect(same(g.content, {1, 1, 1, 1}), "24 px panel: spacingAtMinSize 1 limits every inset");
  c.location = Location::Bottom;
  g = layout(c, screen, 0, oxygen);
  expect(same(g.window, {0, 876, 1440, 24}) && g.borders == TopBorder, "docked bottom panel keeps only its top border");
  c = {}; c.floating = true;
  g = layout(c, screen, 0, oxygen);
  expect(same(g.window, {0, 0, 1440, 40}) && same(g.frame, {8, 8, 1424, 24}), "floating adds the 8 px gap on every side");
  expect(g.borders == AllBorders, "a floating panel touches no screen edge, so it keeps all borders");
  expect(same(g.content, {9, 9, 9, 9}), "floating content starts inside the gap");
  c = {}; c.length = Length::Custom; c.align = Align::Center; c.minLength = c.maxLength = 800; c.offset = 300;
  g = layout(c, screen, 0, oxygen);
  expect(same(g.window, {320, 0, 800, 24}), "centred custom length uses QRect::moveCenter and ignores the offset");
  expect(g.borders == (BottomBorder | LeftBorder | RightBorder), "a shorter docked panel draws its free ends");
  c.align = Align::Left; c.offset = 100;
  g = layout(c, screen, 0, oxygen);
  expect(g.window.x == 100 && g.borders == (BottomBorder | LeftBorder | RightBorder), "left offset moves the panel off the edge");
  c.offset = 0;
  g = layout(c, screen, 0, oxygen);
  expect(g.window.x == 0 && g.borders == (BottomBorder | RightBorder), "left-aligned panel at the edge drops its left border");
  c.align = Align::Right; c.offset = 50;
  g = layout(c, screen, 0, oxygen);
  expect(g.window.x == 590 && g.borders == (BottomBorder | LeftBorder | RightBorder), "right alignment measures the offset from the right edge");
  c = {}; c.length = Length::Custom;
  expect(c.align == Align::Center && layout(c, screen, 300, oxygen).window.x == 0, "Plasma's default alignment is centre");
  c.align = Align::Left;
  expect(layout(c, screen, 300, oxygen).window.w == 1440, "custom lengths default to the screen width, as in restore()");
  c.minLength = 200; c.maxLength = 1000;
  expect(layout(c, screen, 300, oxygen).window.w == 300, "custom length follows content between min and max");
  expect(layout(c, screen, 2000, oxygen).window.w == 1000 && layout(c, screen, 5, oxygen).window.w == 200, "custom length is clamped");
  c.offset = 900;
  expect(layout(c, screen, 2000, oxygen).window.w == 540, "maximum length stops at the screen edge after the offset");
  c = {}; c.length = Length::Fit;
  expect(layout(c, screen, 300, oxygen).window.w == 300 && layout(c, screen, 3, oxygen).window.w == 24, "fit content, never shorter than the thickness");
  c.floating = true;
  expect(layout(c, screen, 300, oxygen).window.w == 316, "fit content includes the floating gaps");
  c = {}; c.thickness = 10;
  expect(layout(c, screen, 0, oxygen).window.h == 20, "thickness has KDE's 20 px minimum");
  c.thickness = 1000;
  expect(layout(c, screen, 0, oxygen).window.h == 450, "thickness has KDE's half-screen maximum");
  c.thickness = 44;
  expect(same(layout(c, screen, 0, oxygen).content, {10, 6, 10, 6}), "44 px: fixed margins (+ smallSpacing along the panel) below spacingAtMinSize");
  Rect second{1440, -200, 1920, 1080};
  c = {};
  g = layout(c, second, 0, oxygen);
  expect(same(g.window, {1440, -200, 1920, 24}) && g.borders == BottomBorder, "other displays use their own origin");
  // KWin shadow with Oxygen's tiles: 16 pt deep (30 pt edges, 16 pt corners), 8 pt hint margins.
  const Size tiles[8] = {{30, 16}, {16, 16}, {16, 30}, {16, 16}, {30, 16}, {16, 16}, {16, 30}, {16, 16}};
  auto near = [](RectF a, RectF b) { return std::fabs(a.x - b.x) < 1e-9 && std::fabs(a.y - b.y) < 1e-9 && std::fabs(a.w - b.w) < 1e-9 && std::fabs(a.h - b.h) < 1e-9; };
  c = {};
  Shadow sh = shadow(layout(c, screen, 0, oxygen), tiles, {8, 8, 8, 8});
  expect(sh.padding.bottom == 8 && sh.padding.top == 0 && sh.padding.left == 0 && sh.padding.right == 0, "docked top: shadow padding only below");
  expect(near(sh.tiles[ShadowBottom].dest, {0, 16, 1440, 16}) && near(sh.tiles[ShadowBottom].crop, {0, 0, 30, 16}), "docked top: one stretched bottom tile, half under the panel");
  int drawn = 0; for (auto &t : sh.tiles) drawn += t.dest.valid();
  expect(drawn == 1, "docked top: no corners or other edges");
  c.floating = true;
  sh = shadow(layout(c, screen, 0, oxygen), tiles, {8, 8, 8, 8});
  expect(sh.padding.left == 0 && sh.padding.top == 0 && sh.padding.right == 0 && sh.padding.bottom == 0, "floating: the gap absorbs the hint margin");
  expect(near(sh.tiles[ShadowTopLeft].dest, {0, 0, 16, 16}) && near(sh.tiles[ShadowBottomRight].dest, {1424, 24, 16, 16}), "floating: corners at the window corners");
  expect(near(sh.tiles[ShadowTop].dest, {16, 0, 1408, 16}) && near(sh.tiles[ShadowLeft].dest, {0, 16, 16, 8}), "floating: edges between the corners");
  // A thin floating panel: top and bottom corners overlap vertically and are split evenly.
  c.thickness = 20;
  sh = shadow(layout(c, screen, 0, oxygen), tiles, {8, 8, 8, 8});
  expect(near(sh.tiles[ShadowTopLeft].dest, {0, 0, 16, 16}) && near(sh.tiles[ShadowBottomLeft].dest, {0, 20, 16, 16}), "36 pt window: corners just meet");
  c.floating = false; c.length = Length::Custom; c.align = Align::Center; c.minLength = c.maxLength = 600;
  sh = shadow(layout(c, screen, 0, oxygen), tiles, {8, 8, 8, 8});
  expect(sh.padding.left == 8 && sh.padding.right == 8 && sh.padding.bottom == 8 && sh.padding.top == 0, "docked custom length: shadow on both free ends and below");
  expect(near(sh.tiles[ShadowBottomLeft].dest, {-8, 12, 16, 16}) && near(sh.tiles[ShadowLeft].dest, {-8, 0, 16, 12}) && near(sh.tiles[ShadowLeft].crop, {0, 0, 16, 30}),
         "docked custom length: bottom-left corner and stretched left edge");
  if (!failures) puts("PASS: Plasma 6 panel geometry: fill/fit/custom length, alignment, offset, floating gaps, screen-contact borders, thickness limits, applet insets.");
  return failures ? 1 : 0;
}
