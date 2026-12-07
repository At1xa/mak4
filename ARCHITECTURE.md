# mak4 Architecture

`mak4` replaces Apple's native menu bar and Dock task strip with a KDE Plasma panel on macOS (targeting macOS 27.2.1 build `26B131` on Apple silicon) while preserving native WindowServer, Dock, and system services. The codebase is organized into four runtime layers backed by a shared pure-C foundation and an offline test zone that runs on stock macOS with SIP enabled.

![mak4 architecture](assets/architecture.svg)

Regenerate the diagram with `luajit scripts/gen-architecture-svg.lua` ([`scripts/gen-architecture-svg.lua`](scripts/gen-architecture-svg.lua)).

## Core Modules

### 1. Control Plane & Asset Tooling

| Module | Primary Sources | Artifact(s) | Responsibility |
| --- | --- | --- | --- |
| CLI & Supervision | [`src/mak4.c`](src/mak4.c), [`src/root.c`](src/root.c), [`src/runtime-ctl.c`](src/runtime-ctl.c) | `mak4`, `mak4-root`, `mak4-runtime` | Command dispatch, aggregate toggles, privilege handoff, and panel lifecycle supervision. |
| Theme & SVG Pipeline | [`src/theme.c`](src/theme.c), [`src/theme-switch.c`](src/theme-switch.c), [`src/kde-svg.c`](src/kde-svg.c), [`src/cache-publish.c`](src/cache-publish.c) | `mak4`, exporters | Resolves Plasma/icon themes and colour schemes, renders SVG/PNG generations, and publishes them atomically. |
| Mach Injector | [`src/inject/main.c`](src/inject/main.c), [`src/inject/launch.c`](src/inject/launch.c), [`src/inject/bootstrap.S`](src/inject/bootstrap.S), [`src/inject/reclaim.c`](src/inject/reclaim.c) | `mak4-inject`, `mak4-reclaim` | Performs arm64e Mach task injection, pointer-authenticated bootstrap, and clean runtime unload. |
| WindowServer Controller | [`src/windowserver.c`](src/windowserver.c), [`src/hash.c`](src/hash.c) | `mak4-windowserver`, `mak4-hash` | Stages content-hashed dylibs and drives `WindowServer` runtime state through an event-driven request file. |

### 2. Replacement Host & Compat Daemon

| Module | Primary Sources | Artifact(s) | Responsibility |
| --- | --- | --- | --- |
| Panel Host & Session | [`src/panel/panel-host.c`](src/panel/panel-host.c), [`src/panel/host-state.c`](src/panel/host-state.c), [`src/panel/items-cli.c`](src/panel/items-cli.c), [`src/panel/session.c`](src/panel/session.c) | `panel-items`, `panel-session` | Hosts one Plasma panel window per desktop Space and fullscreen WallSpace, coordinating geometry, reveal, and reload. |
| Global Menu, Tray & Tasks | [`src/panel/task-applet.c`](src/panel/task-applet.c), [`src/panel/dock-items.c`](src/panel/dock-items.c), [`src/panel/tray-grid.c`](src/panel/tray-grid.c), [`src/panel/preview.c`](src/panel/preview.c), [`src/panel/ax-menu-view.c`](src/panel/ax-menu-view.c), [`src/panel/menu-actions.c`](src/panel/menu-actions.c) | `panel-items` | Renders Task Manager buttons, hover previews, KDE tray cells, Global Menu titles, and routes user actions back to owners. |
| Dock Compat Daemon | [`src/dock/compat-daemon.c`](src/dock/compat-daemon.c), [`src/dock/handoff-protocol.c`](src/dock/handoff-protocol.c), [`src/dock/registration-protocol.c`](src/dock/registration-protocol.c), [`src/dock/label-protocol.c`](src/dock/label-protocol.c) | `mak4-dockd` | Holds the handed-off `com.apple.dock.server` MIG receive right while the panel runs, serving registration and badge labels directly and forwarding other requests to Dock. |

### 3. IPC & Fail-Closed Contract Layer

| Module | Primary Sources | Artifact(s) | Responsibility |
| --- | --- | --- | --- |
| Authenticated Mach Transport | [`src/menubar/status-transport.c`](src/menubar/status-transport.c), [`src/menubar/status-offer.c`](src/menubar/status-offer.c), [`src/menubar/status-pixels.c`](src/menubar/status-pixels.c) | `menubar-status`, `menubar-status.dylib`, `panel-items` | Streams menu titles, immutable IOSurface tray frames, and slot-frame feedback over authenticated Mach ports. |
| Fullscreen & Fade Sync | [`src/panel/space-reveal.c`](src/panel/space-reveal.c), [`src/dock/fade-channel.c`](src/dock/fade-channel.c), [`src/menubar/companions.c`](src/menubar/companions.c) | `menubar.dylib`, `dock-background.dylib`, `panel-items` | Coordinates `org.mak4.panel.reveal` Darwin notifications and Mission Control fade alpha messages (`msg 3`). |
| UUID & Instruction Gate | [`src/menubar/image-uuid.c`](src/menubar/image-uuid.c), [`src/menubar/arm64-match.h`](src/menubar/arm64-match.h), [`src/menubar/appkit-method.c`](src/menubar/appkit-method.c), [`src/dock/import-page.c`](src/dock/import-page.c) | All injected dylibs | Verifies exact Mach-O `Image UUID`, selector encodings, and ARM64 instruction signatures before applying any patch. |

### 4. Injected macOS System Runtimes

| Target Process | Primary Sources | Artifact(s) | Responsibility |
| --- | --- | --- | --- |
| `WindowServer` | [`src/menubar/server-outputs.c`](src/menubar/server-outputs.c), [`src/menubar/server-companions.c`](src/menubar/server-companions.c), [`src/menubar/kawase.c`](src/menubar/kawase.c), [`src/menubar/window-drag.c`](src/menubar/window-drag.c) | `menubar.dylib` | Retires native menu-bar output production, places fullscreen companions, renders dual-Kawase panel blur, and enforces drag exclusion. |
| `Dock` | [`src/dock/server-handoff.c`](src/dock/server-handoff.c), [`src/dock/frame-gate.c`](src/dock/frame-gate.c), [`src/dock/lifecycle.c`](src/dock/lifecycle.c), [`src/dock/minimize-target.c`](src/dock/minimize-target.c), [`src/dock/menubar-fade.c`](src/dock/menubar-fade.c), [`src/dock/tile.c`](src/dock/tile.c), [`src/dock/services.c`](src/dock/services.c), [`src/overview/overview-wallpaper.c`](src/overview/overview-wallpaper.c) | `dock-background.dylib`, `dock-tile.dylib`, `dock-services.dylib`, `overview-wallpaper.dylib` | Hands off `com.apple.dock.server`, gates strip animation and tile allocation, completes minimizes without the native strip, and mirrors Mission Control fade alpha while preserving Spaces, Mission Control, Launchpad, and wallpaper. |
| `Finder` | [`src/finder/preview.c`](src/finder/preview.c), [`src/finder/artwork.c`](src/finder/artwork.c), [`src/finder/watch.c`](src/finder/watch.c), [`src/finder/factory.c`](src/finder/factory.c) | `finder-preview.dylib` | Supplies KDE folder picture previews and watches theme asset generations for live updates. |
| AppKit Apps & Status Owners | [`src/menubar/bar.c`](src/menubar/bar.c), [`src/menubar/status.c`](src/menubar/status.c), [`src/menubar/native-titles.c`](src/menubar/native-titles.c), [`src/buttons/runtime.c`](src/buttons/runtime.c), [`src/buttons/controller.c`](src/buttons/controller.c) | `menubar-bar.dylib`, `menubar-status.dylib`, `window-buttons.dylib`, `menubar-bar`, `menubar-status`, `window-buttons` | Forwards menu titles and status items over Mach transport and installs KDE window buttons through an AppKit provider. |

## Shared Foundations & Headers

Shared C99 modules and headers live at the root of `src/` and in pure-C subfiles that compile and test without live system injection:

- [`src/util.c`](src/util.c) / [`src/util.h`](src/util.h): Checked allocators, fail-fast error helpers, and filesystem/string utilities.
- [`src/arg.h`](src/arg.h): Portable POSIX option-parsing macros.
- [`src/digest.h`](src/digest.h): Content hashing for deterministic dylib staging and cache keys.
- [`src/asset-path.h`](src/asset-path.h): Canonical asset-root resolution across source trees and installed prefixes.
- [`src/objc.h`](src/objc.h), [`src/objc-class.h`](src/objc-class.h), [`src/objc-hook.h`](src/objc-hook.h): Typed C99 wrappers for Objective-C runtime messaging, class lookup, and method swizzling.
- [`src/image.h`](src/image.h), [`src/icon-bitmap.c`](src/icon-bitmap.c), [`src/icon-cache.c`](src/icon-cache.c), [`src/icon-fit.c`](src/icon-fit.c): CoreGraphics/ImageIO bitmap loading, icon fitting, and IconServices cache helpers.
- [`src/menubar/image-uuid.c`](src/menubar/image-uuid.c) / [`src/menubar/arm64-match.h`](src/menubar/arm64-match.h): Loaded Mach-O UUID verification and ARM64 instruction pattern matching.
- [`src/dock/frame-piece.c`](src/dock/frame-piece.c), [`src/menubar/menu-model.c`](src/menubar/menu-model.c), [`src/menubar/wifi-level.c`](src/menubar/wifi-level.c), [`src/menubar/window-coverage.c`](src/menubar/window-coverage.c): Pure-C geometry, 9-slice frame, menu-model, signal-level, and window-coverage logic verified offline in [`tests/`](tests/).

## Standalone Tools & Exporters

Production utilities and offline asset exporters defined in [`Makefile`](Makefile):

| Binary | Primary Source(s) | Purpose |
| --- | --- | --- |
| `panel-export` | [`src/dock/export.c`](src/dock/export.c), [`src/kde-svg.c`](src/kde-svg.c) | Renders Plasma panel 9-slice SVG pieces and `pieces.tsv` metrics. |
| `tasks-export` | [`src/panel/tasks-export.c`](src/panel/tasks-export.c), [`src/kde-svg.c`](src/kde-svg.c) | Renders Task Manager button states and `pieces.tsv` metrics. |
| `buttons-export` | [`src/buttons/export.c`](src/buttons/export.c) | Exports KDE window-button assets from Breeze/Oxygen geometry. |
| `aurorae-export` | [`src/buttons/aurorae-export.c`](src/buttons/aurorae-export.c), [`src/kde-svg.c`](src/kde-svg.c) | Exports Aurorae SVG window-decoration button themes. |
| `icon-export` | [`src/icon-export.c`](src/icon-export.c), [`src/kde-svg.c`](src/kde-svg.c) | Renders themed application and folder icons from [`themes/icons.tsv`](themes/icons.tsv). |
| `icon-lookup` | [`src/icon-lookup.c`](src/icon-lookup.c) | Resolves icon names across inherited KDE icon themes. |
| `svg-filter` | [`src/svg-filter.c`](src/svg-filter.c) | Applies Plasma stylesheet colour substitution to SVG sources. |
| `mak4-thumbnail` | [`src/thumbnail.c`](src/thumbnail.c) | Generates media thumbnails via FFmpeg for formats Quick Look leaves unhandled. |
| `appicon-core` / `foldericon-core` | [`src/appicon.c`](src/appicon.c), [`src/foldericon.c`](src/foldericon.c) | Writes fitted custom application and folder icons into macOS icon caches. |
| `dock-call` | [`src/dock/call-main.c`](src/dock/call-main.c), [`src/dock/call.c`](src/dock/call.c) | Sends control calls to injected Dock runtimes. |
| `mak4-status-owners` / `top-windows` | [`src/status-owners.c`](src/status-owners.c), [`scripts/top-windows.c`](scripts/top-windows.c) | Enumerates active status-item owners and top-level window metadata. |
| `mak4-sync` / `mak4-report` | [`src/sync.c`](src/sync.c), [`src/report.c`](src/report.c) | Synchronizes macOS defaults profiles and prints runtime diagnostics. |

## Dependencies

| Category | Components | Scope |
| --- | --- | --- |
| Required Build | Clang (C99 / Objective-C ARC, `arm64e`), POSIX `make`, `librsvg`, `cairo`, `zlib`, `libbsm`, `LuaJIT` | Builds all core binaries, exporters, injected dylibs, and runs `make test AUTO_INSTALL=0`. |
| Optional Build | `FFmpeg` (`libavformat`, `libavcodec`, `libavutil`, `libswscale`), `quire` | `FFmpeg` builds `mak4-thumbnail`; `quire` generates and checks man pages and project manuals. |
| System Frameworks | `AppKit`, `CoreFoundation`, `CoreGraphics`, `CoreServices`, `CoreText`, `QuartzCore`, `IOSurface`, `ImageIO`, `ApplicationServices`, `QuickLook`, `Security`, `Metal`, `SkyLight` (private SPIs) | Linked by native hosts, exporters, and injected dylibs (declared in [`.depcheck`](.depcheck)). |
| Runtime / SIP Scope | Pure-C unit tests and exporters run on stock macOS with SIP enabled; live `WindowServer`, `Dock`, `Finder`, and AppKit injection requires `arm64e` preview ABI (`-arm64e_preview_abi`) and SIP disabled for task ports. | Keeps offline development and CI isolated from live system state. |

## Core Dataflows

### Menu & Tray IPC

```mermaid
flowchart LR
    owner["Status / Menu Owner"] -->|"titles, IOSurface pixels"| transport["Mach Transport"]
    transport -->|"ordered Mach msgs"| panel["panel Host"]
    panel -->|"click / AX remote-open"| owner
```

- Owners publish menu titles ([`src/menubar/bar.c`](src/menubar/bar.c)) and immutable IOSurface status frames ([`src/menubar/status-pixels.c`](src/menubar/status-pixels.c)) over an authenticated Mach channel ([`src/menubar/status-transport.c`](src/menubar/status-transport.c)).
- The `panel` host renders Global Menu titles and the KDE tray grid ([`src/panel/tray-grid.c`](src/panel/tray-grid.c)), pushes settled slot frames back without blocking, and routes clicks or accessibility actions to the owner's control port (`remote-open`) so native `NSMenu` and Control Center popups anchor to the visible panel cell.

### Theme Switch & Asset Pipeline

```mermaid
flowchart LR
    cmd["mak4 -t NAME"] -->|"resolves theme & colours"| sources["KDE Sources & icons.tsv"]
    sources -->|"renders SVGs & metrics"| exporters["Parallel Exporters"]
    exporters -->|"atomic publish"| reload["assets/ + panel.json -> Reload"]
```

- `mak4 -t NAME` ([`src/theme-switch.c`](src/theme-switch.c)) resolves local or remote KDE Plasma themes, icon themes, and colour schemes alongside [`themes/icons.tsv`](themes/icons.tsv).
- Parallel exporters (`panel-export`, `tasks-export`, `buttons-export`/`aurorae-export`, `icon-export`) render assets and publish complete generations atomically ([`src/cache-publish.c`](src/cache-publish.c)) into `assets/` while preserving non-colour settings in `panel.json`, then trigger live reload across active modules.

## Architecture Invariants

1. **No CG/SLS client display APIs inside `WindowServer`.** Server-side runtimes ([`src/menubar/server-outputs.c`](src/menubar/server-outputs.c), [`src/menubar/server-companions.c`](src/menubar/server-companions.c), [`src/menubar/kawase.c`](src/menubar/kawase.c)) operate strictly on admitted server objects and QuartzCore/SkyLight internals; client display APIs stay in the `panel` host or CLI.
2. **Fail-closed Mach-O `Image UUID` and instruction verification before every native patch.** Every hook in `WindowServer`, `Dock`, `AppKit`, `QuartzCore`, `ControlCenter`, and `MenuBarAgent` verifies the exact loaded binary UUID ([`src/menubar/image-uuid.c`](src/menubar/image-uuid.c)), selector encodings ([`src/menubar/appkit-method.c`](src/menubar/appkit-method.c)), and target instruction bytes ([`src/menubar/arm64-match.h`](src/menubar/arm64-match.h)) before writing a patch.
3. **Native retirement at production.** Native menu-bar outputs, title replicants, and Dock strip tiles are retired at production ([`src/menubar/server-outputs.c`](src/menubar/server-outputs.c), [`src/menubar/native-titles.c`](src/menubar/native-titles.c), [`src/dock/lifecycle.c`](src/dock/lifecycle.c)) so retired surfaces consume zero composition work.
4. **Preserve Apple system services.** Retiring the Dock strip keeps Spaces, Mission Control, Launchpad, and wallpaper running natively. `mak4-dockd` forwards unhandled `com.apple.dock.server` MIG messages to Dock and returns the receive right on exit ([`src/dock/server-handoff.c`](src/dock/server-handoff.c)).
5. **App-agnostic runtime rules.** Menu forwarding, window coverage, tray hosting, and window-button hooks operate on general AppKit and SkyLight contracts across all applications.

## Where to Change X

| Task | Primary Source Files | Overview Documentation |
| --- | --- | --- |
| Change panel layout, coverage, or animation | [`src/panel/panel-host.c`](src/panel/panel-host.c), [`src/panel/host-state.c`](src/panel/host-state.c), [`src/menubar/panel-geometry.c`](src/menubar/panel-geometry.c), [`src/menubar/window-coverage.c`](src/menubar/window-coverage.c) | [`docs/Overviews/Panel.md`](docs/Overviews/Panel.md) |
| Tune or debug panel Kawase blur & material | [`src/menubar/kawase.c`](src/menubar/kawase.c), [`src/menubar/panel-material.c`](src/menubar/panel-material.c), [`src/menubar/panel-background.c`](src/menubar/panel-background.c) | [`docs/Overviews/Blur.md`](docs/Overviews/Blur.md) |
| Add or run a pure-C unit test (no SIP change) | [`tests/`](tests/), [`src/dock/frame-piece.c`](src/dock/frame-piece.c), [`src/menubar/wifi-level.c`](src/menubar/wifi-level.c), [`src/menubar/menu-model.c`](src/menubar/menu-model.c) | [`docs/Overviews/Implementation.md`](docs/Overviews/Implementation.md) |
| Fix a KDE theme, colour, or icon mapping | [`src/theme-switch.c`](src/theme-switch.c), [`src/theme.c`](src/theme.c), [`src/icon-export.c`](src/icon-export.c), [`themes/icons.tsv`](themes/icons.tsv) | [`docs/Overviews/Themes.md`](docs/Overviews/Themes.md) |
| Port hooks to a new macOS build | [`src/menubar/image-uuid.c`](src/menubar/image-uuid.c), [`src/menubar/arm64-match.h`](src/menubar/arm64-match.h), [`src/menubar/appkit-method.c`](src/menubar/appkit-method.c), [`src/dock/import-page.c`](src/dock/import-page.c) | [`docs/Overviews/Implementation.md`](docs/Overviews/Implementation.md), [`docs/Overviews/Spaces.md`](docs/Overviews/Spaces.md) |
| Debug WindowServer menu retirement or fullscreen reveal | [`src/windowserver.c`](src/windowserver.c), [`src/menubar/server-outputs.c`](src/menubar/server-outputs.c), [`src/menubar/server-companions.c`](src/menubar/server-companions.c), [`src/panel/space-reveal.c`](src/panel/space-reveal.c) | [`docs/Overviews/Server-Retirement.md`](docs/Overviews/Server-Retirement.md), [`docs/Overviews/Spaces.md`](docs/Overviews/Spaces.md) |
| Debug Dock strip retirement or MIG handoff | [`src/dock/server-handoff.c`](src/dock/server-handoff.c), [`src/dock/compat-daemon.c`](src/dock/compat-daemon.c), [`src/dock/frame-gate.c`](src/dock/frame-gate.c), [`src/dock/lifecycle.c`](src/dock/lifecycle.c) | [`docs/Overviews/Dock.md`](docs/Overviews/Dock.md) |
| Debug system tray rendering, clicks, or popups | [`src/menubar/status.c`](src/menubar/status.c), [`src/menubar/status-transport.c`](src/menubar/status-transport.c), [`src/panel/tray-grid.c`](src/panel/tray-grid.c) | [`docs/Overviews/Tray.md`](docs/Overviews/Tray.md), [`docs/Overviews/Status-Items.md`](docs/Overviews/Status-Items.md) |
| Debug KDE window buttons | [`src/buttons/runtime.c`](src/buttons/runtime.c), [`src/buttons/controller.c`](src/buttons/controller.c), [`src/buttons/contract.c`](src/buttons/contract.c) | [`docs/Overviews/Window-Buttons.md`](docs/Overviews/Window-Buttons.md) |
