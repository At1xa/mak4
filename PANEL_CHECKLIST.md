# MAK4-PANEL(7)

## NAME

mak4-panel — current replacement coverage and native menu-bar retirement checklist

## DESCRIPTION

The installed panel supplies the bar's desired visible components. Native bar
retirement is incomplete. This checklist records the current implementation and
remaining work only. A checked item means the stated boundary is implemented;
it does not certify unrelated owners or untested configurations.

Retirement means stopping native rendering, registration and recreation while
preserving the replacement and reversible restoration. Transparency, hidden
views, empty native windows, offscreen native bar outputs and covering Apple's
bar do not meet that condition. Offscreen **mak4-owned rendering sources** are
part of the replacement compositor, not evidence of native retirement.

WindowServer remains the system compositor. Retire its Apple menu-bar producers,
not the WindowServer process. General WindowServer window/Space services and
system data/action services may remain in use without retaining Apple's bar.

## FUNCTIONAL COVERAGE

- [x] One host-owned composition per native menu Space: Oxygen background,
  application icons, global application menu, tray and inert KDE clock.
- [x] Host-owned docking/floating geometry and animation; components share body
  coordinates, a fixed native envelope and one graphics transaction.
- [x] App menus use native menu models/actions with replacement labels; scoped
  tracking supports selection, switching, dismissal and keyboard input.
- [x] Tray roots supply live hosted surfaces; pointer events and current popup
  anchors are forwarded to their owners. Integrated tray copies are live layers.
- [x] Panel height is published through WindowServer's display metric; the live
  display reports 48 pt, matching the configured body thickness.
- [x] Fullscreen reveal and Mission Control fade are connected to native events.
  These connections remain retirement dependencies below.
- [x] App-icon context menus, persistent panel size, installed on/off/status/toggle
  and restoration paths exist.
- [x] Desktop/fullscreen presentation, Space switching, tray interaction, app-menu
  tracking and docking/undocking are implemented. Repeat these checks after
  native producer retirement, including display/scale changes, input-source
  changes and new status items.


## NATIVE OWNERSHIP

| Owner / boundary | Current implementation | Remaining retirement work |
|---|---|---|
| AppKit application title windows | Producer retirement is active in all six loaded app runtimes; each reports zero native title windows; unsupported admission is rejected before applying replacement | Cover app launch/relaunch, menu/display changes and owners unavailable to injection |
| AppKit menu publication and presentation | Menu models/tracking are reused; native presentation/reveal objects and publication machinery remain | Separate menu data/actions from native bar publication and presentation; prove remaining publication cannot recreate Apple outputs |
| WindowServer menu-bar outputs | Seven native `Menubar` outputs remain in normal operation; mak4 owns separate composed output windows. `mak4 menubar outputs-retire` gates creation into the native null-output branch and rebuilds every menu Space. Live, its companion placement reveals fullscreen title bars under the panel on real pointer-at-top (`outputs-trace`); status windows break | Connect it to `panel on`/`off` once overview fade and the status lifecycle work without outputs; maintain the panel's general WindowServer connection |
| WindowServer height / work area | Native display metric is published; app runtimes also adjust `NSScreen.visibleFrame` | Verify height, window placement, drag limits, titlebar clearance and notifications without any native bar output; remove redundant client adjustments only after proof |
| AppKit system-status registration / cloning | Nine original system slots remain; tray content is hosted separately. Without native outputs WindowServer clips these windows to 0×0 and popups/actions stop | Replace registration, ordering, visibility, replication and recreation with a mak4 compatibility lifecycle; retire original windows and clones |
| ControlCenter | Seven hosted entries, including an inert clock entry; replacement clock is drawn by the host | Retire native bar/clock producers while retaining required system state/actions and popup behavior |
| TextInputMenuAgent | One hosted entry; original system slot remains | Retire native registration; preserve input-source selection, updates and popup/input behavior |
| SystemUIServer | Process is running; status runtime is unavailable in the live query | Inventory actual menu extras and their producer APIs; running alone does not prove bar ownership or replacement coverage |
| Spotlight / AirPlayUIAgent | Processes are running; current audit does not establish independent bar-item coverage | Identify whether each publishes bar items directly or through another owner; replace any required item before retiring its producer |
| Fullscreen reveal | Host and app runtimes consume native bar visibility, reveal progress and native `Menubar` movement | Replace bar-dependent reveal policy/progress with a proved WindowServer/Space contract that works after native output teardown; companions are placed inside WindowServer only |
| Mission Control / Dock | Native overview notifications and Dock menu-bar alpha transactions drive the composed panel | Prove the fade source survives bar retirement or connect the whole panel to the underlying overview transaction independently |
| Notifications | Notification services remain native; panel height is published | Verify banner placement and fullscreen behavior after bar retirement; notification widgets/actions remain excluded |

The live census establishes native production, not complete ownership discovery.
It classifies WindowServer `Menubar` outputs and selected system slots; it does
not enumerate every third-party registration or establish producer teardown.
Exact interfaces and source locations: [native menu ownership](research/MENU_BAR_RETIREMENT.md).

## RETIREMENT ORDER

1. [x] Map the current dependencies: native title/publication producers, status
   registration and wake/recreation paths, WindowServer output lifecycle, reveal,
   fade, height and restoration. Distinguish OS services from bar producers.
2. [x] Verify the shutdown design's premise with the smallest admitted-build
   probe: can native bar production stop while the existing composed panel,
   height, Space lifecycle, input, reveal and fade continue? Record the actual
   teardown and recreation contracts before installing a producer gate.
   `outputs-retire` keeps WindowServer, height, Spaces, global menu and tasks
   working; fullscreen companion placement and status windows depend on the
   output (see the [ownership map](research/MENU_BAR_RETIREMENT.md)).
3. [ ] Give the Mission Control overview fade an output-independent contract.
   Fullscreen reveal is done: title-bar companions are placed inside WindowServer
   while outputs are retired (`server-companions.hpp`, installed by `outputs-retire`)
   and, verified live with a physical mouse, reveal to `y=48` under the panel and
   back as the native animation runs. Companion placement is the only supported
   method (see [fullscreen companion placement](research/MENU_BAR_RETIREMENT.md#fullscreen-companion-placement)).
   The remaining output-independence work is the overview fade.
4. [ ] Replace status registration and recreate/wake handling. Preserve native
   item APIs as compatibility inputs, settings/order, custom views, actions,
   drag/hold semantics, accessibility and owner restart behavior. Close native
   slots/clones through their verified lifecycle without losing saved state.
5. [ ] Retire remaining app-side bar publication/rendering and the WindowServer
   bar producer. Remove existing outputs and prevent creation on new desktop,
   fullscreen, display, appearance and front-application changes.
6. [x] Require admitted title-producer retirement; reject unsupported integrated
   replacement before changing the active runtime. No title-view hiding fallback.
7. [ ] Remove or isolate native bar styling/suppression commands from the
   replacement path; they remain outside the retirement contract.
8. [ ] Verify shutdown and restoration together: no native outputs/slots/clones,
   no native producer recreation, preserved system settings and item order,
   new app/owner support, crash/restart recovery and exact `mak4 off` restoration.
9. [ ] Recheck installed performance: interactions at most 50 ms; on/off target
   under one second, with password-entry time reported separately. Cached layout
   timing is not complete animation or interaction timing.

## PERL AND PYTHON REPLACEMENT

This is a planned dependency cleanup, not implemented behavior. Keep native
menu-bar retirement as the primary workstream. Use focused C/C++ changes; no
LuaJIT runtime is needed for these operations. Retain Bash for build wrappers
where it only invokes existing native tools.

### Scope

Replace direct Perl calls in `mak4` and `scripts/agents.sh`, and implicit Perl
through `shasum` in `Makefile`, `mak4`, `scripts/install.sh`, `scripts/backup.sh`,
`src/menubar/inject.sh` and `tests/reveal-native.sh`.

Replace these six Python entry points outside REA:

| Entry point | Replacement boundary |
| --- | --- |
| `research/tools/admin-pass` | Native expiring privilege broker/client; installation and `MAK4_ADMIN_PASS` integration |
| `research/tools/wifi-scale` | Make target plus small Bash launcher for the existing `.mm` probe |
| `research/tools/controlcenter-probe` | Build/sign its native library and client through make; preserve CLI and content-addressed dylib identity |
| `research/tools/controlcenter-check` | Objective-C++ geometry/action/restoration fixture using native JSON handling |
| `research/tools/custom-status-probe` | Native or Bash build launcher preserving the scoped Swift module-map overlay; no Python orchestration |
| `research/tools/kawase-sigma` | C++ numeric tool replacing Python and NumPy |

Leave REA itself, its packages and its integration tools unchanged:
`research/tools/rea`, `rea-session`, `rea-swiftc`, `rea-control-center` and
`reverse`. Merely living under `research/tools` does not make a tool part of REA;
the six above perform independent work. This scope removes Python launchers,
not the disposable SwiftUI fixture used by `custom-status-probe`.

### Ordered changes and acceptance

1. [ ] **Native clocks and timeouts.** Extend existing native command-support
   tooling (consider `src/stat.c`) rather than introducing separate interpreters.
   Supply monotonic integer timestamps to Bash and use shell integer subtraction
   instead of Perl floating-point arithmetic in `now()` and `pmark()`. Keep
   password-entry timing separate and retain timing labels/units. A small clock
   subcommand is an intermediate step: it removes Perl but still spawns a process;
   do not claim it eliminates subprocess overhead. Replace the agent alarm with
   native child supervision, preserving working directory, redirected logs and
   exit status. Define timeout status and cancellation explicitly; account for
   descendants so a timed-out turn cannot keep changing the checkout. Check normal
   exit, signal exit, interrupted waits, timeout and child cleanup with disposable
   processes, and compare timing behavior before/after.
2. [ ] **Native hashing.** Reuse native digest APIs and remove every non-REA
   `shasum` invocation. Support SHA-256 and the existing default SHA-1 used for
   backup ref identity; do not accidentally change that to SHA-256 while removing
   Perl. Preserve stdin hashing, ordered multi-file manifests, filename handling,
   locale-independent output, truncated content IDs and missing-file errors.
   Make-generated status class names hash manifest text and then hash it again;
   preserve this identity contract or deliberately update all consumers together.
   Build the hash tool before any target whose recipe needs it; include installed
   use paths and bootstrap builds. Verify known vectors and actual manifests,
   including spaces in filenames, plus backup ref reuse and native-library IDs.
3. [ ] **Native admin session.** Compare `admin-pass` with `src/root.c` before
   sharing implementation: they have different executable allowlists, protocols,
   lifetimes and stdio handling. Prefer shared bounded socket/process primitives
   with a separate explicit session mode over broadening normal root permissions.
   Preserve start/run/status/stop, UID peer checks, executable restrictions,
   request limits, one-hour/idle expiry, child timeout, output and return codes,
   state/socket cleanup and cancellation without automatic password retries.
   Update `src/cli.sh` and installation together. Verify protocol rejection,
   disconnects and timeout paths in an unprivileged own-process fixture first;
   privileged integration must use disposable commands and restore its state.
4. [ ] **Native probe build paths.** Move `wifi-scale` and `controlcenter-probe`
   builds into make and replace their Python launchers with Bash or a shared native
   launcher. Preserve source/header/compiler/flag invalidation and signing;
   content-hashed probe dylibs must remain distinct across live loads. For
   `custom-status-probe`, generate the Swift VFS overlay through a scoped native
   helper if required, without modifying SDK module maps. Preserve its JSON output
   argument and cache invalidation. Check paths with spaces, incremental rebuilds,
   compiler failures and invalid arguments before running native probes.
5. [ ] **Native Control Center check.** Port the orchestration and assertions in
   `controlcenter-check` into an Objective-C++ opt-in fixture, reusing existing
   probe clients and Foundation JSON parsing. Preserve explicit PID/module input,
   no-popup behavior, geometry tolerances, native/host root identity checks and
   restoration on every failure path. Source contains old independent-preview
   assumptions: reconcile with current tray ownership before asserting coverage.
   Keep it outside default tests; use the installed runtime and check the panel
   before live changes. Do not toggle user settings or treat synthetic input as
   proof of physical interaction behavior.
6. [ ] **Native blur calculator.** Port `kawase-sigma` to C++ double-precision
   arrays with its existing bilinear sampling, edge clamping, level sizes,
   strength-table generation, normalization and second-moment calculation.
   Preserve the implemented arithmetic; do not silently correct edge behavior
   during the language port. Compare all 15 strengths against a captured numeric
   reference with explicit tolerances. This removes the independent NumPy need;
   no image rendering/comparison is needed.
7. [ ] **Final dependency audit.** Search tracked executable sources, build rules
   and launchers for Perl/Python shebangs, direct and generated invocations,
   `shasum` and NumPy imports. Allow only the named REA exclusions; inspect false
   matches such as Objective-C `superlayer`. Verify installed helper paths as well
   as checkout paths. Update dependency/candidate documentation and retire obsolete
   entry points only after their callers use the replacements. Do not claim removal
   of Python/Perl internal to external agent clients or excluded REA packages.

For each runtime change, run `make test AUTO_INSTALL=0`, appropriate focused
checks, `make install`, then make a focused commit. Before live changes run
`pgrep -fl 'panel-items panel'`, preserve windows/settings and restore test state.
Documentation-only planning requires link/content validation, not runtime tests.

## SCOPE AND CONSTRAINTS

- Keep WindowServer and the system's non-bar services running. Native Dock service
  replacement is separate work; it must not displace menu-bar retirement.
- Dock-strip/service ownership, wallpaper ownership, other KDE themes and global
  menus in window decorations remain separate workstreams.
- Excluded features: Apple-logo menu, hot corners/settings adapters, widgets,
  clock actions and Finder/Notification Centre clock actions.
- Use KDE source/assets for appearance and exact-build REA for private contracts.
  Validate UUIDs, signatures and instruction bytes; use own-process probes first.
- No app-specific exceptions, autohide workaround or transparency-based shutdown.
  Keep AMFI enabled and preserve browser compatibility.
- Never call CG/SLS client display APIs inside WindowServer. Never use session
  destruction as bar retirement. Check the live panel before state-changing tests
  and restore test state. Current audit/checklist work does not shut anything down.

## SEE ALSO

[Implementation map](research/NOTES.md),
[native menu ownership](research/MENU_BAR_RETIREMENT.md),
[native Space contracts](research/NATIVE_BAR_SPACES.md),
[tray contract](research/TRAY.md), [native analysis](research/REA.md).
