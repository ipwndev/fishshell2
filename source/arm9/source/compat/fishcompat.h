// fishcompat.h -- force-included (-include) into every ARM9 translation unit.
// Bridges the old libnds 1.x API that MoonShell2/FishShell2 was written for
// onto devkitPro libnds 2.x / calico.
#ifndef FISHCOMPAT_H
#define FISHCOMPAT_H

#ifndef __ASSEMBLER__

#include <nds/ndstypes.h>

// old libnds/jtypes.h exported a plain "byte" type
typedef unsigned char byte;

#ifdef __cplusplus
extern "C" {
#endif

// BIOS fast copy is gone from libnds 2; only ever used for word-aligned copies.
#include <string.h>
#ifndef COPY_MODE_FILL
#define COPY_MODE_FILL (1u<<24)
#endif
static inline void swiFastCopy(const void *src, void *dst, int flags)
{
    unsigned words = (unsigned)flags & 0x1FFFFF;
    if (flags & (1u<<24)) {
        unsigned v = *(const unsigned*)src;
        unsigned *d = (unsigned*)dst;
        while (words--) *d++ = v;
    } else {
        memcpy(dst, src, words * 4);
    }
}

// calico runs a scheduler; "wait for any IRQ" == halt until the next interrupt
// (armWaitForIrq comes from calico/arm/common.h, pulled in by <nds.h>).
#define swiWaitForIRQ() armWaitForIrq()

// libnds 1.x had an uncached main-RAM mirror helper. Calico has no such
// mirror; only the NDS-launch path (plug_ndsrom) used it, with explicit
// cache maintenance around it, so an identity mapping is used.
static inline void *memUncached(void *p) { return p; }

// true when the ARM9 owns the GBA slot (DS mode only). Under calico any
// access to 0x08000000-0x0AFFFFFF without ownership is a data abort.
extern bool g_GbaSlotOpen;

// renamed in libnds 2
#define vramSetMainBanks vramSetPrimaryBanks

#ifdef __cplusplus
}
#endif

#endif // __ASSEMBLER__
#endif // FISHCOMPAT_H
