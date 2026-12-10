// OverlayManager.cpp -- libnds 2 / calico port
//
// MoonShell2 originally linked most of its code as overlays that were paged
// in from a separate overlay.dll (ARM RVCT scatter loading). Under calico the
// whole program is linked resident with calico's own ds9.ld: DS mode has
// plenty of room for the ~1.5MB image and DSi mode has 16MB. The OVM_* entry
// points are kept so callers don't change; they no longer load anything.

#include <nds.h>
#include <string.h>

#include "_console.h"
#include "_const.h"
#include "maindef.h"
#include "memtool.h"

#include "OverlayManager.h"

#include "romeo2_ncd.h"

void OVM_Init(void) {}
void OVM_Free(void) {}

void ICache_AllFlush(void)
{
  IC_InvalidateAll();
}

u32 OVM_GetRomeo2NCD_Size(void)
{
  return(romeo2_ncd_Size);
}

void OVM_GetRomeo2NCD_Data(void *pdstbuf,u32 dstbufsize)
{
  if(dstbufsize>romeo2_ncd_Size) dstbufsize=romeo2_ncd_Size;
  memcpy(pdstbuf,romeo2_ncd,dstbufsize);
}

void OVM_proc_MainPass(void) {}
void OVM_proc_Start(ENextProc NextProc) { (void)NextProc; }

void OVM_libsnd_mp3(void) {}
void OVM_libsnd_midi(void) {}
void OVM_libsnd_gme(void) {}
void OVM_libsnd_ogg(void) {}
void OVM_libsnd_wave(void) {}

void OVM_libimg_jpeg(void) {}
void OVM_libimg_png(void) {}
void OVM_libimg_bmp(void) {}
void OVM_libimg_gif(void) {}
void OVM_libimg_psd(void) {}

void OVM_libglobal_dpg(void) {}
void OVM_libglobal_ndsrom(void) {}

void OVM_LoadAfterSystem(void) {}
void OVM_LoadAfterSystem2(void) {}
