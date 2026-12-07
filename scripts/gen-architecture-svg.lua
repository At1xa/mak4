-- Generate assets/architecture.svg from mathematical layout rules.

local W = 1200
local PAD = 24
local INNER_W = W - 2 * PAD
local HEADER_H = 56
local TOP_Y = PAD + HEADER_H + 8

local COL_GAP = 20
local LEFT_W = 840
local RIGHT_W = INNER_W - LEFT_W - COL_GAP
local LAYER_GAP = 22
local ZONE_PAD = 14
local ZONE_TITLE_H = 26

local FONT_SANS = "-apple-system, BlinkMacSystemFont, 'Segoe UI', Helvetica, Arial, sans-serif"
local FONT_MONO = "'SFMono-Regular', Menlo, Consolas, 'Liberation Mono', monospace"

-- Conservative glyph width factor (relative to font size) for fit assertions.
local function est_text_w(s, size, mono)
	local factor = mono and 0.62 or 0.56
	return #s * size * factor
end

local function esc(s)
	s = s:gsub("&", "&amp;")
	s = s:gsub("<", "&lt;")
	s = s:gsub(">", "&gt;")
	s = s:gsub('"', "&quot;")
	return s
end

local out = {}
local function emit(s)
	out[#out + 1] = s
end

local rects = {}
local function check_rect(label, x, y, w, h, parent)
	if w <= 0 or h <= 0 then
		error("non-positive rect: " .. label)
	end
	if parent then
		if x < parent.x or y < parent.y
			or x + w > parent.x + parent.w
			or y + h > parent.y + parent.h then
			error("rect overflows parent: " .. label)
		end
	elseif x < 0 or y < 0 or x + w > W then
		error("rect out of canvas: " .. label)
	end
	return { label = label, x = x, y = y, w = w, h = h }
end

local function check_no_overlap(list)
	for i = 1, #list do
		local a = list[i]
		for j = i + 1, #list do
			local b = list[j]
			local sep = (a.x + a.w <= b.x) or (b.x + b.w <= a.x)
				or (a.y + a.h <= b.y) or (b.y + b.h <= a.y)
			if not sep then
				error("overlapping rects: " .. a.label .. " and " .. b.label)
			end
		end
	end
end

local function check_text_fit(label, text, size, mono, box_w, pad_x)
	local avail = box_w - 2 * pad_x
	local need = est_text_w(text, size, mono)
	if need > avail then
		error(string.format(
			"text overflow in %s: %q needs %.1fpx > avail %.1fpx",
			label, text, need, avail
		))
	end
end

local function draw_zone(z)
	emit(string.format(
		'  <rect x="%d" y="%d" width="%d" height="%d" rx="10" fill="%s" stroke="%s" stroke-width="1.5"/>',
		z.x, z.y, z.w, z.h, z.fill, z.stroke
	))
	check_text_fit(z.label, z.title, 13, false, z.w, ZONE_PAD)
	emit(string.format(
		'  <text x="%d" y="%d" font-family="%s" font-size="13" font-weight="700" fill="%s">%s</text>',
		z.x + ZONE_PAD, z.y + 20, FONT_SANS, z.title_color, esc(z.title)
	))
end

local function draw_card(c, parent)
	local r = check_rect(c.title, c.x, c.y, c.w, c.h, parent)
	emit(string.format(
		'  <rect x="%d" y="%d" width="%d" height="%d" rx="7" fill="#ffffff" stroke="%s" stroke-width="1"/>',
		c.x, c.y, c.w, c.h, c.stroke
	))
	local px = 10
	check_text_fit(c.title, c.title, 11.5, false, c.w, px)
	emit(string.format(
		'  <text x="%d" y="%d" font-family="%s" font-size="11.5" font-weight="600" fill="#1f2328">%s</text>',
		c.x + px, c.y + 18, FONT_SANS, esc(c.title)
	))
	local ly = c.y + 34
	local line_h = c.line_h or 14
	for i = 1, #c.lines do
		local ln = c.lines[i]
		local mono = ln.mono or false
		local size = ln.size or (mono and 9.5 or 10)
		local color = ln.color or (mono and "#334155" or "#57606a")
		check_text_fit(c.title .. " line " .. i, ln.text, size, mono, c.w, px)
		if ly > c.y + c.h - 4 then
			error("vertical text overflow in card: " .. c.title)
		end
		emit(string.format(
			'  <text x="%d" y="%d" font-family="%s" font-size="%.1f" fill="%s">%s</text>',
			c.x + px, ly, mono and FONT_MONO or FONT_SANS, size, color, esc(ln.text)
		))
		ly = ly + line_h
	end
	return r
end

local function draw_v_arrow(x, y1, y2, bidir)
	local attrs = 'stroke="#64748b" stroke-width="1.5" marker-end="url(#arrow)"'
	if bidir then
		attrs = attrs .. ' marker-start="url(#arrow-rev)"'
	end
	emit(string.format(
		'  <line x1="%d" y1="%d" x2="%d" y2="%d" %s/>',
		x, y1, x, y2, attrs
	))
end

-- Layout definitions
local l1_h = 122
local l2_h = 122
local l3_h = 122
local l4_h = 136

local l1_y = TOP_Y
local l2_y = l1_y + l1_h + LAYER_GAP
local l3_y = l2_y + l2_h + LAYER_GAP
local l4_y = l3_y + l3_h + LAYER_GAP
local stack_bottom = l4_y + l4_h
local right_h = stack_bottom - TOP_Y

local bot_y = stack_bottom + 20
local bot_h = 98
local H = bot_y + bot_h + PAD

local z1 = {
	label = "zone-control", x = PAD, y = l1_y, w = LEFT_W, h = l1_h,
	title = "1. Control Plane & Asset Tooling",
	fill = "#eff6ff", stroke = "#3b82f6", title_color = "#1d4ed8",
}
local z2 = {
	label = "zone-host", x = PAD, y = l2_y, w = LEFT_W, h = l2_h,
	title = "2. Replacement Host & Compat Daemon",
	fill = "#f5f3ff", stroke = "#8b5cf6", title_color = "#6d28d9",
}
local z3 = {
	label = "zone-ipc", x = PAD, y = l3_y, w = LEFT_W, h = l3_h,
	title = "3. IPC & Fail-Closed Contract Layer",
	fill = "#fffbeb", stroke = "#d97706", title_color = "#b45309",
}
local z4 = {
	label = "zone-injected", x = PAD, y = l4_y, w = LEFT_W, h = l4_h,
	title = "4. Injected macOS System Runtimes (UUID + Instruction Gated)",
	fill = "#fff1f2", stroke = "#e11d48", title_color = "#be123c",
}
local z_right = {
	label = "zone-offline", x = PAD + LEFT_W + COL_GAP, y = TOP_Y,
	w = RIGHT_W, h = right_h,
	title = "Offline / No-SIP Core & Test Zone",
	fill = "#ecfdf5", stroke = "#059669", title_color = "#047857",
}
local z_bot = {
	label = "zone-foundation", x = PAD, y = bot_y, w = INNER_W, h = bot_h,
	title = "Platform Frameworks & External Dependencies",
	fill = "#f8fafc", stroke = "#64748b", title_color = "#334155",
}

local zones = { z1, z2, z3, z4, z_right, z_bot }
for i = 1, #zones do
	rects[#rects + 1] = check_rect(zones[i].label, zones[i].x, zones[i].y, zones[i].w, zones[i].h)
end
check_no_overlap(rects)

-- SVG header and outer card
emit(string.format(
	'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %d %d" width="%d" height="%d" role="img" aria-label="mak4 Layered Architecture">',
	W, H, W, H
))
emit('  <defs>')
emit('    <marker id="arrow" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="6" markerHeight="6" orient="auto-start-reverse">')
emit('      <path d="M 1 1 L 9 5 L 1 9 z" fill="#64748b"/>')
emit('    </marker>')
emit('    <marker id="arrow-rev" viewBox="0 0 10 10" refX="2" refY="5" markerWidth="6" markerHeight="6" orient="auto">')
emit('      <path d="M 9 1 L 1 5 L 9 9 z" fill="#64748b"/>')
emit('    </marker>')
emit('  </defs>')
emit(string.format(
	'  <rect x="1" y="1" width="%d" height="%d" rx="12" fill="#ffffff" stroke="#d0d7de" stroke-width="1.5"/>',
	W - 2, H - 2
))

-- Title block
emit(string.format(
	'  <text x="%d" y="%d" font-family="%s" font-size="20" font-weight="700" fill="#1f2328">mak4 Layered Architecture</text>',
	PAD, PAD + 22, FONT_SANS
))
emit(string.format(
	'  <text x="%d" y="%d" font-family="%s" font-size="12" fill="#57606a">Native menu-bar &amp; Dock strip retirement on macOS (Apple silicon) with fail-closed runtime boundaries</text>',
	PAD, PAD + 42, FONT_SANS
))

-- Draw zones
for i = 1, #zones do
	draw_zone(zones[i])
end

-- Helper to lay out equal-width cards horizontally inside a zone
local function row_cards(zone, specs, gap)
	local n = #specs
	local total_gap = (n - 1) * gap
	local cw = math.floor((zone.w - 2 * ZONE_PAD - total_gap) / n)
	local cy = zone.y + ZONE_TITLE_H + 6
	local ch = zone.h - ZONE_TITLE_H - 6 - ZONE_PAD
	local placed = {}
	for i = 1, n do
		local s = specs[i]
		local cx = zone.x + ZONE_PAD + (i - 1) * (cw + gap)
		placed[i] = draw_card({
			x = cx, y = cy, w = cw, h = ch,
			stroke = zone.stroke,
			title = s.title,
			lines = s.lines,
			line_h = s.line_h,
		}, zone)
	end
	check_no_overlap(placed)
end

-- Layer 1 cards
row_cards(z1, {
	{
		title = "mak4 CLI",
		lines = {
			{ text = "src/mak4.c", mono = true },
			{ text = "Dispatch, toggles &", mono = false },
			{ text = "process supervision", mono = false },
		},
	},
	{
		title = "Theme & SVG Pipeline",
		lines = {
			{ text = "theme.c theme-switch.c", mono = true },
			{ text = "kde-svg.c icon-*.c", mono = true },
			{ text = "Atomic asset publish", mono = false },
		},
	},
	{
		title = "Mach Injector",
		lines = {
			{ text = "src/inject/", mono = true },
			{ text = "arm64e task inject &", mono = false },
			{ text = "PAC bootstrap", mono = false },
		},
	},
	{
		title = "WindowServer Control",
		lines = {
			{ text = "src/windowserver.c", mono = true },
			{ text = "Hashed dylib staging", mono = false },
			{ text = "& request-file IPC", mono = false },
		},
	},
}, 10)

-- Layer 2 cards (custom split: panel host wider than dockd)
do
	local cy = z2.y + ZONE_TITLE_H + 6
	local ch = z2.h - ZONE_TITLE_H - 6 - ZONE_PAD
	local gap = 12
	local w_panel = 500
	local w_dockd = z2.w - 2 * ZONE_PAD - gap - w_panel
	local c_panel = draw_card({
		x = z2.x + ZONE_PAD, y = cy, w = w_panel, h = ch,
		stroke = z2.stroke,
		title = "panel Host (panel-items, panel-session)",
		lines = {
			{ text = "panel-host.c  task-applet.c  dock-items.c  tray-grid.c", mono = true },
			{ text = "preview.c  ax-menu-view.c  menu-actions.c  space-reveal.c", mono = true },
			{ text = "Plasma panel per Space & fullscreen: Global Menu, Tray, Tasks, Clock", mono = false },
		},
	}, z2)
	local c_dockd = draw_card({
		x = z2.x + ZONE_PAD + w_panel + gap, y = cy, w = w_dockd, h = ch,
		stroke = z2.stroke,
		title = "mak4-dockd MIG Daemon",
		lines = {
			{ text = "src/dock/compat-daemon.c", mono = true },
			{ text = "Holds com.apple.dock.server", mono = false },
			{ text = "Serves badges, forwards MIG", mono = false },
		},
	}, z2)
	check_no_overlap({ c_panel, c_dockd })
end

-- Layer 3 cards
row_cards(z3, {
	{
		title = "Mach Transport",
		lines = {
			{ text = "status-transport.c", mono = true },
			{ text = "Authenticated pixel", mono = false },
			{ text = "& control stream", mono = false },
		},
	},
	{
		title = "Dock MIG Handoff",
		lines = {
			{ text = "handoff-protocol.c", mono = true },
			{ text = "com.apple.dock.server", mono = true, size = 9 },
			{ text = "receive-right transfer", mono = false },
		},
	},
	{
		title = "Darwin Notify",
		lines = {
			{ text = "org.mak4.panel.reveal", mono = true, size = 9 },
			{ text = "Fullscreen reveal &", mono = false },
			{ text = "fade sync (msg 3)", mono = false },
		},
	},
	{
		title = "Hashed Staging",
		lines = {
			{ text = "src/hash.c", mono = true },
			{ text = "src/cache-publish.c", mono = true },
			{ text = "Content-addressed load", mono = false },
		},
	},
	{
		title = "UUID & ARM64 Gate",
		lines = {
			{ text = "image-uuid.c", mono = true },
			{ text = "arm64-match.h", mono = true },
			{ text = "Fail-closed patching", mono = false },
		},
	},
}, 8)

-- Layer 4 cards
row_cards(z4, {
	{
		title = "WindowServer",
		lines = {
			{ text = "server-outputs.c", mono = true },
			{ text = "server-companions.c", mono = true },
			{ text = "kawase.c window-drag.c", mono = true },
			{ text = "Menu retirement & blur", mono = false },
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
			{ text = "Folder picture previews", mono = false },
			{ text = "& KDE defaults", mono = false },
		},
	},
	{
		title = "AppKit & Status Owners",
		lines = {
			{ text = "menubar/bar.c status.c", mono = true },
			{ text = "src/buttons/runtime.c", mono = true },
			{ text = "Menu/tray forwarding &", mono = false },
			{ text = "KDE window buttons", mono = false },
		},
	},
}, 10)

-- Vertical flow arrows between Left Stack layers
local ax1 = PAD + math.floor(LEFT_W * 0.25)
local ax2 = PAD + math.floor(LEFT_W * 0.50)
local ax3 = PAD + math.floor(LEFT_W * 0.75)

draw_v_arrow(ax1, l1_y + l1_h + 2, l2_y - 2, false)
draw_v_arrow(ax3, l1_y + l1_h + 2, l2_y - 2, false)

draw_v_arrow(ax1, l2_y + l2_h + 2, l3_y - 2, true)
draw_v_arrow(ax2, l2_y + l2_h + 2, l3_y - 2, true)
draw_v_arrow(ax3, l2_y + l2_h + 2, l3_y - 2, true)

draw_v_arrow(ax1, l3_y + l3_h + 2, l4_y - 2, true)
draw_v_arrow(ax2, l3_y + l3_h + 2, l4_y - 2, true)
draw_v_arrow(ax3, l3_y + l3_h + 2, l4_y - 2, true)

-- Right Column cards (3 stacked cards)
do
	local rx = z_right.x + ZONE_PAD
	local rw = z_right.w - 2 * ZONE_PAD
	local ry = z_right.y + ZONE_TITLE_H + 8
	local rgap = 12
	local r_avail = z_right.h - ZONE_TITLE_H - 8 - ZONE_PAD - 2 * rgap
	local h1 = math.floor(r_avail * 0.42)
	local h2 = math.floor(r_avail * 0.30)
	local h3 = r_avail - h1 - h2

	local rc1 = draw_card({
		x = rx, y = ry, w = rw, h = h1,
		stroke = z_right.stroke,
		title = "Shared C99 Foundations",
		line_h = 16,
		lines = {
			{ text = "src/util.c  src/util.h", mono = true },
			{ text = "src/digest.h  src/asset-path.h", mono = true },
			{ text = "src/objc.h  src/image.h", mono = true },
			{ text = "src/dock/frame-piece.c", mono = true },
			{ text = "src/menubar/menu-model.c", mono = true },
			{ text = "src/menubar/wifi-level.c", mono = true },
			{ text = "src/menubar/window-coverage.c", mono = true },
			{ text = "Pure-C layout, hashing & models", mono = false },
		},
	}, z_right)

	local rc2 = draw_card({
		x = rx, y = ry + h1 + rgap, w = rw, h = h2,
		stroke = z_right.stroke,
		title = "Offline Exporters & Artwork",
		line_h = 16,
		lines = {
			{ text = "panel-export  tasks-export", mono = true },
			{ text = "buttons-export  aurorae-export", mono = true },
			{ text = "icon-export  icon-lookup", mono = true },
			{ text = "svg-filter  mak4-thumbnail", mono = true },
			{ text = "Deterministic SVG/PNG generation", mono = false },
		},
	}, z_right)

	local rc3 = draw_card({
		x = rx, y = ry + h1 + rgap + h2 + rgap, w = rw, h = h3,
		stroke = z_right.stroke,
		title = "Isolated Unit & Contract Tests",
		line_h = 16,
		lines = {
			{ text = "tests/", mono = true },
			{ text = "make test AUTO_INSTALL=0", mono = true },
			{ text = "Runs on stock macOS with SIP", mono = false },
			{ text = "enabled; zero live state changes", mono = false },
		},
	}, z_right)
	check_no_overlap({ rc1, rc2, rc3 })
end

-- Dashed verification arrow from Offline zone to Left Stack
emit(string.format(
	'  <line x1="%d" y1="%d" x2="%d" y2="%d" stroke="#059669" stroke-width="1.5" stroke-dasharray="5,4" marker-end="url(#arrow)"/>',
	z_right.x - 2, TOP_Y + math.floor(right_h / 2), PAD + LEFT_W + 2, TOP_Y + math.floor(right_h / 2)
))

-- Bottom Foundation Bar content (2 structured rows inside z_bot)
do
	local bx = z_bot.x + ZONE_PAD
	local bw = z_bot.w - 2 * ZONE_PAD
	local r1_y = z_bot.y + ZONE_TITLE_H + 6
	local r2_y = r1_y + 30
	local row_h = 24

	local line1 = "System Frameworks:  AppKit  •  CoreGraphics  •  QuartzCore  •  IOSurface  •  ImageIO  •  ApplicationServices  •  SkyLight / Private SPIs"
	local line2 = "Libraries & Tooling:  libbsm  •  zlib  •  librsvg / cairo  •  FFmpeg (optional thumbnails)  •  LuaJIT  •  quire (optional build-time manuals)"

	check_text_fit("foundation-row-1", line1, 10.5, false, bw, 10)
	check_text_fit("foundation-row-2", line2, 10.5, false, bw, 10)

	emit(string.format(
		'  <rect x="%d" y="%d" width="%d" height="%d" rx="6" fill="#ffffff" stroke="#cbd5e1" stroke-width="1"/>',
		bx, r1_y, bw, row_h
	))
	emit(string.format(
		'  <text x="%d" y="%d" font-family="%s" font-size="10.5" fill="#1f2328">%s</text>',
		bx + 10, r1_y + 16, FONT_SANS, esc(line1)
	))

	emit(string.format(
		'  <rect x="%d" y="%d" width="%d" height="%d" rx="6" fill="#ffffff" stroke="#cbd5e1" stroke-width="1"/>',
		bx, r2_y, bw, row_h
	))
	emit(string.format(
		'  <text x="%d" y="%d" font-family="%s" font-size="10.5" fill="#1f2328">%s</text>',
		bx + 10, r2_y + 16, FONT_SANS, esc(line2)
	))
end

emit('</svg>')

local out_path = "assets/architecture.svg"
local f = assert(io.open(out_path, "wb"))
f:write(table.concat(out, "\n") .. "\n")
f:close()
