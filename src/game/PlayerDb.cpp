/* Player database: everything the game reads and writes in the PLAY table of the STAT
   database and its side tables. Finds free player ids and creates player records, opens the
   player cursors the roster screens walk (by team or other columns, sorted by name or
   position, and the three position-group fastcursors of the team pick screen) and copies a
   team's player rows between the game and profile databases; reads and writes the columns of
   a player row (ids, team, names, appearance, height and weight, ratings, gear, hair and gear
   colours, face features, the per-side pick flags) and builds the short, full and letters-only
   forms of a player's name; sums the rating bonuses of the gear a player wears; counts the
   player pools and the unlockable players; and generates new players by drawing random names,
   a face and attributes and inserting the record. */

#include "game/DbCursor.h"
#include "game/PlayerCursor.h"
#include "game/PlayerCreateRecord.h"
#include "game/DbQuery.h"
#include "game/DbSortKey.h"
#include "game/DbFilterColumn.h"
#include "game/TDbCompilePerformOp.h"

/* The file's data, in the order the target holds it: .data, then .sdata, then .bss. */
extern "C" {
static int _PlayerCreateDb_aGearColorColumns[18] = {
    0x31434850, 0x32434850, 0x31574550, 0x32574550,
    0x31525350, 0x32525350, 0x33525350, 0x314E5050,
    0x324E5050, 0x334E5050, 0x31415550, 0x31424550,
    0x314E4850, 0x31525750, 0x31435350, 0x32435350,
    0x31485350, 0x32485350
};
}

static int _PlayerGear_aColumnTags[14] = {
    0x54414850, 0x52574550, 0x41505350, 0x52415550,
    0x57424550, 0x54525750, 0x444E4850, 0x44485250,
    0x434F5350, 0x4F485350, 0x54525350, 0x544E5050,
    0x54434A50, 0x44454D50
};

extern "C" {
static int _PlayerQuery_aCopyColumns[22] = {
    0x4C554C50, 0x4C574C50, 0x44425450, 0x44465450,
    0x524F4850, 0x54414850, 0x52574550, 0x41505350,
    0x52415550, 0x57424550, 0x54525750, 0x444E4850,
    0x44485250, 0x434F5350, 0x4F485350, 0x54525350,
    0x544E5050, 0x43444850, 0x54434A50, 0x44454D50,
    0x4D545350, 0x4D544850
};

static int _PlayerDb_aRatingColumns[10] = {
    0x49474150, 0x4D554A50, 0x4B544250, 0x48544350, 0x44505350,
    0x4B415450, 0x53535050, 0x4B4C4250, 0x564F4350, 0x54464450,
};

static DbSortKey _PlayerQuery_aNameSortKeys[4] = {
    {0x59414C50, 0x414E4C50, 0, 0},
    {0x59414C50, 0x414E4650, 0, 0},
    {0x59414C50, 0x44494750, 0, 0},
    {-1, -1, 3, 0}
};

static DbSortKey _PlayerQuery_aPositionSortKeys[5] = {
    {0x59414C50, 0x4F504250, 0, 0},
    {0x59414C50, 0x414E4C50, 0, 0},
    {0x59414C50, 0x414E4650, 0, 0},
    {0x59414C50, 0x44494750, 0, 0},
    {-1, -1, 3, 0}
};

static int _PlayerDb_aSgtColumns[4] = { 0x31544753, 0x32544753, 0x33544753, 0x34544753 };

static int _PlayerCreateDb_aRecordGroups[14] = {
    0, 1, 2, 2, 3, 3, 3, 4, 4, 5, 5, 6, 6, 6
};

static DbColumnValue _PlayerGearRatings_aBonusColumns[11] = {
    { 0, 0x50495247, 0x4C474147, 0 },
    { 0, 0x50495247, 0x504D4A47, 0 },
    { 0, 0x50495247, 0x4B544247, 0 },
    { 0, 0x50495247, 0x43544347, 0 },
    { 0, 0x50495247, 0x44505347, 0 },
    { 0, 0x50495247, 0x4B435447, 0 },
    { 0, 0x50495247, 0x53535047, 0 },
    { 0, 0x50495247, 0x4B4C4247, 0 },
    { 0, 0x50495247, 0x564F4347, 0 },
    { 0, 0x50495247, 0x43544447, 0 },
    { 0, -1, -1, 0 },
};

static int _PlayerCreateDb_aUnlockPlayerIds[12] = {
    0x18A, 0x18B, 0x18C, 0x18D, 0x18E, 0x18F, 0x190, 0x192,
    0x193, 0x194, 0x191, 0x7FFF
};
}

static int _PlayerDb_aHairColorColumns[2] = { 0x31414850, 0x43484650 };

extern "C" {
static unsigned char _PlayerCreateDb_bNamesOpen = 0;
static int _PlayerCreateDb_iFirstNameCount = 0;
static int _PlayerCreateDb_iLastNameCount = 0;
}

extern "C" {
static DbCursor _PlayerCreateDb_sGearColorCursor;
QueryCursor _PlayerQuery_sTeamsCursor;
QueryCursor _PlayerQuery_sTeam34Cursor;
QueryCursor _PlayerQuery_sPrtyCursor;
static QueryCursor _PlayerCreateDb_sFirstNameCursor;
static QueryCursor _PlayerCreateDb_sLastNameCursor;
}
#include "game/QueryStatus.h"

/* Release expansion of this file's query-status check: the condition is still evaluated, the report is
   compiled out. */
#define QUERY_ASSERT(c) if (!(c)) {}

extern "C" {


int TDbTblDefaultDbGet(void);
int _TDbQrySelect(int, DbTableRef *, DbExpression *, void *, int *, DbQueryResult *);
int TDbQryDestroy(int);
int DbFileTblLoad(int, int);
int DbFileTblDestroy(int, int);
int DbUserGetId(int);
int DbUserGetDb(int);
void PlayerRecordSetDefaults(PlayerCreateRecord_t *);
void PlayerRecordRandomName(PlayerCreateRecord_t *);
void PlayerRecordRandomFace(PlayerCreateRecord_t *);
void PlayerRecordRandomAttributes(PlayerCreateRecord_t *);
void PlayerRecordFixup(PlayerCreateRecord_t *);
void PlayerRecordInsert(int, PlayerCreateRecord_t *, int, int);
void SndgMusicPumpFrame(int);
}


extern "C" int PlayerRecordFindFreeIds(int db, int table, int *out, unsigned short *count, int start)
{
    int result = 0;
    QueryCursor cursor;
    cursor.mUnknown0 = 0;
    cursor.mUnknown4 = 0;
    cursor.mUnknown8 = -1;
    cursor.mUnknown12 = 0;
    int row;
    if (start < 0)
        result = TDbCompilePerformOp(0, "use \x8c declare \x8a fastcursor for select 'DIGP' into \x82 from \x8c order by 'DIGP' asc\n", db, &cursor, &row, table);
    else
        result = TDbCompilePerformOp(0, "use \x8c declare \x8a fastcursor for select 'DIGP' into \x82 from \x8c where 'DIGP' >= \x82 order by 'DIGP' asc\n", db, &cursor, &row, table, start);
    // FAKEMATCH: compiled-out debug check of the declare status (stripped debug code, 2026-11-20 ruling); its compare
    // survives at 0x8007FAD0, ahead of the four initialisations, and gcse PRE reuses it for the loop-entry test
    QUERY_ASSERT(QUERY_STATUS_ACCEPTED(result));
    int previous = start;
    int high = 0x7FFF;
    int next = -1;
    unsigned short filled = 0;
    while (result == 0 && filled < *count) {
        result = TDbCompilePerformOp(0, "fetch from \x8a\n", &cursor);
        // FAKEMATCH: the same compiled-out check of the fetch status; it gives the failed fetch its own block, which puts
        // the reused compare in cr7 (cmpwi cr7,r28,0 at 0x8007FAD0) as in the target
        QUERY_ASSERT(QUERY_STATUS_ACCEPTED(result));
        if (result == 0) {
            if (row > previous + 1) {
                next = previous + 1;
                for (;;) {
                    if (result != 0 || next >= row || filled >= *count || next > 0x7F14) goto gap_done;
                    out[filled] = next;
                    filled++;
                    next++;
                }
            gap_done:;
            }
            if (next > row) high = next; else high = row;
            previous = row;
        }
    }
    int valid = 0;
    if (result == 0 || result == 23 || result == 21 || result == 20) valid = 1;
    if (valid == 1) {
        if (cursor.mUnknown0 != 0) result = TDbSQLDestroyCursor(&cursor);
        else result = 0;
    } else if (cursor.mUnknown0 != 0) TDbSQLDestroyCursor(&cursor);
    if (result == 0 && filled < *count) {
        if (high == 0x7FFF) next = 0; else next = high + 1;
        for (;;) {
            if (filled >= *count || next > 0x7F14) goto fill_done;
            out[filled] = next;
            filled++;
            next++;
        }
    fill_done:;
    }
    *count = filled;
    return result;
}

extern "C" int PlayerRecordCreate(int source, int value, int reset, int start)
{
    char first[16], last[16], other[16];
    PlayerCreateRecord_t record;
    first[0] = 0;
    last[0] = 0;
    PlayerRecordSetDefaults(&record);
    record.mUnknown04 = first;
    record.mUnknown08 = last;
    record.mUnknown0C = other;
    unsigned short count = 1;
    PlayerRecordFindFreeIds(0x54415453, 0x59414C50, &record.mUnknown00, &count, start);
    record.mUnknown10 = value;
    record.mUnknown14 = value;
    PlayerRecordRandomName(&record);
    SndgMusicPumpFrame(0);
    PlayerRecordRandomFace(&record);
    SndgMusicPumpFrame(0);
    PlayerRecordRandomAttributes(&record);
    SndgMusicPumpFrame(0);
    PlayerRecordFixup(&record);
    SndgMusicPumpFrame(0);
    if (reset) {
        // FAKEMATCH: store order; mUnknown18 is cleared last (the first scheduling pass then puts it fourth, as in the target)
        record.mUnknown10C = 0x41;
        record.mUnknown118 = 2;
        record.mUnknown1C = 1;
        record.mUnknown110 = 0;
        record.mUnknownC8 = 0;
        record.mUnknownC4 = 0;
        record.mUnknownCC = 0;
        record.mUnknownD0 = 0;
        record.mUnknownD4 = 0;
        record.mUnknownD8 = 0;
        record.mUnknownDC = 0;
        record.mUnknownE0 = 0;
        record.mUnknownE4 = 0;
        record.mUnknownE8 = 0;
        record.mUnknownB8 = 0;
        record.mUnknownBC = 0;
        record.mUnknownC0 = 0;
        record.mUnknownA8 = 0;
        record.mUnknownAC = 0;
        record.mUnknownB0 = 0;
        record.mUnknownB4 = 0;
        record.mUnknown6C = 0;
        record.mUnknown70 = 0;
        record.mUnknown74 = 0;
        record.mUnknown84 = 0;
        record.mUnknown88 = 0;
        record.mUnknown8C = 0;
        record.mUnknown90 = 0;
        record.mUnknown94 = 0;
        record.mUnknown98 = 0;
        record.mUnknown9C = 0;
        record.mUnknown18 = 0;
    }
    SndgMusicPumpFrame(0);
    PlayerRecordInsert(0x59414C50, &record, source, 0x1AD);
    SndgMusicPumpFrame(0);
    return record.mUnknown00;
}

/* The query cursor identities are distinct in adjacent source. These
   wrappers use the common query entry point with this caller's object. */
extern "C" void PlayerCursorOpenAll(PlayerCursor *p, void *arg, int flags)
{
    DbCursorOpen(reinterpret_cast<DbCursor *>(p), 0x59414C50, 0x44494750, arg, 0, flags);
}
extern "C" void PlayerCursorOpenByTeam(PlayerCursor *p, void *arg, int selector, int flags)
{
    DbFilter node;
    node.Set(6, 0x59414C5044494754LL, 3, selector);
    DbCursorOpen(reinterpret_cast<DbCursor *>(p), 0x59414C50, 0x44494750, arg, &node, flags);
}
extern "C" void PlayerCursorOpenByPlig(PlayerCursor *p, void *arg, int flags)
{
    DbFilter node;
    // FAKEMATCH: the operand value is held in a local, as the selector parameter of the sibling wrappers is
    int selector = 1;
    node.Set(6, 0x59414C5047494C50LL, 3, selector);
    DbCursorOpen(reinterpret_cast<DbCursor *>(p), 0x59414C50, 0x44494750, arg, &node, flags);
}
extern "C" void PlayerCursorOpenByPrty(PlayerCursor *p, void *arg, int selector, int flags)
{
    DbFilter node;
    node.Set(6, 0x59414C5059545250LL, 3, selector);
    DbCursorOpen(reinterpret_cast<DbCursor *>(p), 0x59414C50, 0x44494750, arg, &node, flags);
}
extern "C" void PlayerCursorOpenByTeamAndId(PlayerCursor *p, void *arg, int selector, int value, int flags)
{
    DbFilter root, left, right;
    root.Set(11, &left, &right);
    left.Set(6, 0x59414C5044494754LL, 3, selector);
    right.SetUnknown32(6, 0x59414C5044494750LL, 3, 0x10006);
    right.mUnknown16.mValue.mInt = value;
    DbCursorOpen(reinterpret_cast<DbCursor *>(p), 0x59414C50, 0x44494750, arg, &root, flags);
}
extern "C" void PlayerRecordWriteById(int value, int handle, int table, DbColumnValue *columns)
{
    DbQueryResult result;
    DbTableRef tables[2];
    DbExpression node;
    tables[0].Set(table, 2, &node);
    tables[1].Set(-1);
    DbFilterSetColumn(&node, 6, table, 0x44494750, 3, value);
    TDbQrySetFirstRow(handle, tables, 0, columns, &result, 0);
}

extern "C" void PlayerRecordCopyTeam(int selector, int index, int mode)
{
    if (index == -1 && mode == 0) return;
    int cursor = 0;
    int source, destination, from, to;
    int created = 0;
    if (mode) {
        from = 0x52475250;
        if (index == -1) {
            source = 0x54415453;
            DbFileTblLoad(source, from);
            created = 1;
        } else source = DbUserGetDb(DbUserGetId(index));
        destination = 0x54415453;
        to = 0x59414C50;
    } else {
        destination = DbUserGetDb(DbUserGetId(index));
        source = 0x54415453;
        from = 0x59414C50;
        to = 0x52475250;
    }
    DbTableRef tables[2];
    DbColumnValue columns[24];
    DbExpression node;
    for (int i = 0; i < 22; ++i) columns[i].Set(from, _PlayerQuery_aCopyColumns[i], 0);
    columns[22].Set(from, 0x44494750);
    columns[22].mValue = 0;
    columns[23].SetEnd();
    if (selector == 0x3FF) tables[0].Set(from);
    else {
        unsigned long long column = 0x44494754;
        node.Set((static_cast<unsigned long long>(static_cast<unsigned int>(from)) << 32) | column, 0x10003, selector);
        tables[0].Set(from, 2, &node);
    }
    tables[1].Set(-1);
    DbQueryResult status;
    int result = _TDbQrySelect(source, tables, 0, 0, &cursor, &status);
    if (result != 0) {
        if (result == 23) goto done;
    }
    if (result != 23) {
        if (TDbQryRetrieve(cursor, 1, 0, columns) == 0) {
            do {
                for (int i = 21; i >= 0; --i) columns[i].mTableTag = to;
                columns[22].mColumnTag = -1;
                columns[22].mTableTag = -1;
                PlayerRecordWriteById(columns[22].mValue, destination, to, columns);
                for (int i = 21; i >= 0; --i) columns[i].mTableTag = from;
                columns[22].mColumnTag = 0x44494750;
                columns[22].mTableTag = from;
            } while (TDbQryRetrieve(cursor, 0, 1, columns) == 0);
        }
    }
done:
    TDbQryDestroy(cursor);
    if (created) DbFileTblDestroy(0x54415453, from);
}

extern "C" void PlayerCursorOpenDefault(PlayerCursor *p, PlayerCursorQuery *desc)
{
    int tag = TDbTblDefaultDbGet();
    PlayerCursorOpen(p, desc, tag);
}
extern "C" void PlayerCursorOpen(PlayerCursor *p, PlayerCursorQuery *desc, int tag)
{
    void *arg = 0;
    PlayerCursorQuery local;
    if (desc) {
        local.mUnknown0 = desc->mUnknown0;
        local.mUnknown4 = desc->mUnknown4;
        local.mUnknown8 = desc->mUnknown8;
        local.mUnknown12 = desc->mUnknown12;
    }
    switch (local.mUnknown0) {
    // FAKEMATCH: the empty case 0 leaves no compare in the target; it only shapes the dispatch tree
    case 0: break;
    case 1: arg = _PlayerQuery_aNameSortKeys; break;
    case 2: arg = _PlayerQuery_aPositionSortKeys; break;
    }
    switch (local.mUnknown4) {
    case 0: PlayerCursorOpenAll(p, arg, tag); break;
    case 1: PlayerCursorOpenByTeam(p, arg, local.mUnknown8, tag); break;
    case 2: PlayerCursorOpenByPlig(p, arg, tag); break;
    case 3: PlayerCursorOpenByPrty(p, arg, local.mUnknown8, tag); break;
    case 4: PlayerCursorOpenByTeamAndId(p, arg, local.mUnknown8, local.mUnknown12, tag); break;
    }
}
extern "C" void PlayerCursorClose(PlayerCursor *p)
{
    DbCursorClose(reinterpret_cast<DbCursor *>(p));
}

extern "C" int PlayerQueryOpen(int *id, int *pos, int *value, int a, int b, int c, int mode)
{
    DbQueryResult result;
    result.mCount = 0;
    if (static_cast<unsigned int>(b) > 15) b = a;
    if (static_cast<unsigned int>(c) > 15) c = a;
    switch (mode) {
    case 0:
        _PlayerQuery_sTeamsCursor.mUnknown0 = 0;
        _PlayerQuery_sTeamsCursor.mUnknown4 = 0;
        _PlayerQuery_sTeamsCursor.mUnknown8 = -1;
        _PlayerQuery_sTeamsCursor.mUnknown12 = 0;
        if (a != 255 && a != -1)
            TDbCompilePerformOp(&result, "use 'TATS' declare \x8a fastcursor for select 'DIGP' into \x85 and 'OPBP' into \x82 and 'PXSP' into \x82 from 'YALP' where (('OPBP' = \x82) or ('OPBP' = \x82) or ('OPBP' = \x82)) and ('DIGT' >= 1 && 'DIGT' <= 32) order by 'DIGP' asc\n", &_PlayerQuery_sTeamsCursor, id, pos, value, a, b, c);
        else
            TDbCompilePerformOp(&result, "use 'TATS' declare \x8a fastcursor for select 'DIGP' into \x85 and 'OPBP' into \x82 and 'PXSP' into \x82 from 'YALP' where ('DIGT' >= 1 && 'DIGT' <= 32) order by 'DIGP' asc\n", &_PlayerQuery_sTeamsCursor, id, pos, value);
        break;
    case 1:
        _PlayerQuery_sTeam34Cursor.mUnknown0 = 0;
        _PlayerQuery_sTeam34Cursor.mUnknown4 = 0;
        _PlayerQuery_sTeam34Cursor.mUnknown8 = -1;
        _PlayerQuery_sTeam34Cursor.mUnknown12 = 0;
        if (a != 255 && a != -1)
        {
            // FAKEMATCH: dead self-increment of a dead status keeps the target's dead cmpwi r3,0 after this call
            int status = TDbCompilePerformOp(&result, "use 'TATS' declare \x8a fastcursor for select 'DIGP' into \x85 and 'OPBP' into \x82 and 'PXSP' into \x82 from 'YALP' where (('OPBP' = \x82) or ('OPBP' = \x82) or ('OPBP' = \x82)) and ('DIGT' = \x82) order by 'DIGP' asc\n", &_PlayerQuery_sTeam34Cursor, id, pos, value, a, b, c, 34);
            if (status != 0) status++;
        }
        else
        {
            // FAKEMATCH: dead self-increment of a dead status keeps the target's dead cmpwi r3,0 after this call
            int status = TDbCompilePerformOp(&result, "use 'TATS' declare \x8a fastcursor for select 'DIGP' into \x85 and 'OPBP' into \x82 and 'PXSP' into \x82 from 'YALP' where ('DIGT' = \x82) order by 'DIGP' asc\n", &_PlayerQuery_sTeam34Cursor, id, pos, value, 34);
            if (status != 0) status++;
        }
        break;
    case 2:
        _PlayerQuery_sPrtyCursor.mUnknown0 = 0;
        _PlayerQuery_sPrtyCursor.mUnknown4 = 0;
        _PlayerQuery_sPrtyCursor.mUnknown8 = -1;
        _PlayerQuery_sPrtyCursor.mUnknown12 = 0;
        if (a != 255 && a != -1)
        {
            // FAKEMATCH: dead self-increment of a dead status keeps the target's dead cmpwi r3,0 after this call
            int status = TDbCompilePerformOp(&result, "use 'TATS' declare \x8a fastcursor for select 'DIGP' into \x85 and 'OPBP' into \x82 and 'PXSP' into \x82 from 'YALP' where (('OPBP' = \x82) or ('OPBP' = \x82) or ('OPBP' = \x82)) and ('YTRP' = \x82) order by 'DIGP' asc\n", &_PlayerQuery_sPrtyCursor, id, pos, value, a, b, c, 1);
            if (status != 0) status++;
        }
        else
            TDbCompilePerformOp(&result, "use 'TATS' declare \x8a fastcursor for select 'DIGP' into \x85 and 'OPBP' into \x82 and 'PXSP' into \x82 from 'YALP' where ('YTRP' = \x82) order by 'DIGP' asc\n", &_PlayerQuery_sPrtyCursor, id, pos, value, 1);
        break;
    }
    return result.mCount;
}
extern "C" void PlayerQueryFetch(int which)
{
    switch (which) {
    case 0: TDbCompilePerformOp(0, "fetch from \x8a\n", &_PlayerQuery_sTeamsCursor); break;
    case 1: TDbCompilePerformOp(0, "fetch from \x8a\n", &_PlayerQuery_sTeam34Cursor); break;
    case 2: TDbCompilePerformOp(0, "fetch from \x8a\n", &_PlayerQuery_sPrtyCursor); break;
    }
}
extern "C" void PlayerQuerySetRow(unsigned short value, int which)
{
    switch (which) {
    case 0: _PlayerQuery_sTeamsCursor.mUnknown4 = value; break;
    case 1: _PlayerQuery_sTeam34Cursor.mUnknown4 = value; break;
    case 2: _PlayerQuery_sPrtyCursor.mUnknown4 = value; break;
    }
}
extern "C" void PlayerQueryClose(int which)
{
    switch (which) {
    case 0: if (_PlayerQuery_sTeamsCursor.mUnknown0) TDbSQLDestroyCursor(&_PlayerQuery_sTeamsCursor); break;
    case 1: if (_PlayerQuery_sTeam34Cursor.mUnknown0) TDbSQLDestroyCursor(&_PlayerQuery_sTeam34Cursor); break;
    case 2: if (_PlayerQuery_sPrtyCursor.mUnknown0) TDbSQLDestroyCursor(&_PlayerQuery_sPrtyCursor); break;
    }
}

#include "game/DbCursor.h"
#include "game/PlayerCursor.h"
#include <string.h>

extern "C" {

extern const int gPlayerBodyTypePflt[];


int PlayerDbGetId(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x44494750);
}

int PlayerDbGetOriginalId(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x44494F50);
}

int PlayerDbGetTeamId(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x44494754);
}

int PlayerDbGetTeamIndex(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x49544754);
}

void PlayerDbSetTeamIndex(PlayerCursor *pObject, int value)
{
    DbCursorSetInt(pObject, 0x49544754, value);
}

int PlayerDbSeekId(PlayerCursor *pObject, int a, int *pResult)
{
    return DbCursorFindInt((DbCursor *)pObject, 0x44494750, a, 0, pResult);
}

int PlayerDbSeekOriginalId(PlayerCursor *pObject, int a, int *pResult)
{
    return DbCursorFindInt((DbCursor *)pObject, 0x44494F50, a, 0, pResult);
}

void PlayerDbGetFirstName(PlayerCursor *pObject, char *pBuffer, int size)
{
    DbCursorGetString((DbCursor *)pObject, 0x414E4650, (int)pBuffer, size);
}

void PlayerDbGetLastName(PlayerCursor *pObject, char *pBuffer, int size)
{
    DbCursorGetString((DbCursor *)pObject, 0x414E4C50, (int)pBuffer, size);
}

/* The 0x4E4B4E50 text, or the upper-cased PlayerDbGetLastName text when it is empty. */
void PlayerDbGetNickname(PlayerCursor *pObject, char *pBuffer, int size)
{
    DbCursorGetString((DbCursor *)pObject, 0x4E4B4E50, (int)pBuffer, size);
    if (strlen(pBuffer) == 0) {
        PlayerDbGetLastName(pObject, pBuffer, size);
        strupr(pBuffer);
    }
}

/* The first non-space character of the PlayerDbGetFirstName text and ". ", then the
   PlayerDbGetLastName text, ending at size. */
void PlayerDbGetShortName(PlayerCursor *pObject, char *pBuffer, int size)
{
    char first[16];
    char last[16];
    char *pFirst;
    int length;
    unsigned int lastLength;
    unsigned int total;

    PlayerDbGetFirstName(pObject, first, 12);
    pFirst = first;
    while (*pFirst == ' ') pFirst++;
    length = strlen(pFirst);
    PlayerDbGetLastName(pObject, last, 15);
    lastLength = strlen(last);
    if (length) {
        pBuffer[0] = *pFirst;
        pBuffer[1] = '.';
        pBuffer[2] = ' ';
        length = 3;
    }
    if (lastLength) {
        strcpy(pBuffer + length, last);
    } else if (length) {
        length--;
    }
    total = length + lastLength;
    if (total > size) total = size;
    pBuffer[total] = 0;
}

/* The PlayerDbGetFirstName text, a space, then the PlayerDbGetLastName text, ending at size. */
void PlayerDbGetFullName(PlayerCursor *pObject, char *pBuffer, int size)
{
    char first[16];
    char last[16];
    int length;
    unsigned int lastLength;
    unsigned int total;

    PlayerDbGetFirstName(pObject, first, 12);
    length = strlen(first);
    PlayerDbGetLastName(pObject, last, 15);
    lastLength = strlen(last);
    if (length) {
        strcpy(pBuffer, first);
        pBuffer[length] = ' ';
        length++;
    }
    if (lastLength) {
        strcpy(pBuffer + length, last);
    } else if (length) {
        length--;
    }
    total = length + lastLength;
    if (total > size) total = size;
    pBuffer[total] = 0;
}

int PlayerDbGetPrty(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x59545250);
}

int PlayerDbHasPlil(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x4C494C50) != 0;
}

int PlayerDbGetPortraitId(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x50585350);
}

/* Only the A-Z bytes of the upper-cased PlayerDbGetLastName text followed by the
   PlayerDbGetFirstName text. Returns 0 with an empty buffer when PlayerDbGetPrty is
   non-zero. */
int PlayerDbGetNameKey(PlayerCursor *pObject, char *pBuffer, int size)
{
    char first[16];
    char *pDest;
    char *pSource;
    int result = 1;

    if (PlayerDbGetPrty(pObject) == 0) {
        pBuffer[0] = 0;
        PlayerDbGetLastName(pObject, pBuffer, 15);
        PlayerDbGetFirstName(pObject, first, 12);
        strncat(pBuffer, first, size);
        strupr(pBuffer);
        pDest = pBuffer;
        for (pSource = pBuffer; *pSource; pSource++) {
            while ((*pSource < 'A' || *pSource > 'Z') && *pSource) pSource++;
            *pDest++ = *pSource;
        }
        *pDest = 0;
    } else {
        pBuffer[0] = 0;
        result = 0;
    }
    return result;
}

int PlayerDbGetPybt(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x54425950);
}

int PlayerDbGetPlex(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x58454C50);
}

int PlayerDbGetPlht(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x54484C50);
}

int PlayerDbGetHairStyle(PlayerCursor *pObject)
{
    int value = DbCursorGetInt(pObject, 0x52414850);
    if (value == 63) value = 0;
    return value;
}

int PlayerDbGetPbpo(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x4F504250);
}

void PlayerDbSetPbpo(PlayerCursor *pObject, int value)
{
    DbCursorSetInt(pObject, 0x4F504250, value);
}

int PlayerDbGetPpsn(void *pObject)
{
    return DbCursorGetInt(pObject, 0x4E535050);
}

int PlayerDbGetSgt(void *pObject, int index)
{
    return DbCursorGetInt(pObject, _PlayerDb_aSgtColumns[index]);
}

void PlayerDbSetPpsn(void *pObject, int value)
{
    DbCursorSetInt(pObject, 0x4E535050, value);
}

void PlayerDbSetSgt(void *pObject, int index, int value)
{
    DbCursorSetInt(pObject, _PlayerDb_aSgtColumns[index], value);
}

void PlayerDbSetHairStyle(PlayerCursor *pObject, int value)
{
    DbCursorSetInt(pObject, 0x52414850, value);
}

void PlayerDbSetPybt(DbCursor *pObject, int index)
{
    DbCursorSetInt(pObject, 0x54425950, index);
    DbCursorSetValue(pObject, 0x544C4650, gPlayerBodyTypePflt[index]);
}

void PlayerDbSetSkinTone(PlayerCursor *pObject, int value)
{
    DbCursorSetInt(pObject, 0x494B5350, value);
}

void PlayerDbSetPlex(PlayerCursor *pObject, int value)
{
    DbCursorSetInt(pObject, 0x58454C50, value);
}

void PlayerDbSetHairColor(PlayerCursor *pObject, int value)
{
    DbCursorSetInt(pObject, 0x31414850, value);
}

int PlayerDbGetHairColor(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x31414850);
}

void PlayerDbSetFacialHairColor(PlayerCursor *pObject, int value)
{
    DbCursorSetInt(pObject, 0x43484650, value);
}

int PlayerDbGetFacialHairColor(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x43484650);
}

void PlayerDbSetWeight(PlayerCursor *pObject, int value)
{
    DbCursorSetInt(pObject, 0x54475750, value - 160);
}

int PlayerDbGetWeight(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x54475750) + 160;
}

void PlayerDbSetHeight(PlayerCursor *pObject, int value)
{
    DbCursorSetInt(pObject, 0x54474850, value);
}

int PlayerDbGetHeight(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x54474850);
}

int PlayerDbGetPhan(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x4E414850);
}

void PlayerDbSetPhan(PlayerCursor *pObject, int value)
{
    DbCursorSetInt(pObject, 0x4E414850, value);
}

int PlayerDbGetPjen(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x4E454A50);
}

void PlayerDbSetPjen(PlayerCursor *pObject, int value)
{
    DbCursorSetInt(pObject, 0x4E454A50, value);
}
}

#include "game/DbCursor.h"
#include "game/PlayerCursor.h"

extern "C" {
void PlayerGearSumBonuses(PlayerGear_t *pInfo, short *pValues);


int PlayerDbGetRating(PlayerCursor *pObject, int index)
{
    return DbCursorGetInt(pObject, _PlayerDb_aRatingColumns[index]);
}

int PlayerDbGetBoostedRating(PlayerCursor *pObject, int index)
{
    unsigned int value = PlayerDbGetRating(pObject, index);
    short values[10];
    PlayerGear_t info;

    PlayerDbReadGear(pObject, &info);
    PlayerGearSumBonuses(&info, values);
    value += values[index];
    return value == 0 ? 1 : (value > 99 ? 99 : value);
}

void PlayerDbSetRating(PlayerCursor *pObject, int index, int value)
{
    DbCursorSetInt(pObject, _PlayerDb_aRatingColumns[index], value);
}

void PlayerDbReadRatings(PlayerCursor *pObject, int *pValues)
{
    DbColumnValue columns[11];
    DbColumnValue *pColumns = columns;
    int i;

    for (i = 0; i < 10; i++) {
        pColumns[i].Set(pObject->mUnknown8, _PlayerDb_aRatingColumns[i], 0);
    }
    columns[10].SetEnd();
    TDbQryRetrieve(pObject->mUnknown0, 0, 0, pColumns);
    for (i = 0; i < 10; i++) {
        pValues[i] = pColumns[i].mValue;
    }
}

}

#include <string.h>

#include "game/DbCursor.h"
#include "game/PlayerCursor.h"
#include "game/DbQueryTable.h"

extern "C" {
int GearDbGetSlotType(int index);
int TDbQryGetSingleRow(int handle, DbQueryTable *pTables, DbFilter *pFilter,
                       DbColumnValue *pColumns);
void PlayerDbReadRatings(PlayerCursor *pObject, int *pValues);
void PlayerGearSumBonuses(PlayerGear_t *pInfo, short *pValues);


static inline void _PlayerGearRatingsSetFilter(DbFilter &filter, int operation,
                                              long long column, int valueKind, int value)
{
    filter.SetUnknown32(6, column, valueKind, operation);
    filter.mUnknown16.mValue.mInt = value;
}

void PlayerGearGetScaledBonuses(PlayerCursor *pObject, short *pValues)
{
    PlayerGear_t info;
    int i;

    PlayerDbReadGear(pObject, &info);
    PlayerGearSumBonuses(&info, pValues);
    for (i = 0; i < 10; i++) {
        pValues[i] = pValues[i] * 255 / 99;
    }
}

void PlayerGearSumBonuses(PlayerGear_t *pInfo, short *pValues)
{
    DbQueryTable tables[3];
    DbFilter filter;
    DbFilter left;
    DbFilter right;
    DbFilter join;
    int i;
    int j;

    memset(pValues, 0, 10 * sizeof(short));
    tables[0].Set(0x52414547, 0, &filter);
    tables[1].Set(0x50495247, 0, &join);
    tables[2].Set(-1);
    join.Set(6, ((unsigned long long)0x50495247 << 32) | 0x594B5047, 6);
    join.mUnknown16.mValue.mLong = ((unsigned long long)0x52414547 << 32) | 0x594B5047;
    filter.Set(11, &left, &right);
    const long long gearIdColumn = ((unsigned long long)0x52414547 << 32) | 0x44494547;
    const long long gearTypeColumn = ((unsigned long long)0x52414547 << 32) | 0x49545247;
    for (i = 0; i < 14; i++) {
        if (i != 7) {
            int gearType = GearDbGetSlotType(i);

            // Slot 7 supplies the fallback gear ID when slot 6 is empty.
            if (i == 6 && pInfo->mValues[6] == 0) {
                i = 7;
            }
            _PlayerGearRatingsSetFilter(left, 0x10003, gearIdColumn, 3, pInfo->mValues[i]);
            _PlayerGearRatingsSetFilter(right, 0x10003, gearTypeColumn, 2, gearType);
            if (TDbQryGetSingleRow(0x54415453, tables, 0, _PlayerGearRatings_aBonusColumns) != 0x17) {
                for (j = 0; j < 10; j++) {
                    pValues[j] += _PlayerGearRatings_aBonusColumns[j].mValue;
                }
            }
        }
    }
}

void PlayerAddGearRatings(PlayerCursor *pObject, PlayerGear_t *pInfo, int *pValues)
{
    short sums[10];
    int i;

    PlayerDbReadRatings(pObject, pValues);
    PlayerGearSumBonuses(pInfo, sums);
    for (i = 0; i < 10; i++) {
        pValues[i] = sums[i] + pValues[i];
        pValues[i] = pValues[i] <= 0 ? 1 : (pValues[i] > 99 ? 99 : pValues[i]);
    }
}

void PlayerGetGearBonuses(PlayerCursor *pObject, short *pValues)
{
    PlayerGear_t info;

    PlayerDbReadGear(pObject, &info);
    PlayerGearSumBonuses(&info, pValues);
}

void PlayerGetGearRatings(PlayerCursor *pObject, int *pValues)
{
    PlayerGear_t info;

    PlayerDbReadGear(pObject, &info);
    PlayerAddGearRatings(pObject, &info, pValues);
}

}

#include "game/PlayerCursor.h"
#include "game/DbCursor.h"
#include "game/DbQuery.h"


extern "C" int PlayerDbReadGear(PlayerCursor *object, PlayerGear_t *info)
{
    DbColumnValue columns[15];
    DbColumnValue *list = columns;
    for (int i = 0; i < 14; ++i) list[i].Set(object->mUnknown8, _PlayerGear_aColumnTags[i], 0);
    columns[14].SetEnd();
    TDbQryRetrieve(object->mUnknown0, 0, 0, list);
    for (int i = 0; i < 14; ++i) info->mValues[i] = list[i].mValue;
    info->mUnknown00 = DbCursorGetInt(object, 0x4C554C50);
    info->mUnknown01 = DbCursorGetInt(object, 0x4C574C50);
    info->mUnknown02 = DbCursorGetInt(object, 0x524F4850);
    info->mUnknown03 = DbCursorGetInt(object, 0x50544550);
    info->mUnknown09 = DbCursorGetInt(object, 0x44465450);
    info->mUnknown0A = DbCursorGetInt(object, 0x44425450);
    info->mUnknown0B = DbCursorGetInt(object, 0x43444850);
    info->mUnknown04 = DbCursorGetInt(object, 0x54415250);
    info->mUnknown05 = DbCursorGetInt(object, 0x4F544150);
    info->mUnknown06[0] = DbCursorGetInt(object, 0x544C5250);
    info->mUnknown06[1] = DbCursorGetInt(object, 0x4F544C50);
    info->mUnknown08 = DbCursorGetInt(object, 0x4F544250);
    info->mUnknown0C = DbCursorGetInt(object, 0x4D545350);
    int result = DbCursorGetInt(object, 0x4D544850);
    info->mUnknown0D = result;
    return result;
}

static inline void _PlayerGearWriteColumns(PlayerCursor *object, DbColumnValue *list)
{
    DbExpression expression;
    DbQueryResult result;
    DbTableRef tables[2];
    DbColumnValue key[2];
    key[0].Set(-1, object->mUnknown12, 0);
    key[1].SetEnd();
    TDbQryRetrieve(object->mUnknown0, 0, 0, key);
    unsigned int keyColumn = object->mUnknown12;
    expression.Set(((unsigned long long)object->mUnknown8 << 32) | keyColumn, 0x10003, key[0].mValue);
    tables[0].Set(object->mUnknown8);
    tables[1].Set(-1);
    TDbQrySetFirstRow(object->mUnknown4, tables, &expression, list, &result, 0);
}

extern "C" void PlayerDbWriteGear(PlayerCursor *object, PlayerGear_t *info)
{
    DbColumnValue columns[15];
    for (int i = 0; i < 14; ++i) {
        columns[i].mValue = info->mValues[i];
        columns[i].Set(0x59414C50, _PlayerGear_aColumnTags[i]);
    }
    columns[14].SetEnd();
    _PlayerGearWriteColumns(object, columns);
    DbCursorSetInt(object, 0x4C554C50, info->mUnknown00);
    DbCursorSetInt(object, 0x4C574C50, info->mUnknown01);
    DbCursorSetInt(object, 0x524F4850, info->mUnknown02);
    DbCursorSetInt(object, 0x50544550, info->mUnknown03);
    DbCursorSetInt(object, 0x44465450, info->mUnknown09);
    DbCursorSetInt(object, 0x44425450, info->mUnknown0A);
    DbCursorSetInt(object, 0x43444850, info->mUnknown0B);
    DbCursorSetInt(object, 0x54415250, info->mUnknown04);
    DbCursorSetInt(object, 0x4F544150, info->mUnknown05);
    // FAKEMATCH: this & 0xFF mask (a cast gives the same lbz) only adds transient insns that set
    // the gcse expression-hash size, which orders the tied expression/tables address pseudos.
    DbCursorSetInt(object, 0x544C5250, info->mUnknown06[0] & 0xFF);
    DbCursorSetInt(object, 0x4F544C50, static_cast<unsigned char>(info->mUnknown06[1]));
    DbCursorSetInt(object, 0x4F544250, info->mUnknown08);
    DbCursorSetInt(object, 0x4D545350, info->mUnknown0C);
    DbCursorSetInt(object, 0x4D544850, info->mUnknown0D);
}

#include "game/DbCursor.h"
#include "game/PlayerCursor.h"

extern "C" {
int PlayerDbGetId(PlayerCursor *pObject);
}


extern "C" void PlayerDbReadHairColors(PlayerCursor *pObject, unsigned char *p)
{
    DbColumnValue columns[3];
    int i;

    PlayerDbGetId(pObject);
    for (i = 0; i < 2; ++i) {
        columns[i].Set(0x59414C50, _PlayerDb_aHairColorColumns[i], 0);
    }
    columns[2].SetEnd();
    pObject->Read(columns);
    for (i = 0; i < 2; ++i) {
        p[i] = columns[i].mValue;
    }
    p[0] += 0x80;
    p[1] += 0x80;
}

#include "game/PlayerCreateRecord.h"
#include "game/FaceFeatures.h"
#include "game/DbTableCursor.h"
#include "game/FchrCursor.h"
#include "game/DbCursor.h"
#include "game/PlayerCursor.h"
#include "game/GearDb.h"
#include "game/TDbCompilePerformOp.h"
#include "game/SyncRandGetRange.h"


extern "C" {
int DbCursorGetRow(DbCursor *pObject);
void GearDbOpenType(DbCursor *pCursor, int value);
void GearDbClose(DbCursor *pCursor);
int GearDbSeekId(DbCursor *pCursor, int key, int *pResult);
int PlayerRecordCreate(int a, int b, int mode, int c);
void PlayerRecordCopyTeam(int a, int b, int mode);
int PlayerQueryOpen(int *pId, int *pPos, int *pValue, int a, int b, int c, int mode);
void PlayerQueryClose(int which);
int PlayerDbGetId(PlayerCursor *pObject);
void SndgMusicPumpFrame(int a);
int UserProfileGetSelected(unsigned char index);
int toupper(int c);
unsigned int DbYalpGetOverallRating(int category, int *pValues, int a);
int DbUtilRandomRange(unsigned int low, unsigned int high);
int DbFileTblLoad(int a, int tag);
int DbFileTblDestroy(int a, int tag);
int DbUserGetId(int index);
int DbUserGetDb(int handle);

int PlayerDbGetFaceId(PlayerCursor *pObject);
int PlayerGetUnlockedCount(int count, unsigned int *pOut);
int PlayerGetUnlockRosterCount(void);

extern const int gPlayerBodyTypePflt[];


void PlayerGearColorsOpen(void)
{
    DbCursorOpen(&_PlayerCreateDb_sGearColorCursor, 0x4C434750, 0x44494750, 0, 0, 0x54415453);
}

void PlayerGearColorsClose(void)
{
    DbCursorClose(&_PlayerCreateDb_sGearColorCursor);
}

int PlayerGearColorsRead(PlayerCursor *pObject, unsigned char *p)
{
    int found = 0;

    if (DbCursorFindInt(&_PlayerCreateDb_sGearColorCursor, 0x44494750, PlayerDbGetId(pObject), 0, 0)) {
        DbColumnValue columns[19];
        int i;

        found = 1;
        for (i = 0; i < 18; i++) {
            columns[i].Set(0x4C434750, _PlayerCreateDb_aGearColorColumns[i], 0);
        }
        columns[18].SetEnd();
        pObject->Read(columns);
        for (i = 0; i < 18; i++) {
            p[i] = columns[i].mValue;
        }
    }
    return found;
}

int PlayerDbGetSkinTone(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x494B5350);
}

void PlayerDbSetFirstName(PlayerCursor *pObject, char *pBuffer, int size)
{
    DbCursorSetString(pObject, 0x414E4650, pBuffer, size);
}

void PlayerDbSetLastName(PlayerCursor *pObject, char *pBuffer, int size)
{
    DbCursorSetString(pObject, 0x414E4C50, pBuffer, size);
}

unsigned int PlayerRatingsScore(int category, int *pValues)
{
    int values[10];

    values[0] = pValues[0];
    values[1] = pValues[4];
    values[2] = pValues[1];
    values[3] = pValues[3];
    values[4] = pValues[2];
    values[5] = pValues[5];
    values[6] = pValues[6];
    values[7] = pValues[7];
    values[8] = pValues[8];
    values[9] = pValues[9];
    return DbYalpGetOverallRating(category, values, 0);
}

void PlayerDbSetPickedFlag(PlayerCursor *pObject, unsigned char side, int a)
{
    unsigned int flags = DbCursorGetInt(pObject, 0x47494C50);

    if (a) {
        if (side == 0) {
            flags |= 1;
        } else {
            flags |= 2;
        }
    } else {
        if (side == 0) {
            flags &= ~1;
        } else {
            flags &= ~2;
        }
    }
    DbCursorSetInt(pObject, 0x47494C50, flags);
}

int PlayerDbGetPickedFlag(PlayerCursor *pObject, int a)
{
    if (a != 0) {
        return (DbCursorGetInt(pObject, 0x47494C50) >> 1) & 1;
    }
    return DbCursorGetInt(pObject, 0x47494C50) & 1;
}

int PlayerDbFindNextPicked(PlayerCursor *pObject, int a, int b, int *pResult, int *pPosition)
{
    DbCursor *pCursor = (DbCursor *)pObject;
    int first;
    int second;
    int row = DbCursorGetRow(pCursor);
    int position = -1;
    int found1 = DbCursorFindInt(pCursor, 0x47494C50, 3, a, &first);
    int found2;
    int found;

    DbCursorSeek(pCursor, row);
    found2 = DbCursorFindInt(pCursor, 0x47494C50, b == 0 ? 1 : 2, a, &second);
    if (found1) {
        if (found2) {
            position = second;
            if (position > first) {
                position = first;
            }
        } else {
            position = first;
        }
    } else if (found2) {
        position = second;
    }
    found = 0;
    if (found1 || found2) {
        found = 1;
    }
    if (found) {
        DbCursorSeek(pCursor, position);
        if (pResult) {
            *pResult = PlayerDbGetId(pObject);
        }
        if (pPosition) {
            *pPosition = position;
        }
    }
    return found;
}

void PlayerDbGetFaceFeatures(PlayerCursor *pObject, FaceFeatures_t *pBlock)
{
    FchrCursor cursor;

    cursor.OpenFchrTable();
    cursor.FindFchrRow(PlayerDbGetFaceId(pObject), 0);
    pBlock->mUnknown0[0] = cursor.GetFchrFhstCode();
    pBlock->mUnknown0[1] = DbCursorGetInt(pObject, 0x57424650);
    pBlock->mUnknown0[2] = DbCursorGetInt(pObject, 0x41454650) + 8;
    pBlock->mUnknown0[3] = DbCursorGetInt(pObject, 0x54484C50);
    pBlock->mUnknown0[4] = DbCursorGetInt(pObject, 0x4F4D4650) + 0x15;
    pBlock->mUnknown0[5] = DbCursorGetInt(pObject, 0x504C4650) + 0x1E;
    pBlock->mUnknown0[6] = DbCursorGetInt(pObject, 0x434A4650) + 0x22;
    pBlock->mUnknown0[7] = DbCursorGetInt(pObject, 0x59454650) + 0x30;
    pBlock->mUnknown0[8] = DbCursorGetInt(pObject, 0x4F4E4650) + 0x48;
    pBlock->mUnknown0[9] = DbCursorGetInt(pObject, 0x54425950);
}

int PlayerDbGetFaceId(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x48464650);
}

void PlayerDbSetFaceId(PlayerCursor *pObject, int value)
{
    DbCursorSetInt(pObject, 0x48464650, value);
}

int PlayerDbGetEyebrows(PlayerCursor *pObject)
{
    int value = DbCursorGetInt(pObject, 0x42454650);

    if (value > 2) {
        value = 0;
    }
    return value;
}

void PlayerDbSetEyebrows(PlayerCursor *pObject, int value)
{
    DbCursorSetInt(pObject, 0x42454650, value);
}

void PlayerDbSetFaceFeatures(PlayerCursor *pObject, FaceFeatures_t *pBlock)
{
    DbCursorSetInt(pObject, 0x57424650, pBlock->mUnknown0[1]);
    DbCursorSetInt(pObject, 0x41454650, pBlock->mUnknown0[2] - 8);
    DbCursorSetInt(pObject, 0x54484C50, pBlock->mUnknown0[3]);
    DbCursorSetInt(pObject, 0x4F4D4650, pBlock->mUnknown0[4] - 0x15);
    DbCursorSetInt(pObject, 0x504C4650, pBlock->mUnknown0[5] - 0x1E);
    DbCursorSetInt(pObject, 0x434A4650, pBlock->mUnknown0[6] - 0x22);
    DbCursorSetInt(pObject, 0x59454650, pBlock->mUnknown0[7] - 0x30);
    DbCursorSetInt(pObject, 0x4F4E4650, pBlock->mUnknown0[8] - 0x48);
}

int PlayerPoolGetCount(int index)
{
    int result;

    switch (index) {
    case 0:
        result = PlayerQueryOpen(0, 0, 0, -1, -1, -1, 0);
        PlayerQueryClose(0);
        return result;
    case 1: {
        int count = PlayerGetUnlockRosterCount();
        unsigned int teams = 0;

        return PlayerGetUnlockedCount(count, &teams);
    }
    case 2:
        return 42;
    case 3: {
        PlayerCursor cursor;
        PlayerCursorQuery desc;

        desc.mUnknown4 = 3;
        desc.mUnknown8 = 1;
        desc.mUnknown0 = 0;
        PlayerCursorOpen(&cursor, &desc, 0x54415453);
        result = DbCursorGetRowCount((DbCursor *)&cursor);
        PlayerCursorClose(&cursor);
        return result;
    }
    }
    return -1;
}

void PlayerRecordSaveTeam(int a, int b)
{
    PlayerRecordCopyTeam(a, b, 0);
}

void PlayerRecordLoadTeam(int a, int b)
{
    PlayerRecordCopyTeam(a, b, 1);
}

}

#include "game/DbTableCursorInline.h"

extern "C" {

int PlayerGetUnlockedCount(int count, unsigned int *pOut)
{
    int result;
    unsigned int pad;
    int i;

    *pOut = 0;
    result = count - 10;
    for (pad = 0; pad <= 1; pad++) {
        int db = UserProfileGetSelected(pad);

        if (db != -1) {
            int handle = DbUserGetDb(DbUserGetId((signed char)db));
            DbTableCursor cursor;

            cursor.OpenTable(0x464E4955, 0x44494755, 0, 0, handle);
            *pOut |= cursor.GetColumnInt(0x504C5555);
        }
    }
    for (i = 0; i < 10; i++) {
        if (*pOut & (1 << i)) {
            result++;
        }
    }
    return result;
}

void PlayerUnlockAll(int db)
{
    int mask = 0;
    int i = 0;

    for (i = 0; i < 10; i++) {
        mask |= 1 << i;
    }
    {
        int handle = DbUserGetDb(DbUserGetId(db));
        DbTableCursor cursor;

        cursor.OpenTable(0x464E4955, 0x44494755, 0, 0, handle);
        cursor.SetColumnInt(0x504C5555, mask);
    }
}

void PlayerUnlockClear(int db)
{
    int mask = 0;
    int handle = DbUserGetDb(DbUserGetId(db));
    DbTableCursor cursor;

    cursor.OpenTable(0x464E4955, 0x44494755, 0, 0, handle);
    cursor.SetColumnInt(0x504C5555, mask);
}

int PlayerIsLocked(int id, unsigned int value)
{
    // FAKEMATCH: the bit of the found index is OR-ed into a zero-initialised mask and the mask is tested,
    // where value & (1 << i) alone gives lwzx r0,r9,r10 for the first table load (98.00%). The target's
    // lwz r0,0(r9) needs a second zero-initialised local beside i that is set after i's last use. No other
    // build of the game shows which local it was (the PlayStation 2, Xbox and PSP builds keep only i and
    // the result). mask is chosen from the two functions above: both targets need int mask = 0; as the
    // first local (PlayerUnlockAll: li r29,0 / mr r9,r29; PlayerUnlockClear: 87.35% without it), and
    // PlayerUnlockAll sets its bits with the same mask |= 1 << i. A mask that is written and never read
    // is exact as well, so the statement is chosen, not proven (evidence.tsv source-form row 0x800827EC).
    // The return value is the same for every input (logic-neutral). Owner ruling 2026-12-08, which
    // supersedes the #1628/#1629 rejections.
    int mask = 0;
    int i = 0;
    int result = 1;

    while (_PlayerCreateDb_aUnlockPlayerIds[i] != id && _PlayerCreateDb_aUnlockPlayerIds[i] != 0x7FFF) {
        i++;
    }
    if (_PlayerCreateDb_aUnlockPlayerIds[i] != 0x7FFF) {
        if (i > 9) {
            result = 0;
        } else {
            mask |= 1 << i;
            if (value & mask) {
                result = 0;
            }
        }
    }
    return result;
}

int PlayerGetUnlockRosterCount(void)
{
    PlayerCursor cursor;
    PlayerCursorQuery desc;
    int count;

    desc.mUnknown4 = 1;
    desc.mUnknown8 = 0x22;
    desc.mUnknown0 = 0;
    PlayerCursorOpen(&cursor, &desc, 0x54415453);
    count = DbCursorGetRowCount((DbCursor *)&cursor);
    PlayerCursorClose(&cursor);
    return count;
}

void PlayerNamesOpen(void)
{
    QueryResult result;

    SndgMusicPumpFrame(0);
    DbFileTblLoad(0, 0x4D4E4653);
    SndgMusicPumpFrame(0);
    DbFileTblLoad(0, 0x4D4E4C53);
    SndgMusicPumpFrame(0);
    _PlayerCreateDb_sFirstNameCursor.mUnknown0 = 0;
    _PlayerCreateDb_sFirstNameCursor.mUnknown4 = 0;
    _PlayerCreateDb_sFirstNameCursor.mUnknown8 = -1;
    _PlayerCreateDb_sFirstNameCursor.mUnknown12 = 0;
    TDbCompilePerformOp(&result, "declare \x8a cursor for select 'ANFP' from 'MNFS'\n", &_PlayerCreateDb_sFirstNameCursor);
    _PlayerCreateDb_iFirstNameCount = result.mUnknown0;
    _PlayerCreateDb_sLastNameCursor.mUnknown0 = 0;
    _PlayerCreateDb_sLastNameCursor.mUnknown4 = 0;
    _PlayerCreateDb_sLastNameCursor.mUnknown8 = -1;
    _PlayerCreateDb_sLastNameCursor.mUnknown12 = 0;
    TDbCompilePerformOp(&result, "declare \x8a cursor for select 'ANLP' from 'MNLS'\n", &_PlayerCreateDb_sLastNameCursor);
    _PlayerCreateDb_iLastNameCount = result.mUnknown0;
    _PlayerCreateDb_bNamesOpen = 1;
}

void PlayerNamesClose(void)
{
    if (_PlayerCreateDb_sLastNameCursor.mUnknown0) {
        TDbSQLDestroyCursor(&_PlayerCreateDb_sLastNameCursor);
    }
    if (_PlayerCreateDb_sFirstNameCursor.mUnknown0) {
        TDbSQLDestroyCursor(&_PlayerCreateDb_sFirstNameCursor);
    }
    SndgMusicPumpFrame(0);
    DbFileTblDestroy(0, 0x4D4E4653);
    SndgMusicPumpFrame(0);
    DbFileTblDestroy(0, 0x4D4E4C53);
    SndgMusicPumpFrame(0);
    _PlayerCreateDb_bNamesOpen = 0;
}

int PlayerCreateRandom(int a, int b)
{
    return PlayerRecordCreate(a, DbUtilRandomRange(0, 14), 0, b);
}

int PlayerCreateAtPosition(int a, int b, int c)
{
    return PlayerRecordCreate(b, a, 0, c);
}

int PlayerCreateStory(int a, int b)
{
    return PlayerRecordCreate(b, a, 1, -1);
}

void PlayerRecordSetDefaults(PlayerCreateRecord_t *pRecord)
{
    pRecord->mUnknown00 = 0x7FFF;
    pRecord->mUnknown04 = 0;
    pRecord->mUnknown08 = 0;
    pRecord->mUnknown0C = 0;
    pRecord->mUnknown10 = 0x1F;
    pRecord->mUnknown14 = 0x1F;
    pRecord->mUnknown18 = 0x7F;
    pRecord->mUnknown1C = 0x7F;
    pRecord->mUnknown20 = 0x3F;
    pRecord->mUnknown24 = 0;
    pRecord->mUnknown2C = 0;
    pRecord->mUnknown68 = 0;
    pRecord->mUnknown30 = 0;
    pRecord->mUnknown34 = 0;
    pRecord->mUnknown38 = 0xF;
    pRecord->mUnknown3C = 0;
    pRecord->mUnknown40 = 0;
    pRecord->mUnknown44 = 0;
    pRecord->mUnknown48 = 0;
    pRecord->mUnknown4C = 0;
    pRecord->mUnknown50 = 0;
    pRecord->mUnknown54 = 0;
    pRecord->mUnknown58 = 0;
    pRecord->mUnknown5C = 7;
    pRecord->mUnknown60 = 0;
    pRecord->mUnknown64 = 0;
    pRecord->mUnknownC4 = 0x7F;
    pRecord->mUnknownC8 = 0x7F;
    pRecord->mUnknownCC = 0x7F;
    pRecord->mUnknownD0 = 0x7F;
    pRecord->mUnknownD4 = 0x7F;
    pRecord->mUnknownD8 = 0x7F;
    pRecord->mUnknownDC = 0x7F;
    pRecord->mUnknownE0 = 0x7F;
    pRecord->mUnknown10C = 0x55;
    pRecord->mUnknown110 = 0x1A0;
    pRecord->mUnknown114 = 3;
    pRecord->mUnknownE4 = 0x7F;
    pRecord->mUnknownE8 = 0x7F;
    pRecord->mUnknownEC = 0x7F;
    pRecord->mUnknownF0 = 0x7F;
    pRecord->mUnknownF4 = 0x7F;
    pRecord->mUnknownF8 = 0x7F;
    pRecord->mUnknownFC = 0x7F;
    pRecord->mUnknown100 = 0x7F;
    pRecord->mUnknown104 = 0x7F;
    pRecord->mUnknown108 = 0x7F;
    pRecord->mUnknown118 = 0;
    pRecord->mUnknown11C = 0;
    pRecord->mUnknown6C = 0x7F;
    pRecord->mUnknown70 = 0x7F;
    pRecord->mUnknown74 = 0x7F;
    pRecord->mUnknown78 = 0x7F;
    pRecord->mUnknown7C = 0x7F;
    pRecord->mUnknown80 = 0x7F;
    pRecord->mUnknown84 = 0x7F;
    pRecord->mUnknown88 = 0x7F;
    pRecord->mUnknown8C = 0x7F;
    pRecord->mUnknown90 = 0x7F;
    pRecord->mUnknown94 = 0x7F;
    pRecord->mUnknown98 = 0x7F;
    pRecord->mUnknown9C = 0x7F;
    pRecord->mUnknownA0 = 0;
    pRecord->mUnknownA4 = 7;
    pRecord->mUnknownA8 = 0;
    pRecord->mUnknownAC = 0;
    pRecord->mUnknownB0 = 0;
    pRecord->mUnknownB4 = 0;
    pRecord->mUnknownB8 = 0;
    pRecord->mUnknownBC = 0;
    pRecord->mUnknownC0 = 0;
    pRecord->mUnknown28 = 0xF;
}

/* Fetches a randomly chosen first and last name through the two name cursors
   opened by PlayerNamesOpen, and stores the upper-case form of the last name. */
void PlayerRecordRandomName(PlayerCreateRecord_t *pRecord)
{
    char *pLast = pRecord->mUnknown08;
    char *pFirst = pRecord->mUnknown04;
    char *pUpper = pRecord->mUnknown0C;
    unsigned int i;

    _PlayerCreateDb_sFirstNameCursor.mUnknown4 = SyncRandGetRange(0, _PlayerCreateDb_iFirstNameCount);
    TDbCompilePerformOp(0, "fetch from \x8a 'ANFP' into \x88\n", &_PlayerCreateDb_sFirstNameCursor, pFirst);
    _PlayerCreateDb_sLastNameCursor.mUnknown4 = SyncRandGetRange(0, _PlayerCreateDb_iLastNameCount);
    TDbCompilePerformOp(0, "fetch from \x8a 'ANLP' into \x88\n", &_PlayerCreateDb_sLastNameCursor, pLast);
    for (i = 0; i < 15; i++) {
        if (pLast) {
            pUpper[i] = toupper(pLast[i]);
        }
    }
}

void PlayerRecordRandomFace(PlayerCreateRecord_t *pRecord)
{
    QueryCursor cursor;
    QueryResult result;
    unsigned int skin = SyncRandGetRange(0, 12);

    pRecord->mUnknown28 = skin;
    cursor.mUnknown0 = 0;
    cursor.mUnknown4 = 0;
    cursor.mUnknown8 = -1;
    cursor.mUnknown12 = 0;
    TDbCompilePerformOp(&result, "use 'TATS' declare \x8a cursor for select * from 'ECAF' where 'IKSP' = \x85\n", &cursor, skin);
    cursor.mUnknown4 = SyncRandGetRange(0, result.mUnknown0);
    TDbCompilePerformOp(0,
                "fetch from \x8a 'CFRP' into \x82 and 'THLP' into \x82 and 'PTEP' into \x82 and 'XELP' into \x82 "
                "and 'HFFP' into \x82 and 'BEFP' into \x82 and 'AEFP' into \x82 and 'OMFP' into \x82 and 'PLFP' "
                "into \x82 and 'CJFP' into \x82 and 'YEFP' into \x82 and 'ONFP' into \x82 and 'RAHP' into \x82 "
                "and '1AHP' into \x82 and 'CHFP' into \x82 and 'PXSP' into \x82\n",
                &cursor, &pRecord->mUnknown2C, &pRecord->mUnknown38, &pRecord->mUnknown34, &pRecord->mUnknown30,
                &pRecord->mUnknown3C, &pRecord->mUnknown40, &pRecord->mUnknown44, &pRecord->mUnknown48,
                &pRecord->mUnknown4C, &pRecord->mUnknown50, &pRecord->mUnknown54, &pRecord->mUnknown58,
                &pRecord->mUnknown5C, &pRecord->mUnknown60, &pRecord->mUnknown64, &pRecord->mUnknown68);
    if (cursor.mUnknown0) {
        TDbSQLDestroyCursor(&cursor);
    }
}

void PlayerRecordRandomAttributes(PlayerCreateRecord_t *pRecord)
{
    QueryCursor cursor;
    QueryResult result;
    unsigned short count;

    cursor.mUnknown0 = 0;
    cursor.mUnknown4 = 0;
    cursor.mUnknown8 = -1;
    cursor.mUnknown12 = 0;
    TDbCompilePerformOp(&result,
                "use 'TATS' declare \x8a cursor for select * from 'YALP' inner join 'MAET' on 'YALP'.'DIGT' = "
                "'MAET'.'DIGT' where 'YALP'.'OPBP' = \x85 and 'MAET'.'PYTT' = \x82\n",
                &cursor, pRecord->mUnknown14, 0);
    count = result.mUnknown0;
    cursor.mUnknown4 = SyncRandGetRange(0, count);
    TDbCompilePerformOp(0,
                "fetch from \x8a 'TAHP' into \x82 and 'ROHP' into \x82 and 'RWEP' into \x82 and 'APSP' into \x82 "
                "and 'TRSP' into \x82 and 'TNPP' into \x82 and 'RAUP' into \x82 and 'LULP' into \x82 and 'WBEP' "
                "into \x82 and 'DNHP' into \x82 and 'DHRP' into \x82 and 'TRWP' into \x82 and 'LWLP' into \x82 "
                "and 'COSP' into \x82 and 'OHSP' into \x82 and 'TARP' into \x82 and 'OTAP' into \x82 and 'TLRP' "
                "into \x82 and 'OTLP' into \x82 and 'DBTP' into \x82 and 'DFTP' into \x82 and 'CDHP' into \x82 "
                "and 'RVOP' into \x82 and 'EGAP' into \x82\n",
                &cursor, &pRecord->mUnknown6C, &pRecord->mUnknown70, &pRecord->mUnknown74, &pRecord->mUnknown78,
                &pRecord->mUnknown7C, &pRecord->mUnknown80, &pRecord->mUnknown84, &pRecord->mUnknown88,
                &pRecord->mUnknown8C, &pRecord->mUnknown90, &pRecord->mUnknown94, &pRecord->mUnknown98,
                &pRecord->mUnknown9C, &pRecord->mUnknownA0, &pRecord->mUnknownA4, &pRecord->mUnknownA8,
                &pRecord->mUnknownAC, &pRecord->mUnknownB0, &pRecord->mUnknownB4, &pRecord->mUnknownB8,
                &pRecord->mUnknownBC, &pRecord->mUnknownC0, &pRecord->mUnknown1C, &pRecord->mUnknown20);
    cursor.mUnknown4 = SyncRandGetRange(0, count);
    TDbCompilePerformOp(0,
                "fetch from \x8a 'DPSP' into \x82 and 'IGAP' into \x82 and 'MUJP' into \x82 and 'HTCP' into \x82 "
                "and 'KTBP' into \x82 and 'KATP' into \x82 and 'SSPP' into \x82 and 'KLBP' into \x82 and 'VOCP' "
                "into \x82 and 'TFDP' into \x82 and 'PMIP' into \x82 and 'NSPP' into \x82 and 'LECP' into \x82 "
                "and 'LCUP' into \x82 and '1TGS' into \x82 and '2TGS' into \x82 and '3TGS' into \x82 and '4TGS' "
                "into \x82 and 'TGHP' into \x82 and 'TGWP' into \x82 and 'NAHP' into \x82 and 'TBYP' into \x82 "
                "and 'TLFP' into \x82\n",
                &cursor, &pRecord->mUnknownC4, &pRecord->mUnknownC8, &pRecord->mUnknownCC, &pRecord->mUnknownD0,
                &pRecord->mUnknownD4, &pRecord->mUnknownD8, &pRecord->mUnknownDC, &pRecord->mUnknownE0,
                &pRecord->mUnknownE4, &pRecord->mUnknownE8, &pRecord->mUnknownEC, &pRecord->mUnknownF0,
                &pRecord->mUnknownF4, &pRecord->mUnknownF8, &pRecord->mUnknownFC, &pRecord->mUnknown100,
                &pRecord->mUnknown104, &pRecord->mUnknown108, &pRecord->mUnknown10C, &pRecord->mUnknown110,
                &pRecord->mUnknown114, &pRecord->mUnknown118, &pRecord->mUnknown11C);
    pRecord->mUnknown18 = SyncRandGetRange(0, 100);
    if (cursor.mUnknown0) {
        TDbSQLDestroyCursor(&cursor);
    }
}

void PlayerRecordFixup(PlayerCreateRecord_t *pRecord)
{
    int dftp;
    int dbtp;
    int cdhp;

    pRecord->mUnknown10 = _PlayerCreateDb_aRecordGroups[pRecord->mUnknown14];
    pRecord->mUnknownA8 = 0;
    pRecord->mUnknownAC = 0;
    pRecord->mUnknownB0 = 0;
    pRecord->mUnknownB4 = 0;
    DbCursor rows;
    GearDbOpenType(&rows, 9);
    GearDbSeekId(&rows, pRecord->mUnknown7C, 0);
    if (GearDbGetGrsi(&rows) == 5) {
        pRecord->mUnknown7C = 0x53;
        pRecord->mUnknown78 = 1;
        pRecord->mUnknownB8 = 0;
        pRecord->mUnknownBC = 0;
    }
    GearDbClose(&rows);
    dftp = pRecord->mUnknownBC;
    dbtp = pRecord->mUnknownB8;
    cdhp = pRecord->mUnknownC0;
    if (dftp >= 2 && dftp <= 4) {
        pRecord->mUnknownBC = 5;
    }
    if (dbtp >= 2 && dbtp <= 4) {
        pRecord->mUnknownB8 = 5;
    }
    if (cdhp >= 2 && cdhp <= 4) {
        pRecord->mUnknownC0 = 5;
    }
    pRecord->mUnknown11C = gPlayerBodyTypePflt[pRecord->mUnknown118];
}

void PlayerRecordInsert(int handle, PlayerCreateRecord_t *pRecord, int team, int offset)
{
    TDbCompilePerformOp(0,
                "use 'TATS' insert into \x8c set 'DIGP' = \x82 and 'DIOP' = \x82 and 'ANFP' = \x88 and 'ANLP' = "
                "\x88 and 'DIGT' = \x82 and 'ITGT' = \x82 and 'YTRP' = \x82 and 'SOPP' = \x82 and 'OPBP' = \x82 "
                "and 'NEJP' = \x82 and 'RVOP' = \x82 and 'EGAP' = \x82 and 'CFRP' = \x82 and 'XELP' = \x82 and "
                "'PXSP' = \x82 and 'PTEP' = \x82 and 'LILP' = \x82 and 'DPSP' = \x82 and 'IGAP' = \x82 and 'MUJP' "
                "= \x82 and 'HTCP' = \x82 and 'KTBP' = \x82 and 'KATP' = \x82 and 'SSPP' = \x82 and 'KLBP' = \x82 "
                "and 'VOCP' = \x82 and 'TFDP' = \x82 and 'PMIP' = \x82 and 'NSPP' = \x82 and 'LECP' = \x82 and "
                "'LCUP' = \x82 and '1TGS' = \x82 and '2TGS' = \x82 and '3TGS' = \x82 and '4TGS' = \x82 and 'TGHP' "
                "= \x82 and 'TGWP' = \x82 and 'NAHP' = \x82 and 'TBYP' = \x82 and 'TLFP' = \x82 and 'THLP' = \x82 "
                "and 'RAHP' = \x82 and '1AHP' = \x82 and 'TAHP' = \x82 and 'ROHP' = \x82 and 'RWEP' = \x82 and "
                "'APSP' = \x82 and 'TRSP' = \x82 and 'TNPP' = \x82 and 'RAUP' = \x82 and 'LULP' = \x82 and 'WBEP' "
                "= \x82 and 'DNHP' = \x82 and 'DHRP' = \x82 and 'TRWP' = \x82 and 'LWLP' = \x82 and 'COSP' = \x82 "
                "and 'OHSP' = \x82 and 'TARP' = \x82 and 'OTAP' = \x82 and 'TLRP' = \x82 and 'OTLP' = \x82 and "
                "'DBTP' = \x82 and 'DFTP' = \x82 and 'CDHP' = \x82 and 'IKSP' = \x82 and 'HFFP' = \x82 and 'BEFP' "
                "= \x82 and 'AEFP' = \x82 and 'OMFP' = \x82 and 'PLFP' = \x82 and 'CJFP' = \x82 and 'YEFP' = \x82 "
                "and 'ONFP' = \x82 and 'CHFP' = \x82\n",
                handle, pRecord->mUnknown00, pRecord->mUnknown00, pRecord->mUnknown04, pRecord->mUnknown08, team,
                team, 2, pRecord->mUnknown10, pRecord->mUnknown14, pRecord->mUnknown18, pRecord->mUnknown1C,
                pRecord->mUnknown20, pRecord->mUnknown2C, pRecord->mUnknown30, pRecord->mUnknown68 + offset,
                pRecord->mUnknown34, pRecord->mUnknown24, pRecord->mUnknownC4, pRecord->mUnknownC8,
                pRecord->mUnknownCC, pRecord->mUnknownD0, pRecord->mUnknownD4, pRecord->mUnknownD8,
                pRecord->mUnknownDC, pRecord->mUnknownE0, pRecord->mUnknownE4, pRecord->mUnknownE8,
                pRecord->mUnknownEC, pRecord->mUnknownF0, pRecord->mUnknownF4, pRecord->mUnknownF8,
                pRecord->mUnknownFC, pRecord->mUnknown100, pRecord->mUnknown104, pRecord->mUnknown108,
                pRecord->mUnknown10C, pRecord->mUnknown110, pRecord->mUnknown114, pRecord->mUnknown118,
                pRecord->mUnknown11C, pRecord->mUnknown38, pRecord->mUnknown5C, pRecord->mUnknown60,
                pRecord->mUnknown6C, pRecord->mUnknown70, pRecord->mUnknown74, pRecord->mUnknown78,
                pRecord->mUnknown7C, pRecord->mUnknown80, pRecord->mUnknown84, pRecord->mUnknown88,
                pRecord->mUnknown8C, pRecord->mUnknown90, pRecord->mUnknown94, pRecord->mUnknown98,
                pRecord->mUnknown9C, pRecord->mUnknownA0, pRecord->mUnknownA4, pRecord->mUnknownA8,
                pRecord->mUnknownAC, pRecord->mUnknownB0, pRecord->mUnknownB4, pRecord->mUnknownB8,
                pRecord->mUnknownBC, pRecord->mUnknownC0, pRecord->mUnknown28, pRecord->mUnknown3C,
                pRecord->mUnknown40, pRecord->mUnknown44, pRecord->mUnknown48, pRecord->mUnknown4C,
                pRecord->mUnknown50, pRecord->mUnknown54, pRecord->mUnknown58, pRecord->mUnknown64);
}

}
