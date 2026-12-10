// libnds 2 / calico port:
// The original self-check wrote stack canaries at fixed ARM7 WRAM addresses
// (0x0380F4xx-0x0380FAxx). Under calico that memory holds calico's own data
// and stacks, so writing there corrupts the system. Calico has its own stack
// handling; the check is kept as a no-op so callers stay unchanged.

static inline void ARM7_SelfCheck_Init(void)
{
  IPC6->ARM7SelfCheck=E7SC_OK;
}

static inline void ARM7_SelfCheck_Check(void)
{
}
