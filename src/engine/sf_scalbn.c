/* Scale a binary32 value by an integral power of two, including subnormal results. */
/* Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com. */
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

#include "engine/scalbnf.h"

typedef union FloatScaleBits_t {
    float value;
    int word;
} FloatScaleBits_t;

#define GET_FLOAT_WORD(i, d) do { FloatScaleBits_t bits; bits.value = (d); (i) = bits.word; } while (0)
#define SET_FLOAT_WORD(d, i) do { FloatScaleBits_t bits; bits.word = (i); (d) = bits.value; } while (0)

static const float
two25   =  3.355443200e+07,	/* 0x4c000000 */
twom25  =  2.9802322388e-08,	/* 0x33000000 */
huge   = 1.0e+30,
tiny   = 1.0e-30;

/* Normalize subnormals before changing the exponent, then round on rescaling. */
float scalbnf(float x, int n)
{
	int k,ix;
	GET_FLOAT_WORD(ix,x);
        k = (ix&0x7f800000)>>23;		/* extract exponent */
        if (k==0) {				/* 0 or subnormal x */
            if ((ix&0x7fffffff)==0) return x; /* +-0 */
	    x *= two25;
	    GET_FLOAT_WORD(ix,x);
	    k = ((ix&0x7f800000)>>23) - 25;
            if (n< -50000) return tiny*x; 	/*underflow*/
	    }
        if (k==0xff) return x+x;		/* NaN or Inf */
        k = k+n;
        if (k >  0xfe) return copysignf(huge,x)*huge; /* overflow  */
        if (k > 0) 				/* normal result */
	    {SET_FLOAT_WORD(x,(ix&0x807fffff)|(k<<23)); return x;}
        if (k <= -25)
            if (n > 50000) 	/* in case integer overflow in n+k */
		return copysignf(huge,x)*huge;	/*overflow*/
	    else return copysignf(tiny,x)*tiny;	/*underflow*/
        k += 25;				/* subnormal result */
	SET_FLOAT_WORD(x,(ix&0x807fffff)|(k<<23));
        return x*twom25;
}
