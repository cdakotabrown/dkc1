# Player: the two Kongs and the animals they ride, $BF84A3-$BFC5A4
C: c/player_move.c (speeds, gravity, ground), c/player_buttons.c (what each button does), c/player_way.c (the Kong behind), c/player_event.c (hits, losing things, jumping on enemies), c/player_state.c (the 87 states);
c/player.h (names). Fields of an object: docs/objects.md. Animation scripts: docs/dispatch.md. Names: cfg/labels.d/player.txt, cfg/ram.d/player.txt.

Numbers with $ are hexadecimal. y grows upwards. Speeds are 1/256 pixel per frame, times are frames. What is not marked as seen is read from the code.
**Kong 1** is object 2 (type 1), **Kong 2** object 4 (type 2). Kong 1 is Donkey Kong, probably: only he slaps the ground, and only he defeats types 6, $2F and $46 by jumping on them.
The one who is played leads, the other one walks behind. The animals' names are known from the game itself; which number is which was concluded from what the code does with them.

## A Kong's frame
1. $BF803C calls the objects one after the other; first it is the way ($BFC392, below). Type 1 begins at $BF84AB (`$84` = 0), type 2 at $BF84A4 (`$84` = 2), type 0 at $BF84A3, type 91 beside them (`rtl` only).
2. $BF84AD takes the contact bits ($16FD, a tyre) into `$BA` and clears them, clears bit 15 of ObjFlags, and jumps by ObjState through the table $BF84CA.
3. A state of the one who is played does in this order: has something hit me ($BFA132; if so the frame is over) - buttons ($BFB2C5 with the number of a set of actions) - gravity - speed one step nearer to the wanted one - move with the ground
   ($BFFBE7) - animation - blinking - jumping on enemies ($BFA75B) - slopes ($BFA5BE) - end of the level ($BF8778).
4. Most states are left by the animation: its script calls a routine in bank $BE that writes ObjState.

ObjectsWait ($1929) says who runs: 0 all; negative: nobody, one frame each (the short stop when something is hit); bit 0: Kongs and what belongs to them; bits 1, 3, 4: docs/objects.md. The states below set it.

## Memory
Arrays of two words, index CurKong (`$84`): 0 Kong 1, 2 Kong 2.

| address | name | meaning |
|---|---|---|
| $0512 | KongAnimal | the animal it rides (offset of the object), 0 none |
| $0516, $0518 | AnimalKind | type 9-$C of that animal, kept over rooms; $0518 is only ever cleared here |
| $1699 | KongFlags | bits below |
| $169D | KongYTime | frame of the last Y, written by set 2 and 4; no reader found |
| $16A1, $16A5 | KongYPressed, KongBPressed | FrameCount (`$28`) when Y and B were pressed |
| $16A9 | KongRollStart | ... when the roll began |
| $16AD | KongAnim | animation as asked for: the same number for both Kongs ($BE80A4 adds $68 for Kong 2) |
| $16B9, $16BD | KongGoalX, KongGoalY | place to go to |
| $16C1, $16C5 | KongKeptX, KongKeptY | speed at the moment of a hit; the other Kong takes over the first one. $16C5 is loaded and thrown away |
| $16CD | KongMarks | goes into the way: bit 0 has jumped, bit 2 runs, high byte touches |
| $16D1 | KongBlinks | frames it still blinks |
| $16D5 | KongProtected | frames it cannot be hurt; ObjContact is $C0 meanwhile, then $C1 |
| $16D9 | KongPicture | the picture, while blinking hides it |
| $16DD, $16E1 | KongYHeld, KongYHeldBefore | last frame with Y held, and the one before |
| $16E5 | RollPhase | 0 none, 1 rolls, 2 has hit something, 3 rolls on after that, 4 no roll until Y is pressed again |
| $16E9, $16ED | KongPressed, KongHeld | its buttons |
| $16F1 | RollSpeed | |
| $16F5 | KongCarries | the barrel or the like it carries, 0 none |
| $16F9 | KongGravity | gravity of this jump, if KongFlags bit 1 is set |
| $16FD | KongTyre | bit 0: something bouncy is under it ($BFDCB5); read into `$BA` in the next frame |
| $1705 | KongExit | level or room the exit leads to (written by exits: $BFD980, $B6C451 and others) |

KongFlags:
| bit | meaning |
|---|---|
| $0001 | B is still held since the jump. The next frame without B clears bits 0 and 1 |
| $0002 | gravity comes from KongGravity: a held jump is higher |
| $0004 | Y held: runs |
| $0008 | behind: comes to stand beside the first one (states 5, 6), or changes places |
| $0010 | cleared by $BFBF0E and four animations, read by $BF8953 (falls with animation $16). Nobody was found who sets it |
| $0040 | second roll less than $10 frames after running: faster |
| $0080 | rolls: things that would hurt it are run over ($BFC77C) |
| $0200 | goes on as fast as with Y until it lands |

Single words:
| address | name | meaning |
|---|---|---|
| $180F | ActionSet | which column of the ten button tables, 0-18 |
| $1811-$1914 | WayRead, WayWrite, WayX, WayY, WayFlags, WayState | the way, below |
| $1915 | WayAnimWait | frames in which the animations of the one behind do not change |
| $1917 | WayMarks | 1, 2 the one behind makes two steps ($BFC465, $BFC551); 4 catches up; 8 stands close; $10 turn round; $20 go on in any case; $40 Select is still held |
| $1919-$191F | LeadWantedX, LeadSpeedX, LeadGroundGap, LeadAnim | of the one who leads, as the way was written |
| $1921 | WayAnim | animation the first one had at the place where the one behind is |
| $1925, $1927 | WayStop, WayEnd | $1925 is compared with WayWrite and set to $FFFF; nobody was found who sets it to a place. $1927: WayWrite when state 5 began |
| $1A69 | CameraAhead | how far the camera looks ahead |
| $1AFD, $1AFF | TouchedRope, TouchedRope2 | upright rope (type $30) or level one (type $31) touched in this frame |
| $1B01 | HeldRope | the one it hangs on |
| $1B21 | HighestY | height of the last stand, or the highest place since ($BFE1C7 compares with it) |
| $1B23, $1B25 | BorderLeft, BorderRight | camera limits: a Kong stops 18 pixels inside the left one and $EE from the right one |
| $1E17 | HitsInARow | up to 7 enemies without touching the ground: from the seventh on a life |
| $1E19 | StateChanged | bit 0: an action has changed the state; $BFB2C5 returns it in C |
| $1E2B | LevelEnd | 1 and 2 won (animations $63 and $64), 3 won, state $55; 4 leaves for a room with a sign (state $4E). Set by bank $B6 |
| $1E33 | PauseTime | $20 when the pause begins |

LevelFlags bit $0400: the animals' rooms, which have their own way back.

Bits of GameFlags ($0579) that belong here: 0 there are two Kongs; 1 the way is not written; 3 the camera follows upwards (probably); $40 pause; $80 camera (probably; set on ropes, shot, in the cart); $400, $800 while the Kongs change places
because of a hit; $1000 jumps in this frame; $2000 a boss is beaten, both cheer.

## Speeds
| what | value |
|---|---|
| gravity, fastest fall | -$70, -$800 ($BFAF81, $BFB174); $30 instead of $70: $BFB18B |
| jump | held B: gravity Kong 1 -$48, Kong 2 -$5A; off a tyre $0A00 with -$50, on a rope $0700 with -$48 |
| walk, run (Y) | $200, $300; Kong 2 $200 and $300 plus an eighth ($BFB55F; $240, $360) |
| ... on Rambi, Winky: walk, run | $200, $380; $200, $300 |
| ... on Expresso | $300, $400 |
| ... under a low ceiling (state $27) | $180 |
| roll | $0100 standing, $0300 with a direction, $0400 within $10 frames after running; Kong 2 plus an eighth. Each enemy rolled over adds $100, up to $800 |
| off an enemy | $0720, Kong 2 $0880; off one that cannot be jumped on $0300 and back with $0200 or $0280 |
| water: gravity, fastest fall | -$0C; -$140, with Down -$200 |
| ... stroke (B) | $200, with Up $280, with Down $100 |
| Enguarde, with the pad | $200 (LevelFlags bit $400: $300) each way |
| ropes: up, with Y; down, with Y | $180, $280; -$280, -$380, plus the rope's own speed |

How a speed goes to the wanted one: ObjSpeed += (wanted - speed) / 2^n, and the wanted one itself when that part is 0. n comes from the table $BFB29E:
| number | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|---|
| part | 1/8 | 1/16 | 1/32 | 1/64 | 1/128 | 1/256 | 1/4 | 1/2 | 3/64 |

On foot 0; on ice (LevelLook 4 and 9) 3, with Y held 8.

## The way of the Kong behind
A ring of 32 places at $1815 (x), $1855 (y), $1895 (marks), $18D5 (animation). $BFC392 writes one place in each frame in which the first one has moved ($BF8047, before the next frame's objects). When the ring is full, reading moves on, too.
$BFC486 puts the one behind on the place WayRead. In the air it goes on in each frame; on the ground only when the first one is $1C pixels or more away. When the first one stands and the other one is not 28 pixels beside it, $BFA8FE looks for a
place 28 pixels behind its back, else before it, where the ground is less than 28 pixels higher or lower, and sends it there (state 5); as soon as the first one moves it goes back to the way (state 6).

## States
"set" = number for $BFB2C5. "0C>" = entered from. "x" in the last column: its code ran in a play of the game (`src/`, instructions without "?"): 66 of 87. The other 21 are read from the code only. A state without "set" does not listen to the pad.

| no. | name | address | set | entered when | left when | seen |
|---|---|---|---|---|---|---|
| $00 | WALK | $8756 | 0 | on the ground, also standing: after landing (animations 5, 8: $BEA724), after a roll, a level's start | B: 1. Down: $22. Y: a roll or takes a barrel. Slope too steep: slides, animation $15 | x |
| $01 | JUMP | $87FD | 1 | B ($BFB9EB), falls from something, takes over | lands: 0. Touches a rope: $25, $26. Lands on an animal: $14 | x |
| $02 | FOLLOW | $898F | | the one behind, on the way | first one stands: 5; is in $25, $26, $29: $34, $33, $35 | x |
| $03 | SWAP_COME | $8ADB | | Select ($BFBFEB), after the clap of state $11: hops ($00FF upwards) to the other one's place, $20 frames | lands: 0 for the new first one, 2 for the other | x |
| $04 | SWAP_GO | $8BDD | | the same, the other Kong; only moves, state 3 does the rest | with state 3 | x |
| $05 | FOLLOW_BESIDE | $8C0E | | the first one stands ($BFA8FE): walks to 28 pixels beside it | the first one has moved: 6 | x |
| $06 | FOLLOW_BACK | $8D00 | | goes to the place WayRead, at most 3 pixels in a frame | is there: 2 | x |
| $07 | TOSSED | $8D52 | 2 | animation $16 ($BE96D6): thrown up with $0600 | the animation ends: 0 | |
| $08 | 08 | $8D61 | 3 | nobody found | | |
| $09 | HURT_RUN | $8D70 | | after $0D: runs off with $0400, jumps over walls | out of the picture: $0C. Eight frames without getting on: $54 | x |
| $0A | TAKEOVER | $8DFA | | after $0E: the other Kong flies to where the hit one was | is there: 1 with $0A00 upwards, 96 frames of blinking, 112 of protection. Two players: $53 | x |
| $0B | DYING | $8FA7 | | the last Kong: animation $10 ($BE993E); bounces three times | the animation ends: a life is lost ($80812F) | x |
| $0C | ABSENT | $8FD3 | | there is no such Kong; also while a level puts it somewhere | from outside | x |
| $0D | HURT | $8FD4 | | hit with two Kongs ($BFA1CC): thrown up with $0800 | lands: 9 ($BE9DB9). In a bonus room $50 | x |
| $0E | TAKEOVER_WAIT | $8FE0 | | the other one at the same time, $24 frames | $0A | x |
| $0F | THROWN_BACK | $9009 | 4 | jumped on or rolled into an enemy that is proof against it | lands (animation 8): 0 | x |
| $10 | CART_JUMP | $9012 | 5 | open: not found ($B69EC0 sets $10 as the state of the cart, not of the Kong) | the cart's code: $11 | |
| $11 | PLAYS | $901B | | only the animation runs: dies alone (animation $10), claps before changing places, sits in the cart, cheers | what the animation does: $0B, 3 and 4 | x |
| $12 | ROLL_START | $901F | 6 | Y on the ground ($BFBDF2): no gravity | animation $18, 8 frames: $13 | x |
| $13 | ROLL | $9054 | 6 | rolls, also over an edge | animation $19 ends: 0. B: 1. Y again: $12 | x |
| $14 | RIDE | $9073 | 0 | on an animal: after mounting (animation $32) or landing | B: $15. Hit: loses the animal | x |
| $15 | RIDE_JUMP | $9169 | $C | B on an animal; loses it in the air | lands: $14. B again on Expresso: $2C | x |
| $16 | MOUNTING | $9184 | | animation $32-$35 ($BEBEF2), all others wait | the animation ends: $14 or $30 | |
| $17 | CARRY | $9188 | 0 | has taken a barrel (Y near one) | Y let go: $18. B: $1A | x |
| $18 | TAKE_OR_THROW | $91A8 | 2 | while the animations $47 (takes), $4A (throws), $4B (puts down) say so | $17 or 0 | x |
| $19 | TYRE_JUMP | $91BB | 7 | message $40: thrown up by something, probably; no changing of places | animation $4E | |
| $1A | CARRY_JUMP | $91CE | $C | B while carrying; falls while carrying | lands: $17 | x |
| $1B | EXIT | $91E5 | | passes the exit ($BFD978) | at once: $1D | x |
| $1C | EXIT_FALL | $922B | | nobody found; falls until there is ground | $1D | |
| $1D | EXIT_WALK | $9250 | | walks to the right with $0200 | $F0 pixels from the left of the picture: $1E | x |
| $1E | EXIT_DARK | $928B | | waits until the picture is dark | leaves the level ($B884B6) | x |
| $1F | DOOR | $92AA | | goes through a door ($B6C609) | at once: $20, to the side ObjOwn3 says | x |
| $20 | DOOR_WALK | $932A | | walks on | the door's code | x |
| $21 | FLOAT | $933D | | Kong 2's animation $64, a boss is beaten ($BEAEBA): gravity -$30 | the animation | |
| $22 | DUCK | $9365 | 8 | Down on the ground | Down let go: 0. Y, Kong 1: $52. B: 1 | x |
| $23 | SWAP_ARC | $93FD | | the second Kong comes out of a barrel ($BED0xx, $BFCAxx) in an arc of ObjOwn1 frames to the first one | 2; when the places change because of a hit: 1 | x |
| $24 | GONE | $94A6 | | $B6C585: Kong and animal are not drawn | from outside | x |
| $25 | ROPE | $94C7 | 9 | touches an upright rope in state 1, $2F, $40 | B with left or right: 1. The rope is gone: 0 | x |
| $26 | LEVEL_ROPE | $954C | $A | touches a thing of type $31 | the same | x |
| $27 | CRAWL | $961A | $B | the ceiling is less than 32 pixels above the feet, without animal and barrel ($BFA4F2) | is not low any more: by the animation | x |
| $28 | SHOT | $964C | $E | out of a barrel: ObjOwn2 frames without steering, ObjOwn1 without gravity | lands: 0 (animation $17), with an animal $14 | x |
| $29 | IN_BARREL | $9702 | $D | touches a barrel that shoots ($BFE494): nothing is drawn | the barrel: $28 or $2A | x |
| $2A | SHOT_AWAY | $9758 | | shot out of the level ($BFE62D) | above the picture: $49 | x |
| $2B | SWIM | $9792 | $F | a level under water | hit | x |
| $2C | GLIDE | $97A5 | $C | Expresso, B held or pressed in the air | lands: $14; B let go: $15, by the animation | x |
| $2D | 2D | $9805 | 0 | nobody found; glides and walks | | |
| $2E | IN_CART | $9821 | $10 | jumps into the mine cart ($B69C99): the cart carries it | B: $10; the cart | x |
| $2F | HELD_51 | $9864 | 1 | B on a thing with $BFBB4E: is kept in its place | the thing is below the picture and not on the ground, or is no longer of type $51: $40 | x |
| $30 | SWORDFISH | $9891 | $11 | rides Enguarde | Y or B: $4C. Hit: $4A | x |
| $31 | WALK_IN | $990A | | start of a level: walks to ObjOwn1 pixels from the left of the picture | 0 | x |
| $32 | WALK_IN_BEHIND | $999A | | the one behind at the same time | 2, set by $31 or $46 | x |
| $33 | FOLLOW_LEVEL_ROPE | $99A2 | | the first one is in $26 and less than 24 pixels away | it is not any more: 2 | |
| $34 | FOLLOW_ROPE | $99DB | | the first one is in $25: same place, its own picture of the same position | it is not any more: 2 | |
| $35 | FOLLOW_BARREL | $9A6B | | the first one is in $29: not drawn | it is not any more: 2 | x |
| $36 | FOLLOW_SWIM | $9AAC | | FOLLOW under water | | x |
| $37 | SWIM_SWAP | $9AC9 | | Select under water: the two swim to each other's place in $20 frames | $2B, the other $36 | x |
| $38 | SWIM_SWAP_OTHER | $9B60 | | the other one at the same time | with $37 | x |
| $39 | SWIM_HURT_AWAY | $9B68 | | after $3A ($BE9DD2): swims off with $0400 | out of the picture: $0C | x |
| $3A | SWIM_HURT | $9B95 | | HURT under water | $39 | x |
| $3B | FALLEN | $9BA1 | | has fallen out of the level: shakes $60 frames below the picture | a life is lost | x |
| $3C | EXIT_SLOW | $9BC9 | | set at $B6C444 (the end of a level under water; ran in the recording level34): as $1B, with $0100 and all other objects waiting | $3D | |
| $3D | EXIT_SLOW_WALK | $9BFE | | walks out of the picture ($100 pixels) | $3E | |
| $3E | EXIT_SLOW_DARK | $9C33 | | as $1E | leaves the level | |
| $3F | BONUS_FALLEN | $9C3F | | has fallen out of a bonus room; nothing is lost | leaves the room | x |
| $40 | LEFT_51 | $9C57 | 1 | after $2F: the attributes are not turned | lands: 0; a rope | x |
| $41 | WALK_IN_FAR | $9C7E | | walks in to 128 pixels, without the ground's help | $42; the other one $43 | x |
| $42 | SPEAKS | $9CD1 | | animation $61 | the animation ($BE8CAA...) or a level's code | x |
| $43 | SPEAKS_BEHIND | $9CD6 | | the one behind at the same time | | |
| $44 | WON_DARK | $9CE4 | | the cheer is over ($BE8B4D), waits for the dark | leaves | x |
| $45 | WON_NOTHING | $9CEC | | the cheer is over in a level that is no boss's ($BE8B5A): $60 frames | a life is lost, probably | |
| $46 | COME_OUT | $9D09 | | start of a level: runs to x = ObjOwn1 | 0 or $14 | x |
| $47 | IN_START_BARREL | $9DE0 | | waits in the thing the level begins with | that thing ($B6F42C): $48 | x |
| $48 | START_SHOT | $9DE7 | | flies out of it for 4 frames | $28 | x |
| $49 | SHOT_AWAY_DARK | $9E15 | | waits until the picture is dark | leaves the level | x |
| $4A | SWIM_THROWN | $9E2F | | loses Enguarde ($BFA326) | the animation $66: $2B | |
| $4B | SWIM_DYING | $9E38 | | nobody found: as $0B with the water's movements | | |
| $4C | THRUST_READY | $9E5A | | Enguarde, Y or B ($BF98DB) | animation $3D: $4D | x |
| $4D | THRUST | $9E76 | | the thrust: box $10 defeats what it touches | animation $3D: $30 | x |
| $4E | TO_SIGN_ROOM | $9EDB | | LevelEnd 4: when it is dark, keeps animal, bananas and flags in $0559-$0565 and begins with one Kong | leaves for the room | x |
| $4F | FROM_SIGN_ROOM | $9F51 | | $B6F9C9: comes back, takes bananas and the second Kong back | leaves the room | |
| $50 | LEAVE_DARK | $9F80 | | hit in a bonus room ($BE9CFC) | leaves the room when it is dark | x |
| $51 | STILL | $9F89 | | $B6842F: a boss's fight, only blinks | | x |
| $52 | SLAP | $9F90 | 7 | Kong 1, Down and Y: slaps the ground (animation $67) | the animation: 0. B: 1 | x |
| $53 | WAIT_START | $9FA7 | $12 | two players as a team, after a takeover: blinks every 16 frames | the new one's B or Y after $20 frames, also when it is only held: 1 | |
| $54 | HURT_JUMP | $9FF3 | | after 9: something is in the way, jumps out of the picture | $0C | x |
| $55 | WON | $A01E | | LevelEnd 3: only the animation | the animation | |
| $56 | SWIM_WAIT_START | $A023 | $12 | $53 under water | $2B | |

### A hit ($BFA132, message 1 or $20)
1. On an animal: the animal is lost, not the Kong. It gets message $10 and runs on with $0600; the Kong jumps off with $0600 (Enguarde: state $4A). ObjectsWait = -15.
2. What it carries falls (message $80).
3. Two Kongs: the hit one gets $0D, the other one $0E. KongKept keeps the speed. $1929 = 3: everything else waits.
4. One Kong: $11 with animation $10, thrown up with $0800 and $C8 to the side it does not look to.

Message $40 is state $19; message $80 takes away the ground: falls with what it rides or carries.

## Button tables
Ten tables of 19 addresses from $BFC216, one after the other: Left, Right, Up, Down, A, B, Y, Select, "neither left nor right", "neither up nor down". $BFB2C5 looks at the buttons in the order Up/Down, Left/Right, A, B, X, Y, L, R, Select, Start; X, L, R have no table and do
nothing (X rises in the water if $0533 is set: left from the makers, probably). $BFBA82 is the `rts` for "nothing". Every table ends where the next begins, the last where code begins ($BFC392).

| set | for | left/right | up/down | A | B | Y | Select | no left/right |
|---|---|---|---|---|---|---|---|---|
| 0 | ground | walk | down: ducks | gets off | jumps | takes, rolls | places | stops |
| 1 | in the air | steer | down: ducks | gets off | keeps the jump | notes the time | places | stops |
| 2 | takes, throws | | | | | notes the time | | stops |
| 3 | state 8 | turns only | | | | | | stops |
| 4, 5 | thrown back; cart jump | keep the direction | | | jumps | 4 notes the time; 5 takes, rolls | | |
| 6 | rolls | turns the roll | | | jumps | rolls again | | |
| 7 | tyre; slap | | | | jumps | | | |
| 8 | ducks | stops | down | | jumps | slaps | | stops |
| 9 | upright rope | walk set | climbs | | jumps off | | | |
| $A | level rope | | | | jumps off | | | |
| $B | crawls | walk | | | | | | stops |
| $C | jump with an animal or a barrel | turns and steers | down | gets off | keeps the jump; Expresso glides | as 0 | places | stops |
| $D | in a barrel | | | | | | | |
| $E | shot | steer | | | jumps | | | stops |
| $F | swims | $200 | $200 | gets off | a stroke | | places | stops |
| $10 | in the cart | | | | notes the time (the cart jumps) | | | |
| $11 | Enguarde | $200 | up, down | gets off | thrust | thrust | places | stops |
| $12 | waits for the other player | | | | goes on | goes on | | |

Times: B counts up to 12 frames before the landing if it is still held; Y up to 8.

## Bugs and leftovers of the original
- $BFAF97: Kong 1 and Kong 2 have two ways to a gravity, with the same value -$70.
- $BFA242, $BFA2FF, $BFA32C, $BF8EE4: `lda #n` directly followed by another `lda`. Probably values that were changed late: for a Kong that dies alone state $0B was once set at once.
- $BF90CB asks for $0512,y without looking whether it is 0. Slot 0 has type 0, so nothing happens.
- $BFA6EC: `sbc` without `sec`: the carry is the one that $BFA485 or the animation left; the limit below the picture is 1 pixel lower or higher. $BFA0D0 uses the carry of the sum before it in the same way.
- $BFB4C0, $BF8827: tests whose both ways lead to the same place.
- $BFB819, $BF928A, $BFBF31, $BFBF33, $BFBE81: empty routines.
- $0533 and $0535: tests of the makers (rise with X, no gravity in the water). $0533 is read here and nobody was found who sets it.
- $BFAD93-$BFAF80 and $BFB040, $BFB21A, $BF959E and other pieces that are not decoded: nothing found leads there.

- $BFC3A5, writing the way in state $19: bit 2 (runs) goes to $1699 + CurObject instead of CurKong. Kong 1 sets it for Kong 2, Kong 2 sets it in $169D, KongYTime of Kong 1.
- $BF92F9 puts Kongs and animal behind the scenery and leaves out the barrel that is carried.
- $BF8E27: asks for animation and state of the hit Kong; both ways go on at the same place.
- $BFBFA4: the test of the buttons in $53 and $56 changes nothing, holding is enough.
- $BFC08B, $BF954C (CameraAhead): values that are written over before anybody reads them. $BF8B7x, $BF9382: `eor #2` without use of the result.
- $BFBB58 with rider 0: the mine cart may lose its rider ($B6A00C) and still look at B in the same frame ($B69CDA). Then object 0 is treated as a Kong, `$84` is $FFFE, the words before the arrays ($1697, $16CB ...) are
  written - or nothing, when DB is $BF, for the index runs into the ROM - and with two Kongs object 6 becomes "the other one". Read from the code, nobody has seen it.
- Animation $26 of a rider is $26 + type - 9. For some types that are no animals ($1-$4, $14, $1C, $25, $29, $69 ...) the first step $BEBB15 would start the same number again until the stack runs into page 0. Only 9-$C can be mounted
  (bit 3 in $11A1), so it was met only with invented memory. With the animals states $1B and $3C run as they should. Nobody was found who sets $3C.
- FOLLOW_SWIM stays 32 places behind, all of the ring.
- The speed of a hop ($BF8B00) is a hardware multiplication of the low byte only.
- $BFBF77: Up and Down choose a level's number, $00-$E5, in $40. Its only caller found is $BCB4D4 in UnusedEditBoxes (bank $BC), which nobody was seen to reach.

## Checked by
All 254 routines of the area are in C. Numbers of 2026-12-24, evening, with the check that aims at limits. Pushed = a state was written into memory from outside: no play of the game, it only makes both versions meet the state.

| what | command | result |
|---|---|---|
| registers and flags | `tools/results.py player` | 0 of 254 |
| play: levels 1,12,22,34,30,42,36,43,5,16,31,37,11,3 and replays goal22, goal224, travel22, ending, water, random | `tools/ccheck.py player --frames 4000`, seed 1 | 136 PASS, 77 FORCED, 4 WEAK, 0 FAIL, 37 NODATA; 20 runs, 0 broken; 1059982 comparisons; 6737 of 7334 instructions; 305 of 370 limits |
| the same levels, and what C calls checked again alone | the same by name | together 157 PASS, 5 WEAK, 69 FORCED, 23 NODATA, 0 FAIL |
| pushed states | the same | real calls compared for 60 more; no difference, but ASSUMEs that the pushed memory breaks (an "animal" that is none), and one run of five in the last round ended in a `brk` of the garbage |
| instructions of $BF845F-$BFC5A4 that ran in a comparison | `--cover` | 5642 of 6206 in play, 6081 with pushed states |
| whole plays | `tools/playcheck.py --only player`, the 14 levels | 15 of 15 identical |
| plays in which the Kong dies | the same, 9000 frames, level 36 seed 2, 43 seed 12, 191 seed 13 | 2 of 2 identical, each |
| states $3B $3E $3F $44 $45 $49 $4B $4E $4F $50 | goal22 with this state instead of $1E, C against the original | identical, 1434 frames each (afternoon, not repeated with the last build) |
| planted faults, limits moved by one | one in each of the five files | 5 of 5 found; that of state $1D only over all 14 levels, not in level 12 alone |

Checks' repeat at 22:25 with the check published at 21:28: `tools/ccheck.py player --levels 12,43 --seeds 61`: 57 PASS, 173 FORCED, 2 WEAK, 0 FAIL, 22 NODATA of 254 routines; 183099 comparisons; 6352 of 7334 instructions run; 296 of 401 limits met exactly.
`tools/results.py player`: 0 of 254. `tools/playcheck.py --only player --levels 12,43,36,57 --seeds 61`: 5 of 5 plays identical. A fault planted in fall_out (`0x121` for `0x120`): found.

**The carry of two movements** (22:51, asked for by things): step_both ($BFB0BE) and approach_y ($BFB22E, $BFB216) give the carry the original leaves, NATIVE lines `X | C` and `Y | C`. $BFB0BE: of the sum of the whole pixels in Y ($BFB100 or $BFB114).
$BFB22E: of the sum of speed and part ($BFB249, $BFB25D); with a part of 0 the speed is only stored, so it is the last bit the part's `lsr` shifted out (bit 2, 3, 4, 5, 6, 7, 1, 0 of the difference's size for the numbers 0-7), and 0 for number 8, whose routine ends in a sum of two small halves ($BFB2B9).
Rooms 12 and 34: 0 differences in 478 and 450 real calls; a fault planted in each carry: both found.

32 routines were never compared in a real call of their own, only with invented values, or (thrust, distance_y) not at all: thrust animal_runs_off drop_from_rope stay_at_holder push_out distance_y put_at_goal_swimming stand float_still both_float approach_y_far
approach_x_plain_far step_x_far face_left push_left roll_left climb_up climb_down clap stop_and_clap both_clap swim_past_each_other play_other_kong note_b jump_off_rope be_held hold_kong choose_level_number press_select swim_animation speak hide_objects.
Many of them ran inside routines that were compared.

Limits that no run met exactly, compared by hand with the listing, all agree: $BF88CB, $BF9354, $BF9420-$BF942C, $BF9445-$BF9451 (`cmp #$8000`, `ror`: a shift with sign), $BF9E4C, $BF9EA9, $BFAA87, $BFAB62, $BFAB86 (without sign, but the value is at most $1C00), $BFABBF, $BFABEC.
At the smallest and greatest values ($BF9354, $BF9E4C, $BFAA87-$BFABEC) equality gives the same on both ways.

## Ways out of a level
Twelve states end in `$80812F` (a life is lost) or `$B884B6` (the level is left): $0B, $1E, $3B, $3E, $3F, $44, $45, $49, $4B, $4E, $4F, $50. A new screen begins there with a new stack and nothing comes back; so does the script of animation $10 ($BE9936).
In the C these calls stand last, after all memory is written: what follows them is not run (pc/src/native.c, `original()`).

## Open
- Who sets states 8, $1C, $2D, $3C, $4B, and KongFlags bit $0010.
- What $1925 was for.
- State $45: why a life.

## States no play ran: what leads to them (finish, 2026-12-25)
Read from the listing: every store to ObjState ($0D45+... field of the state; 288 places), the scripts of bank $B5 (they write the state's field only with 0-$0E) and the callers. All of these
states have their C; "compared" means by invented calls of tools/ccheck.py (the routine forced with random memory), not by a call of the game. The user's word of 2026-12-25: they do not hold the
game back; what is not settled here is "later".

| state | what stores it | settled? |
|---|---|---|
| $07 | immediate stores at $80877D, $81D713, $B6C531, $BFCDB8, $BFCEAC, $BFCF7D, $BFD619 (and probably $BE96D9, $BEB702): which of them aim at a Kong was not followed | later |
| $08 | $81D722 (a figure of the parade), $BFE52A (a thing's own state, type's routine): no store aims at a Kong among those read | later: confirm $BFE52A's X |
| $10 | $B69EC0: the state of the cart, not of a Kong | settled |
| $19 | $BFA164, on message $40; its one sender is $BFD07B (the played Kong falls on a flying or rolling steel barrel, type $22, at least 4 pixels above it, no animal) | reachable; no play did it |
| $1C, $2D, $4B | no store with these numbers given in place. Computed stores found: 10, not the 14 that docs/play.md counts: $81D516 (the parade's record, its own figures, states up to 16), $B6D2F8 / $B6D308 and $B6D7FD (a type's own or linked object), $B6D559 (table $B6F17B: states 0-9 for a new object), $B6F7BE / $B6F7D7 (give back what $B6F821 / $B6F840 kept), $BE80DD and $BFE8F0 (`pla`: the state kept before), $BF9CB5 (Speak: $42 or $43). None can give $1C, $2D or $4B unless the state was that before. `inc`/`dec` of the state stand only in routines of types on their own objects ($81, $B6). So nothing sets them, probably: the 4 stores of the 14 that were not found again are open | later |
| $21 | $BEAEBA in FloatToMiddle ($BEAEA9), called by the script of animation $64 (+$68), which $BFFDA6 starts | later: who calls $BFFDA6 |
| $43 | $BF9CAE: state $41 ends (walk in, $808824, levels 27 80 87 103 152 159 163 220 per docs/levelrun.md) and GameFlags bit 0 (two Kongs) is set: the second Kong speaks | reachable, probably; no recording |
| $45 | $BE8B5F: a cheer ends ($BE8B31) where LevelLook is neither $0C nor $0D and LevelFlags bit $20 is clear | later: which room |
| $56 | $BF8F94: a Kong is lost under water in a team game | reachable; not played |

$53 ran in the recording `takeover`, $3C $3D $3E in `level34` (build/play/INDEX.txt).

Two instructions inside compared routines cannot run: $BF9BC8 (`rtl` behind the call that loses a life and never comes back) and $BFBB23 (`rts` when $7E has neither of bits $0300: the way to
$BFBAD1 is only the branch at $BFBAC4, taken when the same test at $BFBABA found one; between them $7E is not written: its writers are $808235, $BCB4BF, $BFB31C, $BFC047, $BFC153, all the
pads' readers, and animation $52 (+$68), started at $BFBB18, begins with a step, not with a call).
