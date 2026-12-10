
#ifndef CONFIG_H
#define CONFIG_H

#include <nds.h>

// libnds 2 / calico port: hot MPEG-2 code goes to ITCM through calico's
// ".itcm.*" input sections. The former "MTCM" tables (~11KB) would leave too
// little DTCM for the main thread's stack, so they now live in main RAM.
#undef CODE_IN_ITCM_DPG
#define CODE_IN_ITCM_DPG __attribute__ ((section (".itcm.dpg")))
#undef DATA_IN_DTCM
#define DATA_IN_MTCM_SET
#define DATA_IN_MTCM_SET_CONST
#define DATA_IN_MTCM_VAR

#include "_console.h"
#include "_consoleWriteLog.h"
#include "_const.h"


#endif /* CONFIG_H */
