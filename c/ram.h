/* Names of the global memory. Evidence and units: docs/kernel.md. An area adds its own names in c/<area>.h. */
#ifndef RAM_H
#define RAM_H
/* direct page */
#define FrameRoutine     W16(0x001C)   /* what the NMI jumps to: the frame's code, or LOGIC_RUNNING while a frame is still being worked on */
#define LOGIC_RUNNING    0xA98E        /* ... : only sets the brightness; a late frame is a repeated picture */
#define LevelNumber      W16(0x003E)   /* level or room that runs; while the map is shown a place on it */
#define TwoPlayerMode    W16(0x0042)   /* 0 one player, 1 and 2 the games for two */
#define TwoPlayerTurn    W16(0x0044)   /* mode 2: whose turn */
#define OamPos           W16(0x008E)   /* next free sprite in the buffer, as an address ($0200-$0400) */
/* bank 0 */
#define OAM_BUFFER       0x0200        /* 128 sprites of 4 bytes, then 32 bytes of high bits at $0400 */
#define PadHeld1         W16(0x0500)   /* as in $4218: B Y Select Start Up Down Left Right A X L R */
#define PadHeld2         W16(0x0502)
#define PadPressed1      W16(0x0504)   /* new in this frame */
#define PadPressed2      W16(0x0506)
#define StepRoutine      W16(0x0508)   /* what a level's frame calls; from the list at StepList */
#define StepList         W16(0x050A)
#define StepIndex        W16(0x050C)
#define PadHeld          W16(0x050E)   /* of the one whose turn it is */
#define PadPressed       W16(0x0510)
#define Brightness       W8(0x051A)    /* for INIDISP: 0-15 */
#define FadeStep         W8(0x051B)    /* 0 = no fade; n = one step brighter every n frames; $80 | n = darker */
#define FadeCount        W8(0x051C)
#define ActiveKong       W16(0x056F)   /* mode 1: bit 1 picks the pad (probably who is played: 1 or 2) */
#define GameFlags        W16(0x0579)   /* bit $0040: the frame's logic stands still (probably pause) */
#define PadMissing       W16(0x14F9)   /* no pad, or something else, in port 2 */
#endif
