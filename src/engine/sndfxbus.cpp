/* Global effects processor (sndfxbus.cpp): sets how many effects buses the mixer, reverb and stream
   loops run over; the count can only be changed before the sound system has started. */

#include "engine/sndsys.h"
#include "engine/sndlib.h"
#include "engine/sndfxbus.h"

namespace Snd {

int GlobalFxProcessor::SetMaxBuses(int count)
{
    if (sndgs.m168 == 0) {
        gMaxFxBuses = count;
    }
    return 0;
}

/* The next two have no code in this build: SN's linker discarded them (no caller) and only their
   literal pools remain, the file's .rodata 0x802B7900-0x802B790C (1.0f; 1.0f, 0.0f). Medal of Honor:
   European Assault keeps CreateInstance (172 bytes) with this signature; the debug build of Madden
   NFL 2005 has both after SetMaxBuses (0x759CF0, 0x759EE0) and names them in its assert text. The
   bodies follow that build with its range checks compiled out (the level clamp is code of its own
   there). Its Release, Reset, SetPreset, UpdatePreset and SetCustom leave no data here and are not
   reconstructed. */
int GlobalFxProcessor::CreateInstance(Device device, int bus, GlobalFxProcessor **ppInstance)
{
    GlobalFxProcessor *pProcessor;

    SNDSYS_entercritical();
    pProcessor = (GlobalFxProcessor *)SNDMEMI_allocz(sizeof(GlobalFxProcessor));
    SNDSYS_leavecritical();
    if (pProcessor == 0) {
        return -2;
    }
    pProcessor->mSignature = 0x46584253;
    pProcessor->mBus = bus;
    pProcessor->mOutputLevel[0] = 1.0f;
    pProcessor->mOutputLevel[1] = 1.0f;
    pProcessor->mOutputLevel[2] = 1.0f;
    pProcessor->mOutputLevel[3] = 1.0f;
    pProcessor->mOutputLevel[4] = 1.0f;
    pProcessor->mOutputLevel[5] = 1.0f;
    pProcessor->mDevice = device;
    pProcessor->mReset = 1;
    *ppInstance = pProcessor;
    return 0;
}

int GlobalFxProcessor::SetOutputLevel(float level)
{
    if (level > 1.0f) {
        level = 1.0f;
    } else if (level < 0.0f) {
        level = 0.0f;
    }
    mOutputLevel[0] = level;
    mOutputLevel[1] = level;
    mOutputLevel[2] = level;
    mOutputLevel[3] = level;
    mOutputLevel[4] = level;
    mOutputLevel[5] = level;
    Hal::SetFxOutputLevel(this, -1);
    return 0;
}

}
