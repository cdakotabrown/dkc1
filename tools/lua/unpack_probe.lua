-- Every block that the original's unpacker ($B8982F, $B89833) unpacks: "U <address> <length> <crc32 of what it leaves from $7E79FC on>", each block once.
-- For tools/unpack.py --check. LEVEL=n goes to a level (random_input.lua).
local W, S, T = emu.memType.snesWorkRam, emu.memType.snesMemory, 0x79FC
local crcs = {}
for i = 0, 255 do
  local c = i
  for _ = 1, 8 do c = (c & 1 == 1) and (c >> 1 ~ 0xEDB88320) or c >> 1 end
  crcs[i] = c
end
local seen, open = {}, nil
local function on(address, fn) emu.addMemoryCallback(fn, emu.callbackType.exec, address, address, emu.cpuType.snes, S) end
on(0xB8983D, function() local s = emu.getState(); open = s["cpu.dbr"] << 16 | s["cpu.y"] end)
on(0xB8985B, function()                                             -- the end: X = length
  if not open or seen[open] then return end
  seen[open] = true
  local n, c = emu.getState()["cpu.x"], 0xFFFFFFFF
  for i = 0, n - 1 do c = c >> 8 ~ crcs[(c ~ emu.read(T + i, W, false)) & 0xFF] end
  print(string.format("U %06X %d %08X", open, n, c ~ 0xFFFFFFFF))
  open = nil
end)
