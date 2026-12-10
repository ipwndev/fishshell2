@ libnds 2 / calico port:
@ The original wrote 0x80 to CP15 c3 (write-buffer config), which turns the
@ write buffer off for every MPU region except region 7. Under calico the
@ region layout is different (region 7 may be the IPC6 shared page), so this
@ trashed calico's MPU setup. Both entry points are now no-ops.
.section .text
.arm
  .global VRAMWriteCache_Enable
VRAMWriteCache_Enable:
  bx lr

  .global VRAMWriteCache_Disable
VRAMWriteCache_Disable:
  bx lr
