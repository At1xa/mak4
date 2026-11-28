local expected = {
	_mak4_status_content_origin = true,
	_mak4_status_content_place = true,
	_mak4_status_render_cached = true,
}
local symbols = assert(io.popen('/usr/bin/nm -gjU build/status-view.o', 'r'))
for name in symbols:lines() do
	assert(expected[name], 'unneeded status renderer export: ' .. name)
	expected[name] = nil
end
assert(symbols:close(), 'nm failed')
assert(not next(expected), 'missing tray renderer export')
print('PASS: status views export only tray placement and cached publication')
