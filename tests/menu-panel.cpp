// Oxygen menu bar panel backend: generated artwork with one colour per piece kind,
// so painted regions are identifiable. No GUI, no privileged writes.
#include "../src/menubar/panel-image.hpp"
#include "../src/dock/frame.hpp"
#include <unistd.h>
namespace {
struct Colour { unsigned char r, g, b, a; };
const Colour Center{0, 0, 255, 255}, Edge{255, 0, 0, 255}, Corner{255, 255, 0, 255}, Mask{255, 255, 255, 255};
void solid(const fs::path &file, double w, double h, Colour c) {
  auto ctx = oxygenPanel::context(size_t(w * 2), size_t(h * 2));
  CGContextSetRGBFillColor(ctx, c.r / 255., c.g / 255., c.b / 255., c.a / 255.);
  CGContextFillRect(ctx, CGRectMake(0, 0, w * 2, h * 2));
  auto img = CGBitmapContextCreateImage(ctx); CGContextRelease(ctx);
  oxygenPanel::save(img, file); CGImageRelease(img);
}
// Writes a frame for each side. Skipped pieces stay in neither manifest nor directory.
void writeAssets(const fs::path &dir, std::initializer_list<const char *> sides, std::initializer_list<std::string> skip) {
  fs::create_directories(dir);
  std::ofstream m(dir / "pieces.tsv");
  for (std::string side : sides) {
    m << "frame\t" << side << "\t1\n" << "margins\t" << side << "\t6\t5\t4\t3\n";
    for (std::string prefix : {side, "mask-" + side})
      for (std::string part : {"center", "top", "bottom", "left", "right", "topleft", "topright", "bottomleft", "bottomright"}) {
        auto name = prefix + "-" + part;
        if (std::find(skip.begin(), skip.end(), name) != skip.end()) continue;
        double w = part == "center" || part == "top" || part == "bottom" ? 5 : 7, h = part == "center" || part == "left" || part == "right" ? 5 : 7;
        bool mask = prefix != side;
        solid(dir / (name + ".png"), w, h, mask ? Mask : part == "center" ? Center : oxygenPanel::corner(part) ? Corner : Edge);
        m << name << '\t' << w << '\t' << h << '\n';
      }
  }
}
// Pixel at (x, y) in points from the top-left of the image.
Colour at(CGImageRef img, double scale, double x, double y) {
  auto px = imagePixels(img); size_t i = (size_t(y * scale) * CGImageGetWidth(img) + size_t(x * scale)) * 4;
  return {px[i], px[i + 1], px[i + 2], px[i + 3]};
}
bool is(Colour a, Colour b) { return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a; }
// The two shapes a top/bottom panel commonly takes: docked full width (only the desktop-facing
// border) and a complete frame (floating or not touching any screen edge).
unsigned borders(const char *edge, bool full) {
  return full ? oxygenPanel::AllBorders : std::string(edge) == "top" ? oxygenPanel::BottomBorder : oxygenPanel::TopBorder;
}
CGImageRef panel(const fs::path &dir, const char *edge, bool full, double w, double h, double s) {
  std::string error = "stale";
  auto img = menuPanel::image(dir, edge, borders(edge, full), w, h, s, error);
  need(img && error.empty(), std::string("Panel failed: ") + edge + ": " + error);
  need(CGImageGetWidth(img) == size_t(w * s) && CGImageGetHeight(img) == size_t(h * s), "Wrong panel pixel size");
  return img;
}
std::string failure(const fs::path &dir, const char *edge, bool full, double w, double h, double s) {
  std::string error;
  auto img = menuPanel::image(dir, edge, borders(edge, full), w, h, s, error);
  if (img) CGImageRelease(img);
  need(!img && !error.empty(), std::string("Invalid request accepted: ") + edge);
  return error;
}
}
int main() { return runCli("menu-panel-test", [] {
  auto root = fs::temp_directory_path() / ("mak4-menu-panel-" + std::to_string(getpid()));
  fs::remove_all(root);
  auto dir = root / "oxygen";
  writeAssets(dir, {"north", "south", "west"}, {"mask-north-bottomright"});

  // Filtered assets: one direction plus its masks; solid centers keep only their colour.
  oxygenPanel::Assets north(dir, "north");
  for (auto &[name, p] : north.pieces) need(name.rfind("north-", 0) == 0 || name.rfind("mask-north-", 0) == 0, "Unrelated piece loaded: " + name);
  need(north.pieces.size() == 17 && north.at("mask-north-center").solid && !north.at("mask-north-center").image, "Solid mask center kept its bitmap");
  need(oxygenPanel::Assets(dir).pieces.size() == 17 + 18 + 18, "Unfiltered assets must keep every side");

  for (double h : {24., 48.}) for (double s : {1., 2.}) {
    // Top separator: only the desktop-facing (bottom) border, full width.
    auto top = panel(dir, "top", false, 300, h, s);
    need(is(at(top, s, 1, 1), Center) && is(at(top, s, 150, h - 1), Edge) && is(at(top, s, 1, h - 1), Edge), "Top separator must be a full-width bottom border");
    need(is(at(top, s, 150, h - 8), Center), "Top separator border must be the native 7pt");
    // Bottom separator mirrors it.
    auto bottom = panel(dir, "bottom", false, 300, h, s);
    need(is(at(bottom, s, 150, 1), Edge) && is(at(bottom, s, 150, h - 1), Center), "Bottom separator must be a top border");
    // Complete frames: four corners and edges; the absent north mask corner is valid.
    for (auto edge : {"top", "bottom"}) {
      auto full = panel(dir, edge, true, 300, h, s);
      need(is(at(full, s, 1, 1), Corner) && is(at(full, s, 298, h - 1), Corner), "Complete frame corners missing");
      need(is(at(full, s, 150, 1), Edge) && is(at(full, s, 1, h / 2), Edge) && is(at(full, s, 150, h / 2), Center), "Complete frame edges or center wrong");
      CGImageRelease(full);
    }
    CGImageRelease(top); CGImageRelease(bottom);
  }

  // Immutable cache: same parameters share one image; any parameter change does not.
  menuPanel::clear();
  auto a = panel(dir, "top", false, 400, 24, 2), b = panel(dir, "top", false, 400, 24, 2);
  need(a == b, "Identical request was re-rendered");
  auto c = panel(dir, "top", true, 400, 24, 2), e = panel(dir, "top", false, 400, 24, 1);
  std::string error;
  auto d = menuPanel::image(dir, "top", oxygenPanel::BottomBorder | 16, 400, 24, 2, error);
  need(c != a && e != a, "Distinct parameters shared an image");
  need(d == a, "Unknown border bits must not split the cache");
  CGImageRelease(b); CGImageRelease(c); CGImageRelease(d); CGImageRelease(e);
  // Eviction keeps caller retains valid.
  for (double w : {401., 402., 403., 404., 405., 406., 407., 408.}) CGImageRelease(panel(dir, "top", false, w, 24, 2));
  auto f = panel(dir, "top", false, 400, 24, 2);
  need(f != a && is(at(a, 2, 1, 23), Edge), "Evicted image must re-render while the held one stays intact");
  // clear() releases the cache but not callers' images.
  menuPanel::clear();
  need(is(at(f, 2, 1, 1), Center) && is(at(a, 2, 1, 23), Edge), "Held image invalid after clear");
  auto g = panel(dir, "top", false, 400, 24, 2);
  need(g != f, "Cleared cache returned a stale image");
  CGImageRelease(a); CGImageRelease(f); CGImageRelease(g);

  // Invalid geometry, edge, and assets fail with a message; success clears it.
  failure(dir, "top", false, 0, 24, 2);
  failure(dir, "top", false, 300, 24, 3);
  failure(dir, "top", true, 300, 10, 2);
  failure(dir, "left", false, 300, 24, 2);
  failure(dir, "floating", false, 300, 24, 2);
  // A left/right-bordered custom-length panel: corners only where both borders are enabled.
  {
    std::string error;
    auto partial = menuPanel::image(dir, "top", oxygenPanel::BottomBorder | oxygenPanel::LeftBorder, 300, 24, 2, error);
    need(partial && is(at(partial, 2, 1, 23), Corner) && is(at(partial, 2, 1, 1), Edge) && is(at(partial, 2, 298, 23), Edge), "Left border and its corner wrong");
    CGImageRelease(partial);
  }
  // KSvg fixed margins come from the manifest, per side.
  {
    double m[4]; std::string error;
    need(menuPanel::margins(dir, "top", m, error) && m[0] == 6 && m[1] == 5 && m[2] == 4 && m[3] == 3 && error.empty(), "Fixed margins not read");
    need(!menuPanel::margins(dir, "left", m, error) && !error.empty(), "Invalid location accepted for margins");
  }
  failure(root / "missing", "top", false, 300, 24, 2);
  auto broken = root / "broken";
  writeAssets(broken, {"north"}, {"north-bottom"});
  need(failure(broken, "top", false, 300, 24, 2).find("north-bottom") != std::string::npos, "Missing required edge must be reported");
  need(failure(broken, "bottom", false, 300, 24, 2).find("south") != std::string::npos, "Missing frame side must be reported");
  CGImageRelease(panel(dir, "top", false, 300, 24, 2));
  menuPanel::clear();
  fs::remove_all(root);
  std::cout << "PASS: Oxygen menu panel border masks (docked, partial, complete; north/south, 24/48pt, 1x/2x); fixed margins; cache reuse, eviction and clear keep held images; filtered assets; invalid input refused.\n";
}); }
