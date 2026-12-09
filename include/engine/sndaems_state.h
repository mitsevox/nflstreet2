#ifndef ENGINE_SNDAEMS_STATE_H
#define ENGINE_SNDAEMS_STATE_H

/* A client of a sound timer list: the module instances on sndaems.mpTimerClients, and the module
   player's own client sndaems.mTimerClient on Snd::gVariableTimerList. */
struct SndAemsTimerClient_t {
    SndAemsTimerClient_t *mpNext;
    SndAemsTimerClient_t *mpPrev;
    void (*mpCallback)(void *context);
    void *mpContext;
};

/* The list link of a resolved module bank (at +0x50 of the bank). */
struct SndAemsModuleBankLink_t {
    SndAemsModuleBankLink_t *mpNext;
    SndAemsModuleBankLink_t *mpPrev;
};

/* One stream of the module player's stream system (96 bytes): linked on the active or the free
   list, the player handle it serves +0x8, its state +0x14, the stream +0x18, the request it last
   saw and the frames played before it +0x1C/+0x20, the sample entry +0x24 and the last value
   passed to each of the twelve stream setters +0x30. Only saemsstr.c's discarded stream player
   reads it (layout from NFL Street's GameCube build, 0x8021F370). */
struct SndAemsStreamSample_t {
    signed char mType;
};

struct SndAemsStream_t {
    SndAemsStream_t *mpNext;
    SndAemsStream_t *mpPrev;
    int mHandle;
    unsigned char unk_0xC[8];
    unsigned char mState;
    unsigned char unk_0x15[3];
    int mStream;
    int mRequestId;
    unsigned int mBase;
    SndAemsStreamSample_t *mpSample;
    unsigned char unk_0x28[8];
    int mLast[12];
};

struct SndAemsState_t {
    SndAemsTimerClient_t *mpTimerClients;
    SndAemsModuleBankLink_t *mpModuleBanks;
    unsigned char unk_0x8;
    unsigned char mMissedTicks;
    unsigned char unk_0xA[2];
    int mLocked;
    unsigned char unk_0x10[4];
    SndAemsTimerClient_t mTimerClient;
    SndAemsStream_t *mpStreams;
    SndAemsStream_t *mpActiveStreams;
    SndAemsStream_t *mpFreeStreams;
    void (*mpBeforeAddBank)(void);
    void (*mpBeforeRemoveBank)(void);

    SndAemsState_t() : mpTimerClients(0), mpModuleBanks(0), mpActiveStreams(0), mpFreeStreams(0) {}
};

extern "C" SndAemsState_t sndaems;

#endif
