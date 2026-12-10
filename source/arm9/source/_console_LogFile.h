
#define LogFile_BufSize (32768)
typedef struct {
  u32 WriteTopSector;
  u32 TopPos;
  u32 BufPos;
  u32 BufSize;
  char Buf[LogFile_BufSize];
  bool Pause;
} TLogFile;

static TLogFile LogFile;

void _consoleInitLogFile(void)
{
	TLogFile *plf=&LogFile;
	
  plf->WriteTopSector=0;
  plf->TopPos=0;
  plf->BufPos=0;
  plf->BufSize=0;
  plf->Buf[0]=0;
  plf->Pause=false;
}

void _consoleSetLogFile(void *_pf)
{
  FAT_FILE *pf=(FAT_FILE*)_pf;
  
	TLogFile *plf=&LogFile;
	
	u32 spc=FAT2_GetSecPerClus();
	if((LogFile_BufSize/512)<spc) spc=LogFile_BufSize/512;
	
  if(FAT2_GetFileSize(pf)<(spc*512)) StopFatalError(11001,"Log file size error!!\n");
  
  plf->BufPos=0;
  plf->BufSize=spc*512;
  plf->Buf[0]=0;
  plf->Pause=false;
  
  // 初期化してから書き込み先セクタ番号を設定する。
  plf->WriteTopSector=FAT2_ClustToSect(pf->firstCluster);
  
  for(u32 idx=0;idx<plf->BufSize;idx++){
    plf->Buf[idx]='-';
  }
  
  {
    u32 top=plf->WriteTopSector; plf->WriteTopSector=0; // no log writes while printing
    bool ok=disc_WriteSectors(top,plf->BufSize/512,plf->Buf);
    plf->WriteTopSector=top;
  }
  
  LogOutFlag=false;
  
  _consolePrintf("Start log file. topsector=%d size=%dbyte\n",plf->WriteTopSector,plf->BufSize);
//  _consolePrintf("%08x\n",data);
  _consolePrintf("AppName %s %s\n%s\n%s\n%s\n",ROMTITLE,ROMVERSION,ROMDATE,ROMENV,ROMWEB);
  _consolePrintf("__current pc=0x%08x sp=0x%08x\n",__current_pc(),__current_sp());
  
  DISCIO_ShowAdapterInfo();
  
  plf->TopPos=plf->BufPos;
}

void _consoleClearLogFile(void)
{
	TLogFile *plf=&LogFile;
	
	plf->WriteTopSector=0;
	plf->TopPos=0;
	plf->BufPos=0;
	plf->BufSize=0;
	plf->Buf[0]=0;
	plf->Pause=false;
	
	LogOutFlag=false;
}
bool _consoleGetLogFile(void)
{
	TLogFile *plf=&LogFile;
  if(plf->WriteTopSector==0) return(false);
  return(true);
}

void _consoleSetLogOutFlag(bool f)
{
  LogOutFlag=f;
}

static u32 wslastidx;

void _consoleLogPause(void)
{
	TLogFile *plf=&LogFile;
	plf->Pause=true;
  wslastidx=plf->BufPos/512;
}

void _consoleLogResume(void)
{
	TLogFile *plf=&LogFile;
	
	if(plf->Pause==false) return;
	plf->Pause=false;
	
  if(plf->WriteTopSector==0) return;
  
  u32 wsidx=plf->BufPos/512;
  u32 wscnt=plf->BufSize/512;
  
  if(wslastidx<=wsidx){
    disc_WriteSectors(plf->WriteTopSector+wslastidx,wsidx-wslastidx+1,&plf->Buf[wslastidx*512]);
    }else{
    disc_WriteSectors(plf->WriteTopSector+0,wscnt,&plf->Buf[0*512]);
  }
}

// libnds 2 / calico: sector writes go to the ARM7 over PXI and block, which
// would deadlock inside an IRQ handler. Text logged from IRQ context is
// buffered and written by the next log call from thread context.
static inline bool LogInIrqMode(void)
{
  u32 cpsr;
  asm volatile("mrs %0, cpsr" : "=r"(cpsr));
  return((cpsr&0x1f)==0x12);
}
static volatile s32 LogDeferredSector=-1;

volatile u32 g_LogLineCount=0;

static void StoreLogSector(const char *s)
{
	g_LogLineCount++;
	TLogFile *plf=&LogFile;
	
  if(plf->WriteTopSector==0) return;
  
  u32 wsidx=plf->BufPos/512;
  
  while(*s!=0){
    if(*s=='\n') plf->Buf[plf->BufPos++]='\r';
    plf->Buf[plf->BufPos++]=*s++;
    if(plf->BufPos+1==plf->BufSize) plf->BufPos=plf->TopPos;
  }
  plf->Buf[plf->BufPos]='!';
  plf->Buf[plf->BufPos+1]='\0';
  
  if(plf->Pause==false){
    if(LogInIrqMode()){
      LogDeferredSector=0; // flush the whole buffer later
    }else{
      if(LogDeferredSector>=0){
        LogDeferredSector=-1;
        disc_WriteSectors(plf->WriteTopSector,plf->BufSize/512,plf->Buf);
      }else{
        // write every sector the new text touched (it can span a boundary)
        u32 weidx=plf->BufPos/512;
        if(weidx>=wsidx){
          disc_WriteSectors(plf->WriteTopSector+wsidx,weidx-wsidx+1,&plf->Buf[wsidx*512]);
        }else{
          disc_WriteSectors(plf->WriteTopSector,plf->BufSize/512,plf->Buf); // wrapped
        }
      }
    }
  }
}
