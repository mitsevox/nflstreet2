/* Game Boy Advance fan link service: wakes the link service when the link is active. */

#include <dolphin/os.h>

/* Only GBAFanServiceLink is in this executable. The other file statics are the state of
   the service functions the linker did not keep; no retained code reads them. */
static int _GBAFan_iState = 0;
static int _GBAFanButtons = 0;
static char _GBAFanEvent = 0;
static OSCond _GBAFan_ServiceCond;
static unsigned int _GBAFan_uDevice;
static int _GBAFan_iGFLinkState;
static unsigned char _GBAFan_uPct;

void GBAFanServiceLink(void)
{
    if (_GBAFan_iState != 0)
        OSSignalCond(&_GBAFan_ServiceCond);
}
