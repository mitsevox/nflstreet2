/* Sound memory map (smemmap.cpp, a descriptive name): prints the sound library's main-RAM heap, each
   allocated block's offset and size and then the total in use. The NFL Street 2 GameCube build never
   calls it, so SN's linker discarded the function (link_roots.discarded) and only its five format
   strings remain, in the .rodata between supxapf.cpp and eaxadecf.cpp. The strings are those of the EA
   sound library's heap dump that the debug Madden NFL 2005 Xbox build keeps next to smemhigh.cpp's
   SNDMEM_gethighwater; the loop over the pool's entries is a reconstruction. */

#include <stdio.h>
#include "engine/sndsys.h"

extern "C" {

void SNDMEM_printmap(void)
{
    SndMemPool_t *p;
    int count;
    int total;
    int i;

    p = sndgs.m1D4;
    count = -p->mNegativeEntryCount;
    total = 0;
    printf("\n");
    printf("SND library main RAM heap map.\n");
    printf("------------------------------\n");
    for (i = 0; i < count; i++) {
        printf("addr: %-6i size: %i\n", p->mEntries[i].mOffset, p->mEntries[i].mSize);
        total += p->mEntries[i].mSize;
    }
    printf("   Total main RAM in use: %i\n\n", total);
}

}
