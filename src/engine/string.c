/* C string library: copy, append, compare (also without case), search, length, tokenizing (not linked
   in this game), bounded copy that always terminates, and in-place upper-casing. */

#include <string.h>
#include "engine/ctype.h"

#define CTYPE(c) ((gCtypeCharacterClasses + 1)[(unsigned char)(c)])


char *strcpy(char *pDest, const char *pSource)
{
    char *pOut = pDest;

    for (;;) {
        if ((*pOut++ = *pSource++) == 0) {
            break;
        }
    }
    return pDest;
}

char *strncpy(char *pDest, const char *pSource, size_t size)
{
    char *pOut = pDest;

    if (size == 0 || pDest == pSource) {
        return pDest;
    }
    while ((*pOut++ = *pSource++) != 0 && --size) {
    }
    return pDest;
}

char *strcat(char *pDest, const char *pSource)
{
    char *pOut = pDest;

    for (; *pOut++;) {
    }
    pOut--;
    for (;;) {
        if ((*pOut++ = *pSource++) == 0) {
            break;
        }
    }
    return pDest;
}

char *strncat(char *pDest, const char *pSource, size_t size)
{
    char *pStart = pDest;

    while (*pDest) {
        pDest++;
    }
    while (size--) {
        if ((*pDest++ = *pSource++) == 0) {
            break;
        }
        if (size == 0) {
            *pDest = 0;
        }
    }
    return pStart;
}

int strcmp(const char *pString1, const char *pString2)
{
    if (pString1 == pString2) {
        return 0;
    }
    while (*pString1 == *pString2++) {
        if (*pString1++ == 0) {
            return 0;
        }
    }
    return *pString1 - pString2[-1];
}

int strncmp(const char *pString1, const char *pString2, size_t size)
{
    if (size == 0 || pString1 == pString2) {
        return 0;
    }
    while (*pString1 == *pString2++) {
        if (--size == 0) {
            return 0;
        }
        if (*pString1++ == 0) {
            return 0;
        }
    }
    return *pString1 - pString2[-1];
}

char *strchr(const char *pString, int c)
{
    while (*pString) {
        if (*pString++ == (char)c) {
            return (char *)pString - 1;
        }
    }
    return 0;
}

char *strrchr(const char *pString, int c)
{
    char ch = c;
    const char *pLast = 0;

    while (*pString) {
        if (*pString == ch) {
            pLast = pString;
        }
        pString++;
    }
    if (*pString == ch) {
        pLast = pString;
    }
    return (char *)pLast;
}

char *strstr(const char *pString, const char *pFind)
{
    const char *p;
    const char *f;

    for (; *pString; pString++) {
        p = pString;
        f = pFind;
        while (*f && *p == *f) {
            if (f[1] == 0) {
                return (char *)pString;
            }
            f++;
            p++;
        }
    }
    return 0;
}

size_t strlen(const char *pString)
{
    const char *p = pString;

    for (; *p++;) {
    }
    return p - pString - 1;
}

/* Discarded by the GameCube linker (no caller); written from the debug Madden NFL 2005 Xbox build's
   string.c (\Proj\Ll_api\Source\Common\c\string.c), whose strtok keeps the position after the
   last token in the static holder. */
char *strtok(char *pString, const char *pDelimiters)
{
    static char *holder = 0;
    const char *pDelim;
    char *pToken;

    if (pString != 0) {
        holder = pString;
    } else {
        pString = holder;
        if (pString == 0) {
            return 0;
        }
    }
    while (*pString) {
        for (pDelim = pDelimiters; *pDelim; pDelim++) {
            if (*pString == *pDelim) {
                break;
            }
        }
        if (*pDelim == 0) {
            break;
        }
        pString++;
    }
    if (*pString == 0) {
        return 0;
    }
    pToken = pString;
    for (; *pString; pString++) {
        for (pDelim = pDelimiters; *pDelim; pDelim++) {
            if (*pString == *pDelim) {
                *pString = 0;
                holder = pString + 1;
                return pToken;
            }
        }
    }
    holder = 0;
    return pToken;
}

int stricmp(const char *pString1, const char *pString2)
{
    char c1;
    char c2;

    do {
        c1 = *pString1++;
        c2 = *pString2++;
        if ((unsigned int)(c1 - 'A') <= 'Z' - 'A') {
            c1 += 'a' - 'A';
        }
        if ((unsigned int)(c2 - 'A') <= 'Z' - 'A') {
            c2 += 'a' - 'A';
        }
        if (c1 != c2) {
            return c1 - c2;
        }
    } while (c1);
    return 0;
}

int strnicmp(const char *pString1, const char *pString2, size_t size)
{
    const char *pEnd = pString1 + size;
    char c1;
    char c2;

    do {
        c1 = *pString1++;
        if (pString1 > pEnd) {
            break;
        }
        c2 = *pString2++;
        if ((unsigned int)(c1 - 'A') <= 'Z' - 'A') {
            c1 += 'a' - 'A';
        }
        if ((unsigned int)(c2 - 'A') <= 'Z' - 'A') {
            c2 += 'a' - 'A';
        }
        if (c1 != c2) {
            return c1 - c2;
        }
    } while (c1);
    return 0;
}

char *strnzcpy(char *pDest, const char *pSource, size_t size)
{
    char *pOut;

    if (size == 0 || pSource == pDest) {
        return pDest;
    }
    pOut = pDest;
    for (;;) {
        if (--size) {
            if ((*pOut++ = *pSource++) == 0) {
                return pDest;
            }
        } else {
            *pOut = 0;
            return pDest;
        }
    }
}

char *strupr(char *pString)
{
    char *p;

    for (p = pString; *p; p++) {
        if (CTYPE(*p) & 2) {
            *p = toupper(*p);
        }
    }
    return pString;
}
