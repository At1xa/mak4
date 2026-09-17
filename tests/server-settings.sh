#!/bin/sh
set -eu

program=$PWD/build/panel-items
root=$PWD
directory=$(mktemp -d "$PWD/build/probe/server-settings.XXXXXX")
trap 'rm -rf "$directory"' EXIT HUP INT TERM
export MAK4_MENU_CONFIG=$directory/config.json

check()
{
	reserve=$("$program" reserve "$root")
	background=$("$program" background "$root")
	blur=$("$program" blur "$root")
	{
		if [ "$reserve" = 0 ]; then
			printf 'height-restore\n'
		else
			printf 'height %s %s\n' "$reserve" "$("$program" displays)"
		fi
		printf 'outputs-retire %s\n' "$background"
		case $blur in
		'0 '*) printf 'kawase-off\n' ;;
		*) printf 'kawase-on %s\n' "$blur" ;;
		esac
	} > "$directory/expected"
	"$program" server-settings "$root" > "$directory/actual"
	cmp "$directory/expected" "$directory/actual"
}

printf '{}\n' > "$MAK4_MENU_CONFIG"
check
printf '%s\n' '{"location":"bottom","floating":true,"thickness":48,"background":[0.3,0.2,0.1],"blurStrength":0}' > "$MAK4_MENU_CONFIG"
check
printf '%s\n' '{"floating":true,"thickness":36,"blurStrength":7,"saturation":200,"noiseStrength":3}' > "$MAK4_MENU_CONFIG"
check
for invalid in 'null' '{' '{"blurStrength":16}' '{"location":"left"}'; do
	printf '%s\n' "$invalid" > "$MAK4_MENU_CONFIG"
	if "$program" server-settings "$root" > "$directory/actual"; then
		echo 'FAIL: invalid server settings accepted' >&2
		exit 1
	fi
	test ! -s "$directory/actual"
done
echo 'PASS: combined settings preserve geometry, colour and blur; invalid snapshots emit no commands'
