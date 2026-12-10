#ifndef MAIN_INIT_H_
#define MAIN_INIT_H_

//////////////////////////////////////////////////////////////////////
// libnds 2 / calico port: calico owns the IRQ dispatcher and PXI FIFO.
// irqInit/fifoInit/installSystemFIFO are gone; the click-sound addresses
// that were sent over FIFO_USER_01/02 are now fields in IPC6.

static inline void main_InitIRQ(void)
{
    irqSet(IRQ_TIMER1,InterruptHandler_Timer1_Null);
    irqSet(IRQ_VBLANK,InterruptHandler_VBlank);
    irqEnable( IRQ_VBLANK | IRQ_TIMER1 );
    
    snd_click_short_c_bin=IPC6->ClickShortAddr;
    snd_click_long_c_bin=IPC6->ClickLongAddr;
}

static inline void main_InitVsync(void)
{
    VsyncPassed=false;
}

#define PM_NDSLITE_ADR (4)
#define PM_NDSLITE_ISLITE BIT(6)
#define PM_NDSLITE_ExternalPowerPresent BIT(3)
#define PM_NDSLITE_BRIGHTNESS(x) ((x & 0x03)<<0)
#define PM_NDSLITE_BRIGHTNESS_MASK (PM_NDSLITE_BRIGHTNESS(3))

static bool isNDSLite;

static inline void main_InitNDSL(void)
{
    isNDSLite=false;
    IPC6->DefaultBrightness=0;
    IPC6->Brightness=0xff;
  
    if(systemIsTwlMode()){
        IPC6->DSType=DST_DSi;
        return;
    }
  
    if( (PM_GetRegister(PM_NDSLITE_ADR) & PM_NDSLITE_ISLITE) == 0){
        IPC6->DSType=DST_DS;
        return;
    }
  
    IPC6->DSType=DST_DSLite;
    isNDSLite=true;
  
    u8 data;
    data=PM_GetRegister(PM_NDSLITE_ADR);
    data&=PM_NDSLITE_BRIGHTNESS_MASK;
    IPC6->DefaultBrightness=data;
}

static inline void main_InitSoundDevice(void)
{
    // We drive the sound hardware directly (no calico sound server).
    pmSoundSetAmpPower(true);
	REG_SOUNDCNT = SOUND_ENABLE | SOUND_VOL(0x7F);
    swiChangeSoundBias(1,0x400);
}

__attribute__((noinline)) static void main_InitAll(void)
{
    IPC6->heartbeat=0;
  
    // (calico has already set up IRQs, DMA and the RTC)
    
    IPC6->RequestUpdateIPC=true;
    IPC6->curtimeFlag=true;
  
    IPC6->RESET=0;
  
    IPC6->XYButtons=0;
    IPC6->PanelOpened=true;
        
    IPC6->DPG_ControlPowerLED=false;
    IPC6->LCDPowerControl=LCDPC_NOP;
  
    IPC6->RequestStopSound=false;
  
    IPC6->strpcmControl=ESC_NOP;
  
    IPC6->IR=IR_NULL;
  
    IPC6->ClickSE.Apply=false;
    
    IPC6->SoundChannels=0;
    
    // envReadNvramSettings() (called in main) fills the user settings block.
    IPC6->UserLanguage=g_envUserSettings->config.language;
    IPC6->BirthMonth=g_envUserSettings->user.birth_month;
    IPC6->BirthDay=g_envUserSettings->user.birth_day;
  
    main_InitNDSL();
  
    main_InitVsync();
  
    main_InitIRQ();
  
    main_InitSoundDevice();
}

#endif /*MAIN_INIT_H_*/
