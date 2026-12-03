#ifndef ENGINE_MEMALLOC_H
#define ENGINE_MEMALLOC_H

/* Allocation entry points of Memory.c (MemAllocMem, MemHAllocMem, MemFree). */

#ifdef __cplusplus
extern "C" {
#endif
void *MemAllocMem(int size, int a, int b);
void *MemHAllocMem(int heap, int size, int a, int b);
int MemFree(void *p);
#ifdef __cplusplus
}
#endif

#endif
