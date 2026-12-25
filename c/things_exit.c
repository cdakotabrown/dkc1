/* Places where a Kong leaves: types $11, $12, $13. docs/things.md, "Exits" */
#include "things.h"
#include "player.h"
#include "levelrun.h"
#include "things_ext.h"

#define LevelOnMap      W16(0x0040)
#define KONG_GOES_TO(k) W16(0x1705 + (k))       /* the level that follows when it is out */

static u16 here(void) { ASSUME(IS_OBJECT(CurObject)); return CurObject; }

/* OBJ_OWN1 of these types: a level */
static void send_away(u16 kong, u16 level)
{
    OBJ_STATE(kong) = ST_EXIT;
    KONG_GOES_TO(kong - 2) = level;
    clear_slot();
}

/* type $11: at the right end of a level */
static void run_exit(void)
{
    u16 o = here(), kong = which_kong();
    if (!below(OBJ_X(kong), OBJ_X(o))) send_away(kong, OBJ_OWN1(o));
    else if (out_of_picture()) put_back_slot();
}
NATIVE(0xBFD967, run_exit, RTL, 0) { run_exit(); }

/* type $12: the same for a Kong who is held by an object of type $51; that one lets it go (its state $0C) */
static void run_exit_51(void)
{
    u16 o = here(), kong = which_kong();
    if (below(OBJ_X(kong), OBJ_X(o))) return;
    LevelOnMap = OBJ_OWN1(o);
    for (u16 holder = 6; holder < 0x34; holder += 2) {
        if (OBJ_TYPE(holder) != 0x51 || (OBJ_OWN1(holder) != 2 && OBJ_OWN1(holder) != 4)) continue;
        OBJ_STATE(holder) = 0x0C;
        KONG_GOES_TO(kong - 2) = OBJ_OWN1(o);
        mark_level(0, ActiveKong == 0 || !below(ActiveKong, 3));           /* the carry as the routine at $809BAE leaves it */
        clear_slot();
        return;
    }
}
NATIVE(0xBFD993, run_exit_51, RTL, 0) { run_exit_51(); }

/* type $13: a Kong who stands within 8 pixels. Quirk: `and $07` at $BFDA27 reads address $0007, where #$0007 was meant, probably */
static void run_doorway(void)
{
    u16 o = here(), kong = which_kong();
    u16 left = OBJ_X(o) - 8, low = OBJ_Y(o) - 8;
    if (!below(left, OBJ_X(kong)) || below(left + 0x10, OBJ_X(kong))) return;
    if (!below(low, OBJ_Y(kong)) || below(low + 0x10, OBJ_Y(kong))) return;
    if ((OBJ_TOUCHES(kong) & 0x0101) != 0x0101 || (OBJ_GROUND_SHAPE(kong) & W16(0x0007)) == W16(0x00F3)) return;
    send_away(kong, OBJ_OWN1(o));
}
NATIVE(0xBFD9E9, run_doorway, RTL, 0) { run_doorway(); }
