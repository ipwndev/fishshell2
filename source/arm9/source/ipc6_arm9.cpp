// ipc6_arm9.cpp -- ARM9 side of the IPC6 shared block (libnds 2 / calico port)
#include <nds.h>
#include <string.h>
#include <stdio.h>
#include <calico/arm/mpu.h>
#include <calico/arm/cache.h>

#include "../../ipc6.h"

#define IPC6_PAGE_SIZE 4096

// One page, page aligned, so a 4KB MPU region covers exactly this block.
static u8 s_ipc6Page[IPC6_PAGE_SIZE] __attribute__((aligned(IPC6_PAGE_SIZE)));

TransferRegion6 volatile *g_pIPC6 = NULL;

static bool regionCovers(u32 cfg, u32 addr)
{
    if ((cfg & 1) == 0) return false;               // region disabled
    u32 base = cfg & ~0xFFFu;
    u32 sizeBits = (cfg >> 1) & 0x1F;               // size = 2^(sizeBits+1)
    u32 size = (sizeBits >= 31) ? 0xFFFFFFFFu : (2u << sizeBits);
    base &= ~(size - 1);
    return addr >= base && (addr - base) < size;
}

// Map the page uncached using the highest-priority unused MPU region.
// Regions with a higher index win on the ARM946E-S, so the chosen region
// must be above every region that already covers this address.
static bool ipc6MapUncached(void *p)
{
    u32 addr = (u32)p;
    int highestCovering = -1;
    for (int i = 0; i < 8; i++) {
        if (regionCovers(armMpuGetRegion(i), addr)) highestCovering = i;
    }
    for (int i = 7; i > highestCovering; i--) {
        if ((armMpuGetRegion(i) & 1) != 0) continue;  // in use
        int ime = enterCriticalSection();
        armDCacheFlush(p, IPC6_PAGE_SIZE);            // write back + drop lines
        armMpuSetRegionDCacheEnable(i, false);
        armMpuSetRegionICacheEnable(i, false);
        armMpuSetRegionWrBufEnable(i, false);
        armMpuSetRegionDataPerm(i, CP15_PU_PERM_RW);
        armMpuSetRegionCodePerm(i, CP15_PU_PERM_NONE);
        armMpuSetRegion(i, armMpuDefineRegion(addr, CP15_PU_4K));
        leaveCriticalSection(ime);
        return true;
    }
    return false;
}

// MoonShell code reads through NULL pointers in many places (old libnds left
// address 0 readable). Calico leaves it unmapped, so every such read aborts.
// Map the low 1MB privileged read-only: stray reads return harmless data,
// writes through NULL still abort so real bugs remain visible.
static void mapNullPageReadOnly(void)
{
    // Calico defines a 4KB no-access guard region at address 0 in the
    // highest-priority slot (r7), so it can't be overridden from above.
    // Re-purpose that region instead: widen it to 1MB, privileged read-only.
    for (int i = 7; i >= 0; i--) {
        u32 cfg = armMpuGetRegion(i);
        if (!regionCovers(cfg, 0)) continue;
        if ((cfg & ~0xFFFu) != 0) break;          // not a region based at 0: leave it
        // Only the data permission changes. The code permission and size stay
        // as calico set them: the CPU exception vectors live at address 0 and
        // must stay executable, and widening the region would shadow nothing
        // useful (reads past 4KB are rare).
        int ime = enterCriticalSection();
        armMpuSetRegionDataPerm(i, CP15_PU_PERM_PRIV_RO);
        leaveCriticalSection(ime);
        return;
    }
    // No region at 0: add one in a free slot.
    for (int i = 0; i < 8; i++) {
        if ((armMpuGetRegion(i) & 1) != 0) continue;
        int ime = enterCriticalSection();
        armMpuSetRegionDCacheEnable(i, false);
        armMpuSetRegionICacheEnable(i, false);
        armMpuSetRegionWrBufEnable(i, false);
        armMpuSetRegionDataPerm(i, CP15_PU_PERM_PRIV_RO);
        armMpuSetRegionCodePerm(i, CP15_PU_PERM_NONE);
        armMpuSetRegion(i, armMpuDefineRegion(0, CP15_PU_1M));
        leaveCriticalSection(ime);
        return;
    }
}

void ipc6InitARM9(void)
{
    if (g_pIPC6 != NULL) return;

    memset(s_ipc6Page, 0, sizeof(s_ipc6Page));

    if (!ipc6MapUncached(s_ipc6Page)) {
        // No spare MPU region: fall back to cache maintenance only. Shared
        // fields would go stale, so stop loudly instead of misbehaving.
        consoleDemoInit();
        printf("FishShell2: no free MPU region\nfor the ARM7 shared block.\n");
        while (1) swiWaitForVBlank();
    }

    g_pIPC6 = (TransferRegion6 volatile *)s_ipc6Page;

    mapNullPageReadOnly();

    // Hand the block to the ARM7 and wait until it has picked it up.
    pxiWaitRemote(IPC6_PXI_SETUP);
    pxiSend(IPC6_PXI_SETUP, (u32)s_ipc6Page & 0x03FFFFFF);
    while (g_pIPC6->StartFlagARM7 != IPC6_StartFlag_Data) swiWaitForVBlank();
}
