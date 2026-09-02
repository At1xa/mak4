/*
 * Control Center modules shown with one fixed icon, chosen from Oxygen's
 * symbolic tray icons (applets/22x22): the nearest Plasma applet's where one
 * exists.
 */
#include "module-icons.h"

const ModuleIcon module_icons[NMODULEICONS] = {
	/* Virtual Keyboard */
	{ "accessibility", "AccessibilityShortcuts",
	    "input-keyboard-virtual-on" },
	/* KDE Connect */
	{ "airdrop", "AirDrop", "kdeconnect-tray" },
	/* Brightness and Color */
	{ "display", "Display", "brightness-high" },
	{ "hearing", "Hearing", "audio-headphones" },
	{ "keyboardbrightness", "KeyboardBrightness", "input-keyboard" },
	{ "musicrecognition", "MusicRecognition", "audio-input-microphone" },
	/* KScreen */
	{ "screenmirroring", "ScreenMirroring", "preferences-desktop-display" },
	{ "stagemanager", "StageManager", "user-desktop" },
	/* User Switcher */
	{ "userswitcher", "UserSwitcher", "user-identity" },
};
