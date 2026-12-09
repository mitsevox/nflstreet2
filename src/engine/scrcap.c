/* Tiled screen capture (development tool). A viewport is rendered once whole and then once per
   tile of a width x height grid, with the frustum narrowed to that tile, and every frame is
   handed to the caller's save function under a numbered .bmp name.

   No code of this build uses it: SN's linker discarded both functions (no caller) and only
   their data remains, the constants and format strings in .rodata 0x802B19C8-0x802B1A08 and the
   nine zero words of file state in .sdata 0x803EBDF0-0x803EBE14. The file sits between hash.c
   and sound.cpp, where the Xbox prototype of this game keeps the two functions (0x259F10 and
   0x25A190, after its HashString 0x259EC0); the debug build of Madden NFL 2005 has the same two
   (0x7C2750, 0x7C29C0). Both of those are compiled without optimization, so the statements
   below are theirs one for one. The file name and the function and variable names are
   descriptive: no build keeps symbols for them (the only text is the "scrcap%02d-" default
   name). */

#include "engine/viewport.h"

extern int sprintf(char *pBuffer, const char *pFormat, ...);
extern char *strcpy(char *pDest, const char *pSrc);
extern char *strchr(const char *pString, int c);
extern unsigned int strlen(const char *pString);

static float _ScrCap_fTileWidth = 0.0f;
static float _ScrCap_fTileHeight = 0.0f;
static float _ScrCap_fTileX = 0.0f;
static float _ScrCap_fTileY = 0.0f;
static int _ScrCap_iCaptureNum = 0;
static float _ScrCap_fFovY = 0.0f;
static float _ScrCap_fAspect = 0.0f;
static float _ScrCap_fNear = 0.0f;
static float _ScrCap_fFar = 0.0f;

/* Narrow the viewport's frustum to the current tile and set it up for rendering. */
static void _ScrCapSetTile(Viewport_t *pViewport)
{
    Viewport_t *pObject;

    VptSetPerspective(pViewport, _ScrCap_fFovY, _ScrCap_fAspect, _ScrCap_fNear, _ScrCap_fFar);
    pObject = pViewport;
    pObject->mUnknown220 = (_ScrCap_fTileX + 1.0f) * _ScrCap_fTileWidth + pObject->mUnknown216;
    pObject->mUnknown216 = _ScrCap_fTileX * _ScrCap_fTileWidth + pObject->mUnknown216;
    pObject->mUnknown228 = (_ScrCap_fTileY + 1.0f) * _ScrCap_fTileHeight + pObject->mUnknown224;
    pObject->mUnknown224 = _ScrCap_fTileY * _ScrCap_fTileHeight + pObject->mUnknown224;
    if (pObject->mUnknown224 == 0.0f) {
        pObject->mUnknown224 = 0.0001f;
    }
    if (pObject->mUnknown228 == 0.0f) {
        pObject->mUnknown228 = 0.0001f;
    }
    VptSetUpRender(pViewport);
}

void ScrCapCapture(unsigned int width, unsigned int height, const char *pName, Viewport_t *pViewport,
                   float aspect, void (*pRender)(void), void (*pSave)(const char *pFileName))
{
    char *pDot;
    int length = 0;
    char name[64];
    float tilesDown;
    float tilesAcross;
    int tile = 0;

    _ScrCap_fFovY = pViewport->mUnknown204;
    _ScrCap_fAspect = aspect;
    _ScrCap_fNear = pViewport->mUnknown232;
    _ScrCap_fFar = pViewport->mUnknown236;
    if (pName != 0) {
        strcpy(name, pName);
        pDot = strchr(pName, '.');
        length = (pDot == 0) ? (int)strlen(name) : pDot - pName;
        name[length] = '-';
        length = length + 1;
    } else {
        _ScrCap_iCaptureNum = _ScrCap_iCaptureNum + 1;
        sprintf(name, "scrcap%02d-", _ScrCap_iCaptureNum);
        length = strlen(name);
    }
    tilesAcross = width;
    tilesDown = height;
    sprintf(&name[length], "00.bmp");
    if (pRender != 0) {
        pRender();
    }
    if (pSave != 0) {
        pSave(name);
    }
    VptSetPerspective(pViewport, _ScrCap_fFovY, _ScrCap_fAspect, _ScrCap_fNear, _ScrCap_fFar);
    _ScrCap_fTileWidth = (pViewport->mUnknown220 - pViewport->mUnknown216) / tilesAcross;
    _ScrCap_fTileHeight = (pViewport->mUnknown228 - pViewport->mUnknown224) / tilesDown;
    for (_ScrCap_fTileY = 0.0f; _ScrCap_fTileY < tilesDown; _ScrCap_fTileY = _ScrCap_fTileY + 1.0f) {
        for (_ScrCap_fTileX = 0.0f; _ScrCap_fTileX < tilesAcross; _ScrCap_fTileX = _ScrCap_fTileX + 1.0f) {
            tile = tile + 1;
            sprintf(&name[length], "%02d.bmp", tile);
            _ScrCapSetTile(pViewport);
            if (pRender != 0) {
                pRender();
            }
            if (pSave != 0) {
                pSave(name);
            }
        }
    }
    VptSetPerspective(pViewport, _ScrCap_fFovY, _ScrCap_fAspect, _ScrCap_fNear, _ScrCap_fFar);
}
