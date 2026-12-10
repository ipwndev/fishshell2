#---------------------------------------------------------------------------------
# FishShell2 ARM9 (devkitARM + libnds 2.x / calico)
#---------------------------------------------------------------------------------
.SUFFIXES:
#---------------------------------------------------------------------------------
ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM")
endif

include $(DEVKITARM)/ds_rules

#---------------------------------------------------------------------------------
BUILD		:=	build
SOURCES		:=	source source/glib source/libs source/gba_nds_fat\
			source/resource source/plugin source/plugin/Image source/plugin/Sound source/zlib\
			source/plugin/Video source/plugin/Video/libmpeg2 \
			source/plugin/Image/libgif source/plugin/Image/libjpeg source/plugin/Image/libpng \
			source/plugin/Sound/libgme source/plugin/Sound/libmidi source/plugin/Sound/libmp3 source/plugin/Sound/libogg \
			source/procbody source/procbody/proc_AudioPlay source/procbody/Proc_BinView source/procbody/proc_DPGPlay \
			source/procbody/proc_BootROM source/procbody/proc_FileList source/procbody/proc_ImageView \
			source/procbody/proc_Memo source/procbody/proc_MemoList source/procbody/proc_TextView \
			source/plugin/Sound/libgme/format_Ay source/plugin/Sound/libgme/format_Gb \
			source/plugin/Sound/libgme/format_Hes source/plugin/Sound/libgme/format_Kss \
			source/plugin/Sound/libgme/format_Nes source/plugin/Sound/libgme/format_Sap \
			source/plugin/Sound/libgme/format_Sms 

INCLUDES	:=	source/compat source source/glib source/libs source/gba_nds_fat\
			source/resource source/plugin source/plugin/Image source/plugin/Sound \
			source/plugin/Video source/zlib \
			source/plugin/Sound/libgme \
			source/plugin/Sound/libgme/disabled source/plugin/Sound/libgme/documents \
			source/plugin/Sound/libgme/format_Ay source/plugin/Sound/libgme/format_Gb \
			source/plugin/Sound/libgme/format_Hes source/plugin/Sound/libgme/format_Kss \
			source/plugin/Sound/libgme/format_Nes source/plugin/Sound/libgme/format_Sap \
			source/plugin/Sound/libgme/format_Sms \
			source/plugin/Sound/libmidi \
			source/procbody source/procbody/proc_AudioPlay source/procbody/Proc_BinView source/procbody/proc_DPGPlay \
			source/procbody/proc_BootROM source/procbody/proc_FileList source/procbody/proc_ImageView \
			source/procbody/proc_Memo source/procbody/proc_MemoList source/procbody/proc_TextView \
			source/plugin/Sound/libmp3
DATA		:=

#---------------------------------------------------------------------------------
# options for code generation
# ARM (not Thumb) code is kept on purpose: the decoders are speed critical.
#---------------------------------------------------------------------------------
ARCH	:=	-marm -march=armv5te -mtune=arm946e-s

CFLAGS	:=	-g -Wall -O2 -DNO_VIZ \
			-fomit-frame-pointer -ffast-math \
			-ffunction-sections -fdata-sections \
			-fno-delete-null-pointer-checks -fno-isolate-erroneous-paths-dereference \
			-Wno-unused-variable -Wno-unused-but-set-variable \
			$(ARCH)

CFLAGS	+=	$(INCLUDE) -include fishcompat.h -DARM9 -DPluginMode_Sound -DPluginMode_Image -DUSEDPG -DUSELIBMD5
CXXFLAGS	:=	$(CFLAGS) -fno-rtti -fno-exceptions -std=gnu++14 -Wno-register -fpermissive

ASFLAGS	:=	-g $(ARCH) $(INCLUDE) -DARM9

LDFLAGS	=	-specs=$(CALICO)/share/ds9.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)

#---------------------------------------------------------------------------------
# any extra libraries we wish to link with the project (calico is added by ds_rules)
#---------------------------------------------------------------------------------
LIBS	:=	-lfat -lnds9

#---------------------------------------------------------------------------------
# list of directories containing libraries, this must be the top level containing
# include and lib
#---------------------------------------------------------------------------------
LIBDIRS	:=	$(LIBNDS)

#---------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))
#---------------------------------------------------------------------------------

export ARM9ELF	:=	$(CURDIR)/$(TARGET).elf
export DEPSDIR	:=	$(CURDIR)/$(BUILD)

export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) \
			$(foreach dir,$(DATA),$(CURDIR)/$(dir))

CFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES	:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
BINFILES	:=	$(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))

export LD	:=	$(CXX)

export OFILES	:=	$(addsuffix .o,$(BINFILES)) \
			$(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)

export INCLUDE	:=	$(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
			$(foreach dir,$(LIBDIRS),-I$(dir)/include) \
			-I$(CURDIR)/$(BUILD)

export LIBPATHS	:=	$(foreach dir,$(LIBDIRS),-L$(dir)/lib)

.PHONY: $(BUILD) clean

#---------------------------------------------------------------------------------
$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/fs.mk

#---------------------------------------------------------------------------------
clean:
	@echo clean ...
	@rm -fr $(BUILD) *.elf *.map *.lst

#---------------------------------------------------------------------------------
else

DEPENDS	:=	$(OFILES:.o=.d)

#---------------------------------------------------------------------------------
# main targets
#---------------------------------------------------------------------------------
$(ARM9ELF)	:	$(OFILES)

#---------------------------------------------------------------------------------
%.bin.o	:	%.bin
	@echo $(notdir $<)
	@$(bin2o)

-include $(DEPENDS)

#---------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------
