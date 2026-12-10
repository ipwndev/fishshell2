#ifndef arm9tcm_h
#define arm9tcm_h

// libnds 2 / calico port
// ---------------------------------------------------
// The original build swapped many per-library ITCM overlays in and out of the
// 32KB ITCM. Everything is resident now, so only the hottest groups are put
// into ITCM (calico's ds9.ld collects ".itcm.*" input sections); the rest are
// ordinary code in main RAM. Move a group in/out of ITCM by switching its
// macro between FS_ITCM(x) and FS_MAINRAM.

#define FS_ITCM(name) __attribute__ ((section (".itcm." #name)))
#define FS_MAINRAM

#define CODE_IN_ITCM_Global   FS_ITCM(Global)
#define CODE_IN_ITCM_MemTool  FS_ITCM(MemTool)
#define CODE_IN_ITCM_GLIB     FS_MAINRAM
#define CODE_IN_ITCM_DPG      FS_ITCM(dpg)
#define CODE_IN_ITCM_NDSROM   FS_MAINRAM
#define CODE_IN_ITCM_WIFI     FS_MAINRAM
#define CODE_IN_ITCM_JPEG     FS_MAINRAM
#define CODE_IN_ITCM_PNG      FS_MAINRAM
#define CODE_IN_ITCM_BMP      FS_MAINRAM
#define CODE_IN_ITCM_GIF      FS_MAINRAM
#define CODE_IN_ITCM_PSD      FS_MAINRAM
#define CODE_IN_ITCM_MP3      FS_MAINRAM
#define CODE_IN_ITCM_GME      FS_MAINRAM
#define CODE_IN_ITCM_OGG      FS_MAINRAM
#define CODE_IN_ITCM_MIDI     FS_MAINRAM
#define CODE_IN_ITCM_WAVE     FS_MAINRAM

// was "data in ITCM" for libgme; plain RAM is fine now
#define DATA_IN_ITCM_GME

// DTCM: calico's ds9.ld collects ".dtcm" (0x02FF0000, ~15.6KB shared with the main stack)
#define DATA_IN_DTCM __attribute__ ((section (".dtcm")))

// ---------------------------------------------------
// Former per-process overlays: now ordinary resident code/data.
#define DATA_IN_IWRAM_MainPass
#define DATA_IN_IWRAM_ChkDsk
#define DATA_IN_IWRAM_Setup
#define DATA_IN_IWRAM_FileList
#define DATA_IN_IWRAM_SysMenu
#define DATA_IN_IWRAM_DPGCustom
#define DATA_IN_IWRAM_DPGPlay
#define DATA_IN_IWRAM_ImageCustom
#define DATA_IN_IWRAM_ImageView
#define DATA_IN_IWRAM_TextCustom
#define DATA_IN_IWRAM_TextMenu
#define DATA_IN_IWRAM_TextView
#define DATA_IN_IWRAM_BinView
#define DATA_IN_IWRAM_Launch
#define DATA_IN_IWRAM_Custom
#define DATA_IN_IWRAM_BootROM
#define DATA_IN_IWRAM_MemoEdit
#define DATA_IN_IWRAM_MemoList
#define DATA_IN_IWRAM_AudioPlay
#define DATA_IN_IWRAM_AudioCustom

// ---------------------------------------------------
#define DATA_IN_AfterSystem
#define DATA_IN_AfterSystem_CONST
#define CODE_IN_AfterSystem
#define DATA_IN_AfterSystem2
#define CODE_IN_AfterSystem2
// ---------------------------------------------------

#endif
