#ifndef _DOLPHIN_GBA_H_
#define _DOLPHIN_GBA_H_

#include <dolphin/os.h>
#include <dolphin/dsp.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*GBASyncCallback)(s32 chan, int ret);
typedef void (*GBAProcHandler)(s32 chan);

typedef struct GBASecParam {
    u8 readbuf[4];
    s32 paletteColor;
    s32 paletteSpeed;
    s32 length;
    u32* out;
    u8 _padding0[12];
    u32 keyA;
    s32 keyB;
    u8 _padding1[24];
} GBASecParam;

typedef struct GBABootInfo {
    s32 paletteColor;
    s32 paletteSpeed;
    u8* programp;
    s32 length;
    u8* status;
    GBASyncCallback callback;
    u8 readbuf[4];
    u8 writebuf[4];
    int i;
    OSTick start;
    OSTime begin;
    int firstXfer;
    int curOffset;
    u32 crc;
    u32 dummyWord[7];
    u32 keyA;
    s32 keyB;
    u32 initialCode;
    int realLength;
} GBABootInfo;

typedef struct GBAControl {
    u8 output[5];
    u8 input[5];
    int outputBytes;
    int inputBytes;
    u8* status;
    u8 opaque_18[4];
    GBASyncCallback callback;
    int ret;
    OSThreadQueue threadQueue;
    OSTime delay;
    GBAProcHandler proc;
    GBABootInfo bootInfo;
    DSPTaskInfo task;
    GBASecParam* param;
} GBAControl;

void GBAInit(void);
void __GBAX01(s32 chan, s32 ret);
void __GBAX02(s32 chan, u8* readbuf);
void F25(void* task);
BOOL __GBATransfer(s32 chan, u32 outputBytes, u32 inputBytes, GBAProcHandler proc);
int __GBASync(s32 chan);
void __GBASyncCallback(s32 chan, int ret);
int GBAReset(s32 chan, u8* status);
int GBAGetStatus(s32 chan, u8* status);
int GBAResetAsync(s32 chan, u8* status);
int GBAGetStatusAsync(s32 chan, u8* status);

static inline GBAProcHandler getGBAHandler(GBAControl* gba)
{
    return gba->proc;
}

extern GBAControl __GBA[4];
extern BOOL __GBAReset;

#ifdef __cplusplus
}
#endif
#endif
