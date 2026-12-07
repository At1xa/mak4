#!/bin/bash
set -euo pipefail

root=$(pwd)
prefix=${MAK4_PREFIX:-$(cd -- "$(dirname -- "$(command -v mak4)")/.." && pwd)}
installed="$prefix/libexec/mak4"
state="${TMPDIR:-/tmp}/mak4"
mkdir -p "$root/build/probe/dock-retirement"
out=$(mktemp -d "$root/build/probe/dock-retirement/live.XXXXXX")
stem="dock-retirement-$(basename "$out")"
port="org.mak4.$stem"
fixture_pid=''
restore=0
autohide=''

dock() {
	"$installed/build/mak4-runtime" "$installed" "$state" run \
	    dock-background 0 "$1" "$installed/assets/panel"
}
inspect() { "$installed/build/dock-call" "$port" "$1"; }
cleanup() {
	local status=$?
	trap - EXIT
	if [[ -n $autohide ]]; then
		"$root/build/dock-autohide-probe" "$autohide" || status=1
	fi
	if (( restore )); then dock frames-retire || status=1; fi
	if [[ -n $fixture_pid ]] && kill -0 "$fixture_pid" 2>/dev/null; then
		kill -TERM "$fixture_pid" || status=1
	fi
	printf 'Dock retirement evidence: %s\n' "$out"
	exit "$status"
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

pgrep -fl 'panel-items panel' || { echo 'The installed panel must be on.' >&2; exit 1; }
dock frames-status >"$out/before"
[[ $(cat "$out/before") == *'PASS: Dock production retired'* ]]
restore=1
dock frames-restore
autohide=$("$root/build/dock-autohide-probe")
"$root/build/dock-autohide-probe" 0 >"$out/autohide"
cp "$root/build/dock-retirement-probe.dylib" "$out/$stem.dylib"
"$installed/build/mak4-inject" "$(pgrep -x Dock)" "$out/$stem.dylib"
for (( i=0; i<50; i++ )); do
	if inspect status >"$out/ready"; then break; fi
	sleep .1
done
inspect remember >"$out/window-before"
[[ $(cat "$out/window-before") != *'window=0x0 '* ]]
[[ $(cat "$out/window-before") != *'floor=0x0 '* ]]
[[ $(cat "$out/window-before") == *'current_visible=1 '* ]]
[[ $(cat "$out/window-before") == *'previous_visible=1 '* ]]
bmask=$(sed -n 's/.*mask=\(0x[0-9a-fA-F]*\).*/\1/p' "$out/window-before")
[[ -n $bmask ]]
(( (bmask & 0x098003fe) != 0 ))
dock frames-retire
inspect status >"$out/retired"
[[ $(cat "$out/retired") == *'window=0x0 '* ]]
[[ $(cat "$out/retired") == *'floor=0x0 '* ]]
[[ $(cat "$out/retired") == *'copy=0x0 '* ]]
[[ $(cat "$out/retired") == *'tiles=0 '* ]]
[[ $(cat "$out/retired") == *'current_visible=0 '* ]]
[[ $(cat "$out/retired") == *'previous_visible=0 '* ]]
[[ $(cat "$out/retired") == *'cached_zero=1 '* ]]
mask=$(sed -n 's/.*mask=\(0x[0-9a-fA-F]*\).*/\1/p' "$out/retired")
[[ -n $mask ]]
(( (mask & 0x098003fe) == 0 ))
(( (mask & ~0x098003fe) == (bmask & ~0x098003fe) ))
inspect copy >"$out/copy"
[[ $(cat "$out/copy") == *'found=0'* ]]
"$root/build/dock-reservation-probe" >"$out/geometry.json"
MAK4_TEST_GEOMETRY="$out/geometry.json" luajit -e '
local r=dofile("scripts/research.lua")
local t=r.decode(r.read(os.getenv("MAK4_TEST_GEOMETRY"))).rectangle
assert(t.x==0 and t.y==0 and t.width==0 and t.height==0)
'

bundle="$out/Fixture.app/Contents"
mkdir -p "$bundle/MacOS"
cp "$root/build/dock-retirement-client" "$bundle/MacOS/fixture"
cat >"$bundle/Info.plist" <<'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>fixture</string>
<key>CFBundleIdentifier</key><string>org.mak4.dock-retirement-fixture</string>
<key>CFBundleName</key><string>Dock retirement fixture</string>
<key>CFBundlePackageType</key><string>APPL</string>
</dict></plist>
EOF
codesign --force --sign - "$out/Fixture.app"
open -g -n "$out/Fixture.app" --args "$out/client.log"
for (( i=0; i<60; i++ )); do
	if [[ -s $out/client.log ]]; then break; fi
	sleep .1
done
fixture_pid=$(sed -n 's/^pid=//p' "$out/client.log")
[[ $fixture_pid =~ ^[0-9]+$ ]]
dock_pid=$(pgrep -x Dock)
sleep 8.5
cat "$out/client.log"
rg -q '^minimized=1$' "$out/client.log"
rg -q '^minimized_onscreen=0$' "$out/client.log"
rg -q '^restored=1$' "$out/client.log"
rg -q '^restored_onscreen=1$' "$out/client.log"
rg -q '^restored_buttons=1$' "$out/client.log"
rg -q '^fullscreen=1$' "$out/client.log"
rg -q '^windowed=1$' "$out/client.log"
[[ $(pgrep -x Dock) == "$dock_pid" ]]
inspect status >"$out/transitioned"
[[ $(cat "$out/transitioned") == *'window=0x0 '* ]]
[[ $(cat "$out/transitioned") == *'floor=0x0 '* ]]
[[ $(cat "$out/transitioned") == *'tiles=0 '* ]]
[[ $(cat "$out/transitioned") == *'previous_visible=0 '* ]]
inspect "tile:$fixture_pid" >"$out/tile-retired"
[[ $(cat "$out/tile-retired") == *'found=0 '* ]]
dock frames-status >"$out/counters"
[[ $(cat "$out/counters") =~ held=[1-9] ]]
dock frames-restore
inspect "tile:$fixture_pid" >"$out/tile-restored"
[[ $(cat "$out/tile-restored") == *'found=1 '* ]]
inspect "tile:$(pgrep -x Finder)" >"$out/finder-restored"
[[ $(cat "$out/finder-restored") == *'found=1 '* ]]
inspect status >"$out/restored"
[[ $(cat "$out/restored") != *'window=0x0 '* ]]
[[ $(cat "$out/restored") != *'floor=0x0 '* ]]
[[ $(cat "$out/restored") == *'current_visible=1 '* ]]
[[ $(cat "$out/restored") == *'previous_visible=0 '* ]]
[[ $(cat "$out/restored") != *'tiles=0 '* ]]
rmask=$(sed -n 's/.*mask=\(0x[0-9a-fA-F]*\).*/\1/p' "$out/restored")
[[ -n $rmask ]]
(( rmask == bmask ))
dock frames-retire
printf 'PASS: Dock strip window, floor and tiles disposed, mouse mask cleared with swipe masks intact, frames held, minimize/fullscreen survived and native Dock reconstructed cleanly.\n'
