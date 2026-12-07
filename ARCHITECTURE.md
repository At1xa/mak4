# mak4 Architecture

`mak4` replaces Apple's native menu bar and Dock task strip with a KDE Plasma panel on macOS (targeting macOS 27.2.1 build `26B131` on Apple silicon) while preserving native WindowServer, Dock, and system services.

The system splits into four boundary zones: a CLI control plane, a user-space replacement host plus compatibility daemon, narrow runtimes injected into macOS system processes behind fail-closed UUID and instruction gates, and an offline pure-C zone that builds and tests without disabling SIP.

## 1. Bird's-Eye Process & Boundary Map

```mermaid
flowchart TB
    subgraph control["Control Plane"]
        cli["mak4 CLI (src/mak4.c)"]
        inject["Mach Injector & UUID Gate (src/inject/)"]
        wsctl["WindowServer Controller (src/windowserver.c)"]
        themectl["Theme Switcher (src/theme.c, src/theme-switch.c)"]
    end

    subgraph host["Replacement Host & Compat Daemon"]
        panel["panel Host (src/panel/, src/menubar/ views: Plasma panel per Space, Global Menu, System Tray, Task Manager, Clock)"]
        dockd["mak4-dockd (src/dock/compat-daemon.c)"]
    end

    subgraph injected["Injected macOS System Processes (UUID + instruction gated)"]
        ws["WindowServer (server-outputs.c, server-companions.c, kawase.c, window-drag.c)"]
        dock["Dock (server-handoff.c, frame-gate.c, lifecycle.c, minimize-target.c, menubar-fade.c)"]
        finder["Finder (src/finder/: folder previews & KDE defaults)"]
        apps["AppKit Apps & Status Owners (src/menubar/ forwarding, src/buttons/ KDE buttons)"]
    end

    subgraph offline["Offline / No-SIP Safe Zone (make test AUTO_INSTALL=0)"]
        svg["SVG & Icon Tooling (src/kde-svg.c, src/icon-*.c, src/theme*.c)"]
        pure["Pure-C Modules (frame-piece.c, wifi-level.c, menu-model.c, window-coverage.c)"]
        tests["Unit & Contract Tests (tests/)"]
    end

    cli -->|"dispatches"| inject
    cli -->|"manages"| wsctl
    cli -->|"runs"| themectl
    cli -->|"posix_spawn & kqueue"| panel

    wsctl -->|"Mach task injection + request file"| ws
    inject -->|"Mach task injection"| dock
    inject -->|"Mach task injection"| finder
    inject -->|"Mach task injection"| apps

    dock -->|"com.apple.dock.server MIG handoff"| dockd
    dockd -->|"forwarded MIG requests"| dock
    panel -->|"fade pairs (msg 3) & Dock session"| dock

    ws -->|"org.mak4.panel.reveal (Darwin notify)"| panel
    apps -->|"authenticated Mach pixel/control stream"| panel
    panel -->|"remote-open & slot frames"| apps
    apps -->|"AppKit provider (buttons)"| apps

    themectl -->|"assets/ + panel.json"| panel
    themectl -->|"assets/ + IconServices cache"| finder
    svg -->|"exported artwork"| themectl
    tests -.->|"verifies offline"| pure
    tests -.->|"verifies offline"| svg
```

### Zone Summary

- **Control Plane:** [`src/mak4.c`](src/mak4.c) owns command dispatch, aggregate toggles, and process lifecycle. [`src/inject/`](src/inject/) performs arm64e Mach task injection and pointer-authenticated bootstrap. [`src/windowserver.c`](src/windowserver.c) stages content-hashed runtimes and communicates with `WindowServer` via an event-driven request file. [`src/theme.c`](src/theme.c) and [`src/theme-switch.c`](src/theme-switch.c) coordinate theme installation, asset export, and live reload.
- **Replacement Host & Compat Daemon:** The `panel` host ([`src/panel/`](src/panel/) and [`src/menubar/`](src/menubar/) views) renders one Plasma panel window per desktop Space and fullscreen WallSpace, composing Global Menu titles, System Tray cells, Task Manager entries, and the clock. `mak4-dockd` ([`src/dock/compat-daemon.c`](src/dock/compat-daemon.c)) holds the handed-off `com.apple.dock.server` MIG receive right while the panel runs, serving registration and labels directly and forwarding remaining requests to Dock.
- **Injected macOS System Processes:** Every native hook validates the target Mach-O `Image UUID`, selector encodings, and instruction signatures before patching:
  - `WindowServer`: retires native menu-bar output production ([`src/menubar/server-outputs.c`](src/menubar/server-outputs.c)), manages fullscreen companion placement and `org.mak4.panel.reveal` notices ([`src/menubar/server-companions.c`](src/menubar/server-companions.c), [`src/menubar/companions.c`](src/menubar/companions.c)), replaces panel backdrop blur with KWin dual Kawase passes ([`src/menubar/kawase.c`](src/menubar/kawase.c)), and enforces drag exclusion ([`src/menubar/window-drag.c`](src/menubar/window-drag.c)).
  - `Dock`: hands off `com.apple.dock.server` ([`src/dock/server-handoff.c`](src/dock/server-handoff.c)), gates strip animation and tile allocation ([`src/dock/frame-gate.c`](src/dock/frame-gate.c), [`src/dock/lifecycle.c`](src/dock/lifecycle.c)), completes minimizes without the native strip ([`src/dock/minimize-target.c`](src/dock/minimize-target.c)), and mirrors Mission Control fade alpha onto panel and tray windows ([`src/dock/menubar-fade.c`](src/dock/menubar-fade.c)) while keeping Spaces, Mission Control, Launchpad, and wallpaper intact.
  - `Finder`: supplies folder picture previews and KDE defaults ([`src/finder/`](src/finder/)).
  - `AppKit Apps & Status Owners`: forward menu titles and status items over Mach transport ([`src/menubar/`](src/menubar/)) and install KDE window buttons via an AppKit provider ([`src/buttons/`](src/buttons/)).
- **Offline / No-SIP Safe Zone:** Contributors can edit and verify SVG/icon tooling ([`src/kde-svg.c`](src/kde-svg.c), [`src/icon-export.c`](src/icon-export.c), [`src/icon-fit.c`](src/icon-fit.c), [`src/theme.c`](src/theme.c)), pure-C layout and protocol modules ([`src/dock/frame-piece.c`](src/dock/frame-piece.c), [`src/menubar/wifi-level.c`](src/menubar/wifi-level.c), [`src/menubar/menu-model.c`](src/menubar/menu-model.c), [`src/menubar/window-coverage.c`](src/menubar/window-coverage.c)), and unit tests ([`tests/`](tests/)) with `make test AUTO_INSTALL=0` on a stock macOS system with SIP enabled.

## 2. Concrete Dataflows

### Menu & Tray Interaction Path

```mermaid
flowchart LR
    owner["Status / Menu Owner (AppKit app, ControlCenter, MenuBarAgent)"]
    transport["Authenticated Mach Transport (src/menubar/status-transport.c, status-offer.c)"]
    panel["panel Host (src/panel/panel-host.c, tray-grid.c)"]
    action["Click / AX Action (remote-open, slot frame, native popup anchor)"]

    owner -->|"titles, IOSurface pixels, metadata"| transport
    transport -->|"ordered Mach messages"| panel
    panel -->|"renders KDE menu & tray cell"| action
    action -->|"forwarded over owner control port"| owner
```

- Owners publish menu titles ([`src/menubar/bar.c`](src/menubar/bar.c)) and immutable IOSurface status frames ([`src/menubar/status-pixels.c`](src/menubar/status-pixels.c)) over an authenticated Mach channel ([`src/menubar/status-transport.c`](src/menubar/status-transport.c)).
- The `panel` host lays out Global Menu titles and the KDE tray grid ([`src/panel/tray-grid.c`](src/panel/tray-grid.c)) and pushes settled slot frames back to owners without blocking.
- User clicks and accessibility actions route back to the owner's control port (`remote-open`) or native status-item view so NSMenu tracking, validation, and Control Center popups anchor to the visible panel cell.

### Theme Switch & Asset Pipeline

```mermaid
flowchart LR
    cmd["mak4 -t NAME (src/theme-switch.c)"]
    sources["KDE Sources & Icon Map (Plasma/icon themes, themes/icons.tsv)"]
    exporters["Parallel Exporters (panel-export, tasks-export, buttons-export, aurorae-export, icon-export)"]
    output["Exported Assets & Config (assets/ + panel.json)"]
    reload["Live Reload (panel host, buttons, Finder/IconServices)"]

    cmd -->|"resolves theme & colour scheme"| sources
    sources -->|"renders SVGs & colour tables"| exporters
    exporters -->|"atomic publish"| output
    output -->|"preserves non-colour settings"| reload
```

- `mak4 -t NAME` ([`src/theme-switch.c`](src/theme-switch.c)) resolves local or remote KDE Plasma themes, icon themes, and colour schemes alongside [`themes/icons.tsv`](themes/icons.tsv).
- Parallel exporters (`panel-export`, `tasks-export`, `buttons-export`/`aurorae-export`, `icon-export`) render theme assets and publish complete generations atomically ([`src/cache-publish.c`](src/cache-publish.c)) into `assets/` while updating colour arrays in `panel.json`.
- Active modules reload against the new generation without recompiling or losing non-colour panel settings.

## 3. Architecture Invariants

1. **No CG/SLS client display APIs inside `WindowServer`.** Server-side runtimes ([`src/menubar/server-outputs.c`](src/menubar/server-outputs.c), [`src/menubar/server-companions.c`](src/menubar/server-companions.c), [`src/menubar/kawase.c`](src/menubar/kawase.c)) operate strictly on admitted server objects and QuartzCore/SkyLight internals; client display APIs belong in the `panel` host or CLI.
2. **Fail-closed Mach-O `Image UUID` + instruction verification before every native patch.** Every hook in `WindowServer`, `Dock`, `AppKit`, `QuartzCore`, `ControlCenter`, and `MenuBarAgent` verifies the exact loaded binary UUID ([`src/menubar/image-uuid.c`](src/menubar/image-uuid.c)), selector encodings ([`src/menubar/appkit-method.c`](src/menubar/appkit-method.c)), and target instruction bytes before writing a single patch. Mismatches refuse installation cleanly.
3. **Native retirement, not alpha-0 hiding.** Native menu-bar outputs, title replicants, and Dock strip tiles are retired at production ([`src/menubar/server-outputs.c`](src/menubar/server-outputs.c), [`src/menubar/native-titles.c`](src/menubar/native-titles.c), [`src/dock/lifecycle.c`](src/dock/lifecycle.c)) rather than left rendering invisibly at zero alpha.
4. **Preserve Apple system services.** Retiring the Dock strip keeps Spaces, Mission Control, Launchpad, and wallpaper running natively. `mak4-dockd` forwards unhandled `com.apple.dock.server` MIG messages to Dock and returns the receive right on exit ([`src/dock/server-handoff.c`](src/dock/server-handoff.c)).
5. **App-agnostic runtime rules.** Menu forwarding, window coverage, tray hosting, and window-button hooks operate on general AppKit/SkyLight contracts rather than per-application special cases.

## 4. Entry Points & "Where to Change X"

| Task | Primary Source Files | Overview Documentation |
| --- | --- | --- |
| Change panel layout, coverage, or animation | [`src/panel/panel-host.c`](src/panel/panel-host.c), [`src/panel/host-state.c`](src/panel/host-state.c), [`src/menubar/panel-geometry.c`](src/menubar/panel-geometry.c), [`src/menubar/window-coverage.c`](src/menubar/window-coverage.c) | [`docs/Overviews/Panel.md`](docs/Overviews/Panel.md) |
| Tune or debug panel Kawase blur & material | [`src/menubar/kawase.c`](src/menubar/kawase.c), [`src/menubar/panel-material.c`](src/menubar/panel-material.c), [`src/menubar/panel-background.c`](src/menubar/panel-background.c) | [`docs/Overviews/Blur.md`](docs/Overviews/Blur.md) |
| Add or run a pure-C unit test (no SIP change) | [`tests/`](tests/), [`src/dock/frame-piece.c`](src/dock/frame-piece.c), [`src/menubar/wifi-level.c`](src/menubar/wifi-level.c), [`src/menubar/menu-model.c`](src/menubar/menu-model.c) | [`docs/Overviews/Implementation.md`](docs/Overviews/Implementation.md) |
| Fix a KDE theme, colour, or icon mapping | [`src/theme-switch.c`](src/theme-switch.c), [`src/theme.c`](src/theme.c), [`src/icon-export.c`](src/icon-export.c), [`themes/icons.tsv`](themes/icons.tsv) | [`docs/Overviews/Themes.md`](docs/Overviews/Themes.md) |
| Port hooks to a new macOS build | [`src/menubar/image-uuid.c`](src/menubar/image-uuid.c), [`src/menubar/appkit-method.c`](src/menubar/appkit-method.c), [`src/dock/import-page.c`](src/dock/import-page.c) | [`docs/Overviews/Implementation.md`](docs/Overviews/Implementation.md), [`docs/Overviews/Spaces.md`](docs/Overviews/Spaces.md) |
| Debug WindowServer menu retirement or fullscreen reveal | [`src/windowserver.c`](src/windowserver.c), [`src/menubar/server-outputs.c`](src/menubar/server-outputs.c), [`src/menubar/server-companions.c`](src/menubar/server-companions.c), [`src/panel/space-reveal.c`](src/panel/space-reveal.c) | [`docs/Overviews/Spaces.md`](docs/Overviews/Spaces.md) |
| Debug Dock strip retirement or MIG handoff | [`src/dock/server-handoff.c`](src/dock/server-handoff.c), [`src/dock/compat-daemon.c`](src/dock/compat-daemon.c), [`src/dock/frame-gate.c`](src/dock/frame-gate.c), [`src/dock/lifecycle.c`](src/dock/lifecycle.c) | [`docs/Overviews/Dock.md`](docs/Overviews/Dock.md) |
| Debug system tray rendering, clicks, or popups | [`src/menubar/status.c`](src/menubar/status.c), [`src/menubar/status-transport.c`](src/menubar/status-transport.c), [`src/panel/tray-grid.c`](src/panel/tray-grid.c) | [`docs/Overviews/Tray.md`](docs/Overviews/Tray.md) |
