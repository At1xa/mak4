# mak4

mak4 gives macOS the KDE Oxygen appearance. Each feature can be applied,
verified and restored independently.

```bash
make
./mak4 --help
./mak4 FEATURE on | off | status
./mak4 on | off | status
```

Tested environment: macOS 14.5, Apple silicon, Xcode Command Line Tools.
Dock and WindowServer injection require SIP disabled and compatible library
validation settings. Run the CLI as the login user; commands request elevation
when required. Cache changes can require Finder/Dock refresh.

## Features

| Feature | Current behavior |
| --- | --- |
| `dock-background` | Oxygen panel artwork in the native Dock |
| `dock-icon` | KDE logo for Finder's Dock tile |
| `dock-trash` | Oxygen empty/full Trash artwork |
| `folderpreview` | KDE-style folder picture previews in Finder |
| `windowbuttons` | Oxygen close, minimize and zoom buttons in GUI apps |
| `finder-tweaks` | Finder preference settings |
| `menubar` | Oxygen background in the native top menu bar |
| `menubar-icons` | Oxygen system status icons and input-menu text |
| `menubar-titles` | Opt-in cached CoreText title renderer in native app menus |
| `menubar-preview` | Opt-in independent app-menu surface |
| `menubar-status-preview` | Opt-in surface for one app's native status items |
| `theme` | Oxygen icon theme through IconServices |
| `appicon` | Individual application artwork through IconServices |
| `foldericon` | Folder, drive and type artwork through IconServices |

The active desktop uses the native menu bar with Oxygen artwork. Independent
replacement previews are opt-in and outside the global `on/off/status` set.
The complete replacement is under development on `menubar-replacement`.

## Replacement requirements and current scope

The replacement targets native menu and status behavior with an Oxygen-themed
bar background and icons. Widgets are excluded. The preferred default is an
attached, thin top bar with one desktop-facing separator, matching the current
injected bar. Configurable height and a complete Oxygen frame support a thicker
Plasma-style panel. Moving Dock applications/items into that panel, excluding
Trash, is pending. Floating placement is an optional later integrated mode.
Full compatibility and whole-system performance parity remain acceptance gates.

The menu preview retains original NSMenu models, actions, shortcuts and native
submenu tracking. Mouse/arrow root switching, accessibility press/cancel,
dynamic updates, per-display geometry and restoration have automated checks.
Status hosting moves intact native content trees, preserving custom view events
and Oxygen overlays. New items inside an instrumented owner are adopted from
window events. Fitting native slots preserve spacing between owners.

Control Center module placement is bounded to the screen with its native
shadow margin. Restore returns open modules to their native vertical anchor.
Live checks cover Control Center, Wi-Fi, Bluetooth, battery and sound at three
positions, plus inactive Now Playing. Active media controls remain unverified.
Cmd-drag uses native tracking when the host overlaps the native bar; off-bar
reordering is pending. Native placeholders and reservation remain in place.

```bash
./mak4 menubar-preview on Finder
./mak4 menubar-preview status Finder
./mak4 menubar-preview off Finder
./mak4 menubar-status-preview inspect ControlCenter
./mak4 menubar-status-preview on ControlCenter
./mak4 menubar-status-preview refresh ControlCenter
./mak4 menubar-status-preview off ControlCenter
```

Configure previews in `config/menubar.json` and reapply. `edge` accepts `top`,
`bottom` or `floating`; floating `x`, `y`, `width` use points relative to each
screen's bottom-left corner. Menu height is 18–96 points; status height is
24–96 points. Font, text, selection and background colors are configurable.
`customViews: true` also hosts legacy and SwiftUI custom status views.
`packedGroups` reports local compaction; shared compressed layouts are pending.
Status commands require a named running owner or `--pid PID`.

## Runtime features

```bash
./mak4 menubar-icons on | off | status [ICON...]
./mak4 menubar-icons list
./mak4 menubar-icons watch
./mak4 menubar-titles on | off | status [APP...]
./mak4 menubar-titles watch
./mak4 windowbuttons on | off | status [APP...]
./mak4 folderpreview on | off | status
./mak4 folderpreview watch
```

Supported system icons: sound, Wi-Fi, Bluetooth, battery, Now Playing, Control
Center and keyboard. Wi-Fi uses public CoreWLAN events and the existing native
delegate callbacks, with typed ABI checks, coalesced fresh reads and session
invalidation. `list` reports RSSI and event counters. Native three-bar and KDE
quarter-scale glyphs have different thresholds.

`menubar-titles` changes text in the top screen bar, not window titles or
traffic lights. It retains native layout, tracking and actions. The standalone
menu preview controls geometry. Window buttons are a separate feature; native
macOS apps use the configured reversed Oxygen button color assignment.

Finder folder previews use four background workers, directory-level FSEvents,
coalesced reloads and a bounded image cache. Picking/drawing is shared with the
standalone preview command. Up to four pictures use KDE-style frames, shadows
and path-seeded tilt; other file icons fill unused tiles. Images use ImageIO;
other supported formats use Quick Look and ffmpeg. Thumbnails are cached under
`~/Library/Caches/mak4/thumbnails`. Initial runtime loading relaunches Finder;
subsequent commands reuse the loaded runtime. Stop launch watchers before `off`.

## Cache features

```bash
./mak4 appicon --help
./mak4 foldericon --help
./mak4 folderpreview --help
./mak4 theme --help
```

IconServices bitmaps live in `/Library/Caches/com.apple.iconservices.store`.
Cache commands save original/replacement images and checksums in `backups/`.
The root writer validates targets and rolls back interrupted writes. Preserve
backups for restoration. `update BACKUP` covers variants generated later;
`verify BACKUP` checks the live cache; `restore BACKUP` restores saved originals.
Cache eviction and OS updates can require reapplication. Folder custom-icon
mode uses mak4 markers and preserves unrelated custom icons.

## Source and generated files

| Path | Purpose |
| --- | --- |
| `mak4`, `src/cli.sh`, `src/cmd/` | CLI dispatch and feature commands |
| `src/inject/` | Native arm64e Mach/pthread loader |
| `src/iconcache.hpp`, `src/fit.hpp` | Cache access, backups and icon fitting |
| `src/preview.hpp`, `src/finder/` | Folder previews and Finder runtime |
| `src/dock/` | Dock runtimes and shared Oxygen frame renderer |
| `src/buttons/` | Button runtime, controller and watcher |
| `src/menubar/` | Native theming, previews, status events and control channel |
| `config/menubar.json` | Replacement surface configuration |
| `themes/oxygen.tsv` | Icon theme mapping |
| `research/tools/` | REA, Ghidra, probes and admin-pass utilities |
| `research/local/` | Ignored analysis checkouts, Apple binaries and raw sessions |
| `build/`, generated `assets/` | Rebuildable outputs |
| `oxygen/`, `oxygen-icons/`, `kguiaddons/` | Ignored KDE source dependencies |

`make kde-sources` obtains KDE dependencies; `make assets` generates artwork.
Source artwork and licensing metadata stay tracked. Native loads use
content-hashed libraries and scoped sandbox read extensions. Loaded menu
runtimes receive commands on a main-loop CFMessagePort; input and drawing remain
in-process. WindowServer uses its event-driven file channel. Finder launch-time
loading uses LLDB. Unconfirmed loader-worker exit retains mappings safely.

## Verification and reference

```bash
make test
make test-menubar-bar test-menubar-events test-menubar-control-port
make test-menubar-status test-menubar-multi-owner test-menubar-status-native
make test-menubar-titles test-menubar-titles-native test-menubar-layers
make test-inject
```

Run foreground AppKit/live interaction tests sequentially with an unlocked,
visible native menu bar. Never close T3.
The opt-in native module check opens modules without changing settings:

```bash
research/tools/controlcenter-check PID NEW_OUTPUT_DIRECTORY
research/tools/controlcenter-check PID NEW_OUTPUT_DIRECTORY --module WiFi
```

- [Agent handoff](research/HANDOFF.md): current task state and next gates.
- [Implementation reference](research/NOTES.md): current runtime architecture.
- [REA workflow](research/REA.md): decompilation commands and validated findings.
- [Performance](research/PERFORMANCE.md): measurements, safeguards and open gates.
