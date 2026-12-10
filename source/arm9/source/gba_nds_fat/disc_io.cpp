/*

	disc_io.c

	uniformed io-interface to work with Chishm's FAT library

	Written by MightyMax
  
	Modified by Chishm:
	2005-11-06
		* Added WAIT_CR modifications for NDS

	Modified by www.neoflash.com:
	2006-02-03
		* Added SUPPORT_* defines, comment out any of the SUPPORT_* defines in disc_io.h to remove support
		  for the given interface and stop code being linked to the binary

	    * Added support for MK2 MMC interface

		* Added disc_Cache* functions

	Modified by Chishm:
	2006-02-05
		* Added Supercard SD support
*/


#include <nds.h>
#include <stdio.h>
#include "disc_io.h"

#include "unicode.h"
#include "memtool.h"
#include "dllsound.h"
#include <string.h>

// libnds 2 / calico port:
// All storage now goes through calico's block device layer. DLDI drivers run
// on the ARM7 and the DSi internal SD slot is a first-class device, so the
// same code reads a flashcart (DS mode or DSi mode with DLDI) and the DSi SD.
#include <calico/dev/blk.h>
#include <calico/dev/disc_io.h>
#include <calico/arm/cache.h>

static bool disc_Ready=false;
static BlkDevice disc_Device=BlkDevice_Dldi;

bool disc_isGBACartridge;
/*

	Hardware level disc funtions

*/

#include "_console.h"
#include "_const.h"

#include "mediatype.h"

u32 DIMediaType=DIMT_NONE;
const char *DIMediaName="No adapter.";
char DIMediaID[5]="NONE";

#define SystemCacheCount (64)
#define SystemCacheCountMask (SystemCacheCount-1)

typedef struct {
  u32 RingIndex;
  u32 SectorIndex[SystemCacheCount];
  u32 SectorData[(512/4)*SystemCacheCount];
} TSystemCache;

static TSystemCache SystemCache __attribute__((aligned(32)));

#define GetSectorDataPointer(secidx) (&SystemCache.SectorData[(512/4)*secidx])

static void disc_SystemCache_ClearAll(void)
{
  _consolePrint("Clear system cache.\n");
  
  TSystemCache *psc=&SystemCache;
  psc->RingIndex=0;
  for(u32 idx=0;idx<SystemCacheCount;idx++){
    psc->SectorIndex[idx]=(u32)-1;
  }
  MemSet32CPU(0,psc->SectorData,512*SystemCacheCount);
}

// ---------------------------------------------------------------------------
// Bounce buffer for callers whose buffer is not 32-byte aligned or not in
// main RAM (DTCM stacks, VRAM). blkDevReadSectors on the ARM9 requires a
// cache-line aligned main-RAM buffer; aligned callers take the zero-copy path.
// ---------------------------------------------------------------------------
#define BOUNCE_SECTORS (16)
static u32 disc_Bounce[(512/4)*BOUNCE_SECTORS] __attribute__((aligned(32)));

static inline bool disc_IsDirectBuffer(const void *p)
{
  u32 a=(u32)p;
  if((a&31)!=0) return(false);
  return((0x02000000<=a)&&(a<0x03000000)&&!((0x02FF0000<=a)&&(a<0x02FF4000))); // main RAM, not DTCM
}

// The ARM7 fills the buffer behind the ARM9 data cache: write back + drop any
// cached lines first (so a later eviction can't overwrite the new data), and
// drop them again afterwards (so the CPU doesn't read stale lines).
//
// MoonShell code often wraps file access in REG_IME=0 ... REG_IME=1. Calico's
// block device requests are PXI round trips to the ARM7 that need interrupts,
// so interrupts are switched back on for the duration of each request.
#define DISC_IME_ON()  u32 disc_saved_ime=REG_IME; REG_IME=1
#define DISC_IME_RESTORE() REG_IME=disc_saved_ime

static inline bool disc_ReadCoherent(void *buf,u32 sector,u32 n)
{
  armDCacheFlush(buf,n*512);
  DISC_IME_ON();
  bool ok=blkDevReadSectors(disc_Device,buf,sector,n);
  DISC_IME_RESTORE();
  armDCacheInvalidate(buf,n*512);
  return(ok);
}

static inline bool disc_WriteBlk(const void *buf,u32 sector,u32 n)
{
  DISC_IME_ON();
  bool ok=blkDevWriteSectors(disc_Device,buf,sector,n);
  DISC_IME_RESTORE();
  return(ok);
}

static bool disc_RawRead(u32 sector,u32 count,void *buffer)
{
  if(disc_IsDirectBuffer(buffer)) return(disc_ReadCoherent(buffer,sector,count));
  
  u8 *pdst=(u8*)buffer;
  while(count!=0){
    u32 n=(count<BOUNCE_SECTORS)?count:BOUNCE_SECTORS;
    if(disc_ReadCoherent(disc_Bounce,sector,n)==false) return(false);
    memcpy(pdst,disc_Bounce,n*512);
    pdst+=n*512; sector+=n; count-=n;
  }
  return(true);
}

static bool disc_RawWrite(u32 sector,u32 count,const void *buffer)
{
  if((((u32)buffer)&3)==0) {
    armDCacheFlush(buffer,count*512); // make sure the ARM7 sees what the CPU wrote
    return(disc_WriteBlk(buffer,sector,count));
  }
  
  const u8 *psrc=(const u8*)buffer;
  while(count!=0){
    u32 n=(count<BOUNCE_SECTORS)?count:BOUNCE_SECTORS;
    memcpy(disc_Bounce,psrc,n*512);
    armDCacheFlush(disc_Bounce,n*512);
    if(disc_WriteBlk(disc_Bounce,sector,n)==false) return(false);
    psrc+=n*512; sector+=n; count-=n;
  }
  return(true);
}

// ---------------------------------------------------------------------------
// Several fast streaming readers (DPG video, MIDI soundfont, progressive JPEG,
// playlist resume) call active_interface->readSectors() directly. Keep that
// interface, backed by the calico block device.
// ---------------------------------------------------------------------------
static bool shim_startup(void) { return(true); }
static bool shim_isInserted(void) { return(disc_Ready && blkDevIsPresent(disc_Device)); }
static bool shim_readSectors(sec_t sector, sec_t numSecs, void* buffer) { return(disc_RawRead(sector,numSecs,buffer)); }
static bool shim_writeSectors(sec_t sector, sec_t numSecs, const void* buffer) { return(disc_RawWrite(sector,numSecs,buffer)); }
static bool shim_clearStatus(void) { return(true); }
static bool shim_shutdown(void) { return(true); }

static DISC_INTERFACE disc_Shim={
  0,
  FEATURE_MEDIUM_CANREAD|FEATURE_MEDIUM_CANWRITE|FEATURE_SLOT_NDS,
  shim_startup,shim_isInserted,shim_readSectors,shim_writeSectors,shim_clearStatus,shim_shutdown,
};

const DISC_INTERFACE* active_interface = NULL;

void DISCIO_ShowAdapterInfo(void)
{
  if(disc_Ready==false) StopFatalError(11801,"DISCIO_ShowAdapterInfo: Not ready active interface.\n");
  _consolePrintf("Storage: %s (ID=%s), %u sectors.\n",DIMediaName,DIMediaID,blkDevGetSectorCount(disc_Device));
  _consolePrintf("BlockWriteLimitSectorsCount=%d.\n",BlockWriteLimitSectorsCount);
}

#include "maindef.h"
bool disc_Init(void) 
{
  disc_SystemCache_ClearAll();
  
  if(disc_Ready==true) return(true);
  
  // DSi mode: prefer the console's own SD slot, fall back to a DLDI flashcart.
  // DS mode: DLDI only.
  bool found=false;
  if(isDSiMode() && blkDevIsPresent(BlkDevice_TwlSdCard) && blkDevInit(BlkDevice_TwlSdCard)){
    disc_Device=BlkDevice_TwlSdCard;
    DIMediaName="DSi SD card";
    found=true;
  }else if(blkDevIsPresent(BlkDevice_Dldi) && blkDevInit(BlkDevice_Dldi)){
    disc_Device=BlkDevice_Dldi;
    DIMediaName="DLDI flashcart";
    found=true;
  }
  if(found==false) StopFatalError(0,"could not find a working storage device (no DSi SD / DLDI).");
  
  {
    const char *pid=(disc_Device==BlkDevice_TwlSdCard)?"TWSD":"DLDI";
    for(u32 i=0;i<4;i++) DIMediaID[i]=pid[i];
    DIMediaID[4]=0;
    DIMediaType=((u32)pid[0])|((u32)pid[1]<<8)|((u32)pid[2]<<16)|((u32)pid[3]<<24);
  }
  
  // There is no GBA-slot storage path any more; DLDI on DSi/DS-Lite is slot-1.
  disc_isGBACartridge=false;
  
  disc_Ready=true;
  disc_Shim.ioType=DIMediaType;
  active_interface=&disc_Shim;
  DISCIO_ShowAdapterInfo();
  
  return(true);
} 

bool disc_IsInserted(void) 
{
  if(disc_Ready==false) return(false);
  return(blkDevIsPresent(disc_Device));
} 

bool disc_ReadSectors(u32 sector, u8 numSecs, void* buffer) 
{
  if(disc_Ready==false) return(false);
  return(disc_RawRead(sector,(numSecs==0)?256:numSecs,buffer));
} 

bool disc_WriteSectors(u32 sector, u8 numSecs, const void* buffer) 
{
  if(disc_Ready==false) return(false);
  return(disc_RawWrite(sector,(numSecs==0)?256:numSecs,buffer));
} 

static bool SystemWriteCache_Enabled=false;
static u32 SystemWriteCache_TargetSectorIndex=(u32)-1;
static u32 SystemWriteCache_Data[512/4];
void disc_SystemReadSector(u32 sector, void* buffer)
{
  if(disc_Ready==false) StopFatalError(0,"Not startupped.");
  
  if(SystemWriteCache_Enabled==true){
    if(SystemWriteCache_TargetSectorIndex==sector){
      u32 *pdst=(u32*)buffer;
      for(u32 idx=0;idx<512/4;idx++){
        pdst[idx]=SystemWriteCache_Data[idx];
      }
      return;
    }
  }
	
  TSystemCache *psc=&SystemCache;
  
  for(u32 idx=0;idx<SystemCacheCount;idx++){
    if(sector==psc->SectorIndex[idx]){
      MemCopy32CPU(GetSectorDataPointer(idx),buffer,512);
      return;
    }
  }
  
  psc->SectorIndex[psc->RingIndex]=sector;
  if(disc_RawRead(sector,1,buffer)==false) StopFatalError(11804,"%s: sector %u read failed.\n",DIMediaName,sector);
  if(sector==0) _consolePrintf("sector0 sig=%02x%02x\n",((u8*)buffer)[510],((u8*)buffer)[511]);
  MemCopy32CPU(buffer,GetSectorDataPointer(psc->RingIndex),512);
  psc->RingIndex=(psc->RingIndex+1)&SystemCacheCountMask;
}

static void disc_SystemWriteSector_Body(u32 sector, const void* buffer)
{
  if(disc_Ready==false) StopFatalError(0,"Not startupped.");
  
//  _consolePrintf("SW$%x, ",sector);
  
  TSystemCache *psc=&SystemCache;
  
  for(u32 idx=0;idx<SystemCacheCount;idx++){
    if(sector==psc->SectorIndex[idx]){
      u32 *pbuf1=(u32*)buffer;
      u32 *pbuf2=(u32*)GetSectorDataPointer(idx);
      disc_RawWrite(sector,1,pbuf1);
      disc_RawRead(sector,1,pbuf2);
      for(u32 idx=0;idx<512/4;idx++){
        if(pbuf1[idx]!=pbuf2[idx]) StopFatalError(11802,"System disk write verify error on cache.\n");
      }
      return;
    }
  }
  
  psc->SectorIndex[psc->RingIndex]=sector;
  
  {
    u32 *pbuf1=(u32*)buffer;
    u32 *pbuf2=(u32*)GetSectorDataPointer(psc->RingIndex);
    disc_RawWrite(sector,1,pbuf1);
    disc_RawRead(sector,1,pbuf2);
    for(u32 idx=0;idx<512/4;idx++){
      if(pbuf1[idx]!=pbuf2[idx]) StopFatalError(11803,"System disk write verify error on direct.\n");
    }
  }
  
  psc->RingIndex=(psc->RingIndex+1)&SystemCacheCountMask;
}

void disc_SystemWriteSector_SetWriteCache(bool Enabled)
{
  SystemWriteCache_Enabled=Enabled;
  
  if(SystemWriteCache_Enabled==true){
    _consolePrint("Start system write-back cache.\n");
    }else{
    _consolePrint("End system write-back cache.\n");
  }
  
  if(SystemWriteCache_Enabled==false){
    if(SystemWriteCache_TargetSectorIndex!=(u32)-1){
      disc_SystemWriteSector_Body(SystemWriteCache_TargetSectorIndex,SystemWriteCache_Data);
      SystemWriteCache_TargetSectorIndex=(u32)-1;
    }
  }
}
void disc_SystemWriteSector(u32 sector, const void* buffer)
{
  if(SystemWriteCache_Enabled==false){
    disc_SystemWriteSector_Body(sector,buffer);
    return;
  }
  
  if(SystemWriteCache_TargetSectorIndex!=(u32)-1){
    if(SystemWriteCache_TargetSectorIndex!=sector){
      disc_SystemWriteSector_Body(SystemWriteCache_TargetSectorIndex,SystemWriteCache_Data);
      SystemWriteCache_TargetSectorIndex=(u32)-1;
    }
  }
  
  const u32 *psrc=(u32*)buffer;
  
  for(u32 idx=0;idx<512/4;idx++){
    SystemWriteCache_Data[idx]=psrc[idx];
  }
  
  SystemWriteCache_TargetSectorIndex=sector;
}
bool disc_ClearStatus(void) 
{
  return(disc_Ready);
} 

bool disc_Shutdown(void) 
{
  disc_Ready=false;
  active_interface=NULL;
  return(true);
} 

u32	disc_HostType (void)
{
  if(disc_Ready==false) return(0);
  return(DIMediaType);
}
