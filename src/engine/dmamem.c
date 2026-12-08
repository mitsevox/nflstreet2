/* DMA memory pools: the code-less data file of the DMA memory module. Its functions have no
   GameCube caller and are discarded; only its initialized pool list pointer remains. */

void *_DmaMem_pMemPools = 0;
