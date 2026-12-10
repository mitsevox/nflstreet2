/* Sound library module stream setters (saemsstr.c): the stream counterparts of saems.c's bank
   and play-option setters. Each clamps a module output and passes it to the stream function of
   the same parameter; the table lists them in the order of the bank and option tables. */

#include "engine/sndaems_state.h"

struct SndStreamChannel_t *SNDSTRMI_getstreamptr(int index);

extern "C" {
int SNDSTRM_setazimuth(int handle, float azimuth, int time);
int SNDSTRM_fxlevel(int handle, int a, int b);
int SNDSTRM_highpass(int handle, int value);
int SNDSTRM_lowpass(int handle, int value);
int SNDSTRM_pitchmult(int handle, int value);
int SNDSTRM_drylevel(int handle, int value);
int SNDSTRM_timemult(int handle, int value);
int SNDSTRM_setvol(int handle, float volume, int time);
}

void SNDAEMSI_streampitchmult(int handle, int value)
{
    int max = 0xFFFF;

    if (value < 0)
        value = 0;
    else if (value > max)
        value = max;
    SNDSTRM_pitchmult(handle, value);
}

void SNDAEMSI_streamtimemult(int handle, int value)
{
    if (value > 8192)
        value = 8192;
    else if (value < 2048)
        value = 2048;
    SNDSTRM_timemult(handle, value);
}

void SNDAEMSI_streamvol(int handle, int value)
{
    int clamped;

    if (value < 0)
        clamped = 0;
    else if (value > 32767)
        clamped = 32767;
    else
        clamped = value;
    SNDSTRM_setvol(handle, (float)clamped * (1.0f / 32767.0f), -1);
}

void SNDAEMSI_streamazimuth(int handle, int value)
{
    SNDSTRMI_getstreamptr(handle);
    SNDSTRM_setazimuth(handle, (float)(value & 0xFFFF) * (360.0f / 65535.0f), -1);
}

void SNDAEMSI_streamfxwet0(int handle, int value)
{
    int clamped;

    if (value < 0)
        clamped = 0;
    else if (value > 32767)
        clamped = 32767;
    else
        clamped = value;
    SNDSTRM_fxlevel(handle, 0, clamped >> 8);
}

void SNDAEMSI_streamlowpass(int handle, int value)
{
    int max = 0xFFFF;

    if (value < 0)
        value = 0;
    else if (value > max)
        value = max;
    SNDSTRM_lowpass(handle, value);
}

void SNDAEMSI_streamhighpass(int handle, int value)
{
    int max = 0xFFFF;

    if (value < 0)
        value = 0;
    else if (value > max)
        value = max;
    SNDSTRM_highpass(handle, value);
}

void SNDAEMSI_streamdrylevel(int handle, int value)
{
    int clamped;

    if (value < 0)
        clamped = 0;
    else if (value > 32767)
        clamped = 32767;
    else
        clamped = value;
    SNDSTRM_drylevel(handle, clamped >> 8);
}

void SNDAEMSI_streamstub(int handle, int value)
{
}

void (*SNDAEMSstreaminputfn[12])(int handle, int value) = {
    SNDAEMSI_streampitchmult, SNDAEMSI_streamtimemult, SNDAEMSI_streamvol,
    SNDAEMSI_streamazimuth, SNDAEMSI_streamstub, SNDAEMSI_streamfxwet0,
    SNDAEMSI_streamlowpass, SNDAEMSI_streamhighpass, SNDAEMSI_streamdrylevel,
    SNDAEMSI_streamstub, SNDAEMSI_streamstub, SNDAEMSI_streamstub,
};

/* The stream player's update (SNDAEMSI_playerupdatestream; FIFA Soccer 2005's saemsstr.o lists it
   with playerplaystream, playerstopstream, the pause pair and SNDAEMSI_streamsystemtask). No code of
   this build plays a stream through a player module, so SN's linker discarded it and only its
   constants remain (.rodata 0x802B78C0-0x802B78E0). The body follows NFL Street's GameCube build,
   which keeps it (0x8021F370, 792 bytes as in FIFA Soccer 2005): it is the stream counterpart of
   saems.c's SNDAEMSI_playerupdatebank. */

/* A player input record (12 bytes each, from +0x1C of the player) and the two outputs after the
   inputs: the time left and the play position, in milliseconds (the records of saems.c). */
typedef struct StreamPlayerInput_t {
    unsigned char mType;
    unsigned char unk_0x1[3];
    int mLast;
    int mValue;
} StreamPlayerInput_t;

typedef struct StreamPlayerTimes_t {
    int mRemaining;
    int mPosition;
} StreamPlayerTimes_t;

typedef struct StreamPlayerState_t {
    void *mpOwner;
    void *mpSamples;
    int mHandle;
    signed char mMode;
    signed char mPrevMode;
    unsigned char mNumInputs;
    unsigned char mPlaying;
    signed char mType;
    unsigned char unk_0x11[3];
    int mSample;
    int mModeInput;
    StreamPlayerInput_t mInputs[1];
} StreamPlayerState_t;

/* The stream channel and request fields the update reads, at the offsets of NFL Street's
   GameCube build (this file does not include the stream header: its setter declarations differ):
   the sample rate +0x14, the current request +0x11C and the word +0x124 that is zero once nothing
   is queued; of a request the id +0xC and the two frame counts +0x14/+0x18. */
typedef struct StreamRequestView_t {
    unsigned char unk_0x0[0xC];
    int mId;
    unsigned char unk_0x10[4];
    unsigned int mFrames;
    unsigned int mTotalFrames;
} StreamRequestView_t;

typedef struct StreamChannelView_t {
    unsigned char unk_0x0[0x14];
    unsigned short mRate;
    unsigned char unk_0x16[0x106];
    StreamRequestView_t *mpCurrent;
    unsigned char unk_0x120[4];
    int mQueued;
} StreamChannelView_t;

extern "C" int SNDAEMSI_playerresetoutputs(StreamPlayerState_t *p);

static __inline int _SNDAEMSI_streamround(float x)
{
    return (int)(!(x < 0.0f) ? x + 0.5f : x - 0.5f);
}

int SNDAEMSI_playerupdatestream(StreamPlayerState_t *p)
{
    SndAemsStream_t *s = 0;
    SndAemsStream_t *slot = &sndaems.mpStreams[p->mHandle & 0x7F];
    StreamChannelView_t *channel;
    StreamPlayerInput_t *input;
    int i;

    if (p->mHandle == slot->mHandle)
        s = slot;
    if (s != 0) {
        channel = (StreamChannelView_t *)SNDSTRMI_getstreamptr(s->mStream);
        if (!(s->mState == 1 && channel->mQueued == 0 && s->mpSample->mType == 1))
            goto update;
        if (s == sndaems.mpActiveStreams)
            sndaems.mpActiveStreams = s->mpNext;
        if (s->mpPrev != 0)
            s->mpPrev->mpNext = s->mpNext;
        if (s->mpNext != 0)
            s->mpNext->mpPrev = s->mpPrev;
        s->mpPrev = 0;
        s->mpNext = sndaems.mpFreeStreams;
        if (sndaems.mpFreeStreams != 0)
            sndaems.mpFreeStreams->mpPrev = s;
        sndaems.mpFreeStreams = s;
    }
    return SNDAEMSI_playerresetoutputs(p);

update:
    input = p->mInputs;
    for (i = 0; i < p->mNumInputs; i++) {
        if (s->mLast[input->mType] != input->mValue) {
            SNDAEMSstreaminputfn[input->mType](s->mStream, input->mValue);
            s->mLast[input->mType] = input->mValue;
        }
        input++;
    }
    if (p->mPlaying != 0) {
        if (s->mState == 1) {
            int rate = channel->mRate;
            StreamRequestView_t *request = channel->mpCurrent;

            if (rate != 0) {
                float msPerFrame = 1000.0f / (float)rate;

                if (request != 0) {
                    if (s->mRequestId == request->mId) {
                        s->mBase = request->mTotalFrames;
                        ((StreamPlayerTimes_t *)input)->mPosition =
                            _SNDAEMSI_streamround((float)request->mFrames * msPerFrame);
                    } else {
                        ((StreamPlayerTimes_t *)input)->mRemaining =
                            _SNDAEMSI_streamround((float)(request->mTotalFrames - request->mFrames) * msPerFrame);
                        ((StreamPlayerTimes_t *)input)->mPosition =
                            _SNDAEMSI_streamround((float)(s->mBase + request->mFrames) * msPerFrame);
                    }
                }
            }
        } else {
            ((StreamPlayerTimes_t *)input)->mRemaining = 0x7FFFFFFF;
            ((StreamPlayerTimes_t *)input)->mPosition = 0;
        }
    }
    return 1;
}
