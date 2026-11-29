#ifndef GAME_DBFILTERCOLUMN_H
#define GAME_DBFILTERCOLUMN_H

#include "game/DbCursor.h"

/* Filter comparing a table/column operand (kind) with an integer (valueKind): the operator
   word 0x10003 is stored first, then the 64-bit key is formed from the table and column tags
   (table in the high word). Kept out of DbCursor.h, whose inline functions renumber compiler
   guard symbols of the files that include it. */
static inline void DbFilterSetColumn(DbFilter *pFilter, int kind, unsigned int table, unsigned int column,
                                     int valueKind, int value)
{
    pFilter->mUnknown32 = 0x10003;
    pFilter->mUnknown0.mKind = kind;
    pFilter->mUnknown0.mValue.mLong = ((long long)table << 32) | column;
    pFilter->mUnknown16.mKind = valueKind;
    pFilter->mUnknown16.mValue.mInt = value;
}

#endif
