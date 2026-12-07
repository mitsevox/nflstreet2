/* Sound math (SNDI_root1x.c): sqrt(1 + x) for small x, the first eight terms of its binomial series
   (each term is the previous one times x * -(2n - 3) / 2n), summed after all terms are formed (the
   constant pool order shows 1.0f used last). No code of this build uses it: its only caller is the resonator's modify function in sfreson.c, which SN's linker discarded with it, and only
   its constants remain (.rodata 0x802C22D4-0x802C22F4). The name and the file are those of Medal of
   Honor: European Assault (SNDI_rootof1plusx, 144 bytes, in SNDI_root1x.c after SNDI_mult16.c); the
   body follows the copies NFL Street's GameCube build (0x80230B8C, 144 bytes) and this game's
   PlayStation 2 build (0x0043D8F0, called by its resonator modify function) keep. */

#include "engine/sndsys.h"

extern "C" {

float SNDI_rootof1plusx(float x)
{
    float t1;
    float t2;
    float t3;
    float t4;
    float t5;
    float t6;
    float t7;

    t1 = x * 0.5f;
    t2 = t1 * (x * -0.25f);
    t3 = t2 * (x * -0.5f);
    t4 = t3 * (x * -0.625f);
    t5 = t4 * (x * -0.7f);
    t6 = t5 * (x * -0.75f);
    t7 = t6 * (x * -0.7857f);
    return t1 + 1.0f + t2 + t3 + t4 + t5 + t6 + t7;
}

}
