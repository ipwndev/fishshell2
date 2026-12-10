#---------------------------------------------------------------------------------
# FishShell2 top-level Makefile (devkitARM + libnds 2.x / calico)
#---------------------------------------------------------------------------------
.SUFFIXES:
#---------------------------------------------------------------------------------
ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM")
endif

include $(DEVKITARM)/ds_rules

export GAME_TITLE	:=	FishShell2
export GAME_SUBTITLE1	:=	DS/DSi MediaPlayer
export GAME_SUBTITLE2	:=	Team KRypt0n
export GAME_ICON	:=	$(CURDIR)/icon.bmp
export TARGET		:=	fishell2
export TOPDIR		:=	$(CURDIR)

.PHONY: all clean arm7 arm9

#---------------------------------------------------------------------------------
all: $(TARGET).nds

#---------------------------------------------------------------------------------
# ndstool builds a DSi-enhanced (hybrid) ROM automatically when the ELFs carry
# calico's TWL sections, so the same .nds runs in DS mode and DSi mode.
#---------------------------------------------------------------------------------
$(TARGET).nds	:	arm7 arm9
	ndstool -c $(TARGET).nds -7 arm7/$(TARGET).elf -9 arm9/$(TARGET).elf \
		-b $(GAME_ICON) "$(GAME_TITLE);$(GAME_SUBTITLE1);$(GAME_SUBTITLE2)"
	@echo built ... $(notdir $@)

#---------------------------------------------------------------------------------
arm7:
	$(MAKE) -C arm7 -f fs.mk

#---------------------------------------------------------------------------------
arm9:
	$(MAKE) -C arm9 -f fs.mk

#---------------------------------------------------------------------------------
clean:
	$(MAKE) -C arm9 -f fs.mk clean
	$(MAKE) -C arm7 -f fs.mk clean
	rm -f $(TARGET).nds
