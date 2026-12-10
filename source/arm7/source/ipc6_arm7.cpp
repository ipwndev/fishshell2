// ipc6_arm7.cpp -- ARM7 side of the IPC6 shared block (libnds 2 / calico port)
#include <nds.h>
#include "../../ipc6.h"

TransferRegion6 volatile *g_pIPC6 = NULL;

static volatile u32 s_ipc6Addr = 0;

static void ipc6SetupHandler(void *user, u32 data)
{
    (void)user;
    s_ipc6Addr = data & 0x03FFFFFF;
}

void ipc6InitARM7(void)
{
    pxiSetHandler(IPC6_PXI_SETUP, ipc6SetupHandler, NULL);
    while (s_ipc6Addr == 0) threadWaitForVBlank();
    g_pIPC6 = (TransferRegion6 volatile *)s_ipc6Addr;
    // main() sets StartFlagARM7 = IPC6_StartFlag_Data once the rest of the
    // ARM7 state in the block is initialised; the ARM9 waits for that.
}

void ipc6NotifyARM9(void)
{
    // The ARM9 sets StartFlagARM9 once its PXI handler is installed.
    if (g_pIPC6 == NULL || g_pIPC6->StartFlagARM9 == 0) return;
    // Use the hardware IPC SYNC interrupt, as the original code did, not the
    // PXI FIFO: this is called from the audio timer IRQ, and a FIFO send from
    // there can interleave with a multi-word calico PXI message (e.g. a block
    // device reply) being sent by an ARM7 thread, corrupting it -- the ARM9
    // then waits forever for its disk read/write to finish.
    REG_IPC_SYNC |= IPC_SYNC_IRQ_REQUEST;
}
