/* Sound system setup (ssys.cpp): the Snd::System, Snd::Memory and Snd::Profile front end the game
   calls before and after starting the sound library. Each setter reads the library options, changes
   one field (bank and voice counts, output mode, ARAM use, abort handler, heaps, profiler hooks) and
   writes them back, or, once the library runs, queues the change; Init clears the queued changes and
   starts the library. */

#include "engine/ssysinit.h"
#include "engine/ssys.h"

extern "C" {
int SNDPLATFORM_ModeSetUp(SNDSYSOPTS *opts, int mode);
}

/* A setting changed while the library runs: its value and whether it is pending. */
typedef struct SndPendingCount_t {
    unsigned char mCount;
    int mPending;
} SndPendingCount_t;

typedef struct SndPendingRate_t {
    int mRate;
    int mPending;
} SndPendingRate_t;

typedef struct SndPendingMode_t {
    int mMode;
    int mPending;
} SndPendingMode_t;

namespace Snd {

/* The main-memory heap and the output mode that Init hands to the library. */
void *pheap = 0;
OutputMode outputmode = OUTPUT_SURROUND;

/* The changes queued while the library runs; Init clears them. */
SndPendingCount_t gVoicesNext[4];
SndPendingRate_t gOutputSampleRateNext[4];
SndPendingMode_t gOutputModeNext;
int heapsize;

/* The front end's result for a sound library error code. */
static inline int _SndSysResult(int error)
{
    switch (error) {
    case 0:
        return 0;
    case -19:
        return -1;
    case -18:
        return -7;
    case -15:
        return -8;
    case -14:
        return -4;
    case -10:
        return -9;
    case -9:
    case -6:
        return -2;
    case -8:
        return -10;
    case -7:
        return -11;
    default:
        return -6;
    }
}

/* Read and write the library options, giving the front end's result. */
static inline int _SndSysGetOpts(SNDSYSOPTS *opts)
{
    return _SndSysResult(SNDSYS_getopts(opts));
}

static inline int _SndSysSetOpts(SNDSYSOPTS *opts)
{
    return _SndSysResult(SNDSYS_setopts(opts));
}

int System::SetMaxBanks(int count)
{
    SNDSYSOPTS opts;

    _SndSysGetOpts(&opts);
    opts.mParams.m8 = count;
    _SndSysSetOpts(&opts);
    return 0;
}

/* The library's service period, given and returned as a rate: the options hold 1000 / rate (a
   negative value is passed through unchanged). No code of this build calls the pair: SN's linker
   discarded both and their constants start the file's .rodata (0x802B79C8-0x802B79D8). The bodies
   follow the NFL Street 2 Xbox prototype, which keeps them right before CapOutputMode; the names
   are descriptive. */
int System::SetServiceRate(float rate)
{
    SNDSYSOPTS opts;

    if (rate >= 0.0f) {
        rate = 1000.0f / rate;
    }
    _SndSysGetOpts(&opts);
    opts.mParams.m14 = rate;
    _SndSysSetOpts(&opts);
    return 0;
}

int System::GetServiceRate(float *pRate)
{
    SNDSYSOPTS opts;

    _SndSysGetOpts(&opts);
    *pRate = opts.mParams.m14;
    if (*pRate >= 0.0f) {
        *pRate = 1000.0f / *pRate;
    }
    return 0;
}

int System::CapOutputMode(OutputMode mode, bool *capable)
{
    SNDSYSOPTS opts;

    *capable = false;
    _SndSysGetOpts(&opts);
    switch (mode) {
    case 2:
    case 3:
    case 4:
    case 5:
        break;
    case 1:
        if (opts.m5 > 1) {
            *capable = true;
        }
        break;
    case 0:
    case 8:
        *capable = true;
        break;
    }
    return 0;
}

/* Names an output mode (0 mono ... 8 Dolby Pro Logic II) for a menu; -5 for any other mode. No code of
   this build calls it: SN's linker discarded it and its nine names remain in the file's .rodata
   (0x802B79D8-0x802B7A38). The Xbox prototype keeps it right after CapOutputMode (0x28F290); the
   debug build of Madden NFL 2005 gives its name in the assert text of its default case,
   "Snd::System::GetOutputModeName - MODE NOT RECOGNIZED." */
int System::GetOutputModeName(OutputMode mode, const char **ppName)
{
    switch (mode) {
    case 0:
        *ppName = "Mono";
        return 0;
    case 1:
        *ppName = "Stereo";
        return 0;
    case 2:
        *ppName = "4.0";
        return 0;
    case 3:
        *ppName = "5.1";
        return 0;
    case 4:
        *ppName = "DTS 4.0";
        return 0;
    case 5:
        *ppName = "DTS 5.1";
        return 0;
    case 6:
        *ppName = "Dolby Digital 5.1";
        return 0;
    case 7:
        *ppName = "Dolby ProLogic";
        return 0;
    case 8:
        *ppName = "Dolby ProLogic II";
        return 0;
    }
    return -5;
}

int System::SetOutputMode(OutputMode mode)
{
    bool capable;

    CapOutputMode(mode, &capable);
    if (!capable) {
        return -5;
    }
    if (sndgs.m168 == 0) {
        outputmode = mode;
    } else {
        gOutputModeNext.mMode = mode;
        gOutputModeNext.mPending = 1;
    }
    return 0;
}

int System::SetVoices(Device device, int count)
{
    SNDSYSOPTS opts;

    _SndSysGetOpts(&opts);
    switch (device) {
    case DEVICE_MAIN:
        if (sndgs.m168 == 0) {
            opts.mParams.mE = count;
        } else {
            gVoicesNext[device].mCount = count;
            gVoicesNext[device].mPending = 1;
        }
        break;
    case DEVICE_ARAM:
        if (sndgs.m168 == 0) {
            opts.mParams.m12 = count;
        } else {
            gVoicesNext[device].mCount = count;
            gVoicesNext[device].mPending = 1;
        }
        break;
    default:
        return -5;
    }
    if (sndgs.m168 == 0) {
        _SndSysSetOpts(&opts);
    }
    return 0;
}

/* A per-device share kept in the options as a whole percentage (0.0 to 1.0 given, 0 to 100 stored);
   only the main device has one. No code of this build calls the pair: SN's linker discarded both
   and their constants follow the output-mode names in the file's .rodata (0x802B7A38-0x802B7A4C).
   The bodies follow the Xbox prototype (0x28F700, 0x28F760) and the debug build of Madden NFL 2005
   (0x759150, 0x759200), where seven functions that only return -5 come after them; the names are
   descriptive (no build keeps symbols or text for them). */
int System::SetCpuShare(Device device, float share)
{
    SNDSYSOPTS opts;

    _SndSysGetOpts(&opts);
    if (device != DEVICE_MAIN) {
        return -5;
    }
    opts.mParams.m1C = (unsigned char)(share * 100.0f);
    _SndSysSetOpts(&opts);
    return 0;
}

int System::GetCpuShare(Device device, float *pShare)
{
    SNDSYSOPTS opts;

    _SndSysGetOpts(&opts);
    if (device != DEVICE_MAIN) {
        return -5;
    }
    *pShare = opts.mParams.m1C * 0.01f;
    return 0;
}

int System::SetSndInitsAram(bool inits)
{
    SNDSYSOPTS opts;

    _SndSysGetOpts(&opts);
    opts.mParams.m21 = inits;
    _SndSysSetOpts(&opts);
    return 0;
}

int System::SetAbortHandler(void (*handler)(const char *message))
{
    SNDSYSOPTS opts;

    _SndSysGetOpts(&opts);
    opts.mMem.mpAbort = handler;
    _SndSysSetOpts(&opts);
    return 0;
}

int System::Init(int arg)
{
    SNDSYSOPTS opts;
    int result;
    int i;

    result = _SndSysGetOpts(&opts);
    if (result < 0) {
        return _SndSysResult(result);
    }
    for (i = 0; i < 4; i++) {
        gVoicesNext[i].mPending = 0;
        gOutputSampleRateNext[i].mPending = 0;
    }
    gOutputModeNext.mPending = 0;
    sndgs.m231 = 0;
    sndgs.m234 = 0;
    SNDPLATFORM_ModeSetUp(&opts, outputmode);
    _SndSysSetOpts(&opts);
    SNDSYSI_init(pheap, heapsize, arg);
    return 0;
}

bool System::IsInited(void)
{
    return sndgs.m168 == 1;
}

int System::Restore(void)
{
    SNDSYS_restore();
    pheap = 0;
    return 0;
}

int Memory::SetHeap(Device device, void *heap, int size)
{
    SNDSYSOPTS opts;

    switch (device) {
    case DEVICE_MAIN:
        pheap = heap;
        heapsize = size;
        break;
    case DEVICE_ARAM:
        _SndSysGetOpts(&opts);
        opts.mParams.m38 = (unsigned int)heap;
        opts.mParams.m3C = size;
        _SndSysSetOpts(&opts);
        break;
    default:
        return -5;
    }
    return 0;
}

/* The share of the main heap the library may fill, given as 0.0 to 1.0 and kept in the options as
   a whole percentage (SNDSYSI_init's default is 90). No code of this build calls the pair: SN's
   linker discarded both and their constants end the file's .rodata (0x802B7A4C-0x802B7A68). The
   bodies follow the debug build of Madden NFL 2005 (0x759920, 0x759A20, between Memory::SetHeap
   and Profile::SetFunctionProfiler as here), whose assert text names the setter
   ("Snd::Memory::SetHeapThreshold - THRESHOLD RANGE IS 0.0 TO 1.0."); the getter's name is
   descriptive. */
int Memory::SetHeapThreshold(Device device, float threshold)
{
    SNDSYSOPTS opts;

    if (device != DEVICE_MAIN) {
        return -5;
    }
    _SndSysGetOpts(&opts);
    opts.mParams.m27 = (unsigned char)(threshold * 100.0f);
    _SndSysSetOpts(&opts);
    return 0;
}

int Memory::GetHeapThreshold(Device device, float *pThreshold)
{
    SNDSYSOPTS opts;

    *pThreshold = 0.0f;
    if (device != DEVICE_MAIN) {
        return -5;
    }
    _SndSysGetOpts(&opts);
    *pThreshold = opts.mParams.m27 * 0.01f;
    return 0;
}

int Profile::SetFunctionProfiler(void (*enter)(const char *name), void (*exit)(const char *name))
{
    SNDSYSOPTS opts;

    _SndSysGetOpts(&opts);
    opts.mMem.mpProfileEnter = enter;
    opts.mMem.mpProfileExit = exit;
    _SndSysSetOpts(&opts);
    return 0;
}

}
