local ffi = require('ffi')
ffi.cdef[[
struct proc_bsdinfo {
 uint32_t flags, status, xstatus, pid, ppid;
 uint32_t uid, gid, ruid, rgid, svuid, svgid, reserved;
 char comm[16], name[32];
 uint32_t nfiles, pgid, jobc, tdev, tpgid;
 int32_t nice;
 uint64_t start_sec, start_usec;
};
int proc_pidinfo(int, int, uint64_t, void *, int);
int kill(int, int);
int usleep(unsigned int);
unsigned int getuid(void);
]]
local M = {}
local proc = ffi.load('proc')
local function identity(pid)
	pid = tonumber(pid)
	if not pid or pid < 1 or pid > 2147483647 or pid % 1 ~= 0 then return nil end
	local info = ffi.new('struct proc_bsdinfo')
	if proc.proc_pidinfo(pid, 3, 0, info, ffi.sizeof(info)) ~= ffi.sizeof(info) then
		local err = ffi.errno()
		if err == 3 then return nil end -- ESRCH: the process has exited.
		error('Cannot inspect panel process ' .. pid .. ' (errno ' .. err .. ')')
	end
	if info.status == 5 or info.uid ~= ffi.C.getuid() then return nil end
	return os.date('%a %b %e %H:%M:%S %Y', tonumber(info.start_sec)):gsub(' +', ' ')
end
local function record(path)
	local file, _, err = io.open(path, 'r')
	if not file then
		if err == 2 then return nil end
		error('Cannot read panel record: ' .. path)
	end
	local line = file:read('*a')
	file:close()
	local pid, start = line:match('^(%d+) ([^\n]+)\n?$')
	return tonumber(pid), start
end
function M.alive(path)
	local pid, start = record(path)
	return pid ~= nil and identity(pid) == start
end
function M.write(path, pid)
	local start = assert(identity(pid), 'Panel process is not running')
	local file = assert(io.open(path, 'w'))
	assert(file:write(pid .. ' ' .. start .. '\n'))
	assert(file:close())
end
function M.stop(path)
	local pid, start = record(path)
	local function alive() return pid ~= nil and identity(pid) == start end
	for _, signal in ipairs({15, 9}) do
		if not alive() then break end
		assert(ffi.C.kill(pid, signal) == 0 or ffi.errno() == 3,
			'Cannot signal panel process ' .. pid)
		for _ = 1, 100 do
			if not alive() then break end
			ffi.C.usleep(10000)
		end
	end
	assert(not alive(), 'Panel process did not stop; retaining its PID record')
	local ok, _, err = os.remove(path)
	assert(ok or err == 2, 'Cannot remove panel record: ' .. path)
end
return M
