
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <nds.h>

#include "memtool.h"

#include "_console.h"
#include "_consoleWriteLog.h"

#include "../../../ipc6.h"

#include "plug_mp2.h"
#include "_dpgfs.h"
#include "libmpeg2/config.h"

#define ReadBufSize (16*1024) // ring buffer, power of two

DATA_IN_MTCM_VAR static bool Initialized=false;

void FreeMP2(void);

DATA_IN_MTCM_VAR static u64 MoveSample;

#include "plug_mp2_synth_d.h"


bool StartMP2(void)
{
  if(Initialized==true) FreeMP2();
  Initialized=true;
  
  _consolePrint("Request ARM7 mp2 decode.\n");
  
//  IPC6->psynth_d=(void*)D;
  
  IPC6->IR=IR_NULL;
  IPC6->IR_filesize=DPGFS_Audio_GetSize();
  IPC6->IR_readsize=0;
  IPC6->IR_readbuf=(u8*)safemalloc_chkmem(&MM_DLLDPG,ReadBufSize);
  IPC6->IR_readbufsize=0;
  IPC6->IR_ringSize=ReadBufSize;
  IPC6->IR_ringWritePos=0;
  IPC6->IR_ringReadPos=0;
  IPC6->IR_flash=false;
  IPC6->IR_EOF=false;
  
  IPC6->IR_SyncSamples_SendToARM9=0;
  
  MoveSample=0;
  
  return(true);
}

void FreeMP2(void)
{
  if(Initialized==false) return;
  Initialized=false;
  
  IPC6->IR_filesize=0;
  IPC6->IR_readsize=0;
  IPC6->IR_ringSize=0;
  if(IPC6->IR_readbuf!=NULL){
    safefree(&MM_DLLDPG,IPC6->IR_readbuf); IPC6->IR_readbuf=NULL;
  }
}

void MP2_SetPosition(double per,u64 smp)
{
  if(Initialized==false) return;
  
  if(per<0) per=0;
  MoveSample=smp;
  
  u32 MovePosition=(u32)(DPGFS_Audio_GetSize()*per);
  MovePosition&=~3;
  
  u8 *buf=(u8*)IPC6->IR_readbuf;
  
  DPGFS_Audio_SetOffset(MovePosition);
  
  // Restart the ring: the ARM7 is held off by IR_flash until it sees it.
  IPC6->IR_EOF=false;
  IPC6->IR_ringWritePos=0;
  IPC6->IR_ringReadPos=0;
  
  u32 ReadSize=DPGFS_Audio_Read32bit(&buf[0],ReadBufSize/2);
  DCache_CleanRangeOverrun(&buf[0],ReadBufSize/2); // ARM7 reads main RAM directly
  
  if(DPGFS_Audio_GetSize()<=DPGFS_Audio_GetOffset()) IPC6->IR_EOF=true;
  
  IPC6->IR_readbufsize=ReadSize;
  IPC6->IR_ringWritePos=ReadSize;
  
  IPC6->IR_flash=true;
}

// Called from the ARM9 main loop (thread context, IRQs on): top up the ring.
void MP2_LoadReadBuffer(void)
{
  if(Initialized==false) return;
  if(IPC6->IR_EOF==true) return;
  
  u8 *buf=(u8*)IPC6->IR_readbuf;
  
  for(u32 pass=0;pass<2;pass++){ // at most two chunks (before/after wrap)
    u32 wpos=IPC6->IR_ringWritePos;
    u32 used=wpos-IPC6->IR_ringReadPos;
    if(ReadBufSize<=used) return;
    u32 freesize=ReadBufSize-used;
    u32 ofs=wpos&(ReadBufSize-1);
    u32 chunk=ReadBufSize-ofs;
    if(freesize<chunk) chunk=freesize;
    chunk&=~3;
    if(chunk<512) return; // wait until a worthwhile amount is free
    
    u32 ReadedSize=DPGFS_Audio_Read32bit(&buf[ofs],chunk);
    DCache_CleanRangeOverrun(&buf[ofs],chunk);
    
    IPC6->IR_readbufsize=used+ReadedSize;
    IPC6->IR_ringWritePos=wpos+ReadedSize; // publish after the data is in RAM
    
    // DPGFS reads stop early at fragment boundaries, so a short read is not
    // end of file: only the file offset (or a zero-byte read) says that.
    if((ReadedSize==0)||(DPGFS_Audio_GetSize()<=DPGFS_Audio_GetOffset())){
      IPC6->IR_EOF=true;
      return;
    }
    if(ReadedSize<chunk) return; // try again next call
  }
}

CODE_IN_ITCM_DPG void IRQSYNC_MP2_flash(void)
{
  if(Initialized==false) return;
  IPC6->IR_SyncSamples_SendToARM9=MoveSample;
  MoveSample=0;
}

// The ARM7 now consumes the ring directly; nothing to do on the ARM9 side.
CODE_IN_ITCM_DPG void IRQSYNC_MP2_fread(void)
{
}
