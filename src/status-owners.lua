local ffi = require('ffi')
ffi.cdef[[
int proc_pidpath(int, void *, unsigned int);
char **environ;
int pipe(int [2]);
int close(int);
int posix_spawn_file_actions_init(void **);
int posix_spawn_file_actions_adddup2(void **, int, int);
int posix_spawn_file_actions_addopen(void **, int, const char *, int, unsigned short);
int posix_spawn_file_actions_destroy(void **);
int posix_spawnattr_init(void **);
int posix_spawnattr_setflags(void **, short);
int posix_spawnattr_destroy(void **);
int posix_spawnp(int *, const char *, void **, void *, char **, char **);
long read(int, void *, unsigned long);
int waitpid(int, int *, int);
]]
local M = {}
local libproc = ffi.load('proc')

-- Status items publish their windows at layer 25; top-windows prints candidate
-- windows one per line with the owning pid.
function M.parse(text)
	local seen, pids = {}, {}
	for line in text:gmatch('[^\n]+') do
		if line:match('^25%s') then
			local pid = tonumber(line:match('%spid=(%d+)'))
			if pid and pid > 0 and not seen[pid] then
				seen[pid] = true
				pids[#pids + 1] = pid
			end
		end
	end
	table.sort(pids)
	return pids
end

-- nil means the process exited or its executable path is unavailable.
function M.path(pid)
	local buffer = ffi.new('char[4096]')
	local length = libproc.proc_pidpath(pid, buffer, 4096)
	if length <= 0 then return nil end
	return ffi.string(buffer, length)
end

function M.excluded(path)
	return path == nil or path:find('WindowServer', 1, true) ~= nil
		or path:sub(-12) == '/panel-items'
end

local function capture(tool)
	local pipe, pid = ffi.new('int[2]', {-1, -1}), ffi.new('int[1]')
	local actions, attrs = ffi.new('void *[1]'), ffi.new('void *[1]')
	local refs = {ffi.new('char[?]', #tool + 1, tool), ffi.new('char[?]', 6, '--all')}
	local argv = ffi.new('char *[3]', {refs[1], refs[2]})
	local ok, result = pcall(function()
		assert(ffi.C.pipe(pipe) == 0, 'Cannot create status-owner pipe')
		assert(ffi.C.posix_spawn_file_actions_init(actions) == 0)
		assert(ffi.C.posix_spawn_file_actions_adddup2(actions, pipe[1], 1) == 0)
		assert(ffi.C.posix_spawn_file_actions_addopen(actions, 0, '/dev/null', 0, 0) == 0)
		assert(ffi.C.posix_spawnattr_init(attrs) == 0)
		-- Darwin closes every descriptor except those named in the spawn actions.
		assert(ffi.C.posix_spawnattr_setflags(attrs, 0x4000) == 0)
		local code = ffi.C.posix_spawnp(pid, refs[1], actions, attrs, argv, ffi.C.environ)
		assert(code == 0, 'Cannot launch ' .. tool .. ' (errno ' .. code .. ')')
		ffi.C.close(pipe[1]); pipe[1] = -1
		local chunks = {}
		local buffer = ffi.new('char[4096]')
		while true do
			local count = ffi.C.read(pipe[0], buffer, 4096)
			if count == 0 then break end
			if count < 0 then assert(ffi.errno() == 4, 'Cannot read status windows') else
				chunks[#chunks + 1] = ffi.string(buffer, count)
			end
		end
		local status = ffi.new('int[1]')
		local reaped
		repeat reaped = ffi.C.waitpid(pid[0], status, 0) until reaped >= 0 or ffi.errno() ~= 4
		assert(reaped == pid[0], 'Cannot wait for ' .. tool)
		assert(status[0] == 0, tool .. ' could not list status windows (status ' .. status[0] .. ')')
		return table.concat(chunks)
	end)
	if actions[0] ~= nil then ffi.C.posix_spawn_file_actions_destroy(actions) end
	if attrs[0] ~= nil then ffi.C.posix_spawnattr_destroy(attrs) end
	for i = 0, 1 do if pipe[i] >= 0 then ffi.C.close(pipe[i]) end end
	if not ok then error(result, 0) end
	return result
end

function M.list(tool)
	local owners = {}
	for _, pid in ipairs(M.parse(capture(tool))) do
		local path = M.path(pid)
		if not M.excluded(path) then owners[#owners + 1] = pid end
	end
	return owners
end
return M
