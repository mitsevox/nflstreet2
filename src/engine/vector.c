/* Vector library front end: the module init/shutdown guard and the angle between two 3D vectors. */

#include "engine/SysSetLastErrorFunc.h"

extern int MathArcCos(float x);
float Vec3InvMagnitude(float *p);
float Vec3DotProduct(float *pA, float *pB);

static unsigned char _Vec_ModuleActive = 0;

int VecInit(void)
{
    int err = 0;

    if (_Vec_ModuleActive == 0) {
        _Vec_ModuleActive = 1;
    } else {
        err = 0x60001;
    }
    SysSetLastErrorFunc(err);
    return err;
}

int VecShutdown(void)
{
    int err = 0;

    if (_Vec_ModuleActive) {
        _Vec_ModuleActive = 0;
    } else {
        err = 0x60002;
    }
    SysSetLastErrorFunc(err);
    return err;
}

int Vec3GetAngle(float *pA, float *pB)
{
    return MathArcCos(Vec3DotProduct(pA, pB) * Vec3InvMagnitude(pA) * Vec3InvMagnitude(pB));
}

/* Not called in this build; the linker discards it and keeps its pool pi, 2pi, -pi at 0x802B2068.
   Brings each of three angles in radians back into [-pi, pi] by one full turn. */
void Vec3WrapAngles(float *p)
{
    if (p[0] > 3.1415927f) {
        p[0] -= 6.2831855f;
    } else if (p[0] < -3.1415927f) {
        p[0] += 6.2831855f;
    }
    if (p[1] > 3.1415927f) {
        p[1] -= 6.2831855f;
    } else if (p[1] < -3.1415927f) {
        p[1] += 6.2831855f;
    }
    if (p[2] > 3.1415927f) {
        p[2] -= 6.2831855f;
    } else if (p[2] < -3.1415927f) {
        p[2] += 6.2831855f;
    }
}
