/* Evaluate the reduced-angle cosine kernel with a low-part correction. */
/* kf_cos.c -- float version of k_cos.c
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 */

/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

#include "engine/kernel_cosf.h"

typedef union FloatCosineBits_t {
    float value;
    int word;
} FloatCosineBits_t;

#define GET_FLOAT_WORD(i, d) do { FloatCosineBits_t bits; bits.value = (d); (i) = bits.word; } while (0)
#define SET_FLOAT_WORD(d, i) do { FloatCosineBits_t bits; bits.word = (i); (d) = bits.value; } while (0)

static const float
one =  1.0000000000e+00, /* 0x3f800000 */
C1  =  4.1666667908e-02, /* 0x3d2aaaab */
C2  = -1.3888889225e-03, /* 0xbab60b61 */
C3  =  2.4801587642e-05, /* 0x37d00d01 */
C4  = -2.7557314297e-07, /* 0xb493f27c */
C5  =  2.0875723372e-09, /* 0x310f74f6 */
C6  = -1.1359647598e-11; /* 0xad47d74e */

/* Keep the subtraction from one accurate by selecting an intermediate offset. */
float __kernel_cosf(float x, float y)
{
    float a, hz, z, r, qx;
    int ix;
    GET_FLOAT_WORD(ix, x);
    ix &= 0x7fffffff;
    if (ix < 0x32000000) {
        if ((int)x == 0) return one;
    }
    z = x*x;
    r = z*(C1+z*(C2+z*(C3+z*(C4+z*(C5+z*C6)))));
    if (ix < 0x3e99999a)
        return one - (z*(float)0.5 - (z*r - x*y));
    else {
        if (ix > 0x3f480000) {
            qx = (float)0.28125;
        } else {
            SET_FLOAT_WORD(qx, ix-0x01000000);
        }
        hz = z*(float)0.5-qx;
        a = one-qx;
        return a - (hz - (z*r-x*y));
    }
}
