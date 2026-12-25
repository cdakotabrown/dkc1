/* Sounds, random numbers, bananas: small routines of bank $BF that all areas call. docs/things.md, "Small ones" */
#include "things.h"
#include "player.h"
#include "sound.h"
#include "things_ext.h"

/* ---- sounds: an effect of the driver on one of its voices 4 to 7. docs/sound.md, "Commands" --------------------------- */
#define EffectNumber   W16(0x00F5)

/* In levels with the look 5 the voices change places: 4 to 6, 5 to 4, 6 to 5; 7 stays. Why, nobody has looked at. The comparison's carry comes out
 * of the routines, and animations hand it on (c/objects_anim.c). */
static bool look_5(void) { cpu.c = LevelLook >= 5; return LevelLook == 5; }
static void effect(u8 voice, u16 number)
{
    EffectNumber = number;
    u16 command = (u16)(voice << 8) | number;
    send_sound_command(command, command >> 8);
}
void effect_voice_4(u16 number) { effect(look_5() ? 6 : 4, number); }
void effect_voice_5(u16 number) { effect(look_5() ? 4 : 5, number); }
void effect_voice_6(u16 number) { effect(look_5() ? 5 : 6, number); }
void effect_voice_7(u16 number) { effect(7, number); }
NATIVE(0xBFFB62, effect_voice_4, RTS, X | Y | C) { effect_voice_4(cpu.a); }
NATIVE(0xBFFB5E, effect_voice_4_far, RTL, X | Y | C) { effect_voice_4(cpu.a); }
NATIVE(0xBFFB75, effect_voice_5, RTS, X | Y | C) { effect_voice_5(cpu.a); }
NATIVE(0xBFFB71, effect_voice_5_far, RTL, X | Y | C) { effect_voice_5(cpu.a); }
NATIVE(0xBFFB93, effect_voice_6, RTS, X | Y | C) { effect_voice_6(cpu.a); }
NATIVE(0xBFFB8F, effect_voice_6_far, RTL, X | Y | C) { effect_voice_6(cpu.a); }
NATIVE(0xBFFBA6, effect_voice_7, RTS, X | Y | C) { effect_voice_7(cpu.a); }
NATIVE(0xBFFBA2, effect_voice_7_far, RTL, X | Y | C) { effect_voice_7(cpu.a); }

/* $BFFB50 */
static void two_effects(void) { effect_voice_5(0x0A); effect_voice_6(0x0B); }
NATIVE(0xBFFB50, two_effects, RTL, 0) { two_effects(); }

/* $BFFAEE: other types are silent */
void sound_of_defeat(void)
{
    u16 sound;
    ASSUME(A_SLOT(CurObject));
    switch (OBJ_TYPE(CurObject)) {
    case 0x05: sound = 0x49; break;
    case 0x4D: sound = 0x43; break;
    case 0x46: sound = 0x53; break;
    case 0x1A: sound = 0x42; break;
    case 0x68: sound = 0x28; break;
    case 0x29: sound = 0x1D; break;
    case 0x19: sound = 0x0F; break;
    case 0x50: sound = 0x48; break;
    default: return;
    }
    effect_voice_5(sound);
}
NATIVE(0xBFFAEE, sound_of_defeat, RTL, X) { sound_of_defeat(); }

/* $BFFD71: a sound that was asked for with bit 15 in $FC; in every eighth frame (a second test, for every sixteenth, leads nowhere) */
#define SoundAskedFor  W16(0x00FC)
static void effect_asked_for(void)
{
    if (FrameCount & 7) return;
    effect_voice_6(SoundAskedFor & 0xFF);
    SoundAskedFor = 0;
}
NATIVE(0xBFFD71, effect_asked_for, RTL, 0) { effect_asked_for(); }

/* ---- $BFFAD5: one more defeated without touching the ground ---------------------------------------------------------- */
void count_defeated(void)
{
    if ((s16)(HitsInARow - 7) >= 0) { one_more_life(); return; }
    HitsInARow++;
    effect_voice_6(8);
}
NATIVE(0xBFFAD5, count_defeated, RTS, 0) { count_defeated(); }
NATIVE(0xBFFAD1, count_defeated_far, RTL, 0) { count_defeated(); }

/* ---- $BFFD8C, $BFFDA6: a level or a boss is won. GF_CHEER lets the second Kong join in. ------------------------------ */
void cheer_with(u16 animation)
{
    start_animation_of_kong(animation);
    if (GameFlags & GF_TWO_KONGS) GameFlags |= GF_CHEER;
}
NATIVE(0xBFFD8C, cheer_level_won, RTS, 0) { cheer_with(0x63); }
NATIVE(0xBFFDA6, cheer_boss_won, RTS, 0) { cheer_with(0x64); }

/* ---- random numbers: two shift registers of 32 bits ------------------------------------------------------------------- */
#define RandomLow      W16(0x0034)
#define RandomHigh     W16(0x0036)
u16 random_16(void)
{
    u32 row = RandomLow | (u32)RandomHigh << 16;
    W16(0x004E) = RandomLow;
    W16(0x004C) = row >> 15;
    cpu.c = RandomHigh >> 15;                   /* $B6E173 goes on with this carry */
    RandomHigh = RandomLow;
    return RandomLow = (row >> 15) ^ (row >> 8);
}
NATIVE(0xBFFABA, random_16, RTS, A | X | Y | C) { cpu.a = random_16(); }
NATIVE(0xBFFAB6, random_16_far, RTL, A | X | Y | C) { cpu.a = random_16(); }

/* $BFFA96: $39 is made from $3A and $3B, $38 from $39 and $3A; the bytes move up meanwhile */
u8 random_8(void)
{
    u8 a = W8(0x0038), b = W8(0x0039), c = W8(0x003A), d = W8(0x003B);
    W8(0x0039) = c ^ d;
    W8(0x003B) = b;
    W8(0x003A) = a;
    return W8(0x0038) = b ^ (u8)(c << 2 | (b >> 7) << 1 | c >> 7);
}
NATIVE(0xBFFA96, random_8, RTS, A | X | Y) { cpu.a = (cpu.a & 0xFF00) | random_8(); }
NATIVE(0xBFFA92, random_8_far, RTL, A | X | Y) { cpu.a = (cpu.a & 0xFF00) | random_8(); }

/* ---- $BFD957 ------------------------------------------------------------------------------------------------------------ */
void add_bananas(u16 count)
{
    u16 sum = Bananas + count;
    Bananas = sum < 999 ? sum : 999;
}
NATIVE(0xBFD957, add_bananas, RTS, 0) { add_bananas(cpu.a); }
NATIVE(0xBFD953, add_bananas_far, RTL, 0) { add_bananas(cpu.a); }
