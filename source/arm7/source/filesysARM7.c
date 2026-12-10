#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <nds.h>

#include "filesysARM7.h"

#include "_console.h"

#include "../../ipc6.h"

int FileSys_GetFileSize(void) {
	return (IPC6->IR_filesize);
}

int FileSys_MP2_fread(void *buf, int size) {
	// Reads from the ARM9-filled ring buffer (see ipc6.h). Runs inside the
	// ARM7 timer IRQ, so it must never wait on the ARM9: the ARM9 may itself
	// be waiting on the ARM7 for a disk sector (DLDI/SD run on the ARM7).
	u8 *ring=(u8*)IPC6->IR_readbuf;
	u32 ringsize=IPC6->IR_ringSize;
	if((ring==NULL)||(ringsize==0)) return(0);

	u32 rpos=IPC6->IR_ringReadPos;
	u32 avail=IPC6->IR_ringWritePos-rpos;
	if(avail<(u32)size) size=avail; // short read (end of file or ARM9 behind)
	if(size<=0) return(0);

	u8 *dst=(u8*)buf;
	u32 ofs=rpos&(ringsize-1);
	u32 first=ringsize-ofs;
	if((u32)size<first) first=size;
	memcpy(dst,&ring[ofs],first);
	if((u32)size>first) memcpy(&dst[first],&ring[0],size-first);

	IPC6->IR_ringReadPos=rpos+size;
	return (size);
}
