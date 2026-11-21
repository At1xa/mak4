#!/bin/bash
set -euo pipefail

prefix=${MAK4_PREFIX:-$(cd -- "$(dirname -- "$(command -v mak4)")/.." && pwd)}
installed="$prefix/libexec/mak4"
out=build/probe/dock-minimize
mkdir -p "$out"
pgrep -fl 'panel-items panel'
luajit "$installed/src/runtime" "$installed" "${TMPDIR:-/tmp}/mak4" \
    run dock-background 0 frames-status "$installed/assets/oxygen-panel" \
    >"$out/before"
rg -q 'PASS: Dock production retired' "$out/before"
bundle="$out/Fixture.app/Contents"
mkdir -p "$bundle/MacOS"
cp build/dock-retirement-client "$bundle/MacOS/fixture"
cat >"$bundle/Info.plist" <<'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>CFBundleIdentifier</key><string>org.mak4.test.dock-minimize</string>
<key>CFBundleExecutable</key><string>fixture</string>
<key>CFBundlePackageType</key><string>APPL</string>
</dict></plist>
EOF
codesign --force --sign - "$out/Fixture.app"
foreground=$(./build/dock-retirement-client --foreground)
open -W -n "$out/Fixture.app" --args "$PWD/$out/client.log" \
    --minimize-only "$foreground"
cat "$out/client.log"
for expected in started_onscreen=1 minimized=1 minimized_onscreen=0 restored=1 \
    restored_onscreen=1 restored_buttons=1; do
	rg -q "^$expected$" "$out/client.log"
done
printf 'PASS: minimize orders the window out; restore returns it with visible buttons.\n'
