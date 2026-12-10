#---------------------------------------------------------------------------------
# FishShell2 ARM7 (devkitARM + libnds 2.x / calico)
#---------------------------------------------------------------------------------
.SUFFIXES:
#---------------------------------------------------------------------------------
ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM")
endif

include $(DEVKITARM)/ds_rules

#---------------------------------------------------------------------------------
BUILD		:=	build
SOURCES		:=	source source/fpga source/libmp2 source/resources
INCLUDES	:=	source source/fpga source/libmp2 source/resources
DATA		:=

#---------------------------------------------------------------------------------
# options for code generation
#---------------------------------------------------------------------------------
ARCH	:=	-marm -mcpu=arm7tdmi -mtune=arm7tdmi

CFLAGS	:=	-g -Wall -O2 \
		-fomit-frame-pointer -ffast-math \
		-ffunction-sections -fdata-sections \
			-fno-delete-null-pointer-checks -fno-isolate-erroneous-paths-dereference \
		-Wno-unused-variable -Wno-unused-but-set-variable \
		$(ARCH)

CFLAGS	+=	$(INCLUDE) -DARM7 -D_FPM_ARM -DUSE_MP2 -DFPM_DEFAULT -DIGNORE_MAD_LAYER_I \
		-DOPT_ACCURACY -DASO_IMDCT -DASO_INTERLEAVE1
CXXFLAGS	:=	$(CFLAGS) -fno-rtti -fno-exceptions -std=gnu++14 -Wno-register -fpermissive

ASFLAGS	:=	-g $(ARCH) $(INCLUDE) -DARM7
LDFLAGS	=	-specs=$(CALICO)/share/ds7.specs -g $(ARCH) -Wl,-Map,$(notdir $*).map

LIBS	:=	-lnds7

#---------------------------------------------------------------------------------
LIBDIRS	:=	$(LIBNDS)

#---------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))
#---------------------------------------------------------------------------------

export ARM7ELF	:=	$(CURDIR)/$(TARGET).elf
export DEPSDIR	:=	$(CURDIR)/$(BUILD)

export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir))

CFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES	:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
BINFILES	:=	$(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))

export OFILES	:=	$(addsuffix .o,$(BINFILES)) \
			$(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)

export INCLUDE	:=	$(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
			$(foreach dir,$(LIBDIRS),-I$(dir)/include) \
			-I$(CURDIR)/$(BUILD)

export LIBPATHS	:=	$(foreach dir,$(LIBDIRS),-L$(dir)/lib)

export LD	:=	$(CXX)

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
$(ARM7ELF)	:	$(OFILES)

#---------------------------------------------------------------------------------
%.bin.o	:	%.bin
	@echo $(notdir $<)
	@$(bin2o)

-include $(DEPENDS)

#---------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------
