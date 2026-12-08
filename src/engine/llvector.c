/* 2D and 3D vector operations for gameplay, collision and rendering. Computes lengths and distances,
   projects points onto segments, and scales, rotates, interpolates and transforms vectors. */

#include <math.h>

extern float MathInvSqrt(float x);
extern void MathSinCos(int angle, float *pFirst, float *pSecond);
extern void MathSinCosVec4(int *pAngles, float *pFirst, float *pSecond);
extern void MatStore(float m[4][4]);
extern double fabs(double x);

float Vec2Magnitude(float *p)
{
    return sqrtf(p[0] * p[0] + p[1] * p[1]);
}

float Vec3Magnitude(float *p)
{
    return sqrtf(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
}

float Vec2MagnitudeSqr(float *p)
{
    return p[0] * p[0] + p[1] * p[1];
}

float Vec3MagnitudeSqr(float *p)
{
    return p[0] * p[0] + p[1] * p[1] + p[2] * p[2];
}

float Vec2InvMagnitude(float *p)
{
    return MathInvSqrt(p[0] * p[0] + p[1] * p[1]);
}

float Vec3InvMagnitude(float *p)
{
    return MathInvSqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
}

void Vec2Normalize(float *pOut, float *p)
{
    float scale = Vec2InvMagnitude(p);

    pOut[0] = p[0] * scale;
    pOut[1] = p[1] * scale;
}

void Vec3Normalize(float *pOut, float *p)
{
    float scale = Vec3InvMagnitude(p);

    pOut[0] = p[0] * scale;
    pOut[1] = p[1] * scale;
    pOut[2] = p[2] * scale;
}

void Vec2Scale(float *pOut, float *p, float scale)
{
    pOut[0] = p[0] * scale;
    pOut[1] = p[1] * scale;
}

void Vec3Scale(float *pOut, float *p, float scale)
{
    pOut[0] = p[0] * scale;
    pOut[1] = p[1] * scale;
    pOut[2] = p[2] * scale;
}

void Vec2ScaleLength(float *pOut, float *p, float length)
{
    Vec2Scale(pOut, p, length / Vec2Magnitude(p));
}

void Vec3ScaleLength(float *pOut, float *p, float length)
{
    Vec3Scale(pOut, p, length / Vec3Magnitude(p));
}

void Vec2ScaleAcc(float *pOut, float *p, float scale)
{
    pOut[0] += p[0] * scale;
    pOut[1] += p[1] * scale;
}

void Vec3ScaleAcc(float *pOut, float *p, float scale)
{
    pOut[0] += p[0] * scale;
    pOut[1] += p[1] * scale;
    pOut[2] += p[2] * scale;
}

void Vec2Rotate(float *pOut, float *p, int angle)
{
    float s;
    float c;

    float x;
    float y;

    MathSinCos(angle, &s, &c);
    x = p[0];
    y = p[1];
    pOut[0] = c * x - s * y;
    pOut[1] = c * y + s * x;
}

void Vec3RotateXYZ(float *pOut, float *p, int a, int b, int c)
{
    float first[3];
    float second[3];
    int angles[3];
    float x0;
    float y0;
    float x1;
    float z1;

    angles[0] = a;
    angles[1] = b;
    angles[2] = c;
    MathSinCosVec4(angles, first, second);
    x0 = second[2] * p[0] - first[2] * p[1];
    y0 = first[2] * p[0] + second[2] * p[1];
    x1 = second[1] * x0 + first[1] * p[2];
    z1 = second[1] * p[2] - first[1] * x0;
    pOut[0] = x1;
    pOut[1] = second[0] * y0 - first[0] * z1;
    pOut[2] = first[0] * y0 + second[0] * z1;
}

void Vec3RotateZYX(float *pOut, float *p, int a, int b, int c)
{
    float first[3];
    float second[3];
    int angles[3];
    float y0;
    float z0;
    float x1;
    float z1;

    angles[0] = c;
    angles[1] = b;
    angles[2] = a;
    MathSinCosVec4(angles, first, second);
    y0 = second[0] * p[1] - first[0] * p[2];
    z0 = first[0] * p[1] + second[0] * p[2];
    x1 = second[1] * p[0] + first[1] * z0;
    z1 = second[1] * z0 - first[1] * p[0];
    pOut[0] = second[2] * x1 - first[2] * y0;
    pOut[1] = first[2] * x1 + second[2] * y0;
    pOut[2] = z1;
}

void Vec2FromAngle(float *pOut, int angle, float length)
{
    float first;
    float second;

    MathSinCos(angle, &first, &second);
    pOut[0] = second * length;
    pOut[1] = first * length;
}

int Vec2Equal(float *pA, float *pB, float eps)
{
    float dx = fabs(pA[0] - pB[0]);
    float dy = fabs(pA[1] - pB[1]);

    return dx < eps && dy < eps;
}

int Vec3Equal(float *pA, float *pB, float eps)
{
    float dx = fabs(pA[0] - pB[0]);
    float dy = fabs(pA[1] - pB[1]);
    float dz = fabs(pA[2] - pB[2]);

    return dx < eps && dy < eps && dz < eps;
}

void Vec2Add(float *pOut, float *pA, float *pB)
{
    pOut[0] = pA[0] + pB[0];
    pOut[1] = pA[1] + pB[1];
}

void Vec3Add(float *pOut, float *pA, float *pB)
{
    pOut[0] = pA[0] + pB[0];
    pOut[1] = pA[1] + pB[1];
    pOut[2] = pA[2] + pB[2];
}

void Vec2Sub(float *pOut, float *pA, float *pB)
{
    pOut[0] = pA[0] - pB[0];
    pOut[1] = pA[1] - pB[1];
}

void Vec3Sub(float *pOut, float *pA, float *pB)
{
    pOut[0] = pA[0] - pB[0];
    pOut[1] = pA[1] - pB[1];
    pOut[2] = pA[2] - pB[2];
}

float Vec2DotProduct(float *pA, float *pB)
{
    return pA[0] * pB[0] + pA[1] * pB[1];
}

float Vec3DotProduct(float *pA, float *pB)
{
    return pA[0] * pB[0] + pA[1] * pB[1] + pA[2] * pB[2];
}

/* Not called in this build; the linker discards it and keeps its 1.0 at 0x802B2074. */
float Vec2CosAngle(float *pA, float *pB)
{
    float len;
    float inv;

    len = sqrtf(pA[0] * pA[0] + pA[1] * pA[1]);
    len *= sqrtf(pB[0] * pB[0] + pB[1] * pB[1]);
    inv = 1.0f / len;
    return pA[0] * pB[0] * inv + pA[1] * pB[1] * inv;
}

float Vec3CosAngle(float *pA, float *pB)
{
    float len;
    float inv;

    len = sqrtf(pA[0] * pA[0] + pA[1] * pA[1] + pA[2] * pA[2]);
    len *= sqrtf(pB[0] * pB[0] + pB[1] * pB[1] + pB[2] * pB[2]);
    inv = 1.0f / len;
    return pA[0] * pB[0] * inv + pA[1] * pB[1] * inv + pA[2] * pB[2] * inv;
}

/* Not called in this build; the linker discards it and keeps its 1.0 at 0x802B207C. */
float Vec4CosAngle(float *pA, float *pB)
{
    float len;
    float inv;

    len = sqrtf(pA[0] * pA[0] + pA[1] * pA[1] + pA[2] * pA[2] + pA[3] * pA[3]);
    len *= sqrtf(pB[0] * pB[0] + pB[1] * pB[1] + pB[2] * pB[2] + pB[3] * pB[3]);
    inv = 1.0f / len;
    return pA[0] * pB[0] * inv + pA[1] * pB[1] * inv + pA[2] * pB[2] * inv + pA[3] * pB[3] * inv;
}

void Vec3CrossProduct(float *pOut, float *pA, float *pB)
{
    float x = pA[1] * pB[2] - pA[2] * pB[1];
    float y = pA[2] * pB[0] - pA[0] * pB[2];
    float z = pA[0] * pB[1] - pA[1] * pB[0];

    pOut[0] = x;
    pOut[1] = y;
    pOut[2] = z;
}

float Vec2Distance(float *pA, float *pB)
{
    float d[2];

    Vec2Sub(d, pA, pB);
    return Vec2Magnitude(d);
}

float Vec3Distance(float *pA, float *pB)
{
    float d[3];

    Vec3Sub(d, pA, pB);
    return Vec3Magnitude(d);
}

float Vec2DistanceSqr(float *pA, float *pB)
{
    float d[2];

    Vec2Sub(d, pA, pB);
    return Vec2MagnitudeSqr(d);
}

float Vec3DistanceSqr(float *pA, float *pB)
{
    float d[3];

    Vec3Sub(d, pA, pB);
    return Vec3MagnitudeSqr(d);
}

void Vec2Lerp(float *pOut, float *pA, float *pB, float t)
{
    float x = pB[0];
    float y = pB[1];

    pOut[0] = (pA[0] - x) * t + x;
    pOut[1] = (pA[1] - y) * t + y;
}

void Vec3Lerp(float *pOut, float *pA, float *pB, float t)
{
    float x = pB[0];
    float y = pB[1];
    float z = pB[2];

    pOut[0] = (pA[0] - x) * t + x;
    pOut[1] = (pA[1] - y) * t + y;
    pOut[2] = (pA[2] - z) * t + z;
}

/* Not called in this build (nor are the next two); the linker discards it and keeps pi, 2pi, -pi at
   0x802B2080. Per component, the angle in pA or pB is moved by a full turn so that the two are at
   most pi apart, then the pair is interpolated as in Vec3Lerp. */
void Vec3LerpAngle(float *pOut, float *pA, float *pB, float t)
{
    float a;
    float b;

    a = pA[0];
    b = pB[0];
    if (a - b > 3.1415927f) {
        b += 6.2831855f;
    } else if (a - b < -3.1415927f) {
        a += 6.2831855f;
    }
    pOut[0] = (a - b) * t + b;

    a = pA[1];
    b = pB[1];
    if (a - b > 3.1415927f) {
        b += 6.2831855f;
    } else if (a - b < -3.1415927f) {
        a += 6.2831855f;
    }
    pOut[1] = (a - b) * t + b;

    a = pA[2];
    b = pB[2];
    if (a - b > 3.1415927f) {
        b += 6.2831855f;
    } else if (a - b < -3.1415927f) {
        a += 6.2831855f;
    }
    pOut[2] = (a - b) * t + b;
}

/* Vertex of the parabola y = ax^2 + bx + c through three 2D points (pool 0.0, 0.5 at 0x802B208C).
   Returns 1 when two points share an x, 3 when all three share a y (pOut is p0), 2 when the points
   are collinear, otherwise 0 with the vertex in pOut. */
int Vec2ParabolaVertex(float *p0, float *p1, float *p2, float *pOut)
{
    float d;
    float x;

    pOut[0] = 0.0f;
    pOut[1] = 0.0f;
    if (p0[0] == p1[0] || p1[0] == p2[0] || p2[0] == p0[0]) {
        return 1;
    }
    if (p0[1] == p1[1] && p1[1] == p2[1] && p2[1] == p0[1]) {
        pOut[0] = p0[0];
        pOut[1] = p0[1];
        return 3;
    }
    d = (p1[0] - p2[0]) * p0[1] - (p0[0] - p2[0]) * p1[1] + (p0[0] - p1[0]) * p2[1];
    if (d == 0.0f) {
        return 2;
    }
    x = ((p1[1] - p0[1]) * p2[0] * p2[0] + (p0[1] - p2[1]) * p1[0] * p1[0] + (p2[1] - p1[1]) * p0[0] * p0[0]) / d
        * 0.5f;
    pOut[0] = x;
    pOut[1] = ((x - p2[0]) * (x - p1[0]) * (p1[0] - p2[0]) * p0[1]
               - (x - p0[0]) * (x - p2[0]) * (p0[0] - p2[0]) * p1[1]
               + (x - p0[0]) * (x - p1[0]) * (p0[0] - p1[0]) * p2[1])
              / ((p0[0] - p1[0]) * (p0[0] - p2[0]) * (p1[0] - p2[0]));
    return 0;
}

/* Lowest point over [min x, max x] of the parabola through three 2D points: the lowest of the three,
   or the vertex when it lies strictly inside the x range and below it (pool 0.0 at 0x802B2094).
   Returns 1 when two points share an x, otherwise 0. */
int Vec2ParabolaMinimum(float *p0, float *p1, float *p2, float *pX, float *pY)
{
    float aVertex[2];
    float minX;
    float maxX;

    *pX = 0.0f;
    *pY = 0.0f;
    if (p0[0] == p1[0] || p1[0] == p2[0] || p2[0] == p0[0]) {
        return 1;
    }
    minX = p0[0];
    if (p1[0] < minX) {
        minX = p1[0];
    }
    if (p2[0] < minX) {
        minX = p2[0];
    }
    maxX = p0[0];
    if (p1[0] > maxX) {
        maxX = p1[0];
    }
    if (p2[0] > maxX) {
        maxX = p2[0];
    }
    if (p0[1] <= p1[1] && p0[1] <= p2[1]) {
        *pX = p0[0];
        *pY = p0[1];
    } else if (p1[1] <= p0[1] && p1[1] <= p2[1]) {
        *pX = p1[0];
        *pY = p1[1];
    } else if (p2[1] <= p0[1] && p2[1] <= p1[1]) {
        *pX = p2[0];
        *pY = p2[1];
    }
    if (Vec2ParabolaVertex(p0, p1, p2, aVertex) != 2 && aVertex[1] < *pY && minX < aVertex[0] && aVertex[0] < maxX) {
        *pX = aVertex[0];
        *pY = aVertex[1];
    }
    return 0;
}

void Vec3ClosestPointOnSegment(float *pA, float *pB, float *pP, float *pOut, float *pDistSq, float *pT)
{
    float dx;
    float dy;
    float dz;
    float ex;
    float ey;
    float ez;

    if (pA[0] == pB[0] && pA[1] == pB[1] && pA[2] == pB[2]) {
        *pT = 0.0f;
        pOut[0] = pA[0];
        pOut[1] = pA[1];
        pOut[2] = pA[2];
    } else {
        ex = pA[0] - pB[0];
        ey = pA[1] - pB[1];
        ez = pA[2] - pB[2];
        *pT = ((pA[0] - pP[0]) * ex + (pA[1] - pP[1]) * ey + (pA[2] - pP[2]) * ez) / (ex * ex + ey * ey + ez * ez);
        if (*pT < 0.0f) {
            *pT = 0.0f;
            pOut[0] = pA[0];
            pOut[1] = pA[1];
            pOut[2] = pA[2];
        } else if (*pT > 1.0f) {
            *pT = 1.0f;
            pOut[0] = pB[0];
            pOut[1] = pB[1];
            pOut[2] = pB[2];
        } else {
            pOut[0] = pA[0] + *pT * (pB[0] - pA[0]);
            pOut[1] = pA[1] + *pT * (pB[1] - pA[1]);
            pOut[2] = pA[2] + *pT * (pB[2] - pA[2]);
        }
    }
    dx = pOut[0] - pP[0];
    dy = pOut[1] - pP[1];
    dz = pOut[2] - pP[2];
    *pDistSq = dx * dx + dy * dy + dz * dz;
}

float Vec3DistanceSqrToSegment(float *pA, float *pB, float *pP)
{
    float aPoint[3];
    float ex;
    float ey;
    float ez;
    float t;
    float dx;
    float dy;
    float dz;

    if (pA[0] == pB[0] && pA[1] == pB[1] && pA[2] == pB[2]) {
        aPoint[0] = pA[0];
        aPoint[1] = pA[1];
        aPoint[2] = pA[2];
    } else {
        float lengthSquared;

        ex = pA[0] - pB[0];
        ey = pA[1] - pB[1];
        ez = pA[2] - pB[2];
        lengthSquared = ex * ex + ey * ey + ez * ez;
        t = ((pA[0] - pP[0]) * ex + (pA[1] - pP[1]) * ey + (pA[2] - pP[2]) * ez) / lengthSquared;
        if (t > 1.0f) {
            t = 1.0f;
        }
        if (t < 0.0f) {
            t = 0.0f;
        }
        aPoint[0] = pA[0] + t * (pB[0] - pA[0]);
        aPoint[1] = pA[1] + t * (pB[1] - pA[1]);
        aPoint[2] = pA[2] + t * (pB[2] - pA[2]);
    }
    dx = aPoint[0] - pP[0];
    dy = aPoint[1] - pP[1];
    dz = aPoint[2] - pP[2];
    return dx * dx + dy * dy + dz * dz;
}

/* Not called in this build (nor is the next one); the linker discards it and keeps 1.0, 0.0 at
   0x802B20A8. Squared distances of three points to one segment, sharing the segment's reciprocal
   squared length. */
void Vec3DistanceSqrToSegment3(float *pA, float *pB, float *pP0, float *pP1, float *pP2, float *pDistSq0,
                               float *pDistSq1, float *pDistSq2)
{
    float aPoint0[3];
    float aPoint1[3];
    float aPoint2[3];
    float ex;
    float ey;
    float ez;
    float inv;
    float t0;
    float t1;
    float t2;
    float dx;
    float dy;
    float dz;

    if (pA[0] == pB[0] && pA[1] == pB[1] && pA[2] == pB[2]) {
        aPoint0[0] = aPoint1[0] = aPoint2[0] = pA[0];
        aPoint0[1] = aPoint1[1] = aPoint2[1] = pA[1];
        aPoint0[2] = aPoint1[2] = aPoint2[2] = pA[2];
    } else {
        ex = pA[0] - pB[0];
        ey = pA[1] - pB[1];
        ez = pA[2] - pB[2];
        inv = 1.0f / (ex * ex + ey * ey + ez * ez);
        t0 = ((pA[0] - pP0[0]) * ex + (pA[1] - pP0[1]) * ey + (pA[2] - pP0[2]) * ez) * inv;
        t1 = ((pA[0] - pP1[0]) * ex + (pA[1] - pP1[1]) * ey + (pA[2] - pP1[2]) * ez) * inv;
        t2 = ((pA[0] - pP2[0]) * ex + (pA[1] - pP2[1]) * ey + (pA[2] - pP2[2]) * ez) * inv;
        if (t0 >= 1.0f) {
            t0 = 1.0f;
        } else if (t0 <= 0.0f) {
            t0 = 0.0f;
        }
        if (t1 >= 1.0f) {
            t1 = 1.0f;
        } else if (t1 <= 0.0f) {
            t1 = 0.0f;
        }
        if (t2 >= 1.0f) {
            t2 = 1.0f;
        } else if (t2 <= 0.0f) {
            t2 = 0.0f;
        }
        dx = pB[0] - pA[0];
        dy = pB[1] - pA[1];
        dz = pB[2] - pA[2];
        aPoint0[0] = dx * t0 + pA[0];
        aPoint0[1] = dy * t0 + pA[1];
        aPoint0[2] = dz * t0 + pA[2];
        aPoint1[0] = dx * t1 + pA[0];
        aPoint1[1] = dy * t1 + pA[1];
        aPoint1[2] = dz * t1 + pA[2];
        aPoint2[0] = dx * t2 + pA[0];
        aPoint2[1] = dy * t2 + pA[1];
        aPoint2[2] = dz * t2 + pA[2];
    }
    dx = aPoint0[0] - pP0[0];
    dy = aPoint0[1] - pP0[1];
    dz = aPoint0[2] - pP0[2];
    *pDistSq0 = dx * dx + dy * dy + dz * dz;
    dx = aPoint1[0] - pP1[0];
    dy = aPoint1[1] - pP1[1];
    dz = aPoint1[2] - pP1[2];
    *pDistSq1 = dx * dx + dy * dy + dz * dz;
    dx = aPoint2[0] - pP2[0];
    dy = aPoint2[1] - pP2[1];
    dz = aPoint2[2] - pP2[2];
    *pDistSq2 = dx * dx + dy * dy + dz * dz;
}

/* Approximate squared distance between segments AB and CD (pool 0.5, 0.0, 1.0 at 0x802B20B0): the
   points of CD closest to A and to B, and their midpoint, give three squared distances to AB at
   0, 0.5 and 1; the lowest point of the parabola through them is the result. */
float Vec3SegmentDistanceSqr(float *pA, float *pB, float *pC, float *pD)
{
    float aStart[3];
    float aEnd[3];
    float aMid[3];
    float distSqStart;
    float distSqEnd;
    float tStart;
    float tEnd;
    float aP0[2];
    float aP1[2];
    float aP2[2];
    float x;
    float y;

    Vec3ClosestPointOnSegment(pC, pD, pA, aStart, &distSqStart, &tStart);
    Vec3ClosestPointOnSegment(pC, pD, pB, aEnd, &distSqEnd, &tEnd);
    if (tStart == tEnd) {
        return Vec3DistanceSqrToSegment(pA, pB, aStart);
    }
    aMid[0] = (aEnd[0] + aStart[0]) * 0.5f;
    aMid[1] = (aEnd[1] + aStart[1]) * 0.5f;
    aMid[2] = (aEnd[2] + aStart[2]) * 0.5f;
    aP0[1] = Vec3DistanceSqrToSegment(pA, pB, aStart);
    aP1[1] = Vec3DistanceSqrToSegment(pA, pB, aMid);
    aP2[1] = Vec3DistanceSqrToSegment(pA, pB, aEnd);
    aP0[0] = 0.0f;
    aP1[0] = 0.5f;
    aP2[0] = 1.0f;
    Vec2ParabolaMinimum(aP0, aP1, aP2, &x, &y);
    return y;
}

void Vec3Mat33Mul(float *pOut, float *p)
{
    float m[4][4];
    float x;
    float y;
    float z;

    MatStore(m);
    x = p[0];
    y = p[1];
    z = p[2];
    pOut[0] = m[0][0] * x + m[0][1] * y + m[0][2] * z;
    pOut[1] = m[1][0] * x + m[1][1] * y + m[1][2] * z;
    pOut[2] = m[2][0] * x + m[2][1] * y + m[2][2] * z;
}

void Vec3Mat34Mul(float *pOut, float *p)
{
    float m[4][4];
    float x;
    float y;
    float z;

    MatStore(m);
    x = p[0];
    y = p[1];
    z = p[2];
    pOut[0] = m[0][0] * x + m[0][1] * y + m[0][2] * z + m[0][3];
    pOut[1] = m[1][0] * x + m[1][1] * y + m[1][2] * z + m[1][3];
    pOut[2] = m[2][0] * x + m[2][1] * y + m[2][2] * z + m[2][3];
}

void Vec3Mat44Mul(float *pOut, float *pV)
{
    float m[4][4];
    float x;
    float y;
    float z;

    MatStore(m);
    x = pV[0];
    y = pV[1];
    z = pV[2];
    pOut[0] = m[0][0] * x + m[0][1] * y + m[0][2] * z + m[0][3];
    pOut[1] = m[1][0] * x + m[1][1] * y + m[1][2] * z + m[1][3];
    pOut[2] = m[2][0] * x + m[2][1] * y + m[2][2] * z + m[2][3];
    pOut[3] = m[3][0] * x + m[3][1] * y + m[3][2] * z + 1.0f;
}

void Vec4Mat44Mul(float *pOut, float *p)
{
    float m[4][4];
    float x;
    float y;
    float z;
    float w;

    MatStore(m);
    x = p[0];
    y = p[1];
    z = p[2];
    w = p[3];
    pOut[0] = m[0][0] * x + m[0][1] * y + m[0][2] * z + m[0][3] * w;
    pOut[1] = m[1][0] * x + m[1][1] * y + m[1][2] * z + m[1][3] * w;
    pOut[2] = m[2][0] * x + m[2][1] * y + m[2][2] * z + m[2][3] * w;
    pOut[3] = m[3][0] * x + m[3][1] * y + m[3][2] * z + m[3][3] * w;
}

/* Not called in this build; the linker discards it and keeps its 1.0 at 0x802B20C0. Vec3Mat44Mul over
   an array of count three-component inputs, writing four components per input. */
void Vec3Mat44MulArray(float *pOut, float *p, int count)
{
    float m[4][4];
    float x;
    float y;
    float z;
    int i;

    MatStore(m);
    for (i = 0; i < count; i++) {
        x = p[0];
        y = p[1];
        z = p[2];
        pOut[0] = m[0][0] * x + m[0][1] * y + m[0][2] * z + m[0][3];
        pOut[1] = m[1][0] * x + m[1][1] * y + m[1][2] * z + m[1][3];
        pOut[2] = m[2][0] * x + m[2][1] * y + m[2][2] * z + m[2][3];
        pOut[3] = m[3][0] * x + m[3][1] * y + m[3][2] * z + 1.0f;
        p += 3;
        pOut += 4;
    }
}
