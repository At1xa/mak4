# MAK4-THEMES(7)

## NAME

mak4-themes - theme selection, role-based artwork and the Oxygen fallback

## DESCRIPTION

mak4 renders the selected KDE Plasma theme. Oxygen is the default and fallback
when no other theme is selected. Oxygen is not bundled with mak4: the running
system supplies theme artwork, and the build exports fallback assets from the
pinned KDE sources.

Artwork is selected by role, not by product name: panel frame and mask, task
frame, window buttons, tray icons, folder icons and colours. A role the selected
theme does not define falls back to the default theme. The current implementation
still resolves fixed `assets/oxygen-*` directories and `themes/oxygen.tsv`;
general theme selection is tracked in [KDE themes](../PANEL_CHECKLIST.md#kde-themes).

Selection order:

1. Explicit build or configuration selection.
2. The selected KDE Plasma theme and colour scheme.
3. Oxygen fallback.

The existing `panelAssets` and `taskAssets` configuration keys select exported
theme directories containing `pieces.tsv` and PNG artwork. They must keep working
after role-based selection is added.

Colours come from the selected colour scheme when the theme does not define them.
Blur strength and adaptive transparency come from the theme's `BlurBehindEffect`
and `AdaptiveTransparency` entries when present.

Frame artwork follows KSvg FrameSvg semantics: tiling, stretched borders and
fixed margins/insets. A whole-frame stretch is not equivalent. See
[compact artwork](PANEL_RASTERS.md#compact-artwork).

## FILES

`themes/oxygen.tsv` - current icon-target mapping.

`assets/build-oxygen.sh`, `assets/build-tray.sh` - current asset export.

`src/dock/frame.hpp` - current FrameSvg composition.

`src/panel/task-theme.c` - task artwork roles.

`src/panel/panel-host.mm` - `panelAssets` and `taskAssets` defaults and loading.

## SEE ALSO

[Panel checklist](../PANEL_CHECKLIST.md#kde-themes), [tray](TRAY.md),
[panel rasters](PANEL_RASTERS.md), [implementation map](NOTES.md).
