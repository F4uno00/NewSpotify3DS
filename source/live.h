#pragma once
// One HTTPS request per track or position change. Fixed-size NDSP ring, no audio files on SD.
enum { LIVE_COUNT=8, LIVE_BYTES=9600 };
static ndspWaveBuf liveWave[LIVE_COUNT];
static u8 *liveData;
static int liveSlot,liveUsed,liveQueued,livePeak;
static bool liveCancel,liveExit;
enum { LIVE_RUN, LIVE_STOP, LIVE_BACK, LIVE_NEXT, LIVE_SEEK, LIVE_PAUSE, LIVE_END, LIVE_RETRY };
static int liveCommand;
static bool reconnecting;
static u32 liveStart,livePosition,liveDuration;
static unsigned long long lastPaint;
static void livePanel(const char *state){
 u8 *b=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
 rect(b,0,0,320,240,INK);
 rawLabel(b,12,8,cards[indexOnPage].title,WHITE,1,310);
 rawLabel(b,12,38,state,GREEN,0,310);
 char elapsed[16],length[16];clockText(elapsed,livePosition);clockText(length,liveDuration);
 rawLabel(b,12,69,elapsed,GRAY,0,130);rawLabel(b,242,69,liveDuration?length:"--:--",GRAY,0,319);
 int px=liveDuration?(int)(livePosition*292ULL/liveDuration):0;
 rect(b,14,109,292,5,GRAY);
 if(px>0)rect(b,14,109,px,5,GREEN);
 if(liveDuration)rect(b,10+px,103,8,17,GREEN);
 box(b,6,137,81,44,"ZL  |<",false);
 box(b,92,137,136,44,liveCommand==LIVE_PAUSE?"A   Play":"A   Pausa",true);
 box(b,233,137,81,44,"ZR  >|",false);
 box(b,6,190,308,42,"B   Stop",false);
 flushUI();
}
static bool pollLive(void){
 if(liveCancel)return false;
 if(!aptMainLoop()){liveExit=liveCancel=true;liveCommand=LIVE_STOP;return false;}
 hidScanInput();
 u32 k=hidKeysDown();
 unsigned long long now=osGetTime();
 if(k&KEY_TOUCH){
  touchPosition p;hidTouchRead(&p);
  if(p.py>=190)k=KEY_B;
  else if(p.py>=137&&p.py<182)k=p.px<90?KEY_ZL:p.px>=230?KEY_ZR:KEY_A;
  else if(p.py>=88&&p.py<=131&&liveDuration){
   int px=p.px<14?0:p.px>=306?291:(int)p.px-14;
   livePosition=(u32)(liveDuration*(unsigned long long)px/292);
   if(liveCommand!=LIVE_PAUSE)liveCommand=LIVE_SEEK;
  }
 }
 if(deadline&&now>=deadline){deadline=0;timerIndex=0;k=KEY_B;}
 if(k&(KEY_B|KEY_START))liveCommand=LIVE_STOP;
 else if(k&KEY_ZL)liveCommand=LIVE_BACK;
 else if(k&KEY_ZR)liveCommand=LIVE_NEXT;
 else if(k&KEY_A)liveCommand=liveCommand==LIVE_PAUSE?LIVE_SEEK:LIVE_PAUSE;
 if(liveCommand!=LIVE_RUN){liveCancel=true;return false;}
 if(now-lastPaint>=250){
  lastPaint=now;
  livePanel(reconnecting?"Riconnessione...":liveQueued>=4?"Spotify   /   Audio 3DS":"Connessione...");
 }
 return true;
}
static void samplePosition(void){
 if(liveCommand==LIVE_SEEK)return;
 int pending=0;
 for(int i=0;i<LIVE_COUNT;i++)if(liveWave[i].status==NDSP_WBUF_QUEUED||liveWave[i].status==NDSP_WBUF_PLAYING)pending++;
 livePosition=liveStart+100*(liveQueued>pending?liveQueued-pending:0);
 if(liveDuration&&livePosition>liveDuration)livePosition=liveDuration;
}
static int liveProgress(void *ctx,curl_off_t a,curl_off_t b,curl_off_t c,curl_off_t d){
 return !pollLive();
}
static size_t liveWrite(char *p,size_t width,size_t count,void *arg){
 size_t len=width*count,left=len;
 long code=0;
 curl_easy_getinfo((CURL*)arg,CURLINFO_RESPONSE_CODE,&code);
 if(code!=200)return len;
 while(left){
  ndspWaveBuf *buf=&liveWave[liveSlot];
  while(buf->status!=NDSP_WBUF_DONE&&buf->status!=NDSP_WBUF_FREE){
   if(!pollLive())return 0;
   gspWaitForVBlank();
  }
  u8 *dst=liveData+liveSlot*LIVE_BYTES;
  size_t n=LIVE_BYTES-liveUsed;
  if(n>left)n=left;
  memcpy(dst+liveUsed,p,n);liveUsed+=n;left-=n;p+=n;
  if(liveUsed==LIVE_BYTES){
   for(int i=0;i<LIVE_BYTES/2;i++){
    int level=abs((int)((s16*)dst)[i]);if(level>livePeak)livePeak=level;
   }
   *buf=(ndspWaveBuf){.data_vaddr=dst,.nsamples=LIVE_BYTES/4};
   DSP_FlushDataCache(dst,LIVE_BYTES);
   ndspChnWaveBufAdd(2,buf);
   liveSlot=(liveSlot+1)%LIVE_COUNT;liveUsed=0;
   ++liveQueued;samplePosition();
   if(liveQueued==4){
    ndspChnSetPaused(2,false);
    livePanel("Spotify   /   Audio 3DS");
   }
  }
 }
 return len;
}
static void liveChannel(void){
 ndspChnReset(2);ndspChnSetRate(2,24000);
 ndspChnSetFormat(2,NDSP_FORMAT_STEREO_PCM16);
 float mix[12]={1.0f,1.0f};ndspChnSetMix(2,mix);
 ndspChnSetPaused(2,false);
}
static void liveResult(void){
 u8 *b=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
 rect(b,0,0,320,240,INK);
 label(b,12,16,"Audio 3DS   /   1.8.0",GREEN,1,310);
 rawLabel(b,12,61,message,WHITE,0,315);
 char stats[64];snprintf(stats,sizeof stats,"PCM %d KB    Peak %d",liveQueued*LIVE_BYTES/1024,livePeak);
 rawLabel(b,12,99,stats,GRAY,0,310);
 if(ready)label(b,12,145,"Y   Test audio locale",GREEN,0,310);
 box(b,8,183,304,45,"B   Indietro",true);flushUI();
 while(aptMainLoop()){
  hidScanInput();u32 k=hidKeysDown();
  if(k&(KEY_B|KEY_START|KEY_TOUCH))return;
  if((k&KEY_Y)&&ready){
   s16 *tone=linearAlloc(LIVE_BYTES);
   if(tone){
    for(int i=0;i<LIVE_BYTES/4;i++)tone[2*i]=tone[2*i+1]=(s16)(3000*sin(6.28318530718*440*i/24000));
    ndspWaveBuf waveTest={.data_vaddr=tone,.nsamples=LIVE_BYTES/4,.looping=true};
    liveChannel();DSP_FlushDataCache(tone,LIVE_BYTES);ndspChnWaveBufAdd(2,&waveTest);
    for(int j=0;j<24;j++)gspWaitForVBlank();
    ndspChnWaveBufClear(2);ndspChnReset(2);linearFree(tone);
   }
  }
  gspWaitForVBlank();
 }
 liveExit=true;
}
static void streamTrack(void){
 liveCancel=false;livePeak=liveQueued=0;liveCommand=LIVE_RUN;lastPaint=0;liveStart=livePosition;
 Card *c=&cards[indexOnPage];
 if(!itemCount||collection(view)||view==PROFILE||view==DEVICES||strlen(c->id)!=22){
  strcpy(message,"Seleziona un brano Spotify");return;
 }
 if(!audio()){error=0;strcpy(message,"DSP non disponibile");return;}
 void *pool=memalign(4096,0x100000);
 liveData=linearAlloc(LIVE_COUNT*LIVE_BYTES);
 if(!pool||!liveData||R_FAILED(socInit(pool,0x100000))){
  if(liveData)linearFree(liveData);
  free(pool);strcpy(message,"Memoria / Wi-Fi");return;
 }
 showLink=fullPlayer=false;message[0]=0;
 u8 *top=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL);
 onlineDraw();
 u8 *other=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL);
 if(other!=top)memcpy(other,top,400*720);
 livePanel("Connessione...");
 liveCancel=liveExit=false;liveSlot=liveUsed=liveQueued=0;
 memset(liveWave,0,sizeof liveWave);
 liveChannel();
 ndspChnSetPaused(2,true);
 char request[84];snprintf(request,sizeof request,"%.43s%.22s:%lu",token,c->id,(unsigned long)liveStart);
 long status=0;CURLcode result=CURLE_FAILED_INIT;
 if(curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK){
  CURL *curl=curl_easy_init();
  if(curl){
   curl_easy_setopt(curl,CURLOPT_URL,BASE "audio");
   curl_easy_setopt(curl,CURLOPT_CAINFO,TRUST);
   curl_easy_setopt(curl,CURLOPT_SSL_VERIFYPEER,1L);
   curl_easy_setopt(curl,CURLOPT_SSL_VERIFYHOST,2L);
   curl_easy_setopt(curl,CURLOPT_POSTFIELDS,request);
   curl_easy_setopt(curl,CURLOPT_POSTFIELDSIZE,(long)strlen(request));
   curl_easy_setopt(curl,CURLOPT_WRITEFUNCTION,liveWrite);
   curl_easy_setopt(curl,CURLOPT_WRITEDATA,curl);
   curl_easy_setopt(curl,CURLOPT_NOPROGRESS,0L);
   curl_easy_setopt(curl,CURLOPT_XFERINFOFUNCTION,liveProgress);
   curl_easy_setopt(curl,CURLOPT_NOSIGNAL,1L);
   curl_easy_setopt(curl,CURLOPT_CONNECTTIMEOUT,12L);
   curl_easy_setopt(curl,CURLOPT_TIMEOUT,1280L);
   curl_easy_setopt(curl,CURLOPT_LOW_SPEED_LIMIT,100L);
   curl_easy_setopt(curl,CURLOPT_LOW_SPEED_TIME,32L);
   result=curl_easy_perform(curl);
   curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,&status);curl_easy_cleanup(curl);
  }
  curl_global_cleanup();
 }
 memset(request,0,sizeof request);
 if(!liveCancel&&liveQueued>=4&&result==CURLE_OK){
  unsigned long long end=osGetTime()+1000;
  while(osGetTime()<end&&pollLive()){samplePosition();if(livePosition>=liveStart+100*liveQueued)break;gspWaitForVBlank();}
 }
 samplePosition();
 ndspChnWaveBufClear(2);ndspChnReset(2);linearFree(liveData);liveData=NULL;
 socExit();free(pool);
 if(liveCancel)strcpy(message,"Stop 3DS");
 else if(status==428||status==401)snprintf(message,sizeof message,"%ld   Rifai il login dal Profilo",status);
 else if(status==424)strcpy(message,"Spotify Web Player non pronto (424)");
 else if(status==403)strcpy(message,"Spotify ha negato Play (403)");
 else if(status==429)strcpy(message,"Player occupato, riprova (429)");
 else if(status==200&&liveQueued>=4&&result==CURLE_OK){
  liveCommand=liveDuration&&livePosition+2200<liveDuration?LIVE_RETRY:LIVE_END;
  strcpy(message,liveCommand==LIVE_END?"Fine audio 3DS":"Flusso interrotto");
 }
 else snprintf(message,sizeof message,"Audio 3DS   HTTP %ld   TLS %d",status,(int)result);
 if(!liveCancel&&liveCommand==LIVE_RUN&&(!status||status==429||status>=500||(status==200&&result!=CURLE_OK)))liveCommand=LIVE_RETRY;
 syncAt=osGetTime()+5000;
}
static void playLive(void){
 liveExit=false;livePosition=0;
 int retries=0;
 bool failed=false;
 if(keepAwake)aptSetSleepAllowed(false);
 for(;;){
  liveDuration=le32(cards[indexOnPage].pad+1);
  if(liveDuration>86400000)liveDuration=0;
  streamTrack();
  if(liveExit||liveCommand==LIVE_STOP)break;
  handlePause:
  if(liveCommand==LIVE_PAUSE){
   if(keepAwake)aptSetSleepAllowed(true);
   while(liveCommand==LIVE_PAUSE){
    livePanel("In pausa");
    for(int i=0;i<5&&liveCommand==LIVE_PAUSE;i++){
     gspWaitForVBlank();liveCancel=false;pollLive();
    }
   }
   if(keepAwake)aptSetSleepAllowed(false);
   if(liveExit||liveCommand==LIVE_STOP)break;
  }
  if(liveCommand==LIVE_RETRY){
   if(++retries>2){failed=true;break;}
   liveCancel=false;liveCommand=LIVE_RUN;reconnecting=true;lastPaint=0;
   for(int i=0;i<75*retries;i++){
    if(!pollLive())break;
    gspWaitForVBlank();
   }
   reconnecting=false;
   if(liveCommand==LIVE_PAUSE)goto handlePause;
   if(liveCommand==LIVE_RUN)continue;
   if(liveCommand==LIVE_STOP||liveExit)break;
  }
  if(liveCommand==LIVE_SEEK){retries=0;continue;}
  if(liveCommand==LIVE_BACK||liveCommand==LIVE_NEXT||liveCommand==LIVE_END){
   int dir=liveCommand==LIVE_BACK?-1:1;
   livePosition=0;retries=0;
   if(!nextPlayable(dir)){
    if(dir<0&&unlocked&&itemCount)continue;
    break;
   }
   continue;
  }
  failed=true;break;
 }
 if(keepAwake)aptSetSleepAllowed(true);
 if(failed&&!liveExit)liveResult();
}
