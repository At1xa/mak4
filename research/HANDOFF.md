# Current agent handoff

Branch: `menubar-replacement`. Tested platform: macOS 14.5, Apple silicon.
The desktop uses the native menu bar with injected Oxygen artwork. Replacement
previews are off after validation. Keep T3 running. Work is local; no PR exists.

## Product requirements

- Native menu/status compatibility with Oxygen panel artwork and icons.
- Widgets excluded.
- Default: attached thin top bar, one desktop-facing separator.
- Configurable thicker Plasma-style panel and complete Oxygen frame.
- Dock applications/items inside the thicker panel, excluding Trash: pending.
- Floating panel: optional later integrated mode; preview geometry supports it.
- Full native-or-better input latency and total resource use are acceptance gates.

## Implemented

App-menu preview: original NSMenu actions and native submenu tracking, cached
CoreText model shared across displays, event-driven mutations, root mouse/arrow
switching, accessibility press/cancel, cancellation and safe restoration.

Status preview: intact native view hosting, opt-in custom views, event-driven
new-item adoption, width/visibility updates, native cross-owner spacing when
slots fit, restoration across runtime builds. `packedGroups` marks local packing.
Native Cmd-drag runs within the real native bar's vertical span.

Control Center: scoped public window-setter hook bounds native module placement;
restore reanchors open modules vertically. Native dimensions and shadow margin
are preserved. Five active module types pass three-position live checks;
inactive Now Playing preserves its no-popup behavior.

Wi-Fi: public and native events share coalesced RSSI reads. Session/interface
checks reject stale delivery. Typed native hooks restore and forward correctly.
ThreadSanitizer and actual native callback delivery are verified.

Menu configuration commands use the loaded owner's main-loop CFMessagePort.
Initial loading uses the native injector and scoped sandbox extensions. Runtime
input/drawing do not use IPC. Source entrypoints and tools are in [NOTES.md](NOTES.md).

## Verification

```bash
make test
make test-menubar-bar test-menubar-events test-menubar-control-port
make test-menubar-status test-menubar-multi-owner test-menubar-status-native
make test-menubar-titles-native
```

Run foreground checks sequentially with a visible native menu bar. Recorded scope:
[controlcenter-compatibility-2026-10-17.json](controlcenter-compatibility-2026-10-17.json).
Raw live module matrix: `research/local/controlcenter-modules-final-pass2/`.
Current test evidence is scoped; full replacement performance remains unproven.

## Remaining work

1. Shared Oxygen background and consistent configuration for menu/status panels.
2. Cross-owner compressed layout and automatic instrumentation of new owners.
3. Keyboard/AX module opening, right/Option-click, active media, open-module
   resizing/movement, physical dragging and restore during drag.
4. Multiple displays/scales, RTL, hotplug, Spaces and fullscreen; real VoiceOver.
5. Native-bar suppression and screen reservation with safe restoration.
6. Thicker-panel Dock items without Trash, and integrated floating mode.
7. Whole-system latency/CPU/GPU/memory/wakeup gates, then retire redundant paths.

The raw injector can retain initial-load mappings when worker exit is unconfirmed.
The loaded-runtime control channel avoids further worker loads for commands.

## Tools and operation

Use [REA.md](REA.md) for the pinned REA/Ghidra workflow. Claude CLI model `opus`
selects Opus 5.5; OpenCode model is `opencode/big-pickle`. Delegate bounded source
areas and inspect their output before applying findings. Keep helper transcripts
in ignored `research/local/`. All Markdown reports current state only.

Administrator commands can share one authenticated pass:

```bash
research/tools/admin-pass start
MAK4_ADMIN_PASS=1 ./mak4 menubar status
research/tools/admin-pass stop
```

The broker uses a peer-UID-checked UNIX socket, an executable allowlist and
expiry. Homebrew and ordinary app-owner preview commands run as the login user.
