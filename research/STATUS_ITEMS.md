# MAK4-STATUS-ITEMS(7)

## NAME

mak4-status-items - windowless status items drawn by the panel

## SYNOPSIS

The panel is one window per menu Space. Global Menu titles and tray items are
drawn inside it from data their owners publish. Owners keep their models and
actions; nothing of theirs is on screen, hidden, transparent or parked off screen.

## DESCRIPTION

### Rules

- One panel window per menu Space holds background, tasks, Global Menu, tray and
  clock. No second window per item, per owner or per layer.
- No proxies: no CALayerHost copies, captured images of live windows or
  duplicate windows. A native component is replaced or retired, never hidden by
  transparency, alpha zero, off-screen placement or covering.
- Idle cost: with nothing changing, the panel and the processes it touches do no
  work; it redraws once a minute for the clock.
- Performance must at least match Apple's bar; the panel does less work than the
  native path wherever it can.
- C first, Objective-C where Cocoa is required, C++ only with a stated concrete
  advantage. Private contracts are recovered by exact-build REA and validated by
  the smallest own-process probe before use.

### Why the panel draws status items itself

Measured on macOS 14.5 (top floating 48 pt panel, 1440x900 pt display), quiet
idle measured in a background job with the terminal idle:

- Panel copies of owner windows held at system alpha zero: every owner repaint,
  even with identical pixels, invalidated the panel backdrop and re-ran its full
  blur, about 28 times per second (WindowServer 13.5 % against 3.7 % with
  Apple's bar). Removing the hidden sources and copies brought WindowServer to
  parity (3.4-3.9 % against 3.6 %).
- Owner windows at the slots then had to follow the panel by pushed frames:
  a frame of lag during animations, hiding and Space switches in the owner, and
  separate windows against the single-window rule.
- Retiring native outputs without the native status update left desktop Spaces
  at appearance 0, so AppKit kept a replicant of every status item and re-laid
  each one out per update; server-menu-status.hpp now gives every retired Space
  the panel's appearance.

Drawing published data inside the panel window removes all three: items move,
hide and switch Spaces with the panel because they are its layers, and a repaint
reaches the panel only when the item's pixels change.

### Model

Owner side, in the status runtime injected into each owner (status.mm):

- NSStatusBar and NSStatusItem are taken over so items create no AppKit status
  window and register nothing with WindowServer's system status bar.
- Each item's button or custom view lives in a windowless view hierarchy. It is
  rendered into an IOSurface only when its content changes; an unchanged
  rendering (byte comparison) publishes nothing.
- The runtime publishes per item: identity, length, scale, the surface and its
  accessibility description, through the owner's control port.
- APIs that need a window answer from the panel slot the host pushes:
  button.window and its frame and conversions, popUpStatusItemMenu:, the menu
  property and highlight, length, visibility, autosaved position and ordering,
  removal by drag.

Panel side (panel-host.mm):

- One layer per item in the panel window, its contents the owner's IOSurface,
  placed by the KDE tray geometry (tray-geometry.hpp).
- Presses, releases, hover and scrolling go to the owner with their timestamps
  and are judged as the owner's own events, as remote-open is for the Global Menu.
- Accessibility is exposed by the panel and forwards actions to the owner.
- Popups (menus, Control Center modules) anchor at the slot frame and popup edge
  the host already computes (kdePanel::popupEdge).

mak4's own Oxygen system icons (icons.cpp: Wi-Fi, Bluetooth, battery, sound,
keyboard, Now Playing, Control Center) are drawn by the panel from system state,
as KDE draws them; their owner is involved only to open its module.

The Global Menu already follows this model (bar.mm publishMenus, remote-open):
titles are drawn by the panel. Its owner keeps a closed model window that holds
the pushed slot for popup anchoring; that window is replaced by the same slot
answer as status items (stage 9).

### Contracts to recover

AppKit 14.5 (UUID 61f710be91323cc2883d066365fba1ad), each by exact-build REA,
then an own-process fixture:

- Item creation and installation: -[NSStatusBar _statusItemWithLength:withPriority:],
  -[NSStatusItem _initWithStatusBar:length:priority:systemInsertOrder:],
  -[NSStatusBar _insertStatusItem:], -[NSStatusBar _createStatusItemControlInWindow:].
- WindowServer registration: -[NSStatusItem _wakeStatusItem] and
  +[NSCGSStatusItem statusItemWithWindowID:...] (SLSSystemStatusBarRegisterWindow).
- Window-dependent behaviour: button, -[NSStatusBarWindow initForStatusItem:],
  popUpStatusItemMenu:, menu tracking highlight, _updateItemForCurrentMetrics,
  replicants (_updateReplicant:, replicantConfigs), autosave and visibility,
  drag removal (_startStatusItemDrag:).
- Control Center (UUID per research/REA.md): its StatusItem subclasses, SwiftUI
  hosting, and module placement from the status window frame (0x1000e1d00,
  research/TRAY.md#native-activation).
- Transport: IOSurface hand-off from owner to host (IOSurfaceCreateMachPort over a
  Mach message, or another sendable form), including sandboxed owners that
  cannot reach the host's port (remoteSurface::publish falls back to a
  distributed notification today).

Large decompilation jobs write to research/local/decompiled (AppKit,
ControlCenter); their logs are in research/local/status-item-rea.

## STAGES

Each stage builds, passes `make test AUTO_INSTALL=0`, is installed and checked
live, and is committed on its own. Until a stage covers an owner, that owner
keeps the current path; no stage adds a hidden or duplicate component.

1. REA of the contracts above; record addresses, instruction words and type
   encodings in this document. Own-process fixture: an app with one status item
   whose creation, button, menu and popover are observed without changes.
2. Transport probe: two own processes hand an IOSurface over, the receiver shows
   it as layer contents, an unchanged rendering sends nothing; a sandboxed
   sender's reachability is recorded.
3. Panel drawing for mak4's owned Oxygen views (status.mm owned views): the owner
   renders on change and publishes; the panel draws the item. The owner's source
   window for those items is no longer created.
4. Input for converted items: press, release, hover and scroll with timestamps;
   native actions and menus; popUpStatusItemMenu: at the slot.
5. Third-party items: custom views and SwiftUI (fixtures first, then Caffeine and
   Control Center's own items).
6. Control Center modules: placement from the slot frame; switching between
   modules as today (research/TRAY.md#panel-placement-and-switching).
7. Registration replacement: owners create no AppKit status window and register
   nothing with WindowServer. Owners started after `panel on` and restarted owners
   announce themselves to the host instead of WindowServer's 0x335 notification.
   `panel off` re-creates the native items exactly (order, visibility, autosave).
8. Accessibility, drag removal, ordering and visibility from the panel.
9. Global Menu model windows replaced by the same slot answer; accessibility of
   the panel-drawn titles.
10. System icons from state in the panel (icons.cpp logic moved to the host).
11. Removal of the interim paths: owner source windows (status.mm hostedInput,
    entry->host), DesktopCopies (space-windows.hpp), layer-context publication
    (remoteSurface::context) and MAK4RemoteSurfaceView slot geometry for the tray.

## VERIFICATION

- Idle: quiet measurement as in the reasons above; WindowServer, the panel and
  every owner at or below Apple's bar; kawase-status blur renders 0 per second.
- Window list: no owner window on screen, ordered out or off screen for a
  converted item (build/top-windows, CGWindowListCopyWindowInfo per owner).
- Behaviour: animation, fullscreen reveal, Space switches, Mission Control fade,
  popup anchoring, owner restart and exact `panel off` restoration.
- Visual acceptance is the user's; measurements and fixtures cover the rest.

## SEE ALSO

[Tray](TRAY.md), [native ownership](MENU_BAR_RETIREMENT.md),
[Space lifecycle](NATIVE_BAR_SPACES.md), [native analysis](REA.md),
[checklist](../PANEL_CHECKLIST.md).
