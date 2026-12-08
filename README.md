<!-- Logo: [![mak4 logo](.github/readme/logo.png)](#) -->

# mak4

KDE Plasma for macOS, drawn by macOS itself.

[Install](#install) · [Usage](#usage) · [Troubleshooting](#troubleshooting) ·
[Documentation](#documentation) · [Uninstall](#uninstall)

<!-- Hero: [![mak4 panel on macOS](.github/readme/hero.webp)](#) -->

mak4 replaces Apple's menu bar and Dock with a KDE Plasma panel and themes
Finder, window buttons and icons. It does not draw a fake bar on top of the
real one: the native menu bar and Dock stop producing frames, and the panel
takes their place.

## What you get

- **A real Plasma panel:** Global Menu, System Tray, task manager and clock in
  one bar, in place of both the menu bar and the Dock.
- **Overview:** Mission Control fades the wallpaper like KDE Overview.
- **KDE window buttons:** close, minimize and maximize in every app.
- **Dolphin-style Finder:** live picture previews on folder icons and KDE
  defaults for Finder preferences.
- **Icon themes:** application and folder icons themed in IconServices, kept
  across restarts.
- **Any Plasma theme:** KDE SVG and icon themes rendered as-is (Oxygen by
  default).
- **Pick what you want:** every module turns on and off on its own.
- **Lightweight:** no Electron, no overlay windows, no relaying data out of
  macOS processes.

## Install

### 1. Check your macOS build

mak4 runs only on Apple silicon with macOS 27.2.1, build `26B131`:

```sh
sw_vers -buildVersion   # must print 26B131
```

On any other build, stop here: the private interfaces mak4 uses are checked
against this exact build.

### 2. Build and install

There are no prebuilt releases yet:

```sh
xcode-select --install
brew install luajit librsvg cairo pkg-config ffmpeg
git clone https://github.com/At1xa/mak4.git
cd mak4
make install
```

### 3. Turn off SIP and relax library validation

The panel, overview, menu bar, Dock, window buttons and folder previews load
code into system processes. That needs three things: SIP off, arm64e code
allowed, and AMFI library validation relaxed. The icon theme, single-icon
commands and Finder preferences work without any of this.

1. Shut down, then hold the power button until **Loading startup options**
   appears. Select **Options**, then **Continue**, and log in.
2. Open **Utilities → Startup Security Utility**, select your startup disk,
   choose **Reduced Security** and confirm.
3. Open **Utilities → Terminal** and run:
   ```sh
   csrutil clear
   csrutil disable
   ```
   Answer `y`, then enter an admin user's short name and password. It must
   end with `System Integrity Protection is off.`
4. In the same Terminal, set the boot arguments and check them:
   ```sh
   nvram boot-args="-arm64e_preview_abi amfi_get_out_of_my_way=1"
   csrutil status
   nvram boot-args
   ```
5. Restart. Boot arguments only take effect after a restart.

Back in macOS, confirm all of these before going on:

```sh
csrutil status                  # System Integrity Protection status: disabled.
nvram boot-args                 # -arm64e_preview_abi amfi_get_out_of_my_way=1
sudo bputil -d | grep -E 'Security Mode|Boot Args Filtering'
                                # Permissive, and filtering Disabled
```

`amfi_get_out_of_my_way=1` turns off library validation system-wide. Some
Electron and iPhone/iPad apps may misbehave while it is set.

### 4. Grant Accessibility and start

Allow `mak4` in **System Settings → Privacy & Security → Accessibility**. It is
used for the Global Menu fallback, window tracking and tray discovery. Then:

```sh
mak4 on
mak4 status
```

## Usage

```sh
mak4 on                 # panel, overview, Finder and window buttons
mak4 off                # back to native macOS
mak4 status             # check modules and native surfaces
mak4 icon-theme on      # theme app and folder icons
mak4 app-icon set APP IMAGE
mak4 folder-icon set IMAGE
```

Every module (`panel`, `overview`, `menu-bar`, `dock`, `finder`,
`window-buttons`, `icon-theme`) takes `on`, `off` and `status`.

## Troubleshooting

**`sudo nvram boot-args=…` fails with `(iokit/common) not permitted`**
: SIP is still partly on. `csrutil status` showing `Custom Configuration` with
  `NVRAM Protections: enabled` means an earlier partial setup is still active.
  Redo step 3 including `csrutil clear`.

**`runtime unavailable: …dylib` for Finder, WindowServer or the panel**
: The system refused to load mak4's ad-hoc signed libraries. Check the
  reason with:
  ```sh
  log show --last 5m --style compact --predicate 'process == "kernel" AND eventMessage CONTAINS "AMFI"'
  ```
  `has no CMS blob` or `Unrecoverable CT signature issue` means
  `amfi_get_out_of_my_way=1` is missing from `nvram boot-args`, or the Mac has
  not been restarted since it was set.

**Nothing changed after setting boot arguments**
: Restart. Unchanged PIDs for `WindowServer` and `Dock` in `mak4 status`
  mean the Mac has not restarted.

## Documentation

The docs are Markdown that also installs as man pages, so you can read them
here or with `man`.

- [mak4(1)](.quire/docs/mak4.1.md): every command (`man mak4`)
- [research-index(7)](.quire/docs/research-index.7.md): how mak4 works
- [runtime-failures(7)](.quire/docs/runtime-failures.7.md): failure recovery
- [All pages](.quire/docs)

## Uninstall

```sh
mak4 off
mak4 icon-theme off
P=$(brew --prefix)      # or the PREFIX you installed to
rm -rf "$P/bin/mak4" "$P/libexec/mak4" "$P/share/mak4" "$P"/share/man/man*/mak4*
```

First restore any icons you changed with `app-icon` or `folder-icon` from the
backup directories they printed. To turn protections back on, run these in the
Recovery Terminal, then restart:

```sh
nvram -d boot-args
csrutil enable
```

Optionally set **Full Security** again in Startup Security Utility.

## License

[AGPL-3.0](LICENSE)
