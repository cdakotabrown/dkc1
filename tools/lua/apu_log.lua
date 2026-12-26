-- The sound CPU's state, behind lockstep.lua (tools/pclockstep.py --apu N): every N video frames, at the two moments of a frame at which the sound CPU stands at a known clock
--   APU  <frame> <hash of its RAM> <hash of the DSP registers> <hash of the echo buffer> <hash of the RAM that has never been echo buffer>     when line 225 begins
--   APU0 <frame> the same four                                                                                                                 at line 0 behind it
-- RAM without the I/O registers ($F0-$FF) and the echo buffer (counted apart: the DSP writes it), all 128 DSP registers.
-- The moments: Mesen2 catches the sound CPU up to the CPU's clock when a port is touched, when line 225 begins, and once more when the instruction of that moment is over.
-- "inputPolled" comes right behind the second of these three, the one at line 225: the sound CPU stands at the clock of the line's start, and pc/src/main.c shows its own at the same clock (APU).
-- "startFrame" is line 0: the third catch-up has happened, and usually the game's NMI has talked to the sound CPU; a program that models only the catch-up to the line's start differs here (APU0).
-- The frame's number is in both the one that line 0 has.
-- (The first moment was found by dkc1, the second is the one dkc2 and dkc3 looked at; with the merged chip's two catch-ups both are identical: board, 2026-12-25 14:23.)
-- APU_DUMP=n: "APUDUMP <hex of RAM and registers>" at that frame, at the first moment. pc/src/main.c prints the same.
local A, D = emu.memType.spcRam, emu.memType.spcDspRegisters
APU_DUMP = APU_DUMP or -1
local was = {}                                    -- blocks of 4 bytes, looked at once a frame, at line 225
local function look(tag, f)
  local delay = emu.read(0x7D, D, false) & 15
  local echo = emu.read(0x6D, D, false) << 8
  local stop = echo + (delay > 0 and delay * 2048 or 4)
  local hr, he, hd, hn = 0, 0, 0, 0
  for i = 0, 0xFFFF do
    if i < 0xF0 or i > 0xFF then
      local v = emu.read(i, A, false)
      if not was[i >> 2] then hn = (hn * 31 + v) & 0xFFFFFFFF end
      if (i >= echo and i < stop) or (stop > 0x10000 and i < stop - 0x10000) then he = (he * 31 + v) & 0xFFFFFFFF else hr = (hr * 31 + v) & 0xFFFFFFFF end
    end
  end
  for i = 0, 0x7F do hd = (hd * 31 + emu.read(i, D, false)) & 0xFFFFFFFF end
  print(string.format("%s %d %08X %08X %08X %08X", tag, f, hr, hd, he, hn))
end
emu.addEventCallback(function()
  local f = emu.getState()["ppu.frameCount"]
  if f == APU_DUMP then
    local t = {}
    for i = 0, 0xFFFF do t[#t + 1] = string.format("%02X", emu.read(i, A, false)) end
    for i = 0, 0x7F do t[#t + 1] = string.format("%02X", emu.read(i, D, false)) end
    print("APUDUMP " .. table.concat(t))
  end
  local delay = emu.read(0x7D, D, false) & 15
  local echo = emu.read(0x6D, D, false) << 8
  local stop = echo + (delay > 0 and delay * 2048 or 4)
  if emu.read(0x6C, D, false) & 0x20 == 0 then for i = echo, stop - 1, 4 do was[(i & 0xFFFF) >> 2] = true end end
  if f % APU_LOG == 0 then look("APU", f) end
end, emu.eventType.inputPolled)
emu.addEventCallback(function()
  local f = emu.getState()["ppu.frameCount"]
  if f % APU_LOG == 0 then look("APU0", f) end
end, emu.eventType.startFrame)
-- APU_POKE="frame:kind:address:value,..." (hexadecimal address and value; kind r = the sound CPU's memory, d = the sound chip's registers): written behind the look at line 225 of that frame.
-- For constructed cases only; pc/src/main.c does the same at the same clock of the sound CPU.
if APU_POKE then
  local pokes = {}
  for fr, kind, adr, val in string.gmatch(APU_POKE, "(%d+):(%a):(%x+):(%x+)") do pokes[#pokes + 1] = {tonumber(fr), kind, tonumber(adr, 16), tonumber(val, 16)} end
  emu.addEventCallback(function()
    local f = emu.getState()["ppu.frameCount"]
    for _, p in ipairs(pokes) do if p[1] == f then emu.write(p[3], p[4], p[2] == "r" and A or D) end end
  end, emu.eventType.inputPolled)
end
