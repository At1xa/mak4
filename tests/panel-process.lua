local ffi = require('ffi')
local process = dofile('src/panel-process.lua')
ffi.cdef[[
int getpid(void);
int fork(void);
int pipe(int [2]);
long read(int, void *, unsigned long);
long write(int, const void *, unsigned long);
int close(int);
int pause(void);
int waitpid(int, int *, int);
void _exit(int);
typedef void (*panel_signal)(int);
panel_signal signal(int, panel_signal);
]]
local path = os.tmpname()
local child
local function put(text)
	local file = assert(io.open(path, 'w'))
	assert(file:write(text))
	assert(file:close())
end
local function test()
	process.write(path, ffi.C.getpid())
	assert(process.alive(path))
	local file = assert(io.open(path))
	local saved = file:read('*a'); file:close()
	put(saved:gsub(' (%a)', '  %1', 1))
	assert(not process.alive(path))
	put('0 invalid\n'); assert(not process.alive(path))
	put('malformed\n'); process.stop(path)
	assert(not process.alive(path))
	print('PASS: own identity, malformed records and absent files')
	local pipe = ffi.new('int[2]')
	assert(ffi.C.pipe(pipe) == 0)
	child = ffi.C.fork()
	assert(child >= 0)
	if child == 0 then
		ffi.C.close(pipe[0])
		ffi.C.signal(15, ffi.cast('panel_signal', 1))
		ffi.C.write(pipe[1], 'x', 1)
		while true do ffi.C.pause() end
	end
	ffi.C.close(pipe[1])
	assert(ffi.C.read(pipe[0], ffi.new('char[1]'), 1) == 1)
	ffi.C.close(pipe[0])
	process.write(path, child)
	assert(process.alive(path))
	put(child .. ' wrong start time\n')
	process.stop(path)
	assert(ffi.C.kill(child, 0) == 0)
	print('PASS: mismatched birth time does not signal the process')
	process.write(path, child)
	process.stop(path)
	local status = ffi.new('int[1]')
	assert(ffi.C.waitpid(child, status, 0) == child)
	child = nil
	assert(status[0] == 9 and not process.alive(path))
	print('PASS: TERM-resistant owned child killed before record removal')
end
local ok, err = pcall(test)
if child and child > 0 then ffi.C.kill(child, 9); ffi.C.waitpid(child, nil, 0) end
os.remove(path)
assert(ok, err)
