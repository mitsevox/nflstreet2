/* Sound master volume (smasterv.c): sets the level (0-127) every voice's volume is scaled by and
   refreshes the voices that are playing.

   No code of this build uses it: SN's linker discarded the function (no caller) and only its
   literal pool remains (.rodata 0x802B78F0-0x802B78FC, the int-to-float bias double and 1/127).
   NASCAR 2005 keeps SNDmastervol (smasterv.c, 192 bytes); the body follows the copy this game's
   Xbox prototype keeps (0x291E50), which the debug build of Madden NFL 2005 names in its assert
   text (smasterv.c, "SNDmastervol"). */

#include "engine/sndlib.h"
#include "engine/sndstrm.h"
#include "engine/sndvoice.h"

extern "C" {

int SNDmastervol(int vol)
{
    int i;

    SNDSYS_entercritical();
    Snd::gMasterVol = vol * (1.0f / 127.0f);
    for (i = 0; i < sndgs.m16C; i++) {
        if (sndgs.m1CC[i].m6D == 1) {
            iSNDcalcvol(i);
            SndHalSetVol(i);
        }
    }
    SNDSYS_leavecritical();
    return 0;
}

}
