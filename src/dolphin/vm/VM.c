/* Nintendo SDK virtual memory: lets the game address more memory than main RAM holds by keeping
 * 4 KB pages in ARAM and swapping them into a main-memory page cache on a page fault. The game
 * calls VMInit once at start-up. */
#include <dolphin/os.h>
#include <dolphin/base/PPCArch.h>
#include <libc/stdio.h>
#include "__ar.h"

#include <dolphin/__vm.h>

/* The file's variables. They are defined at the end of the file, after VMStoreOnePage: the
 * compiler lays small data out in reverse order of definition, and the game has the counter of
 * VMStoreOnePage above all six of them (see evidence.tsv, data row 0x803ED248). Names as in the
 * symbol tables of other games built with this library. */
extern BOOL g_vmInitialized;
extern VMLogStatsCallback g_cbLogStats;
extern u32 g_vmNumPagesInMRAM;
extern u32 g_vmSizeVMARAM;
extern u32 g_vmBaseVMMainMemory;
extern u32 g_vmSizeVMMainMemory;
extern u32 g_vmBaseVMARAM;

/* Sets up virtual memory once: mramSize bytes of main memory (taken from the arena) cache 4 KB
 * pages of the ARAM range starting at aramStart, aramSize bytes long. Later calls do nothing. */
void VMInit(u32 mramSize, u32 aramStart, u32 aramSize) {
    BOOL enabled;

    if (!g_vmInitialized) {
        enabled = OSDisableInterrupts();
        g_vmInitialized = TRUE;
        g_vmBaseVMARAM = aramStart;
        g_vmSizeVMARAM = aramSize;
        g_vmSizeVMMainMemory = mramSize;
        g_vmNumPagesInMRAM = mramSize >> 12;
        VMBASEInit(__VMSwapPageIn);
        __VMAllocVirtualToARAMLUT();
        __VMAllocARAMToVirtualLUT();
        __VMAllocMRAMSwapSpace();
        OSRestoreInterrupts(enabled);
    }
}

/* Sets the function called after every page-in (NULL for none). */
void VMSetLogStatsCallback(VMLogStatsCallback callback) {
    g_cbLogStats = callback;
}

u32 __VMGetNumPagesInMRAM(void) {
    return g_vmNumPagesInMRAM;
}

u32 VMGetARAMSize(void) {
    return g_vmSizeVMARAM;
}

u32 VMGetARAMBase(void) {
    return g_vmBaseVMARAM;
}

/* Takes the main-memory page cache (mramSize bytes) from the bottom of the arena. */
void __VMAllocMRAMSwapSpace(void) {
    g_vmBaseVMMainMemory = (u32)OSGetArenaLo();
    OSSetArenaLo((void*)(g_vmBaseVMMainMemory + g_vmSizeVMMainMemory));
}

/* Page-fault handler: brings the 4 KB page holding virtualAddr into main memory. Picks a page to
 * replace, writes it back to ARAM first if it was changed, then copies the wanted page in from
 * ARAM (or leaves it as it is when it was never written out) and maps it. An address that was
 * never given to VMAlloc halts the game. */
void __VMSwapPageIn(u32 virtualAddr) {
    u32 physAddr;
    BOOL swappedOut;
    u32 page;
    BOOL arInterrupt;
    u32 physPage;
    u32 start;
    BOOL enabled;
    u32 oldVirtualAddr;

    start = OSTicksToMicroseconds(OSGetTime());
    page = virtualAddr & ~0xFFF;
    swappedOut = FALSE;
    physPage = __VMGetPageToReplace();
    physAddr = g_vmBaseVMMainMemory + (physPage << 12);
    oldVirtualAddr = __VMBASEGetVirtualAddr(physPage);
    enabled = OSDisableInterrupts();
    while (ARGetDMAStatus()) {}
    arInterrupt = __ARGetInterruptStatus();
    if (oldVirtualAddr) {
        if (__VMBASEIsPageChanged(oldVirtualAddr)) {
            __VMSetARAMPageAsDirty(oldVirtualAddr);
            swappedOut = TRUE;
            DCFlushRange((void*)physAddr, 0x1000);
            ARStartDMA(ARAM_DIR_MRAM_TO_ARAM, physAddr, __VMTranslateVMPageToARAMPage(oldVirtualAddr), 0x1000);
            while (ARGetDMAStatus()) {}
        }
        VMBASEClearPageTableEntry(oldVirtualAddr, physPage);
    }
    if (__VMIsARAMPageDirty(page)) {
        ARStartDMA(ARAM_DIR_ARAM_TO_MRAM, physAddr, __VMTranslateVMPageToARAMPage(page), 0x1000);
        while (ARGetDMAStatus()) {}
        DCInvalidateRange((void*)physAddr, 0x1000);
        ICInvalidateRange((void*)physAddr, 0x1000);
    } else if (!__VMDoesMappingExist(page)) {
        __VMMappingErrorAlert(page);
    }
    if (!arInterrupt) {
        __ARClearInterrupt();
    }
    VMBASESetPageTableEntry(page, physAddr, physPage);
    OSRestoreInterrupts(enabled);
    if (g_cbLogStats) {
        g_cbLogStats(virtualAddr, physAddr, physPage, (u32)OSTicksToMicroseconds(OSGetTime()) - start, swappedOut);
    }
}

/* Writes the resident page of virtualAddr back to its ARAM page and marks it as held in ARAM.
 * The page stays mapped. */
void __VMSwapPageOut(u32 virtualAddr) {
    u32 physAddr;
    BOOL arInterrupt;
    BOOL enabled;

    physAddr = __VMBASEGetPhysicalAddr(virtualAddr);
    enabled = OSDisableInterrupts();
    while (ARGetDMAStatus()) {}
    arInterrupt = __ARGetInterruptStatus();
    DCFlushRange((void*)physAddr, 0x1000);
    ARStartDMA(ARAM_DIR_MRAM_TO_ARAM, physAddr, __VMTranslateVMPageToARAMPage(virtualAddr), 0x1000);
    while (ARGetDMAStatus()) {}
    if (!arInterrupt) {
        __ARClearInterrupt();
    }
    OSRestoreInterrupts(enabled);
    __VMSetARAMPageAsDirty(virtualAddr);
}

/* Writes every changed resident page back to ARAM: vmbase walks the page table, calls
 * __VMSwapPageOut for each valid entry marked changed, and clears its changed bit. */
void VMStoreAllPages(void) {
    VMBASEStoreAllPages(__VMSwapPageOut);
}

/* Writes at most one changed resident page back to ARAM per call and returns TRUE when it wrote
 * one, FALSE once it has gone through all pages; nextPageToCheck keeps its place between calls.
 * Nothing calls it and the linker drops it; the game keeps only its counter (see evidence.tsv).
 * Body: the later SDK revision's, from the Mario Strikers decompilation. */
BOOL VMStoreOnePage(void) {
    static u32 nextPageToCheck;
    u32 virtualAddr;
    u32 physAddr;
    BOOL enabled;
    BOOL arInterrupt;

    enabled = OSDisableInterrupts();
    while (nextPageToCheck < g_vmNumPagesInMRAM) {
        virtualAddr = __VMBASEGetVirtualAddr(nextPageToCheck);
        if (virtualAddr && __VMBASEIsPageChanged(virtualAddr)) {
            physAddr = g_vmBaseVMMainMemory + (nextPageToCheck << 12);
            while (ARGetDMAStatus()) {}
            arInterrupt = __ARGetInterruptStatus();
            __VMSetARAMPageAsDirty(virtualAddr);
            DCFlushRange((void*)physAddr, 0x1000);
            ARStartDMA(ARAM_DIR_MRAM_TO_ARAM, physAddr, __VMTranslateVMPageToARAMPage(virtualAddr), 0x1000);
            while (ARGetDMAStatus()) {}
            if (!arInterrupt) {
                __ARClearInterrupt();
            }
            VMBASESetPageDirty(virtualAddr, FALSE);
            nextPageToCheck++;
            OSRestoreInterrupts(enabled);
            return TRUE;
        }
        nextPageToCheck++;
    }
    nextPageToCheck = 0;
    OSRestoreInterrupts(enabled);
    return FALSE;
}

BOOL g_vmInitialized;
VMLogStatsCallback g_cbLogStats;
u32 g_vmNumPagesInMRAM;
u32 g_vmSizeVMARAM;
u32 g_vmBaseVMMainMemory;
u32 g_vmSizeVMMainMemory;
u32 g_vmBaseVMARAM = 0x4000;
