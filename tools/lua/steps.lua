-- A scenario as a list of steps (cfg/scenarios.json "STEPS", joined with ";"), run behind lockstep.lua, one look at it after each logic frame:
--   wait N | until COND [max]             let time pass (max: logic frames, default 3000; then the scenario has failed)
--   press BTNS | hold BTNS N | hold BTNS COND [max] | mash BTNS COND [max]          buttons joined with +, "2:" before them = pad 2
--   poke A=V ... | keep A=V ... | free    write to WRAM now (A|V: set bits, A~V: clear them) | after every logic frame | stop that
--   random N | randomright N | randomright COND [max]      pads as random_input.lua makes them
--   travel PX N | travel PX COND [max]    randomright, and the Kong is carried on by PX pixels a frame, 200 frames of 240: a run sees all of a level
--   stomp TYPE N | stomp TYPE COND [max]  the Kong is dropped on an object of that type (hex; more with commas: 15,70; not,69,70: any but these) again and again: how bosses are beaten
--   throw TYPE THING COND [max]           things of the type THING are thrown at an object of that type
--   leave                                 out of a level by its goal: the Kong's state $1E with the fade it starts (docs/parity.md)
--   enter ROOM | exit                     from a level into a bonus room (hex; flags $0020, $0400 or $0800), and back out: states $4E and $4F
--   go NODE                               the map's cursor put on a place (its number, hex): $3E
--   code ADDR N                           a sequence of N buttons that the game compares with its own table at ADDR; read from the ROM, not kept here
--   want COND | say TEXT | show A ...     must be true now | a place that was reached | print words
--   play                                  the pads of a recording (REC, from build/play/<name>.rec: scenario play:<name>), one entry for each logic frame from the first on; must be the first step
--   @name                                 the steps of another scenario (tools/pclockstep.py puts them in)
-- COND may also be a place, :map :level :title ... (PLACES below): that screen, with the picture fully bright.
-- A: hex offset in WRAM. V: 2 hex digits a byte, 4 a word. COND: A=V A!=V A<V A>V, A/M=V with a mask first, joined with &.
-- Writes are printed as "LP <logic frame> <address> <byte>": the program does the same after the same frame's fingerprint. "STEPS DONE" is the last
-- line of a scenario that got to its end, with "SRAMEND <hex>": the battery memory for a scenario that starts from it (SRAM_HEX).
-- ROOMS = "1,2,3": the same steps for one level after the other, with one run-up: at $8082AF, where LEVEL changes $3E, the emulator's state is
-- kept, and each level begins from it. "ROOM <n>" stands before the lines of each; what comes before the first belongs to all.
local W, SR, S = emu.memType.snesWorkRam, emu.memType.snesSaveRam, emu.memType.snesMemory
local n, k, t, steps, kept = 0, 1, 0, {}, {}
local pads = {{}, {}}
for s in string.gmatch(STEPS, "[^;]+") do
  local w = {}
  for x in string.gmatch(s, "%S+") do w[#w + 1] = x end
  if #w > 0 then w.text = s; steps[#steps + 1] = w end
end
local function peek(a, size) local v = emu.read(a, W, false); if size == 2 then v = v | emu.read(a + 1, W, false) << 8 end; return v end
-- $1C: the frame routine ($80xxxx); the hook runs before a level puts its own back, so there it is still $A98E. Brightness $051A
local PLACES = {logo = 0xBC9E, title = 0xCC69, files = 0xF848, players = 0xE047, map = 0xE677, level = 0xA98E, cranky = 0xEE54, candy = 0xF0F3,
  funky = 0xF592, gameover = 0xDEAC, language = 0xFBFB, water = 0xDA98, copier = 0xEA43}
local function at(place)
  if not PLACES[place] then error("place: " .. place) end
  return peek(0x1C, 2) == PLACES[place] and peek(0x51A, 2) & 0xFF == 0x0F
end
local function cond(c)
  for one in string.gmatch(c, "[^&]+") do
    if string.sub(one, 1, 1) == ":" then
      if not at(string.sub(one, 2)) then return false end
      goto next
    end
    do
    local a, m, op, v = string.match(one, "^(%x+)/?(%x*)([!<>=]+)(%x+)$")
    if not a then error("condition: " .. one) end
    local x, y = peek(tonumber(a, 16), #v > 2 and 2 or 1), tonumber(v, 16)
    if m ~= "" then x = x & tonumber(m, 16) end
    if not ((op == "=" and x == y) or (op == "!=" and x ~= y) or (op == "<" and x < y) or (op == ">" and x > y)) then return false end
    end
    ::next::
  end
  return true
end
local function poke(kv)
  local a, op, v = string.match(kv, "^(%x+)([=|~])(%x+)$")
  if not a or #v > 4 then error("poke: " .. kv) end
  a = tonumber(a, 16)
  for i = 1, #v > 2 and 2 or 1 do
    local b = tonumber(v, 16) >> (8 * (i - 1)) & 0xFF
    if op == "|" then b = peek(a + i - 1, 1) | b elseif op == "~" then b = peek(a + i - 1, 1) & ~b end
    emu.write(a + i - 1, b, W)
    print(string.format("LP %d %05X %02X", n, a + i - 1, b))
  end
end
local function buttons(s)
  local p, r = 1, {}
  if string.sub(s, 1, 2) == "2:" then p = 2; s = string.sub(s, 3) end
  for b in string.gmatch(s, "[^+]+") do r[b] = true end
  pads = {{}, {}}; pads[p] = r
end
local rs = SEED
local function rnd() rs = (rs * 1103515245 + 12345) % 2147483648; return rs >> 8 end
local left = 0
local function random(right)
  if left <= 0 then
    local h = {}
    for _, b in ipairs({"a", "b", "x", "y", "up", "down", "left", "right"}) do if rnd() % 4 == 0 then h[b] = true end end
    if h.up and h.down then h.down = nil end
    if h.left and h.right then h.right = nil end
    if right and rnd() % 4 ~= 0 then h.left = nil; h.right = true; h.y = true end
    pads = {h, h}; left = 4 + rnd() % 30                -- both pads: in a game of two the one whose turn it is counts
  end
  left = left - 1
end
local function leave()                            -- $0512 of the one in play: which slot leads is $056F (1: the first Kong)
  local x = peek(0x56F, 2) == 2 and 4 or 2
  poke(string.format("%X=001E", 0x1029 + x)); poke("051A=820F")
end
local function enter_room(to)                     -- to a room, as the way into a bonus room does it ($BF9EDB); nil: back out of one ($BF9F51)
  local x = peek(0x56F, 2) == 2 and 4 or 2
  if to then poke(string.format("%X=%04X", 0x1705 + x - 2, tonumber(to, 16))) end
  poke(string.format("%X=%s", 0x1029 + x, to and "004E" or "004F")); poke("051A=820F")
end
local height                                      -- $0BC1 grows upwards
local function push(px)                           -- 200 frames carried on, a little above where he was, then 40 on his own among what is there
  local x = peek(0x56F, 2) == 2 and 4 or 2
  if peek(0x1C, 2) ~= 0xA98E or peek(0x51A, 2) ~= 0x0F or t % 240 >= 200 then height = nil; return end
  local y = peek(0xBC1 + x, 2)
  if not height then height = math.max((y > 0x8000 and 0 or y) + 0x50, 0x80) end
  poke(string.format("%X=%04X", 0xB19 + x, (peek(0xB19 + x, 2) + px) & 0xFFFF))
  poke(string.format("%X=0000", 0xEF1 + x))
  if y < height or y > 0x8000 then poke(string.format("%X=%04X", 0xBC1 + x, (y + 5) & 0xFFFF)) end
end
local dropped = 0
local function stomp(kinds)                       -- above the first object of these types, falling, when it can be hurt (ObjProof $109D clear, ObjContact $11A1 set) or 200 frames
  local x = peek(0x56F, 2) == 2 and 4 or 2        -- after the last fall; on the map (he has died) back in. Between two falls nothing hurts the Kong (KongProtected)
  pads = {{}, {}}
  if t == 0 then dropped = 0 end
  if at("map") then if t % 60 < 4 then pads[1].a = true end; return end
  if peek(0x1C, 2) ~= 0xA98E then return end
  if t - dropped > 18 then poke("16D5=0003"); poke("16D7=0003") end
  if t - dropped < 70 then return end
  for o = 6, 0x32, 2 do
    local kind = peek(0xD45 + o, 2)
    local soft = (peek(0x109D + o, 2) & 5 == 0 or x == 2 and (kind == 6 or kind == 0x2F or kind == 0x46)) and peek(0x11A1 + o, 2) ~= 0      -- those three only the first Kong hurts ($BFA831)
    local named = string.find(kinds, string.format(",%02X,", kind), 1, true)
    if string.sub(kinds, 1, 5) == ",not," then named = not named and kind ~= 0 and soft end                      -- anything that can be hurt but these
    if named and (t - dropped >= 200 or soft) then
      poke("16D5=0000"); poke("16D7=0000")
      poke(string.format("%X=%04X", 0xB19 + x, peek(0xB19 + o, 2))); poke(string.format("%X=%04X", 0xBC1 + x, (peek(0xBC1 + o, 2) + 0x40) & 0xFFFF))
      poke(string.format("%X=FC00", 0xEF1 + x)); dropped = t; return
    end
  end
end
local let_go = -99
local function throw(boss, thing)                 -- for bosses that only a thrown barrel hurts: beside the thing, Y held until he has it ($16F5), then beside the boss, Y let go
  local x = peek(0x56F, 2) == 2 and 4 or 2
  pads = {{}, {}}
  if t == 0 then let_go = -99 end
  if at("map") then if t % 60 < 4 then pads[1].a = true end; return end
  if peek(0x1C, 2) ~= 0xA98E then return end
  poke("16D5=0003"); poke("16D7=0003")
  if t - let_go < 60 then return end
  local function find(kind) for o = 6, 0x32, 2 do if peek(0xD45 + o, 2) == kind then return o end end end
  local function put(o, dx, dy)
    poke(string.format("%X=%04X", 0xB19 + x, (peek(0xB19 + o, 2) + dx) & 0xFFFF)); poke(string.format("%X=%04X", 0xBC1 + x, (peek(0xBC1 + o, 2) + dy) & 0xFFFF))
    poke(string.format("%X=%04X", 0xC69 + x, peek(0xC69 + x, 2) & 0xBFFF))                       -- he looks to the right
  end
  if peek(0x16F5 + x - 2, 2) == 0 then
    local o = find(thing)
    if o and t % 40 == 0 then put(o, -16, 0) end
    pads[1].y = t % 40 > 4
  else
    pads[1].y = true
    local o = find(boss)
    if o and t % 40 == 39 then put(o, -28, 0); pads[1].y = false; let_go = t end
  end
end
local BITS = {{0x8000, "b"}, {0x4000, "y"}, {0x2000, "select"}, {0x1000, "start"}, {0x800, "up"}, {0x400, "down"}, {0x200, "left"}, {0x100, "right"}, {0x80, "a"}, {0x40, "x"}, {0x20, "l"}, {0x10, "r"}}
local function code(w)                            -- 3 frames held, 5 free, for each button; the first bit of an entry that has several
  local i = t // 8
  if i >= tonumber(w[3]) then return true end
  local a = tonumber(w[2], 16) + 2 * i
  local v = emu.read(a, S, false) | emu.read(a + 1, S, false) << 8
  pads = {{}, {}}
  if t % 8 < 3 then for _, e in ipairs(BITS) do if v & e[1] ~= 0 then pads[1][e[2]] = true; break end end end
  return false
end
local recPads                                     -- a recording of buttons (tools/play.py): REC = "pad1 pad2 count,...", entry n is held after logic frame n. Nothing but pads
local function play()
  if not recPads then
    recPads = {}
    for p1, p2, c in string.gmatch(REC, "(%x+) (%x+) (%d+)") do
      for _ = 1, tonumber(c) do recPads[#recPads + 1] = {tonumber(p1, 16), tonumber(p2, 16)} end
    end
  end
  local e = recPads[n]
  pads = {{}, {}}
  if not e then return true end
  for i = 1, 2 do for _, b in ipairs(BITS) do if e[i] & b[1] ~= 0 then pads[i][b[2]] = true end end end
  return false
end
local over, moved = false, false                  -- moved: the state was loaded, t belongs to the new level
local rooms, room, home, kept0 = {}, 0, nil, nil
for r in string.gmatch(ROOMS or "", "%d+") do rooms[#rooms + 1] = tonumber(r) end
local function enter()
  room = room + 1
  print("ROOM " .. rooms[room])
  emu.write(0x3E, rooms[room] & 0xFF, W); emu.write(0x3F, rooms[room] >> 8, W)
  print("LEVEL " .. rooms[room] .. " at frame " .. frame)
end
local function finish(text)                       -- only from an exec callback: a state cannot be loaded elsewhere
  print(text)
  if not home or room >= #rooms then emu.stop(0); return end
  if not emu.loadSavestate(home) then print("LUAERR state not loaded"); emu.stop(0); return end
  n, k, t, frame, rs, left = table.unpack(kept0)
  probeRestore(kept0.probe)
  kept, pads, over, moved = {}, {{}, {}}, false, true
  enter()
end
if #rooms > 0 then
  emu.addMemoryCallback(function()
    if home then return end
    kept0 = {n, k, t, frame, rs, left, probe = probeState()}
    home = emu.createSavestate()
    enter()
  end, emu.callbackType.exec, 0x8082AF, 0x8082AF, emu.cpuType.snes, S)
  onFrame(function()                              -- a level that never gets to a logic frame must not end the others
    if not home or over or frame < kept0[4] + (ROOM_FRAMES or 2000) then return end
    over = true
    local id
    id = emu.addMemoryCallback(function()
      emu.removeMemoryCallback(id, emu.callbackType.exec, 0x800000, 0xFFFFFF, emu.cpuType.snes, S)
      finish("STEPFAIL " .. n .. " no end after " .. (ROOM_FRAMES or 2000) .. " video frames in step " .. k)
    end, emu.callbackType.exec, 0x800000, 0xFFFFFF, emu.cpuType.snes, S)
  end)
end
local function one()                               -- true: the step is done
  local w = steps[k]
  local v, max = w[1], 3000
  if v == "wait" then return t >= tonumber(w[2]) end
  if v == "until" then max = tonumber(w[3] or max); if cond(w[2]) then return true end
  elseif v == "press" then buttons(w[2]); if t >= 3 then pads = {{}, {}} end; return t >= 6
  elseif v == "hold" then
    buttons(w[2]); max = tonumber(w[4] or max)
    if tonumber(w[3]) and not string.find(w[3], "[=<>]") then if t >= tonumber(w[3]) then return true end; max = 1e9
    elseif cond(w[3]) then return true end
  elseif v == "mash" then
    buttons(w[2]); if t % 8 >= 3 then pads = {{}, {}} end; max = tonumber(w[4] or max)
    if cond(w[3]) then return true end
  elseif v == "poke" then for i = 2, #w do poke(w[i]) end; return true
  elseif v == "keep" then for i = 2, #w do kept[#kept + 1] = w[i] end; return true
  elseif v == "free" then kept = {}; return true
  elseif v == "random" or v == "randomright" then
    random(v == "randomright"); max = tonumber(w[3] or max)
    if tonumber(w[2]) then if t >= tonumber(w[2]) then return true end; max = 1e9 elseif cond(w[2]) then return true end
  elseif v == "travel" then
    random(true); push(tonumber(w[2])); max = tonumber(w[4] or max)
    if tonumber(w[3]) then if t >= tonumber(w[3]) then return true end; max = 1e9 elseif cond(w[3]) then return true end
  elseif v == "stomp" then
    stomp("," .. w[2] .. ","); max = tonumber(w[4] or max)
    if tonumber(w[3]) then if t >= tonumber(w[3]) then return true end; max = 1e9 elseif cond(w[3]) then return true end
  elseif v == "throw" then
    throw(tonumber(w[2], 16), tonumber(w[3], 16)); max = tonumber(w[5] or max)
    if cond(w[4]) then return true end
  elseif v == "play" then if play() then return true end; max = 1e9
  elseif v == "leave" then leave(); return true
  elseif v == "enter" then enter_room(w[2]); return true
  elseif v == "exit" then enter_room(nil); return true
  elseif v == "go" then poke("003E=" .. string.format("%04X", tonumber(w[2], 16))); return true
  elseif v == "code" then return code(w)
  elseif v == "want" then if cond(w[2]) then return true end; max = -1
  elseif v == "say" then print("SAY " .. n .. " " .. w.text); return true
  elseif v == "show" then
    local r = {}
    for i = 2, #w do r[#r + 1] = string.format("%s:%04X", w[i], peek(tonumber(w[i], 16), 2)) end
    print("SHOW " .. n .. " " .. table.concat(r, " ")); return true
  else error("step: " .. w.text) end
  if t > max then over = true; finish(string.format("STEPFAIL %d step %d:%s", n, k, " " .. w.text)) end
  return false
end
local function step()
  n = n + 1
  if over then return end
  local ok, err = pcall(function()
    for _, kv in ipairs(kept) do poke(kv) end
    while one() do
      pads = {{}, {}}
      k = k + 1; t = 0
      if k > #steps then
        over = true
        local h = {}
        for i = 0, 0x7FF do h[#h + 1] = string.format("%02X", emu.read(i, SR, false)) end
        print("SRAMEND " .. table.concat(h))
        finish("STEPS DONE " .. n)
        moved = false
        return
      end
    end
    if moved then moved = false; return end
    t = t + 1
  end)
  if not ok then over = true; finish("STEPFAIL " .. n .. " " .. tostring(err)) end
end
for a in string.gmatch(WAITS, "%x+") do
  a = tonumber(a, 16)
  emu.addMemoryCallback(step, emu.callbackType.exec, a, a, emu.cpuType.snes, S)
  emu.addMemoryCallback(step, emu.callbackType.exec, a & 0x7FFFFF, a & 0x7FFFFF, emu.cpuType.snes, S)      -- the start runs in bank $00
end
-- the Mesen built here takes the port from the third argument (LuaApi::SetInput pads three to four and reads from the end)
emu.addEventCallback(function() emu.setInput(pads[1], 0, 0); if PADS == 2 then emu.setInput(pads[2], 0, 1) end end, emu.eventType.inputPolled)
-- What the game really reads from port 2: emu.read's peek at $421A gives the upper byte twice (Mesen2, InternalRegisters::Peek), so the second
-- number of lockstep.lua's JOY lines cannot be used. tools/pclockstep.py puts this one in its place.
if PADS == 2 then
  local low = 0
  for i = 0, 0x7F do
    local b = (i < 0x40 and i or i + 0x40) << 16
    emu.addMemoryCallback(function(_, v) low = v & 0xFF end, emu.callbackType.read, b + 0x421A, b + 0x421A, emu.cpuType.snes, S)
    emu.addMemoryCallback(function(_, v) print(string.format("JOY2 %04X", low | (v & 0xFF) << 8)) end, emu.callbackType.read, b + 0x421B, b + 0x421B, emu.cpuType.snes, S)
  end
end
if SRAM_HEX then
  emu.addMemoryCallback(function()
    for i = 0, 0x7FF do emu.write(i, tonumber(string.sub(SRAM_HEX, i * 2 + 1, i * 2 + 2), 16), SR) end
  end, emu.callbackType.exec, 0x008000, 0x008000, emu.cpuType.snes, S)
end
