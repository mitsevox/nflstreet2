#ifndef ENGINE_SNDFXBUS_H
#define ENGINE_SNDFXBUS_H

/* The global effects processor of the sound library (sndfxbus.cpp). */

#include "engine/ssys.h"

namespace Snd {

/* The platform layer's side of a processor (no GameCube code of it is linked). */
class Hal {
public:
    static int SetFxOutputLevel(void *pProcessor, int channel);
};

/* One effects bus of a device: 0x2C bytes from the sound heap. */
class GlobalFxProcessor {
public:
    static int SetMaxBuses(int count);
    static int CreateInstance(Device device, int bus, GlobalFxProcessor **ppInstance);
    int SetOutputLevel(float level);

    int mSignature;        /* 0x46584253 */
    int mBus;
    float mOutputLevel[6]; /* one per output channel */
    Device mDevice;
    int mReset;
    void *mpHal;
};

}

#endif
