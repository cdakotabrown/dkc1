# Sound, the main processor's side: $8AB0ED-$8AB538, $B99023-$B990FF
C: c/sound.c, c/loader.c (music of a level). Names: cfg/labels.d/loader.txt, kernel.txt. The sound CPU's own program is another area; what is said about it here is only what can be seen from
the main processor: which bytes go where, and which answers it waits for. "Seen" = watched in the program or in Mesen2, "read" = from the code only. Numbers with $ are hexadecimal.

## Flow
1. Start of the game, $80803B: `UploadSoundLoader` $8AB0ED puts a loader of $28 bytes into the sound CPU with the console's own start program: wait for $BBAA in the ports, then address, $CC,
   and one byte after the other with a running number. From $8AA342, to sound address $04B8. `$00` = $29 afterwards: the number of the next byte. Seen.
2. $8AB133 sends two blocks through this loader: the driver, $D7B bytes from $8AA372 to $04E8, and the effects from $C92D95, $E26 bytes to $2380. Nothing is started yet. Seen.
3. $8AB3F6 the samples every song needs, once ($80C27B; `$0525` says that it is done).
4. For each song: $B99027 the samples it needs besides (only if `$0521`, the song they belong to, is another one), $8AB1CB its notes (to $12A0), start.
5. While a song plays the driver runs, and only commands of 2 bytes are sent, `SendSoundCommand` $8AB1AF. Before anything can be loaded again it is sent back into the loader: command $FF.

| routine | does |
|---|---|
| $B99036 play_song | A = song: NMI off (`$4200` = 1), stop, samples, notes, start |
| $B99049 change_song | the same, but nothing if this song is playing already (`$0523`) |
| $B990E7 stop_sound | `$0523` = 0. If the driver runs (`$051D`): command $FF |
| $B99023 | the samples only (the first logos load the short list 27 that way with song $0A) |
| $B990CE | notes and start, command $FE |

Every wait is a loop on a port without a way out: a sound CPU that does not answer stops the game. (One case is known: an effect sent before command $FE, see "The driver" below. The game was not seen doing that.)

## Protocol
The main processor remembers in `$00` the number that the sound CPU has to show in port 0 ($2140) before the next step may be sent.

| | port 0 | port 1 | ports 2, 3 |
|---|---|---|---|
| one byte of data | (old number ^ $80) \| 1 | the byte | the address it goes to |
| start the driver | (old number ^ $80) & $80 | | the address, $05E8 |
| a command to the driver ($8AB1AF) | (old number ^ $80) \| 1 | low byte: command | port 2: high byte |

Every byte carries its own address, so there is no "go to". A block has a head of 4 bytes in ROM: size in bytes, address in the sound memory. $8AB4EB reads the head; $8AB504 sends data without one,
but always skips 4 bytes first: its callers give an address that is **4 too low**.
After a song's block the driver is started at $05E8; it shows $FF in port 1 when it runs.

### Commands
| low byte | high byte | |
|---|---|---|
| $FE | 0 | play the song at $12A0 |
| $FF | 0 | stop, back into the loader |
| other: number of an effect | voice 4-7 | at once; there is no queue, the main processor waits for the answer to the command before |

Effects are asked for through five entries in bank $BF ($BFFB62-$BFFBAB, not this area), which differ in the voice. In the look 5 (`$32`) they move one voice down, probably because the music there needs the upper one:

| entry | voice | in look 5 |
|---|---|---|
| $BFFB62 | 4 | 6 |
| $BFFB71 | 5 | 4 |
| $BFFB8F | 6 | 5 |
| $BFFBA2 | 7 | 7 |

`$F5` is their scratch word. A number of an effect found so far: see the routines of the screens' animations in c/loader_show.c.

## Tables
| table | entries | what | ends because |
|---|---|---|---|
| $8AB15E | 27 * 3 bytes | song -> its block, with a head | code at $8AB1AF |
| $8AB212 | 28 words | song -> list of samples; number 27 = $B330, 4 samples for the first logos | the first list, $8AB24A |
| $8AB24A | words, $FFFF ends | 29 samples that are always there, 31,484 bytes | |
| $8AB286-$8AB3F5 | words, $FFFF ends | lists of songs, 1 to 11 samples, at most 12,140 bytes. Two songs (18 and 26) share $B38A | code at $8AB3F6 |
| $89FF00 | 70 * 3 bytes | sample -> its data, $C70000-$C821A9 | what follows are no such addresses |

A sample in ROM: word = offset of the loop from its beginning, word = size, then the data as the sound chip takes it (BRR, 9 bytes for 16 values).
The songs' blocks have $1D3 to $10A6 bytes and all go to $12A0, so the highest address used is $2345; the effects begin at $2380.

## Memory of the sound CPU as it is filled
| address | what |
|---|---|
| $04B8 | loader, $28 bytes |
| $04E8 | driver, $D7B bytes. Its first 255 bytes are overwritten by the table "sample number -> place in the directory" ($7E7000 in main memory) |
| $12A0 | the song |
| $2380 | the effects, $E26 bytes |
| $3200 | directory of the sound chip, 4 bytes for each sample: start, loop |
| $3300 | samples, one behind the other in the order they were asked for: first the common ones, then those of the song over the ones of the song before |

That table explains the note in docs/ROM.md that $04E8-$052D differ from the ROM. It has 256 bytes in main memory; 255 are sent, the last one never is (no sample has that number).

## Memory
| address | name | meaning |
|---|---|---|
| `$00` | SoundHandshake | number that port 0 must show before the next word |
| `$16`, `$18`, `$1A` | | end of the directory, end of the samples, number of samples after the common ones: where a song's samples begin |
| `$051D` | SoundOn | the driver runs |
| `$0521` | SongOfSamples | $FFFF at the start |
| `$0523` | SongPlaying | 0 also when nothing plays, so `change_song(0)` after a stop does nothing (read) |
| `$0525` | | common samples are loaded |
| `$7E7000` | | sample number -> place in the directory |

## Which level has which song
By `play_level_song`, table $B983B6. Songs $09, $0A, $0C, $0F, $12, $14, $16, $19 and $1A are in no level; the screens use some of them (docs/screens.md).
What a song sounds like nobody has written down: the names by look are in docs/loader.md.

## Open
- What the driver does with the high byte of effects beyond the voice, and the format of songs: area sound.
- $B9916D: a player for songs and effects by pad from the makers; nothing calls it.
- Whether 0 in `$0523` ever keeps song 0 from starting. Not for levels: they use $B99036. $B99049 is called by screens only.

# The sound CPU's side: loader, driver, songs, effects
Read from the ROM with `tools/spcdis.py` (listing: build/sound/driver.s; names: cfg/spc.d/) and proved by the C of it (c/spc_*.c), which does the same as the original in every write to the
sound chip and in its memory (see "Checked by" below). Numbers with $ are hexadecimal; addresses here are the sound CPU's own. "Chip" = the sound chip (S-DSP).
The driver is $D7B bytes: 1393 instructions with the loader, six tables; no byte is left over (`tools/spcdis.py --check`).

## The driver
### One round ($0606-$071E)
1. Has port 0 another number than the last time? Then port 2 (value) and port 1 (message) are taken and the number is given back. One message in a round, so at most one in a tick; the main processor waits meanwhile.
2. Wait for timer 0: 8000 / `Clock` ticks a second. `Clock` ($EC) is 60 at the start (133 ticks); every song sets 100 with its first commands: **80 ticks a second**.
3. The tempo is added to a counter of 8 bits; if it overflows this tick is a **step**. Songs: tempo ($27) * 80 / 256 steps a second. Effects have a tempo of their own ($2A, byte 17 of the song): 160 in all songs but $0F
   (128), so 50 steps a second.
4. For voice 0 to 7: the song's channel, then, if an effect has the voice, the effect's channel. In a step they count their lengths and read on; in a tick without a step only slide, vibrato and tremolo go on.

Ticks that pass while the driver works are lost (it asks whether the timer has counted, not how often). In the game's songs, also with effects: 0 of 597,577 ticks.

| message | does | sent by the game |
|---|---|---|
| $FF | voices off, 25 ms by timer 1, echo off, chip stopped (FLG = $A0), 0 on port 1, back to the loader | yes |
| $FE | begin to play | yes |
| $FD | `Part` = value, for command $2D | never |
| $FC | `Mono` = value: volumes become the mean of left and right | never |
| other | effect on voice `value` | yes; from $80 up it would be the effect - $80 |

$FD and $FC run a tick at once, without waiting. **An effect before $FE** waits for a timer that stands still, for ever, and then the main processor does, too. The logos send $FE only some
frames after the song's start ($80BDC3, $80C0C0); no request for an effect was found in their code.

### Channels
16: 0-7 play the song, 8-15 effects. Channel 8 + n sounds on voice n, like channel n: **song and effects share the 8 voices**.
An effect takes its voice at once, also from another effect: its first step lets go what sounds there, the second begins. `Taken` ($01A0 + n) is 1 then: the song's channel goes on counting and carries out commands, but starts no notes. When the effect ends (command 0) the voice is off
until the song's next note; the echo is switched back to what the song's channel had (`EchoOn`), noise is off. An effect that never ends is ended by effect 0, which consists of nothing but command 0.
Effects are not ranked: the last one wins.

### Notes
A byte from $80 up is a note, $80 a rest. Place in the table of pitches ($11E6) = note - $80 + transposition, modulo 128. 62 places: 0 is pitch 0; 1-61 are 12 to the octave, 37 is the sample's own speed (pitch $1000), 61 $3FFF.
`FineTune` adds pitch * n / 1024 (n signed), so up to an eighth.
Behind the note stands its length in steps: 1 byte; 2 (high, low) after command $2B; none while a fixed length (command 6) holds. A length of 0 is one of 1. The voice is let go one step before the end; a note of a single step is not.
A note writes volume, pitch, sample, envelope, gain ($7F, without effect while the envelope is on), then key-off 0 and key-on.

### Slide, vibrato, tremolo
All three count ticks, not steps, and begin anew with each note.
- **Slide**: after `delay` ticks (0: after `interval`), every `interval` ticks `change` is added to the pitch, `steps` times. The first `back` of them go the other way.
- **Vibrato**: every `interval` ticks `change`; after `half` changes it turns. The first swing goes up and has `half` / 2 changes.
- **Tremolo**: the same with both volumes.

A delay of 255 for a slide means never; an interval, `steps` or `half` of 0 counts as 256.

### Echo
Buffer $DF00-$FEFF, delay 4 (64 ms); cleared at the start of each song. Until a song gives command $15 the chip may not write there (FLG bit 5); song 0 never does and has no echo. All others: volume 23 on both sides, feedback 11 to
99. The samples of the longest list (song 0) end at $DD68, 408 bytes below the buffer.

### Commands of songs and effects
One table for both ($1014, 49 entries). Used: at how many places of the songs and of the effects, each channel counted by itself, and in how many of the 27 songs
and the 112 different effects.

| byte | bytes | operands | does | used in songs | in effects |
|---|---|---|---|---|---|
| 00 | 1 |  | end; an effect gives the voice back | 51 in 8 | 110 in 110 |
| 01 | 2 | sample | sample of the game (0-69); fine tune becomes 0 | 1160 in 27 | 125 in 110 |
| 02 | 3 | left, right | volume, signed, from the next note on | 4193 in 27 | 326 in 110 |
| 03 | 3 | address | go on there | 165 in 21 | 3 in 3 |
| 04 | 4 | times, address | play that part so often; up to 8 inside each other (at most 4 are used) | 2315 in 27 | 23 in 9 |
| 05 | 1 |  | end of the part | 1137 in 27 | 9 in 9 |
| 06 | 2 / 3 | length | for all following notes; two bytes after $2B | 167 in 15 | 23 in 21 |
| 07 | 1 |  | each note has its own length again | 157 in 15 | 23 in 21 |
| 08 | 6 | delay, interval, steps, change, back | slide up | 197 in 15 | 14 in 14 |
| 09 | 6 | the same | slide down: the change is taken negative | 43 in 11 | 7 in 7 |
| 0A | 1 |  | slide off | 210 in 17 | - |
| 0B | 2 | value | tempo of the song, also from an effect | 22 in 6 | - |
| 0C | 2 | value | added to it | 1 in 1 | - |
| 0D | 4 | half, interval, change | vibrato | - | 14 in 14 |
| 0E | 1 |  | vibrato off | 67 in 10 | - |
| 0F | 5 | half, interval, change, delay | vibrato that begins later | 237 in 23 | 9 in 9 |
| 10 | 3 | two bytes | envelope, as the chip takes it (ADSR) | 2618 in 27 | 171 in 110 |
| 11 | 3 | left, right | main volume | 27 in 27 | - |
| 12 | 2 | value | fine tune, signed | 668 in 27 | 29 in 12 |
| 13 | 2 | value | transposition, signed | 654 in 27 | 6 in 6 |
| 14 | 2 | value | added to it | 482 in 15 | 11 in 11 |
| 15 | 4 | feedback, left, right | echo; from now on it is written | 26 in 26 | - |
| 16 | 1 |  | echo on for this voice | 218 in 25 | 13 in 13 |
| 17 | 1 |  | echo off | 128 in 25 | 7 in 7 |
| 18 | 9 | 8 values | filter of the echo | 28 in 27 | - |
| 19 | 2 | value | clock of the noise, 0-31 | - | 5 in 5 |
| 1A | 1 |  | this voice plays noise instead of the sample | - | 5 in 5 |
| 1B | 1 |  | the sample again | - | 5 in 5 |
| 1C-20 | 5 | left, right, two bytes | keep volume and envelope as set 1-5, for all channels together | - | - |
| 21-25 | 1 | | give set 1-5 to the voice | - | - |
| 26 | 5 | delay, interval, n, change | slide: n changes up, then n back down | - | - |
| 27 | 5 | the same | down and back up | - | - |
| 28 | 4 | sample, left, right | 1 and 2 together | 79 in 9 | - |
| 29 | 2 | speed | fade: in every step of the song so much more is taken off all main volumes, down to 0 | - | - |
| 2A | 2 | value | `Clock`: 8000 / value ticks a second | 27 in 27 | - |
| 2B | 1 |  | lengths have 2 bytes | 150 in 14 | 3 in 3 |
| 2C | 1 |  | lengths have 1 byte | 150 in 14 | 3 in 3 |
| 2D | 3 and more | addresses | go on at number `Part` of them | - | - |
| 2E | 2 | value | `Part`; without $2D it does nothing | 3 in 3 | - |
| 2F | 5 | half, interval, change, delay | tremolo around the volume of now | 6 in 1 | - |
| 30 | 1 |  | tremolo off | 6 in 1 | - |

$31-$7F have no entry; none occurs. Every channel of every song and every effect was followed through this table (`tools/spcsong.py`): all end or repeat, none leaves its block.
Never used by the game: 1C-27, 29, 2D, and with 2D missing, 2E. So the driver can do more than the game asks for: fades, mono, songs in parts.

### Formats
- **Song**: 8 addresses of channels, tempo, tempo of the effects, then the channels.
- **Effects**: one address each, 119 of them ($00-$76); the table ends where the lowest effect begins ($246E). The stretches $2FB5-$305E and $3182-$31A5 belong to no number; they read cleanly as 12 more effects that nothing can start.
- **Samples in ROM** ($89FF00): loop, size, data. The chip's blocks have 9 bytes for 16 values. 68 of 70 have one byte too many at the end; it is sent, too, and does no harm. Bit 1 of a block's first byte: go back to the loop; bit 0: the end.
- **Directory** ($3200): start and loop address, 4 bytes for each. A song names a sample by the game's number; $04E8 + number gives the place in the directory.

### Tables in the program
| address | what | ends because |
|---|---|---|
| $04E8 | 256 bytes, sample -> place in the directory. Zeros in the ROM | the code at $05E8 |
| $1004 | 16 bytes, bit of the voice, twice 8 | the commands at $1014 |
| $1014 | 49 addresses, commands | code at $1076, which $05F3 calls |
| $11E6 | 62 words, pitches | $3FFF is the highest the chip takes; one byte 0 is left over |

### Memory
`+` = one byte for each of the 16 channels. All names: cfg/spc.d/ram.txt.

| address | what |
|---|---|
| $01-$06 | scratch |
| $0B, $0D | fade: taken off now, more in each step |
| $0E, $0F | clock of the noise (only written); $20 until the echo is set up |
| $10-$23 | five sets of volume and envelope |
| $24, $25 | playing; mono |
| $26-$28, $29-$2B | counter, tempo, "this tick is a step": song, effects |
| $2C+, $3C+ | steps left, high and low |
| $4C+, $5C+ | place, low and high |
| $6C+ | fine tune |
| $7C+, $8C+ | pitch now, high and low |
| $9C+, $AC+, $BC+, $CC+ | slide: changes left; vibrato: changes left, wait, delay |
| $DC+ | next free place for a call |
| $EC, $ED | `Clock`, `Part` |
| $0100+, $0160+, $0180+ | slide: wait, delay ($FF = over), changes the other way left |
| $0110+ | the channel runs |
| $0120+, $0130+ | fixed length, low and high |
| $0140+ | transposition |
| $0150+ | bits: 1 slide, 2 vibrato, 4 tremolo |
| $0170+, $01B0-$01EF | slide as the command said: change; delay, interval, steps, back |
| $0190+ | lengths have 2 bytes |
| $01A0+ | an effect has the voice (0-7) |
| $01F0-$01FF | stack; 7 bytes are the most that was used |
| $0200+, $0210+, $0220+, $0234+ | vibrato: half, interval, delay, change |
| $0230-$0233 | main volume left, right; echo left, right |
| $0244+ - $0294+ | sample, volume left, right, envelope (2), echo |
| $02A4+ - $0324+ | tremolo: delay, wait, interval, change, changes left, half, delay as said, volume at its start left, right |
| $0334, $03B4, $0434 | calls: address low, high, times left; 16 * 8 places each |
| $04DE, $04E0 | number of the last message; its value |

## Songs
Block: address in ROM, bytes. The names of the scenery are those of docs/levels.md. Select on the choice of games with a code (docs/screens.md) plays all 27.

| song | block | tempo | ends | asked for by |
|---|---|---|---|---|
| $00 | $8A9361, 4061 | 160 | repeats | 21 levels: jungle at night, rain; jungle room, sunset; jungle, day; tree tops and ropes |
| $01 | $C90000, 2100 | 192 | repeats | 25 levels: cave, brown; cave, dark; cave, dark, with fires; cave, dim red; cave, green; cave, violet |
| $02 | $C90838, 1863 | 128 | repeats | 13 levels: mine with lamps; mine, dark, lamps switched by barrels; mine, green fog |
| $03 | $8A8000, 3169 | 128 | repeats | 8 levels: under water, blue coral; under water, brown rocks; under water, green |
| $04 | $C93BBF, 4262 | 140 | repeats | 8 levels: mine cart; mine walkways |
| $05 | $C91CF8, 4249 | 160 | repeats | 9 levels: snow |
| $06 | $DF1650, 3056 | 154 | repeats | 10 levels: temple, outside |
| $07 | $C90F83, 3441 | 114 | repeats | 9 levels: factory; factory, the light goes out |
| $08 | $E3CDA7, 2560 | 122 | repeats | 16 levels: mine walkways |
| $09 | $D3D88C, 2595 | 222 | repeats | CopyrightFrame $80F2E9, GameChoiceFrame $80FB53 (never seen running), GameOverFrame $80DEF3, PlayerChoiceFrame $80E121 (never seen running), WavingTitleFrame $80DB2E |
| $0A | $EA0000, 519 | 160 | 5 s | nobody |
| $0B | $F095BE, 3020 | 91 | repeats | 6 levels: ice cave |
| $0C | $C16B84, 2354 | 255 | repeats | EnterMapOfPlace $80E275, MapFrame $80E6F1 |
| $0D | $C50000, 2318 | 80 | repeats | 10 levels: pine forest |
| $0E | $DFDBB4, 1486 | 122 | repeats | 1 level: inside the tree house |
| $0F | $F40000, 467 | 84 | 20 s | GameOverScreen $80DE3B |
| $10 | $DBF5D8, 2141 | 186 | repeats | 75 levels: cave, dark, with fires; cave, violet; factory; huts in high trees; huts in high trees, pale; ice cave; jungle at night, rain; jungle room, sunset; jungle, day; mine walkways; mine with lamps; mine, dark, lamps switched by barrels; pine forest; snow; temple, outside; under water, blue coral |
| $11 | $E10000, 481 | 160 | 4 s | Song11 $BE9845 |
| $12 | $EE1476, 867 | 154 | 8 s | Song12 $BE8922 |
| $13 | $C5EBC6, 2840 | 131 | repeats | 9 levels: huts in high trees; huts in high trees, pale |
| $14 | $C60000, 2421 | 120 | repeats | FunkyScreen $80F3DC |
| $15 | $E9C6A4, 4148 | 128 | repeats | 7 levels: boss's arena; jungle, day |
| $16 | $F1BB58, 1899 | 184 | repeats | CandyScreen $80EF93 |
| $17 | $8A8C65, 1784 | 144 | repeats | 1 level: inside the tree house, CrankyScreen $80EA5D |
| $18 | $C22ECC, 3935 | 186 | repeats | 1 level: deck of the ship |
| $19 | $D3E2B3, 2595 | 186 | 5 s | Song19 $BE8B76 |
| $1A | $D3E789, 564 | 176 | 4 s | EnterMapOfPlace $80E26C |
Song $0A is the first logos' ($80B600, through $B99023, docs/screens.md).

## Effects
Steps: 50 are a second. Samples by the game's number. "v5": voice asked for (the look 5 changes it, see above). A name or address is the place in the main program; "animation" and "cast" are the scripts of bank $BE and bank $81
(docs/dispatch.md), numbers of animations with $. `-`: nobody found; they can still be played with the makers' player at $B9916D, which nothing calls.

| effect | at | steps | samples | asked for by |
|---|---|---|---|---|
| $00 | $2FB4 | 0 |  | FrameMine $809828 v4, CartRollingSound $B69F3D v4, $B6E8E2 v4, RemovePart $BEEEDA v4 |
| $01 | $2F9F | 16 | 27 | GoWithOwner $BEEF11 v6, Jump $BFBA4E v6, $BFDDC2 v6, $BFDE02 v6, animations $116 v6, $118 v6 |
| $02 | $2F8F | 24 | 18 | CartLands $B6A555 v6, $B6DCE7 v4, $BFD296 v5 |
| $03 | $2F23 | 128 | 31 | Make8611 $BEB48A v5, MakeF8c5InState4 $BEE771 v5, MakeFde1 $BEEB39 v5, MakeFd07 $BEEE54 v5 |
| $04 | $2F01 | 34 | 33 | $B6F095 v5, $BFE65C v5 |
| $05 | $2EF6 | 4 | 34 | cast code 81EDA5 v6 |
| $06 | $2EEB | 5 | 34 | Sound06IfSeen $BECFD5 v5, cast record 36 v56, cast record 37 v56 |
| $07 | $2EDB | 14 | 33 | ShowLifeLost $B6A88A v6 |
| $08 | $2EC0 | 13 | 2 14 | $B6E781 v5, ShowLandOnFirst $BCE143 v5, LandWithOwner $BEEF34 v5, $BFDAF8 v5, CountDefeated $BFFAEA v6, cast code 81D842 v5 |
| $09 | $2E8B | 106 | 18 | - |
| $0A | $2E6A | 55 | 6 | EnterCodeInIntro $80CE5B v4, GameChoiceFrame $80F9C7 v5, GameChoiceFrame $80FA0F v5, GameChoiceFrame $80FA57 v5, $B6FAB8 v4, TwoEffects $BFFB53 v5 |
| $0B | $2E47 | 62 | 6 | EnterCodeInIntro $80CE62 v7, GameChoiceFrame $80F9CE v6, GameChoiceFrame $80FA16 v6, GameChoiceFrame $80FA5E v6, $B6FABF v5, TwoEffects $BFFB5A v6 |
| $0C | $2E32 | 24 | 11 | ShowLandAndBreak $BCECDE v5 |
| $0D | $2E21 | 10 | 11 | ShowBounce $BCECFD v5, ShowComeToRest $BCED1C v5, cast record 39 v5, cast record 40 v5, animations $02E v5, $036 v5, $096 v5, $09E v5 |
| $0E | $2E12 | 31 | 14 | $B6E181 v4, cast record 6 v5, cast record 7 v5, cast record 8 v5, cast record 9 v5, cast record 44 v5 |
| $0F | $2DFD | 18 | 14 | $B6DF4F v4, SoundOfDefeat $BFFB1F v5, animation $19B v5 |
| $10 | $2DE3 | 19 | 22 | Sound10IfSeen $BEB921 v6 |
| $11 | $2DCA | 32 | 35 | BreaksCart $B6A6C7 v4, $BFD413 v5, $BFD467 v5 |
| $12 | $2DBB | 16 | 32 | - |
| $13 | $2D99 | 152 | 32 | ShowHop $BCE9E9 v5, animations $001 v4, $009 v4, $071 v4 |
| $14 | $2D55 | 116 | 17 33 | $B6CD7C v5, $B6F3D7 v5, $B6F758 v5, $B6F7B0 v5, ShowEffect14 $BCEDB6 v5, FallAndRoll $BFD0E3 v5, RunBlast $BFE32A v5 |
| $15 | $2D55 | 116 | 17 33 | LandWithOwner $BEEF3B v5 |
| $16 | $2D44 | 24 | 29 | cast record 2 v5, cast record 3 v5, cast code 81EBC3 v6, cast code 81EDA5 v6, animations $010 v6, $020 v5, $069 v6, $088 v5, $0F5 v5 |
| $17 | $2D31 | 61440 | 29 | CartRollingSound $B69F3D v4, MakePart $BEEE95 v4, cast record 34 v6 |
| $18 | $2D1F | 17 | 29 | $B6BE06 v5 |
| $19 | $2D09 | 46 | 29 | $B6DDA9 v4, cast record 5 v5, animations $138 v5, $177 v5, $186 v5, $188 v5 |
| $1A | $2CE9 | 359 | 17 29 33 | - |
| $1B | $2CD7 | 40 | 8 | - |
| $1C | $2CC5 | 4 | 8 | - |
| $1D | $2CB3 | 64 | 8 | SoundOfDefeat $BFFB1F v5, cast record 10 v5 |
| $1E | $2C93 | 26 | 33 | $B6F0D0 v5, cast code 81D78A v6 |
| $1F | $2C92 | 0 |  | - |
| $20 | $2C92 | 0 |  | - |
| $21 | $2C81 | 6 | 3 | $B6CC4B v5, $B6CCD8 v5, $B6D38F v5, $B6D418 v5, $B6D605 v4, $B6D60C v5, $B6D78B v5, $B6F930 v5, SendBananaToCounter $B8BDE5 v5, SendBananaToCounter $B8BDFF v5 |
| $22 | $2C58 | 40 | 3 | $B6D63C v5, $BFD833 v5 |
| $23 | $247D | no end | 11 | GetInCart $B69D87 v4, GetInCart $B69D8E v5 |
| $24 | $247D | no end | 11 | - |
| $25 | $247D | no end | 11 | - |
| $26 | $2C42 | 14 | 11 | ActorJumpAboard $80CFC1 v5, $B69791 v5, $B6D118 v5, $B6D434 v4, $B6DDBD v5, TakeMissile $BEDE64 v5, $BFE45C v6 |
| $27 | $2C37 | 2 | 11 | cast record 50 v5, animations $026 v6, $08E v6 |
| $28 | $2C2C | 3 | 2 | ShowEffect28 $BCE7DF v5, $BFC933 v5, SoundOfDefeat $BFFB1F v5, cast record 50 v5, cast code 81D842 v5, animations $026 v6, $08E v6, $0F4 v5, $15E v4 |
| $29 | $2C21 | 2 | 33 | - |
| $2A | $2C21 | 2 | 33 | - |
| $2B | $2C21 | 2 | 33 | - |
| $2C | $2C07 | 16 | 25 | BurnFuel $B6AFEC v7, BurnFuel $B6B032 v7 |
| $2D | $2BF3 | 4 | 10 | EndPause $809B95 v6, $B6BF0F v6, $BF9FEE v6 |
| $2E | $2BDB | 4 | 3 | ShowEffect2e $BCC493 v5 |
| $2F | $2BC6 | 10 | 3 | $B6A90B v6, $B6D3A2 v4, $BFD66B v6 |
| $30 | $2BBB | 2 | 11 | - |
| $31 | $2B93 | 54 | 3 | RunFuel $B6B098 v6, $B6CE91 v4, $B6D01B v5, $B6F9A0 v5 |
| $32 | $2B80 | 6 | 7 | - |
| $33 | $2B71 | 2 | 2 | SoundOfLanding $BEA755 v5, EffectAskedFor $BFFD85 v6, cast record 29 v5, cast record 30 v5, cast record 31 v5, cast record 32 v5, cast record 38 v5, cast record 51 v5, animations $027 v6, $08F v6 |
| $34 | $2B23 | 26 | 33 | $B6DCEE v5, RideIntoOthers $BEBCFB v6 |
| $35 | $2B2A | 26 | 33 | - |
| $36 | $2B31 | 26 | 33 | - |
| $37 | $2B38 | 26 | 33 | - |
| $38 | $2B3F | 26 | 33 | - |
| $39 | $2B46 | 26 | 33 | - |
| $3A | $2B4D | 26 | 33 | - |
| $3B | $2BC6 | 10 | 3 | - |
| $3C | $2A76 | 170 | 28 | RunWeather $80B05C v4 |
| $3D | $2AB2 | 170 | 33 | RunWeather $80B063 v6 |
| $3E | $294E | 92 | 36 37 38 68 | $BFC14F v6, FreeSecondKong $BFCABB v6, $BFD113 v6, cast code 81D842 v5, cast code 81EDA5 v6, animations $09A v6, $09B v6, $09C v6, $09D v6, $0B7 v6 |
| $3F | $2985 | 96 | 36 37 38 68 | ShowEffect3fVoice6 $BCE9F1 v6, FreeSecondKong $BFCABB v6, $BFD113 v6, cast code 81D7D6 v5, animations $032 v6, $033 v6, $034 v6, $035 v6, $04F v6 |
| $40 | $29E1 | 60 | 39 | ShowEffect40 $BCCB44 v5, cast code 81D78A v6, cast code 81D7D6 v5, cast code 81D842 v6, animations $00A v6, $063 v6 |
| $41 | $29BC | 48 | 39 | cast code 81D78A v6, cast code 81D842 v5, animations $063 v6, $072 v6 |
| $42 | $2A11 | 15 | 40 | ShowEffect42Voice6 $BCD36B v6, SoundOfDefeat $BFFB1F v5, cast code 81D7D6 v5, animation $00B v6 |
| $43 | $2A06 | 14 | 40 | SoundOfDefeat $BFFB1F v5, cast code 81D78A v5, cast code 81EDA5 v6, animations $073 v6, $074 v6, $075 v6, $078 v6 |
| $44 | $2A33 | 88 | 41 | - |
| $45 | $2A1C | 83 | 41 | - |
| $46 | $2A4A | 16 | 42 | cast code 81D78A v6, animations $00C v5, $00D v5, $010 v5 |
| $47 | $2A55 | 8 | 42 | $B6DBFF v5, $BFF0E5 v5, cast code 81EDA5 v6, animations $0FF v5, $195 v5 |
| $48 | $2A60 | 24 | 43 | $BFC8FE v5, SoundOfDefeat $BFFB1F v5, animation $064 v6 |
| $49 | $2A6B | 15 | 43 | $B6D5EE v4, $B6D5F5 v5, SoundOfDefeat $BFFB1F v5, animation $0F9 v6 |
| $4A | $2536 | 24 | 7 | ShowEffect4aVoice6 $BCE7D7 v6, cast record 56 v5, cast record 60 v5, cast record 61 v5, cast record 65 v5, cast record 66 v5 |
| $4B | $28B9 | 572 | 31 | - |
| $4C | $2937 | 576 | 1 | - |
| $4D | $28AE | 8 | 2 | ShowLand $BCE18C v5, animations $067 v6, $0CC v6, $0CF v6 |
| $4E | $2899 | 15 | 2 | ShowLandAndRise $BCEE81 v5, cast record 19 v5, cast record 33 v5, cast code 81EDA5 v6, animations $010 v6, $078 v6, $181 v5 |
| $4F | $2882 | 18 | 7 | $B6D3AA v4, $BFD79E v7 |
| $50 | $286B | 18 | 7 | $B6D3AA v4, $BFD79E v7 |
| $51 | $2854 | 18 | 7 | $B6D3AA v4, $BFD79E v7 |
| $52 | $283D | 18 | 7 | $B6D3AA v4, PressStart $BFBF6B v6, $BFD79E v7 |
| $53 | $2551 | 18 | 43 | StrongOneTakesMessage $B686C7 v5, SoundOfDefeat $BFFB1F v5, animations $0F7 v6, $1A8 v5, $1AF v5, $1B2 v5 |
| $54 | $282E | 12 | 9 | cast record 48 v5, animation $1A5 v5 |
| $55 | $281F | 24 | 9 | - |
| $56 | $2584 | 15 | 41 | cast record 11 v5, animations $03A v5, $03B v5, $03C v5, $0A2 v5, $0A3 v5, $0A4 v5 and 1 more |
| $57 | $2804 | 31 | 3 | BeginThrust $BEBC34 v6, LeapAsSet $BEE010 v5, cast record 20 v5, cast record 21 v5, cast record 24 v5, cast record 25 v5, cast record 26 v5, cast record 27 v5, cast record 52 v5 |
| $58 | $27E7 | 14 | 2 7 | $B6BEDF v6, $B6CB71 v4, $B6D62E v5, $BEE911 v5, $BEE92D v5, $BEEB09 v5, $BEEB18 v5, AnimalHits $BF9156 v6, LoseAnimal $BFA357 v6, cast record 42 v5, cast record 45 v5, cast code 81D7D6 v5, animations $032 v5, $033 v5, $034 v5, $035 v5, $09A v5, $09B v5 and 3 more |
| $59 | $27D6 | 15 | 33 | CartLands $B6A547 v5, $B6E5DC v4, ShowEffect59 $BCC48B v5, ShowEffect59Voice6 $BCD373 v6, ShowObject8Moves $BCE73E v5, Sound59IfSeen $BEDCF4 v5, cast record 4 v5, cast record 12 v5, cast record 17 v5, cast record 18 v5, cast record 22 v5, cast record 23 v5, cast record 54 v5, cast code 81D78A v5, cast code 81D7D6 v5, cast code 81EBC3 v6, cast code 81EDA5 v6, animations $043 v6, $044 v6, $045 v6, $04A v5, $069 v6, $0AB v6 and 7 more |
| $5A | $27BD | 24 | 33 | - |
| $5B | $27A4 | 24 | 33 | animations $18C v5, $1A6 v5 |
| $5C | $278B | 24 | 33 | ThrowMissile $BEDEB6 v5, cast code 81D7D6 v5 |
| $5D | $273D | 81 | 9 38 | SoundOfKong $BED474 v6 |
| $5E | $26D9 | 98 | 2 39 | SoundOfKong $BED474 v6 |
| $5F | $26C3 | 21 | 6 | CartJumpSound $B6A250 v6, Rise0700WithSound $BEA7F8 v6, Rise0700WithSound2 $BEA806 v6, Rise0800WithSound $BEA814 v6, MakeTwoF8e1 $BEE64E v5, SwordHits $BF9ED6 v5, cast record 53 v5, animations $028 v5, $090 v5, $0F5 v5, $1B0 v4 |
| $60 | $264C | 10 | 3 | $B68415 v7, $B6853F v7, $B6FB43 v4 |
| $61 | $2678 | 19 | 3 | $B68415 v7, $B6853F v7, $B6FB79 v4 |
| $62 | $25D8 | 28 | 3 | $B68415 v7, $B6853F v7, $B68569 v5 |
| $63 | $258F | 38 | 41 | StrongOneTakesMessage $B6869D v5, ShowFloatDown $BCE730 v6, animations $196 v5, $197 v5 |
| $64 | $25AE | 13 | 2 | SoundOfLanding $BEA74E v5, cast code 81D78A v6, animations $001 v6, $009 v6, $063 v6, $071 v6 |
| $65 | $25C3 | 12 | 33 | animations $04F v6, $0B7 v6 |
| $66 | $305F | 48 | 54 | $B694C2 v5, $B6E588 v5, $B6E5BA v5, LetOut $BED07B v4, OnceLess $BEEAE3 v5, animation $0F8 v6 |
| $67 | $3083 | 61 | 54 | Beaten4f $B68732 v5, $B6BAE8 v5, $B6E676 v5, cast record 43 v5, cast record 47 v5, animation $1A3 v5 |
| $68 | $30A7 | 12 | 21 | - |
| $69 | $30CA | 8 | 11 | - |
| $6A | $30DF | 68 | 12 | - |
| $6B | $3105 | 2048 | 8 | - |
| $6C | $3118 | 41 | 3 | - |
| $6D | $3144 | no end | 29 | - |
| $6E | $246E | 31 | 14 | animation $113 v5 |
| $6F | $3160 | 23 | 32 | - |
| $70 | $316E | 23 | 41 | cast record 15 v5, cast record 16 v5 |
| $71 | $250C | 37 | 15 | - |
| $72 | $24F3 | 48 | 15 | - |
| $73 | $24B1 | 48 | 1 | $B6A75B v7 |
| $74 | $2523 | 16 | 33 | - |
| $75 | $255C | 17 | 12 | SwimStroke $BFBC0D v6 |
| $76 | $2571 | 13 | 12 | SwimStroke $BFBC0D v6 |
$1F and $20 are empty like $00.

## Quirks and bugs of the original
What the game's data make of them was looked up with `tools/spcsong.py --facts`.
- **What a song does not set stays from the song before**: volume, sample, envelope, `EchoOn`. Song $17 (Cranky, the tree house) plays channel 2 without setting an envelope: it sounds with the one of channel 2 of whatever came before.
  `EchoOn` is not cleared either: 35 of the channels 4-7 say nothing about echo; after the first effect on such a voice the song goes on with the echo flag of an older song.
- **Notes outside the table of pitches** are not caught. Song $05 plays its channel 6 with 74 of them (places 115 to 125, after a transposition by -36 from 0; a slip, probably): the pitches are bytes of the song
  itself. One note of song $08 (place 63) reads $1264, which nothing ever writes: on a console whatever stood there at power-on. Effect $6D, used by nobody, climbs through all of the 128 places.
- **Effects with samples that are not loaded**: $01, $02, $09, $2C, $3C, $68, $6A, $75, $76 need samples 12, 18, 21, 25, 27 or 28, which only some songs bring along. With another song the table says 0 or the place from an earlier song,
  and another sample sounds. Mostly the songs fit where the effects are used: $75 and $76 (swimming) need 12, which $03, the song under water, has. Effect $01 (jump) lacks its sample 27 in songs $03, $0A, $0E (inside the
  tree house) and $0F. $2C (fuel burning, $B6AFEC) needs 25, which only songs $00 and $10 bring. Whether it is ever heard wrong was not tried.
- A tremolo writes the volume of its beginning too late: the first moment of each note has the volume where the last tremolo stopped. A new volume counts only after the next command $2F. (Song $08 only.)
- A fixed length of 256, 512 ... counts as none, since only its low byte is asked; a short fixed length does not clear the high byte of a long one before it. Not in the data.
- Command $15 does not set the step counter as all others do. Twice in a row, or behind a note of length 0, it stops the channel for 254 steps. Not in the data.
- Commands $16, $17, $1A, $1B and $21-$25 of a song's channel reach the voice also while an effect has it. A song that has echo commands in channels 4-7 changes the echo of effects that way.
- Commands $21-$25 in an effect write to registers from $80 up, which do not exist.
- Mono, never used: command $11 gives the left side its own volume instead of the mean, and the mean is one of bytes without a sign, so that -10 and 10 make a loud 128.
- The fade takes the echo's volume without a sign, too. After it, commands $11 and $15 bring back the sound.
- Key-off is one register for all voices, written with one bit. The chip looks every 64 cycles; two that follow faster would lose the first. Never found in the game's songs and effects (0 of 219,293).
- `$0C`, the high byte of the fade, is never set. It is 0 because the console's start program clears $00-$EF.

## The driver in C
c/spc_driver.c (loader, messages, clock, start and stop, fade), c/spc_channel.c (lengths, notes, slide, vibrato, tremolo), c/spc_commands.c (the 49 commands), c/spc_driver.h (memory, and what it needs from outside: `SpcHost`).
It stands beside the program and is called by nobody. What is missing to use it: a host that answers `read` of the timer's count with the time going on (a coroutine like the one in pc/src/apu_glue.c), and counts the cycles the
original would have needed: the C knows ticks, not cycles, so the answers to the main processor would come earlier than the original's, and the program would no longer agree with Mesen2 in the beam's position.

## Checked by
`tools/spccheck.py`, 2026-12-24: the original on the SPC700 of pc/3rd/lakesnes, with timers and ports but without a sound chip behind it, and the C beside it. After every round are compared: each write to the sound chip and
to ports and timers, in order; which loop it is in; the chip's registers; the 64 KiB of memory. The songs go in through the loader, which is compared, too.

| test | what | rounds | writes | result |
|---|---|---|---|---|
| songs | all 27, one after the other, until each channel has ended or repeated | 302,870 | 1,980,822 | equal |
| effects | all 119 on each of the 8 voices during a song | 189,625 | 1,683,999 | equal |
| mixed, seeds 1 and 2 | effects at random during each song | 596,309 | 4,294,011 | equal |
| changes | 150 changes of song, with $FC, $FD, $FE and effects at random; an effect before $FE stops both | 479,774 | 916,529 | equal |
| invented, seeds 2 and 3 | 394 songs with 12 effects each, made up from all 49 commands | 1,369,119 | 5,775,154 | equal |

Within one test the game's own data run at most 1176 of the 1393 instructions, the invented songs all of them. All lines of the C ran (gcov).
18 faults planted one at a time in a copy, 6 for each file: all found (`--faults`; one of the first list turned out to be no fault, it changed nothing, and was replaced). The invented songs found one mistake in the C that the
game's data did not show: the odd command $15.
Left out: $01-$06, scratch, because the C does not write them (test `scratch`: the original against itself with random bytes there between the rounds, 190,262 rounds, no difference); the 7 bytes of stack that were used; $F0-$FF as
memory, since the writes to them are compared.
Not tested: a message that arrives in the middle of a round (the ports stay as they are during a round; the driver reads port 0 only once in it). How long the original takes for a round is not part of the C.
`tools/spcdis.py --check`: 0 findings; each of 7 spoiled lines of cfg/spc.d/ gives one. `tools/spcsong.py`: 216 channels and 119 effects, 0 faults.

## Two volumes
Settings "Music" and "Effects" (Sound; `music_volume`, `effects_volume`, 0 to 100, normally 100; the square goes to the chip, so that 50 sounds like half). Made by the chip's part `split` (pc/3rd/lakesnes/dsp.c, from DKC2),
which knows of the game only the address `GAME_SPC_EFFECT_FLAGS` = $01A0 (pc/src/game_port.h).

**Whose note is it?** A voice is shared by a song's channel n and an effect's channel n + 8. `Taken` ($01A0 + voice) is not 0 from the moment an effect takes the voice (`start_effect`) until it gives it back (`end`, behind its key-off),
and while it is, a song's note goes away before the write to KON (`play_note`, c/spc_channel.c). So at each write to KON: flag not 0 = an effect's note. The driver has one place that keys on, $08DB-$08E1, for one voice at a time.
Measured there, with the channel in X as the witness: ten recordings (levels 1, 22, 191, 224, 43, water, Cranky, the ending, a contest, the last boss), 29559 notes, 24485 of songs and 5074 of effects, 0 where flag and channel disagree.
The voice stays the effect's until its next note, so a sound that dies away keeps its volume.

**What is scaled.** Beside the chip's own sums a second one runs with the effects' voices only, with an echo of its own of the same length and filter. The finished sample is (all - effects) x music + effects x effects' volume; at 100 and 100 the chip's
sample goes out untouched, and with `--parity` always. The sums, the echo buffer in the sound memory and the registers stay the chip's: the sound CPU can read nothing of it.

**What cannot be parted**
- An effect takes a voice from the tune. With effects at 0 the tune lacks that voice for as long as the effect lasts, as on the console.
- The echo buffer carries both; it is told apart only by the second echo, which starts empty after a state is loaded: what still sounds then counts as the tune's until it has died away (the effects' part was seen to need about two seconds).
- The chip's rounding and clamping belong to the sum of both: the parts put together again are off by 0 of 17853 (measured), the second echo by at most 3 when every note is counted as an effect's.
DKC2 has the same three limits (../dkc2/docs/frontend.md, "Music and effects apart"). No song or effect here uses pitch modulation, by which one voice could shape another.

| check | result as printed |
|---|---|
| `check_window.py volumes --old <program before>` | 100 and 100 equal to the program before, sample for sample, in 3000 pictures; `1599291 samples; the two together off by at most 0 of 17853; 1541 pictures long after an effect: the effects' part at most 13; the echo is right to 3` |
| 100 and 100 against the program before the merged chip, levels 1, 224, 38, 4000 pictures each | 0 of 4000 pieces of sound differ |
| `pclockstep.py --apu 1` with volumes 0,0 50,50 100,100 0,100 100,0: rooms 1, 22, 104, water, plays of levels 1 and 191 | five times `6 of 6 runs identical` |

Planted faults: the flags' address 8 further, the second echo without feedback, 1 changed at 100 and 100: `volumes` finds each. 2 added to the echo buffer while a volume is not 100: 0 of 6 runs identical at 50,50. Volumes that work with `--parity`: `parity_off` finds it.
Not found by anything: a first form of the fourth, whose byte the chip writes over at once (harmless).

## Against Mesen2
The sound CPU of the program (the original's code on LakeSnes, pc/3rd/lakesnes, driven by pc/src/apu_glue.c) with `tools/pclockstep.py --apu n`: every n video frames, when
line 225 begins and again at line 0 behind it, a fingerprint of the 64 KiB of sound memory without the ports $F0-$FF and without the echo buffer, of all 128 registers of the sound chip, and of the echo buffer
(which the chip writes by itself). Since 2026-12-25 a difference is a FAIL of the run, as is a run without a sample. Byte by byte: `tools/spcdiff.py`.

State of 2026-12-25, every video frame (`--apu 1`), all samples identical in all three:

| run | video frames compared | of them identical in memory, registers and echo buffer |
|---|---|---|
| attract (logos, title, attract mode) | 3999 | 3999 |
| start, world (choice of game and players, the map) | 1442, 1822 | all |
| cranky | 5840 | 5840 |
| water (the water level, back to the title) | 7645 | 7645 |
| beat:224, beatlast (two bosses beaten) | 3321, 10399 | all |
| ending | 21569 | 21569 |
| one room for each of the 17 songs that a level's routine names (8, 1, 10, 34, 39, 36, 53, 64, 43, 98, 101, 94, 2, 84, 33, 92, 104), about ten seconds of each | 41482 | 41482 |
| room:22 | 2462 | 2462 |
| play:level1 (level 1 from its start to the goal and on to the map, with song $1A) | 5309 | 5309 |

These are the lines `sound`, `sound-screens`, `sound-rooms` and `sound-play` of `tools/test.py`. Also every seventh frame of candy, funky, gameover, bonus, pause, rooms 1 and 104: identical.

### The merged chip (2026-12-25, evening)
pc/3rd/lakesnes is now the sound chip that the three projects share: dkc2's dsp.c, dsp.h, apu.c, apu.h, unchanged, with this project's exact start of line 225 as the first catch-up (`apu_sync_line`) and
dkc2's second one at the end of the CPU's instruction (`unit_end` in pc/src/timing.c). With both, the program agrees with Mesen2 at both moments of a frame at which the two sound CPUs stand at a known
clock, so the comparison looks at both (`APU` at line 225, `APU0` at line 0) and a difference at either is a FAIL. What this project's own chip did otherwise: BRR shifts 13-15 with a negative nibble, and the last
tap of the echo's filter where it leaves 16 bits; no recording of this game shows either. The game's part of pc/src/apu_glue.c is one number, `GAME_SPC_EFFECT_FLAGS` in pc/src/game_port.h.

`tools/pclockstep.py --apu 1`, video frames compared at each of the two moments, all identical in memory, registers and echo buffer: room:1 2353, room:22 2462, room:104 2347, water 7645, play:level1 5309,
play:level191 9920, candy 3144, attract (logos and title) 3999, start 1442.

Faults planted in a copy of dsp.c, against room:1, room:22, room:104, water, play:level1, candy: the decay's rate one step off: 0 of 6 identical; the lowest bit of the echo that is written kept: 0 of 6; the rate
counter with 30721 states: 0 of 6; the wrong bit in the noise's feedback: 4 of 6 (room:1 and play:level1 find it: only there noise plays; `sound` of the short form, room 22, does not).

A saved state has the new chip's fields and `apu_sync_due`: VERSION in pc/src/savestate.c is 4. States of version 3 are refused with "The state was made by another version of this program."; the battery
memory is another file and stays.

### What was wrong until 2026-12-24, and why
(Written about this project's own chip, which the merged one has replaced; the causes are the same.)

Then: registers equal (without ENVX and OUTX, which were left out), memory equal but for one byte in one frame of some hundred, echo buffer different from video frame 159 on.
Three causes, each shown by putting it back in a copy (`build/sound2/f1`, `f5`, `f3`):
1. **The chip's rate counter.** Envelopes and noise step when a counter that runs down once a sample is a multiple of their rate. The hardware's counter has 30720 states; LakeSnes
   went from 0 to 30720, 30721 states, so every envelope came a sample later with each second that passed. With only this put back: room 22, 82 samples, registers 53 and echo
   buffer 54 equal (attract, 1200 samples: registers 482 and echo buffer 531 different).
2. **A sample at once.** LakeSnes computed a whole sample in the first of its 32 cycles of the sound CPU. The hardware spreads it over 32 steps: a voice passes nine stages, three
   voices are under way at a time; KON and KOFF are taken in step 30 of every second sample and seen by a voice in its next sample; the echo buffer is read in steps 22 and 23 and
   written in 29 and 30; ENVX, OUTX and ENDX are written voice by voice (pc/3rd/lakesnes/dsp.c has the table). The first differing bytes, video frame 159 of the attract mode, were
   the first echo of the first note: $F1AC-$F1AF, the program's voice had begun one sample early (the same numbers 4 bytes further on in Mesen2), since LakeSnes looked at the KON
   register itself in the sample in which it was written. With the counter right and this left as it was: attract, 1200 samples, registers 453 and echo buffer 531 different.
   The chip now starts with step 0 at the sound CPU's first cycle; of the 32 x 2 possible starts only this one gives Mesen2's bytes (steps 30, 31, 1, 2 and the other half of the
   KON samples tried, looked at at line 0, where the right one had 8: 477 to 531 of 1200 different).
3. **The moment of the look.** Mesen2 catches its sound CPU up when a port is touched, when line 225 begins (to the clock of the line's start, in the middle of the CPU's
   instruction), and once more when that instruction is over. The comparison looked at line 0: there Mesen2's stood at the end of that instruction, the program's at the end of the
   CPU's cycle that crossed into line 225. The single bytes ($003E in frame 270, $00BD in frame 300 of the attract mode: a `dec` that one side had carried out and the other had not)
   were that, and so were 8 frames of 1200 in the echo buffer once 1 and 2 were mended. Now both sides are looked at right behind the catch-up of line 225 (Mesen2: the event
   `inputPolled`; the program: `frontend_vblank`, with the sound CPU caught up to the line's start and not to the cycle's end: with the cycle's end 10 of 1200 frames differ).
   Nothing in the game depended on this: it was the measurement.
ENVX and OUTX, the two registers a voice writes by itself, are compared since: they were different only through 1 and 2.

Not compared with Mesen2: the two numbers a sample that leave the chip (voices and echo with the main and the echo volume, the mute bit): nothing here reads them from Mesen2.
BRR blocks with a shift of 13 to 15: the merged chip does with them what Mesen2 does (measured by dkc2 on its ROM); none of the 70 samples of the game has one (shifts 0 to 12 in 8191 blocks).
A saved state keeps the chip's new fields: `STATE_TEST=500,200 APU_LOG=1` on the attract mode gives the same 200 fingerprints after the load as before it. States saved before
this change are refused (the version, above).

### Song $1A
The tune of a level finished for the first time is asked for by `$80E269` only when a level is left for the map for the first time (docs/assets.md); the rooms and screens never get
there. `tools/spcmem.py` plays the recording `build/play/level1.rec`, looks into the sound memory every 60 video frames (`APU_DUMP=a,b,...` works with `REC=`) and compares, in the
last look in which the song's block lies at its address: `song $1A in the sound memory (recording level1, video frame 5400, 94 looks): 44520 bytes of the song, the effects and
the samples compared, 0 differ`. Against Mesen2 the same play: the row `play:level1` above. A byte of the block spoiled in a copy (`build/sound2/f4`): the block is no longer
found, exit code 1.

## Open
- What songs and effects sound like and are called; nobody listened. Effects without a caller.
- Why the look 5 changes the voices of effects.
- Whether an effect is ever asked for while a song without its sample plays.
