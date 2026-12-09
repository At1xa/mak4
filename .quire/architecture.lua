return {
	title = "mak4 Layered Architecture",
	subtitle = "Native menu-bar & Dock strip retirement on macOS (Apple silicon) with fail-closed runtime boundaries",
	output = "assets/architecture.svg",
	width = 1200,
	layers = {
		{
			title = "1. Control Plane & Asset Tooling",
			tone = "blue",
			height = 122,
			cards = {
				{
					title = "mak4 CLI",
					lines = {
						{ text = "src/mak4.c", mono = true },
						"Dispatch, toggles &",
						"process supervision",
					},
				},
				{
					title = "Theme & SVG Pipeline",
					lines = {
						{ text = "theme.c theme-switch.c", mono = true },
						{ text = "kde-svg.c icon-*.c", mono = true },
						"Atomic asset publish",
					},
				},
				{
					title = "Mach Injector",
					lines = {
						{ text = "src/inject/", mono = true },
						"arm64e task inject &",
						"PAC bootstrap",
					},
				},
				{
					title = "WindowServer Control",
					lines = {
						{ text = "src/windowserver.c", mono = true },
						"Hashed dylib staging",
						"& request-file IPC",
					},
				},
			},
		},
		{
			title = "2. Replacement Host & Compat Daemon",
			tone = "indigo",
			height = 122,
			cards = {
				{
					title = "panel Host (panel-items, panel-session)",
					weight = 1.85,
					lines = {
						{ text = "panel-host.c  task-applet.c  dock-items.c  tray-grid.c", mono = true },
						{ text = "preview.c  ax-menu-view.c  menu-actions.c  space-reveal.c", mono = true },
						"Plasma panel per Space & fullscreen: Global Menu, Tray, Tasks, Clock",
					},
				},
				{
					title = "mak4-dockd MIG Daemon",
					weight = 1,
					lines = {
						{ text = "src/dock/compat-daemon.c", mono = true },
						"Holds com.apple.dock.server",
						"Serves badges, forwards MIG",
					},
				},
			},
		},
		{
			title = "3. IPC & Fail-Closed Contract Layer",
			tone = "amber",
			height = 122,
			cards = {
				{
					title = "Mach Transport",
					lines = {
						{ text = "status-transport.c", mono = true },
						"Authenticated pixel",
						"& control stream",
					},
				},
				{
					title = "Dock MIG Handoff",
					lines = {
						{ text = "handoff-protocol.c", mono = true },
						{ text = "com.apple.dock.server", mono = true, size = 9 },
						"receive-right transfer",
					},
				},
				{
					title = "Darwin Notify",
					lines = {
						{ text = "org.mak4.panel.reveal", mono = true, size = 9 },
						"Fullscreen reveal &",
						"fade sync (msg 3)",
					},
				},
				{
					title = "Hashed Staging",
					lines = {
						{ text = "src/hash.c", mono = true },
						{ text = "src/cache-publish.c", mono = true },
						"Content-addressed load",
					},
				},
				{
					title = "UUID & ARM64 Gate",
					lines = {
						{ text = "image-uuid.c", mono = true },
						{ text = "arm64-match.h", mono = true },
						"Fail-closed patching",
					},
				},
			},
		},
		{
			title = "4. Injected macOS System Runtimes (UUID + Instruction Gated)",
			tone = "rose",
			height = 136,
			cards = {
				{
					title = "WindowServer",
					lines = {
						{ text = "server-outputs.c", mono = true },
						{ text = "server-companions.c", mono = true },
						{ text = "kawase.c window-drag.c", mono = true },
						"Menu retirement & blur",
					},
				},
				{
					title = "Dock",
					lines = {
						{ text = "server-handoff.c", mono = true },
						{ text = "frame-gate.c lifecycle.c", mono = true },
						{ text = "minimize-target.c", mono = true },
						{ text = "menubar-fade.c", mono = true },
					},
				},
				{
					title = "Finder",
					lines = {
						{ text = "src/finder/preview.c", mono = true },
						{ text = "artwork.c watch.c", mono = true },
						"Folder picture previews",
						"& KDE defaults",
					},
				},
				{
					title = "AppKit & Status Owners",
					lines = {
						{ text = "menubar/bar.c status.c", mono = true },
						{ text = "src/buttons/runtime.c", mono = true },
						"Menu/tray forwarding &",
						"KDE window buttons",
					},
				},
			},
		},
	},
	arrows = {
		{ from = 1, to = 2, count = 2, bidir = false },
		{ from = 2, to = 3, count = 3, bidir = true },
		{ from = 3, to = 4, count = 3, bidir = true },
	},
	sidebar = {
		title = "Offline / No-SIP Core & Test Zone",
		tone = "emerald",
		width = 292,
		gap = 12,
		cards = {
			{
				title = "Shared C99 Foundations",
				weight = 42,
				line_h = 16,
				lines = {
					{ text = "src/util.c  src/util.h", mono = true },
					{ text = "src/digest.h  src/asset-path.h", mono = true },
					{ text = "src/objc.h  src/image.h", mono = true },
					{ text = "src/dock/frame-piece.c", mono = true },
					{ text = "src/menubar/menu-model.c", mono = true },
					{ text = "src/menubar/wifi-level.c", mono = true },
					{ text = "src/menubar/window-coverage.c", mono = true },
					"Pure-C layout, hashing & models",
				},
			},
			{
				title = "Offline Exporters & Artwork",
				weight = 30,
				line_h = 16,
				lines = {
					{ text = "panel-export  tasks-export", mono = true },
					{ text = "buttons-export  aurorae-export", mono = true },
					{ text = "icon-export  icon-lookup", mono = true },
					{ text = "svg-filter  mak4-thumbnail", mono = true },
					"Deterministic SVG/PNG generation",
				},
			},
			{
				title = "Isolated Unit & Contract Tests",
				weight = 28,
				line_h = 16,
				lines = {
					{ text = "tests/", mono = true },
					{ text = "make test AUTO_INSTALL=0", mono = true },
					"Runs on stock macOS with SIP",
					"enabled; zero live state changes",
				},
			},
		},
	},
	foundation = {
		title = "Platform Frameworks & External Dependencies",
		tone = "slate",
		chips = {
			"AppKit",
			"CoreGraphics",
			"QuartzCore",
			"IOSurface",
			"ImageIO",
			"ApplicationServices",
			"SkyLight / Private SPIs",
			{ text = "libbsm", mono = true },
			{ text = "zlib", mono = true },
			{ text = "librsvg / cairo", mono = true },
			"FFmpeg (optional thumbnails)",
			{ text = "LuaJIT", mono = true },
			"quire (optional build-time manuals)",
		},
	},
}
