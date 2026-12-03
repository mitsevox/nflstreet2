/* Partial source: starts and stops every game-database module and runs the game-mode steps over the database tables. */

#include "engine/TDbCreate.h"
#include "engine/tdbext.h"
#include "engine/dbutil.h"
#include "engine/TDbLoad.h"

#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXTev.h>
#include <dolphin/mtx.h>
#include <dolphin/os.h>
#include <string.h>
#include "engine/DbNiomModeFuncs.h"
#include "game/DbUserSetCurrent.h"
#include "engine/llmodel.h"
#include "game/TDbCompilePerformOp.h"
#include "engine/texfile.h"
#include "game/Object_80235588.h"
#include "game/QueryStatus.h"

#include "engine/DbUserEntry.h"

#include "engine/DbNiomHandlers.h"
#include "game/Request_802329F0.h"

typedef struct Block_80233588 {
    int mUnknown0;
    char *mpUnknown4;
    int mUnknown8;
} Block_80233588;

int DbManagerCreateGameDb(Block_80233588 *p);
int DbManagerInitHook(void);

typedef struct ModelBlend_t {
    void *mpUnknown0;
    unsigned int mUnknown4;
    char mUnknown8[8];
    char mUnknown10[0x34];
} ModelBlend_t;

typedef struct ModelClusterModel_t {
    char mUnknown0[12];
    int *mpUnknown12;
    void *mpUnknown16;
} ModelClusterModel_t;

typedef struct ModelClusterObj_t {
    int mUnknown0;
    int mUnknown4;
} ModelClusterObj_t;

typedef struct ModelSwapStates_t {
    unsigned int mUnknown0[2];
    unsigned char mUnknown8[64];
} ModelSwapStates_t;

typedef struct ModelSwapList_t {
    unsigned int mUnknown0;
} ModelSwapList_t;

typedef struct ModelSwapModel_t {
    char mUnknown0[20];
    ModelSwapList_t *mpUnknown20;
} ModelSwapModel_t;

typedef struct ModelScreenBox_t {
    float mUnknown0;
    float mUnknown4;
    float mUnknown8;
    char mUnknown12[4];
    float mUnknown16;
    float mUnknown20;
    char mUnknown24[8];
} ModelScreenBox_t;

/* Record updated by 0x8023424C and searched by 0x80234394; partial layout. */
typedef struct ModelLodInstance_t {
    int mUnknown0;
    float mUnknown4;
    float mUnknown8;
    float mUnknown12;
    float mUnknown16;
    unsigned int mUnknown20;
    ModelLodSet_t *mpUnknown24;
    float *mpUnknown28;
    void *mpUnknown32;
    void *mpUnknown36;
} ModelLodInstance_t;

typedef struct ModelTexDesc_t {
    const char *mpUnknown0;
    char mUnknown4[16];
    void *mpUnknown20;
    struct ModelTexLib_t *mpUnknown24;
    void *mpUnknown28;
} ModelTexDesc_t;

typedef struct ModelTexLib_t {
    char mUnknown0[36];
    void *mpUnknown36;
} ModelTexLib_t;

typedef struct ModelMaterialEntry_t {
    char mUnknown0[8];
    short mUnknown8;
    char mUnknown10[2];
    const char *mpUnknown12;
    char mUnknown16[32];
} ModelMaterialEntry_t;

typedef struct ModelMaterialTable_t {
    int mUnknown0;
    ModelMaterialEntry_t *mpUnknown4;
} ModelMaterialTable_t;

typedef struct ModelMaterialModel_t {
    char mUnknown0[24];
    ModelMaterialTable_t *mpUnknown24;
} ModelMaterialModel_t;

typedef struct ModelMaterialList_t {
    unsigned int mUnknown0;
} ModelMaterialList_t;

typedef struct ModelFloatArray_t {
    unsigned int mUnknown0;
    float *mpUnknown4;
    int mUnknown8;
} ModelFloatArray_t;

typedef struct ModelPacket_t {
    int mUnknown0;
    int mUnknown4;
    int mUnknown8;
    void *mpUnknown12;
    int mUnknown16;
    ModelSwapStates_t mUnknown20;
    int mUnknown92;
    short mUnknown96[64];
    void *mpUnknown224;
    void *mpUnknown228;
    void *mpUnknown232[2];
} ModelPacket_t;

typedef struct ModelDrawContext_t {
    char mUnknown0[64];
    Mtx44 mUnknown64;
} ModelDrawContext_t;

typedef struct ModelTexChunkInfo_t {
    char mUnknown0[8];
    int mUnknown8;
} ModelTexChunkInfo_t;

typedef struct ModelTexSet_t {
    char mUnknown0[40];
    void *mpUnknown40;
    void *mpUnknown44;
} ModelTexSet_t;

typedef struct ModelTexOwner_t {
    char mUnknown0[88];
    ModelTexSet_t *mpUnknown88;
} ModelTexOwner_t;

typedef struct Table_803E96E8 {
    char mUnknown0[12];
    struct Group_803E96E8 *mpUnknown12;
} Table_803E96E8;

typedef struct Group_803E96E8 {
    char mUnknown0[12];
    unsigned short *mpUnknown12;
} Group_803E96E8;

typedef struct Range_80216190 {
    char mUnknown0[16];
    unsigned short mUnknown16;
    unsigned short mUnknown18;
} Range_80216190;

typedef struct Source_80235328 {
    char *mpUnknown0;
} Source_80235328;

typedef struct Owner_80235328 {
    char mUnknown0[8];
    Source_80235328 *mpUnknown8;
} Owner_80235328;

typedef struct Cache_8022F8A8 {
    unsigned short mUnknown0;
    char mUnknown2[2];
    int mUnknown4;
    int mUnknown8;
    void *mpUnknown12[2];
    void *mpUnknown20[2];
    void *mpUnknown28[2];
    union {
        int mWord;
        unsigned char mBytes[4];
    } mUnknown36;
    char mUnknown40[56];
    struct Cache_8022F8A8 *mpUnknown96;
    struct Cache_8022F8A8 *mpUnknown100;
} Cache_8022F8A8;

typedef struct Entry_802FB310 {
    int mUnknown0;
    int mUnknown4;
    int mUnknown8;
    int mUnknown12;
} Entry_802FB310;

extern char lbl_802B5D88[];
extern char lbl_802B5DB0[];
extern char lbl_802B6520[];
extern char lbl_802B7128[];
extern char lbl_802B7130[];
extern char lbl_802B7154[];
extern char lbl_802B715C[];
extern DbUserEntry_t _DbUser_aEntries[];
extern Entry_802FB310 _DbCache_aTables[];
extern int lbl_802FB3F8[];
extern void *lbl_803A2648[];
extern Table_803E96E8 lbl_803E96E8;
extern int _DbUser_iSize;
extern char *_DbUser_pFileName;
extern int _DbUser_iMode;
extern int _DbUser_iCurrent;
extern unsigned char _DbUser_iCount;
extern Cache_8022F8A8 *_DbCache_pList;
extern int _DbOccp_iHandlerTag;
extern int _DbOccp_iDb;
extern int lbl_803EC0F0;
extern void *lbl_803EC0F4;
extern int lbl_803ED020;
extern int lbl_803ED024;
extern const int _DbUser_aDbIds[2];

double fabs(double);

extern void MatPush(void);
extern void MatPushUnit(void);
extern void MatPop(void);
extern void MatCat(Mtx44 m);
extern void MatStore(Mtx44 m);
extern void MatLoadSlot(int a);
extern void *fn_801D2B7C(int size, int a, int b);
extern int fn_801D2BD0(void *p);
extern int ResLoad(void *pData, int index, int a);
extern int ResCopyToBuffer(void *pArchive, int id, void *pDest);
extern int ResUnLoad(void *pData, int index);
extern int ResIsLoaded(void *pData, int index);
extern int TDbExists(int handle);
extern int TDbSave(int handle, int a, int b);
extern int TDbTblDefaultDbPush(int a, int *pTable4, int *pTable8);
extern int TDbTblDefaultDbPop(void);
extern int TDbTblFindUnusedId(int handle, int *pTable);
extern int TDbTblExists(int handle, int table);
extern int TDbTblInfoSetPersistent(int handle, int table, int a);
extern int TDbRegisterHandler(void *pCallback, int tag);
extern int TDbUnregisterHandler(int tag);
extern void LLTexCopyFlush(void *pDst, void *pSrc, unsigned int size);
extern void TMModelResRelocate(void *p);
extern void *TMModelResGetChunk(void *p, unsigned int tag, void *pOut);
extern void TMModelReset(void *p);
extern void TMModelClone(void *pDst, void *pSrc);
extern void TMModelBindModelRes(void *p, void *pData);
extern void TMModelRemapMaterials(void *p, void *pRef);
extern void TMModelRemapClusters(void *p, void *q);
extern void TMModelResetChannels(void *p);
extern void TMModelAllocChannels(void *p);
extern void TMModelFreeChannels(void *p);
extern void TMModelAddExtent(void *p, void *q, int a, int b);
extern void TMMaterialBindTextureClut(const char *pName, void *pTexture, void *pPalette);
extern void TMMaterialBindShader(int handle);
extern void TMMaterialListAlloc(void *p, int a);
extern void TMMaterialListFree(void *p);
extern void TMMaterialListSelect(void *p, int a);
extern void TMRenderBindModel(void *p);
extern void TMRenderBindClusterObj(void *p);
extern void TMRenderBindMaterialList(void *p);
extern void TMRenderGeomList(short *pValues, int count);
extern void TMRenderGeomListDirect(short *pValues, int count);
extern int TMShaderLibGetShader(const char *pName);
extern void TMTexLibLoad(void *p, int a);
extern void TMTexLibUnload(void *p);
extern void *TMTexLibGetTextureByTexNode(void *p);
extern void *TMTexLibGetClutByTexNode(void *p, int a);
extern void TMClusterObjInitObj(void *p);
extern void TMClusterObjAllocMatrices(ModelClusterObj_t *pJoints, int a);
extern void TMClusterObjSynthesizeMatrices(ModelClusterObj_t *pJoints, void *p, int *q, void *pPose);
extern void TMClusterObjSynthesizeMatricesSlerp(ModelClusterObj_t *pJoints, void *p, int *q, void *pPose, unsigned char *pFlags);
extern void TMTevSetTevOp(int a, int b, int c);
extern void TMClipProjection(int a);
extern void TMClipMatrix(int a);
extern void TMClipMatrixWorld(int a, void *p, void *q);
extern unsigned int TMClipBBox(void *p, void *q, int a);
extern void TMClipResetExtent(void *p);
extern void TMBufferNew(void *p, int a, int b);
extern void TMBufferDelete(void *p);
extern void TMBufferReset(void *p);
extern void TMBlendSetWeights(short *pValues, int count);
extern void TMBlendBegin(void *p);
extern void TMBlendEnd(void);
extern void TMBlendBindModel(void *p);
extern void TMBlendGeomAll(void);
extern Range_80216190 *TMSwapGetState(Group_803E96E8 *pGroup, int a, int key);
extern int TMSwapGetGeomRefs(ModelSwapList_t *pList, short *pOut, unsigned int index, int value);
extern int DbOcmtModuleInit(void);
extern void DbOcmtModuleShutdown(void);
extern int DbOptionsModuleInit(void);
extern void DbOptionsModuleShutdown(void);
extern int DbNiomEndMode(void);
extern int DbNiomReadOnce(int a, int b);
extern void DbNiomSetModeFuncs(DbNiomModeFuncs_t *pFuncs);
extern void DbNiomClearModeFuncs(void);
extern int DbNiomModeLoad(void **ppData, void *p);
extern int DbNiomModeReset(int a, int b);
extern int DbYalpModuleInit(void);
extern int DbYalpModuleShutdown(void);
extern int DbSplpModuleInit(void);
extern void DbSplpModuleShutdown(void);
extern int DbMttsModuleInit(int a);
extern void DbMttsModuleShutdown(void);
extern int DbSrptModuleInit(int a);
extern void DbSrptModuleShutdown(void);
extern int DbSrptDeleteUnflaggedTeams(int a);
extern int DbSrptDeleteUnflaggedTypedTeams(int a);
extern int DbUslpModuleInit(void);
extern int DbUslpModuleShutdown(void);
extern int DbThcdModuleInit(void);
extern void DbThcdModuleShutdown(void);
extern int DbFnigModuleInit(int *p);
extern void DbFnigModuleShutdown(void);
extern int DbResetGameInfo(void);
extern int DbFnigSetHomeTeam(int a);
extern int DbFnigSetAwayTeam(int a);
extern int DbRunUpdateChain(int a, int b, unsigned char *p, int *pA, int *pB);
extern int DbRunLoadChain(void);
extern int DbLeagueModuleInit(void);
extern void DbLeagueModuleShutdown(void);
extern int DbLeagueLoad(void);
extern int DbEvasModuleInit(void);
extern void DbEvasModuleShutdown(void);
extern int DbTatsCopyAllTables(int a, int b, int c);
extern signed char DbUserFindIndex(int key);
extern int DbUserGetDb(int key);
extern int DbCacheCreate(int key, Cache_8022F8A8 **ppCache);
extern int DbCacheCopyRows(unsigned short id, int a, int b, int c, int d, int e, int f);
extern void ModelDrawContextReset(void *p);
struct TMRenderState_t;
struct TMGeomNode_t;
extern void ModelObjEnvMapTexCoords(struct TMRenderState_t *pState, struct TMGeomNode_t *pNode);
extern void fn_80236F00(void);

void DbOccpUpdateHandler(void *p, int mode, unsigned char *pDone);
int DbManagerEnterMode0(void);
int DbManagerEnterMode1(void);
int DbManagerMode1Leave(void);
int DbManagerMode2Leave(void);
void DbManagerGetModeFuncs(int mode, DbNiomModeFuncs_t *pFuncs);
int DbManagerLoadGameDb(void **ppData, void *p);
int DbManagerSaveGameDb(int a, int b);
int DbManagerDestroyGameDb(void);
int ModelSwapBuildGeomList(short *pOut, ModelSwapModel_t *pModel, ModelSwapStates_t *pValues);
void ModelSwapReset(ModelSwapStates_t *pValues);
float ModelBoxArea(ModelScreenBox_t *pBox);
unsigned int ModelProjectBBox(float *pBox, void *m, void *p, void *q);
extern int TMClipVertex(float *pNdc, float *pClip, float *pPos);
void ModelBoxClip(ModelScreenBox_t *pBox);
int ModelLodSelectBySize(ModelLodSet_t *pObject, float value);
ModelTexDesc_t *ModelTexDescFind(ModelTexDesc_t *pDescs, const char *pName);
void ModelMaterialBindTexture(void *p, int a, int b, ModelTexDesc_t *pA, ModelTexDesc_t *pB, int c);
void ModelPacketSetDirty(ModelPacket_t *pPart, int mask);
void ModelPacketSetModel(ModelPacket_t *pPart, void *pRecord);
void ModelPacketUpdateGeomList(ModelPacket_t *pPart);
void ModelTexLoadEx(int a, ModelTexSet_t *pSprite, int c, int d, const char *pName, int e);


































































































































/* prototypes of the db functions in 0x8022F428-0x802355E4 (dbuser.c to cu_802336C4.c) */
int DbUserFindIdByDb(int key);
int DbUserSetCurrent(int value);
int DbUserSelect(int value);
int DbUserGetCurrent(void);
int DbUserOpenDatabases(void);
int DbUserPostLoad(int a);
int DbUserCloseDatabases(void);
int DbUserSetName(int value, char *pName);
unsigned short DbCacheNewId(void);
Cache_8022F8A8 *DbCacheFindById(unsigned short id);
Cache_8022F8A8 *DbCacheFindByDb(int key);
int DbCacheDestroy(Cache_8022F8A8 *pCache);
int DbCacheGetTableId(int index);
int DbCacheOpen(int key, unsigned short *pId);
int DbCacheClose(unsigned short id);
int DbCacheCopy(int a, int b, int c, int key, int e, int f);
int DbOccpModuleInit(int handle);
void DbOccpModuleShutdown(void);
int DbOccpQueryNone(void);
int DbManagerInitModules(void);
void DbManagerShutdownModules(void);
int DbManagerPushGameDb(void);
int DbManagerPopGameDb(void);
int DbManagerInit(struct Request_802329F0 *p);
int DbManagerShutdown(void);
int DbManagerLoad(void **ppData, void *p);
int DbManagerSave(int a, int b);
int DbManagerEnterMode0(void);
int DbManagerMode0Leave(void);
int DbManagerMode0Load(void);
int DbManagerMode0Save(void);
int DbManagerMode0Finish(void);
int DbManagerMode0Abort(void);
int DbManagerEnterMode1(void);
int DbManagerMode1Leave(void);
int DbManagerMode1Load(void);
int DbManagerMode1Save(void);
int DbManagerMode1Finish(void);
int DbManagerMode1Abort(void);
int DbManagerEnterMode2(int *pRecord0, int *pRecord1);
int DbManagerMode2Leave(void);
int DbManagerMode2Load(void);
int DbManagerMode2Save(int a, int b);
int DbManagerMode2Finish(void);
int DbManagerMode2Abort(void);
void DbManagerGetModeFuncs(int mode, DbNiomModeFuncs_t *pFuncs);
int DbManagerResultAccept(int a, int b, unsigned char *pDone);
int DbManagerResultRecord(void);
int DbManagerResultFinish(void);
int DbManagerCreateGameDb(Block_80233588 *p);
int DbManagerLoadGameDb(void **ppData, void *p);
int DbManagerSaveGameDb(int a, int b);
int DbManagerDestroyGameDb(void);
int DbManagerInitHook(void);
void ModelBlendInit(ModelBlend_t *pBlock, void *pSource, int a);
void ModelBlendFree(ModelBlend_t *pBlock);
void ModelBlendUpdate(ModelBlend_t *pBlock, short *pValues, int count);
void ModelClusterBuildMatrices(ModelClusterModel_t *pModel, ModelClusterObj_t *pJoints, void *pPose, unsigned int mask);
void ModelClusterBuildMatricesSlerp(ModelClusterModel_t *pModel, ModelClusterObj_t *pJoints, void *pPose, unsigned int mask, unsigned char *pFlags);
void ModelClusterInit(void *pJoints, int a, int b);
void ModelClusterFree(void *pJoints);
void ModelClusterSetSkeleton(void *pJoints, void *pSkeleton);
void ModelClusterBeginPose(void);
int ModelSwapBuildGeomList(short *pOut, ModelSwapModel_t *pModel, ModelSwapStates_t *pValues);
void ModelSwapReset(ModelSwapStates_t *pValues);
void ModelSwapSetState(void *p, int index, int value);
void ModelLodBindData(ModelLod_t *pLod, void *pData, void *p);
void ModelLodLoadRes(ModelLodSet_t *pObject, ModelLod_t *pLods, const char *pName, int a, void *pData, void *p);
void ModelLodLoad(ModelLodSet_t *pObject, ModelLod_t *pLods, const char *pName, int a, void *pArchive, AnimSkeleton_t *pSkeleton, void **ppData, int load);
void ModelLodUnload(ModelLodSet_t *pObject);
float ModelBoxArea(ModelScreenBox_t *pBox);
void ModelBoxClip(ModelScreenBox_t *pBox);
int ModelLodSelectBySize(ModelLodSet_t *pObject, float value);
int ModelLodSelectByBox(ModelLodSet_t *pObject, void *pBox);
ModelLodModel_t *ModelLodGetModel(ModelLodSet_t *pObject, int index);
void ModelLodInstancesInit(void);
void ModelLodInstancesShutdown(void);
void ModelLodAddInstance(void *p);
void ModelLodRemoveInstance(void *p);
void ModelLodRateInstance(ModelLodInstance_t *p, int *pCounts, ModelScreenBox_t *pClip);
int ModelLodDemoteInstance(ModelLodInstance_t **ppList, unsigned int count, int key);
void ModelSetMaterialLib(void *p);
void ModelLodSetBudgets(void *pSource, int count);
ModelTexDesc_t *ModelTexDescFind(ModelTexDesc_t *pDescs, const char *pName);
void ModelTexDescBindModel(ModelMaterialList_t *pObject, ModelMaterialModel_t *pModel, ModelTexDesc_t *pDescs);
void ModelMaterialBindTexture(void *p, int a, int b, ModelTexDesc_t *pA, ModelTexDesc_t *pB, int c);
void ModelTexDescLoad(void *pData, ModelTexDesc_t *pDesc, int a, int b);
void ModelTexDescUnload(ModelTexDesc_t *pDesc);
void ModelMaterialListAlloc(void *p, int a);
void ModelMaterialListFree(void *p);
void ModelPassShadersInit(int a);
void ModelPassShadersClear(void);
void ModelFloatArrayFree(ModelFloatArray_t *pArray);
void ModelFloatArraySetMode(ModelFloatArray_t *pArray, int value);
void ModelPacketSetDirty(ModelPacket_t *pPart, int mask);
void ModelPacketInit(ModelPacket_t *pPart, int a);
void ModelPacketFree(ModelPacket_t *pPart);
void ModelPacketSetModel(ModelPacket_t *pPart, void *pRecord);
void ModelPacketSetBlendModel(ModelPacket_t *pPart, ModelBlend_t *pBlock);
void ModelDrawContextInit(void *p);
void ModelDrawContextBegin(void *p);
void ModelDrawContextSetMatrix(ModelDrawContext_t *pObject, Mtx44 a, Mtx44 b);
int ModelDrawContextFinish(void *p);
void ModelPacketUpdateGeomList(ModelPacket_t *pPart);
void ModelPacketDraw(int a, ModelPacket_t *pPart, int mode);
void ModelPacketSetClusterObj(ModelPacket_t *pPart, void *p);
void ModelPacketSetFloatArray(ModelPacket_t *pPart, void *p);
void ModelPacketSetMaterialList(ModelPacket_t *pPart, int index, void *p);
void ModelClipBBox(void *pIn, void *pOut);
unsigned int ModelProjectBBox(float *pBox, void *m, void *p, void *q);
void ModelPacketSetMode(void *p, int a);
void ModelDrawContextSetMode(void *p, int a);
void ModelDrawContextSetClipFlags(void *p, unsigned int a);
void ModelTexLoad(int a, ModelTexSet_t *pSprite, const char *pName, int b);
void ModelTexLoadEx(int a, ModelTexSet_t *pSprite, int c, int d, const char *pName, int e);
void ModelTexUnload(ModelTexSet_t *pSprite, int keep);
void ModelTexCopyImage(ModelTexOwner_t *pHolder, int index, void *pData, unsigned char sourceIndex);
void ModelTexCopyPalette(ModelTexSet_t *pSprite, int index, void *pData, unsigned char sourceIndex, int offset);
void ModelObjEnvMapSwapState(Owner_80235328 *pOwner, int key);
void ModelObjSetLightParamsNop(void *p);
void ModelObjSetLightColorsNop(void *p);
void ModelObjSetTextureFlagsNop(Object_80235588 *p, int flags);
void ModelObjSetFlags(Object_80235588 *p, int flags);
void ModelObjClearFlags(Object_80235588 *p, int flags);
void ModelObjSetSwapStateFromFlags(Object_80235588 *p, int flags);
void ModelObjSetSwapState(Object_80235588 *p, int mode);
void ModelObjInit(Object_80235588 *p, int a);

static DbNiomHandlers_t _DbManager_Handlers = { DbManagerShutdown, DbManagerLoad, DbManagerSave };
static int _DbManager_aResultFuncs[3] = { (int)DbManagerResultAccept, (int)DbManagerResultRecord, (int)DbManagerResultFinish };
static int _DbManager_aSaveTables[3] = { 0x45564153, 0x45564153, -1 };
static int _DbManager_aOptionTables[3] = { 0x54504F53, 0x54504F47, -1 };
static DbNiomModeFuncs_t _DbManager_Mode0Funcs = { DbManagerMode0Leave, DbManagerMode0Load, DbManagerMode0Save, DbManagerMode0Finish, DbManagerMode0Abort };
static DbNiomModeFuncs_t _DbManager_Mode1Funcs = { DbManagerMode1Leave, DbManagerMode1Load, DbManagerMode1Save, DbManagerMode1Finish, DbManagerMode1Abort };
static DbNiomModeFuncs_t _DbManager_Mode2Funcs = { DbManagerMode2Leave, DbManagerMode2Load, DbManagerMode2Save, DbManagerMode2Finish, DbManagerMode2Abort };

int DbManagerInitModules(void)
{
    int err;

    if ((err = DbEvasModuleInit()) != 0) {
        return err;
    }
    if ((err = DbOptionsModuleInit()) != 0) {
        return err;
    }
    if ((err = DbOcmtModuleInit()) != 0) {
        return err;
    }
    if ((err = DbLeagueModuleInit()) != 0) {
        return err;
    }
    if ((err = DbSplpModuleInit()) != 0) {
        return err;
    }
    if ((err = DbMttsModuleInit(0)) != 0) {
        return err;
    }
    if ((err = DbSrptModuleInit(0)) != 0) {
        return err;
    }
    if ((err = DbYalpModuleInit()) != 0) {
        return err;
    }
    if ((err = DbThcdModuleInit()) != 0) {
        return err;
    }
    if ((err = DbUslpModuleInit()) != 0) {
        return err;
    }
    return DbFnigModuleInit(_DbManager_aResultFuncs);
}

void DbManagerShutdownModules(void)
{
    DbFnigModuleShutdown();
    DbUslpModuleShutdown();
    DbThcdModuleShutdown();
    DbYalpModuleShutdown();
    DbSrptModuleShutdown();
    DbMttsModuleShutdown();
    DbSplpModuleShutdown();
    DbLeagueModuleShutdown();
    DbOcmtModuleShutdown();
    DbOptionsModuleShutdown();
    DbEvasModuleShutdown();
}

int DbManagerPushGameDb(void)
{
    return TDbTblDefaultDbPush(0x454D4147, _DbManager_aOptionTables, _DbManager_aSaveTables);
}

int DbManagerPopGameDb(void)
{
    return TDbTblDefaultDbPop();
}

int DbManagerInit(struct Request_802329F0 *p)
{
    int result;
    DbNiomSetHandlers(&_DbManager_Handlers);
    result = DbManagerCreateGameDb((Block_80233588 *)&p->mSize);
    if (result == 0) {
        result = DbManagerPushGameDb();
        if (result == 0) {
            result = DbManagerInitHook();
            if (result == 0) {
                result = DbCacheCopy(1023, 0x54415453, 1, 0x454D4147, 0x04000000, 0);
                if (result == 0) {
                    result = DbNiomBeginMode(&p->mMode);
                    if (result == 0) {
                        result = DbManagerInitModules();
                        if (result == 0) {
                            result = DbManagerEnterMode0();
                        }
                    }
                }
            }
        }
    }
    return result;
}

int DbManagerShutdown(void)
{
    int err;

    DbManagerShutdownModules();
    err = DbManagerPopGameDb();
    if (TDbExists(0x454D4147) == 0) {
        if (err == 0) {
            err = DbManagerDestroyGameDb();
        } else {
            DbManagerDestroyGameDb();
        }
    }
    return err;
}

int DbManagerLoad(void **ppData, void *p)
{
    DbNiomModeFuncs_t funcs;
    int mode;
    int err;

    DbManagerShutdownModules();
    if ((err = DbManagerLoadGameDb(ppData, p)) != 0) {
        return err;
    }
    if ((err = DbManagerInitModules()) != 0) {
        return err;
    }
    mode = 0;
    if ((err = TDbCompilePerformOp(0, "select 'ASCM' into \202 from 'NIOM'\n", &mode)) != 0) {
        return err;
    }
    DbManagerGetModeFuncs(mode, &funcs);
    DbNiomSetModeFuncs(&funcs);
    return DbNiomModeLoad(ppData, p);
}

int DbManagerSave(int a, int b)
{
    struct QueryCursor cursor;
    int mode;
    int id;
    int err = TDbCompilePerformOp(0, "select 'ASCM' into \202 from 'NIOM'\n", &mode);

    if (err == 0) {
        if (mode != 2) {
            cursor.mUnknown0 = 0;
            cursor.mUnknown4 = 0;
            cursor.mUnknown8 = -1;
            cursor.mUnknown12 = 0;
            err = TDbCompilePerformOp(0, "declare \212 cursor for select * from 'LBAT' where ('OIFT' = \202)\n", &cursor, 1);
            if (err == 0) {
                do {
                    err = TDbCompilePerformOp(0, "fetch from \212 'FERT' into \202\n", &cursor, &id);
                    if (err != 0) {
                        break;
                    }
                    err = TDbCompilePerformOp(0, "delete from \214\n", id);
                } while (err == 0);
            }
            if (QUERY_STATUS_ACCEPTED(err) == 1) {
                if (cursor.mUnknown0 != 0) {
                    err = TDbSQLDestroyCursor(&cursor);
                } else {
                    err = 0;
                }
            } else if (cursor.mUnknown0 != 0) {
                TDbSQLDestroyCursor(&cursor);
            }
        }
        if (err == 0) {
            cursor.mUnknown0 = 0;
            cursor.mUnknown4 = 0;
            cursor.mUnknown8 = -1;
            cursor.mUnknown12 = 0;
            err = TDbCompilePerformOp(0, "declare \212 cursor for select * from 'LBAT' where ('EPFT' = \202)\n", &cursor, 0);
            if (err == 0) {
                do {
                    err = TDbCompilePerformOp(0, "fetch from \212 'FERT' into \202\n", &cursor, &id);
                    if (err != 0) {
                        break;
                    }
                    if (TDbTblExists(0, id) == 0) {
                        err = TDbTblInfoSetPersistent(0, id, 0);
                    }
                } while (err == 0);
            }
            if (QUERY_STATUS_ACCEPTED(err) == 1) {
                if (cursor.mUnknown0 != 0) {
                    err = TDbSQLDestroyCursor(&cursor);
                } else {
                    err = 0;
                }
            } else if (cursor.mUnknown0 != 0) {
                TDbSQLDestroyCursor(&cursor);
            }
            if (err == 0) {
                err = DbNiomModeReset(a, b);
            }
        }
    }
    return err;
}

int DbManagerEnterMode0(void)
{
    DbNiomSetModeFuncs(&_DbManager_Mode0Funcs);
    return TDbCompilePerformOp(0, "update 'NIOM' set 'ASCM' = \202\n", 0);
}

int DbManagerMode0Leave(void)
{
    int err = TDbCompilePerformOp(0, "update 'NIOM' set 'ASPM' = \202 and 'ASCM' = \202\n", 0, 4);

    if (err == 0) {
        DbNiomClearModeFuncs();
    }
    return err;
}

int DbManagerMode0Load(void)
{
    return 0;
}

int DbManagerMode0Save(void)
{
    return 0;
}

int DbManagerMode0Finish(void)
{
    int err = DbManagerMode0Leave();

    if (err == 0) {
        err = DbManagerEnterMode1();
    }
    return err;
}

int DbManagerMode0Abort(void)
{
    return 0;
}

int DbManagerEnterMode1(void)
{
    DbNiomSetModeFuncs(&_DbManager_Mode1Funcs);
    return TDbCompilePerformOp(0, "update 'NIOM' set 'ASCM' = \202\n", 1);
}

int DbManagerMode1Leave(void)
{
    int err = TDbCompilePerformOp(0, "update 'NIOM' set 'ASPM' = \202 and 'ASCM' = \202\n", 1, 4);

    if (err == 0) {
        DbNiomClearModeFuncs();
    }
    return err;
}

int DbManagerMode1Load(void)
{
    return 0;
}

int DbManagerMode1Save(void)
{
    return 0;
}

int DbManagerMode1Finish(void)
{
    return DbManagerMode1Leave();
}

int DbManagerMode1Abort(void)
{
    int mode;
    int err = TDbCompilePerformOp(0, "select 'ASPM' into \202 from 'NIOM'\n", &mode);

    if (err == 0) {
        if (mode == 4) {
            err = DbNiomEndMode();
        } else {
            err = DbManagerMode1Leave();
            if (err == 0) {
                err = DbManagerEnterMode0();
            }
        }
    }
    return err;
}

int DbManagerEnterMode2(int *pRecord0, int *pRecord1)
{
    unsigned char flag;
    unsigned char result;
    int id0;
    int id1;
    unsigned int i;
    int err;

    DbNiomSetModeFuncs(&_DbManager_Mode2Funcs);
    err = TDbCompilePerformOp(0, "select 'PNIG' into \203 from 'FNIG'\n", &flag);
    if (err == 0) {
        if (flag == 0) {
            err = DbSrptDeleteUnflaggedTypedTeams(0x07000000);
            if (err == 0) {
                err = DbSrptDeleteUnflaggedTeams(0x04000000);
                if (err == 0) {
                    err = DbNiomReadOnce(0x07000000, 0x03000000);
                    if (err == 0) {
                        err = DbLeagueLoad();
                    }
                }
            }
            id0 = 0;
            id1 = 0;
            if (err == 0 && (err = TDbCompilePerformOp(0, "select 'DIGT' into \202 from 'MTTS' where ('UNLS' = \202)\n", &id0, 0)) == 0
                && (err = TDbCompilePerformOp(0, "select 'DIGT' into \202 from 'MTTS' where ('UNLS' = \202)\n", &id1, 1)) == 0
                && (err = DbFnigSetHomeTeam(id0)) == 0 && (err = DbFnigSetAwayTeam(id1)) == 0) {
                for (i = 0; i <= 13; i++) {
                    TDbCompilePerformOp(0, "select 'DIGP' into \205 from 'YALP' where 'DIOP' = \205 and 'DIGT' = \205\n", &pRecord0[i], pRecord0[i], id0);
                }
                for (i = 0; i <= 13; i++) {
                    TDbCompilePerformOp(0, "select 'DIGP' into \205 from 'YALP' where 'DIOP' = \205 and 'DIGT' = \205\n", &pRecord1[i], pRecord1[i], id1);
                }
                if (err == 0) {
                    err = DbRunUpdateChain(flag, 0, &result, pRecord0, pRecord1);
                }
            }
        }
        if (err == 0) {
            err = TDbCompilePerformOp(0, "update 'NIOM' set 'ASCM' = \202\n", 2);
        }
    }
    return err;
}

int DbManagerMode2Leave(void)
{
    struct QueryCursor cursor;
    int id;
    int dead = 0;
    int err = TDbCompilePerformOp(0, "use 'TATS' declare \212 cursor for select 'DIGT' from 'MAET' where 'PYTT' = \202 or 'PYTT' = \202\n", &cursor, 6, 5);

    if (err == 0) {
        int *pId = &id;
        for (;;) {
            err = TDbCompilePerformOp(0, "fetch from \212 'DIGT' into \205\n", &cursor, pId);
            if (err != 0) {
                break;
            }
            err = TDbCompilePerformOp(0, "use 'TATS' delete from 'YALP' where 'DIGT' = \202\n", id);
            if (err != 0) {
                break;
            }
        }
    }
    if (QUERY_STATUS_ACCEPTED(err) == 1) {
        if (cursor.mUnknown0 != 0) {
            err = TDbSQLDestroyCursor(&cursor);
        } else {
            err = 0;
        }
    } else if (cursor.mUnknown0 != 0) {
        TDbSQLDestroyCursor(&cursor);
    }
    if (err == 0) {
        err = TDbCompilePerformOp(0, "use 'TATS' delete from 'MAET' where 'PYTT' = \202 or 'PYTT' = \202\n", 6, 5);
        /* FAKEMATCH: dead increment of an unused counter; its compare gives the target's status-copy-first schedule, nothing reads dead. */
        if (err != 0) dead++;
        if (QUERY_STATUS_ACCEPTED(err) == 1) {
            err = 0;
        }
        if (err == 0) {
            err = TDbCompilePerformOp(0, "update 'NIOM' set 'ASPM' = \202 and 'ASCM' = \202\n", 2, 4);
            if (err == 0) {
                DbNiomClearModeFuncs();
            }
        }
    }
    return err;
}

int DbManagerMode2Load(void)
{
    return 0;
}

int DbManagerMode2Save(int a, int b)
{
    int err = TDbCompilePerformOp(0, "update 'NIOM' set 'ASPM' = \202 and 'ASCM' = \202\n", 4, 1);

    if (err == 0) {
        err = TDbCompilePerformOp(0, "update 'FNIG' set 'PNIG' = \203\n", 1);
    }
    if (err == 0) {
        err = DbManagerSaveGameDb(a, b);
    }
    if (err == 0) {
        err = TDbCompilePerformOp(0, "update 'NIOM' set 'ASPM' = \202 and 'ASCM' = \202\n", 1, 2);
    } else {
        TDbCompilePerformOp(0, "update 'NIOM' set 'ASPM' = \202 and 'ASCM' = \202\n", 1, 2);
    }
    if (err == 0) {
        err = TDbCompilePerformOp(0, "update 'FNIG' set 'PNIG' = \203\n", 0);
    } else {
        TDbCompilePerformOp(0, "update 'FNIG' set 'PNIG' = \203\n", 0);
    }
    return err;
}

int DbManagerMode2Finish(void)
{
    int mode;
    int err = TDbCompilePerformOp(0, "select 'RTQG' into \202 from 'FNIG'\n", &mode);

    if (err == 0) {
        if (mode == 6) {
            err = DbRunLoadChain();
        }
        if (err == 0) {
            err = DbResetGameInfo();
            if (err == 0) {
                err = DbManagerMode2Leave();
                if (err == 0) {
                    err = DbManagerEnterMode0();
                }
            }
        }
    }
    return err;
}

int DbManagerMode2Abort(void)
{
    int err = DbManagerMode2Leave();

    if (err == 0) {
        err = DbManagerEnterMode0();
    }
    return err;
}

void DbManagerGetModeFuncs(int mode, DbNiomModeFuncs_t *pFuncs)
{
    switch (mode) {
    case 0:
        *pFuncs = _DbManager_Mode0Funcs;
        break;
    case 1:
        *pFuncs = _DbManager_Mode1Funcs;
        break;
    case 2:
        *pFuncs = _DbManager_Mode2Funcs;
        break;
    }
}

int DbManagerResultAccept(int a, int b, unsigned char *pDone)
{
    *pDone = 1;
    return 0;
}

int DbManagerResultRecord(void)
{
    return 0;
}

int DbManagerResultFinish(void)
{
    return 0;
}

int DbManagerCreateGameDb(Block_80233588 *p)
{
    int err = TDbCreate(0x454D4147, p->mUnknown0);

    if (err != 0) {
        return err;
    }
    err = TDbExtLoadFromResource(0x454D4147, p->mpUnknown4, p->mUnknown8, 3);
    if (err != 0) {
        return err;
    }
    return DbTatsCopyAllTables(0x454D4147, 0x4C424154, 0x534C4654);
}

int DbManagerLoadGameDb(void **ppData, void *p)
{
    int err = TDbLoad(0x454D4147, (int)ppData, 3, (int)p);

    if (err != 0) {
        return err;
    }
    return DbTatsCopyAllTables(0x454D4147, 0x4C424154, 0x534C4654);
}

int DbManagerSaveGameDb(int a, int b)
{
    return TDbSave(0x454D4147, a, b);
}

int DbManagerDestroyGameDb(void)
{
    return TDbDestroy(0x454D4147);
}

int DbManagerInitHook(void)
{
    return 0;
}
