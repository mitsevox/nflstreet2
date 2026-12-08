/* AEMS timer update (saemstimupdt.c): the sound library's timer callback for the AEMS module
   player. While the module state is locked it only counts the missed tick; otherwise it calls
   every client on the module's timer list with its context. */

#include "engine/sndaems_state.h"

extern "C" {

void SNDAEMSI_timerupdate(void *unused)
{
    SndAemsState_t *state = &sndaems;
    SndAemsTimerClient_t *client;

    if (state->mLocked != 0) {
        state->mMissedTicks++;
        return;
    }
    client = state->mpTimerClients;
    if (client != 0) {
        /* Hand-written client loop: next (+0) in r0, callback (+8) to LR, context (+12) in r3;
           LR is kept in r22 and r31 in r21 across the call, the next pointer in r20.
           The clobbers are what the loop writes and the EABI volatile registers the
           callee may change; r9 is the operand, which the loop reloads after the call,
           and LR is not listed because the loop restores it itself. */
        asm volatile("1:\n"
                     "\tlwz 0,0(%0)\n"
                     "\tlwz 3,8(%0)\n"
                     "\tmflr 22\n"
                     "\tmtlr 3\n"
                     "\tlwz 3,12(%0)\n"
                     "\tmr 20,0\n"
                     "\tmr 21,31\n"
                     "\tblrl\n"
                     "\tmr 31,21\n"
                     "\tmr 0,20\n"
                     "\tmtlr 22\n"
                     "\tmr. %0,0\n"
                     "\tbne 1b"
                     : "+b"(client)
                     :
                     : "r0", "r3", "r4", "r5", "r6", "r7", "r8", "r10", "r11", "r12",
                       "r20", "r21", "r22", "cr0", "cr1", "cr5", "cr6", "cr7", "ctr",
                       "fr0", "fr1", "fr2", "fr3", "fr4", "fr5", "fr6", "fr7",
                       "fr8", "fr9", "fr10", "fr11", "fr12", "fr13", "memory");
    }
}

}
