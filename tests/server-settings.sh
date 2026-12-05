#!/bin/sh
set -eu

program=$PWD/build/panel-items
root=$PWD
directory=$(mktemp -d "$PWD/build/probe/server-settings.XXXXXX")
trap 'rm -rf "$directory"' EXIT HUP INT TERM
export MAK4_MENU_CONFIG=$directory/config.json

check()
{
	background=$("$program" background "$root")
	bar=$("$program" bar "$root")
	blur=$("$program" blur "$root")
	{
		printf 'outputs-retire %s %s\n' "$background" "$bar"
		case $blur in
		'0 '*) printf 'kawase-off\n' ;;
		*) printf 'kawase-on %s\n' "$blur" ;;
		esac
	} > "$directory/expected"
	"$program" server-settings "$root" > "$directory/actual"
	cmp "$directory/expected" "$directory/actual"
}

# A top panel's docked strip, floating or not; a bottom panel has none.
strip()
{
	test "$("$program" bar "$root")" = "$1" ||
		{ echo "FAIL: companion strip is not $1" >&2; exit 1; }
}

printf '{}\n' > "$MAK4_MENU_CONFIG"
check
printf '%s\n' '{"location":"bottom","floating":true,"thickness":48,"background":[0.3,0.2,0.1],"blurStrength":0}' > "$MAK4_MENU_CONFIG"
check
strip 0
printf '%s\n' '{"floating":true,"thickness":36,"blurStrength":7,"saturation":200,"noiseStrength":3}' > "$MAK4_MENU_CONFIG"
check
strip 36
printf '%s\n' '{"thickness":36}' > "$MAK4_MENU_CONFIG"
strip 36
"$program" configure "$root" "$directory/resized.json" 64
test "$(MAK4_MENU_CONFIG="$directory/resized.json" "$program" size "$root")" = 64
test "$("$program" size "$root")" = 36
test "$(MAK4_MENU_CONFIG="${directory#"$root"/}/config.json" "$program" size "$root")" = 36
mkdir "$directory/config"
cp "$MAK4_MENU_CONFIG" "$directory/config/panel.json"
test "$(env -u MAK4_MENU_CONFIG "$program" size "$directory")" = 36
for invalid in 'null' '{' '{"blurStrength":16}' '{"location":"left"}'; do
	printf '%s\n' "$invalid" > "$MAK4_MENU_CONFIG"
	if "$program" server-settings "$root" > "$directory/actual"; then
		echo 'FAIL: invalid server settings accepted' >&2
		exit 1
	fi
	test ! -s "$directory/actual"
done
echo 'PASS: shared configuration paths, size editing and combined settings; invalid snapshots emit no commands'
