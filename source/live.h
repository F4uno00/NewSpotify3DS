#pragma once
// Experimental one-track output. Fixed-size NDSP ring, no audio files on SD.
enum { LIVE_COUNT=8, LIVE_BYTES=9600 };
static ndspWaveBuf liveWave[LIVE_COUNT];
static u8 *liveData;
static int liveSlot,liveUsed,liveQueued;
static bool liveCancel,liveExit;
static bool pollLive(void){
 if(liveCancel)return false;
 if(!aptMainLoop()){liveExit=liveCancel=true;return false;}
 hidScanInput();
 if(hidKeysHeld()&(KEY_B|KEY_START))liveCancel=true;
 if(deadline&&osGetTime()>=deadline){deadline=0;timerIndex=0;liveCancel=true;}
 return !liveCancel;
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
   *buf=(ndspWaveBuf){.data_vaddr=dst,.nsamples=LIVE_BYTES/4};
   DSP_FlushDataCache(dst,LIVE_BYTES);
   ndspChnWaveBufAdd(2,buf);
   liveSlot=(liveSlot+1)%LIVE_COUNT;liveUsed=0;
   if(++liveQueued==4){
    ndspChnSetPaused(2,false);
    waitUI("Spotify   /   3DS     B   Stop");
   }
  }
 }
 return len;
}
static void playLive(void){
 Card *c=&cards[indexOnPage];
 if(!itemCount||!c->play||collection(view)||view==PROFILE||view==DEVICES||strlen(c->id)!=22){
  strcpy(message,"Seleziona un brano Spotify");return;
 }
 if(!audio()){error=0;strcpy(message,"DSP non disponibile");return;}
 void *pool=memalign(4096,0x100000);
 liveData=linearAlloc(LIVE_COUNT*LIVE_BYTES);
 if(!pool||!liveData||R_FAILED(socInit(pool,0x100000))){
  if(liveData)linearFree(liveData);
  free(pool);strcpy(message,"Memoria / Wi-Fi");return;
 }
 showLink=false;message[0]=0;onlineDraw();
 waitUI("Spotify Premium...   B   Stop");
 liveCancel=liveExit=false;liveSlot=liveUsed=liveQueued=0;
 memset(liveWave,0,sizeof liveWave);
 ndspChnReset(2);ndspChnSetRate(2,24000);
 ndspChnSetFormat(2,NDSP_FORMAT_STEREO_PCM16);
 ndspChnSetPaused(2,true);
 char request[66];memcpy(request,token,43);memcpy(request+43,c->id,22);request[65]=0;
 long status=0;CURLcode result=CURLE_FAILED_INIT;
 if(curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK){
  CURL *curl=curl_easy_init();
  if(curl){
   curl_easy_setopt(curl,CURLOPT_URL,BASE "audio");
   curl_easy_setopt(curl,CURLOPT_CAINFO,TRUST);
   curl_easy_setopt(curl,CURLOPT_SSL_VERIFYPEER,1L);
   curl_easy_setopt(curl,CURLOPT_SSL_VERIFYHOST,2L);
   curl_easy_setopt(curl,CURLOPT_POSTFIELDS,request);
   curl_easy_setopt(curl,CURLOPT_POSTFIELDSIZE,65L);
   curl_easy_setopt(curl,CURLOPT_WRITEFUNCTION,liveWrite);
   curl_easy_setopt(curl,CURLOPT_WRITEDATA,curl);
   curl_easy_setopt(curl,CURLOPT_NOPROGRESS,0L);
   curl_easy_setopt(curl,CURLOPT_XFERINFOFUNCTION,liveProgress);
   curl_easy_setopt(curl,CURLOPT_NOSIGNAL,1L);
   curl_easy_setopt(curl,CURLOPT_CONNECTTIMEOUT,12L);
   curl_easy_setopt(curl,CURLOPT_TIMEOUT,1280L);
   curl_easy_setopt(curl,CURLOPT_LOW_SPEED_LIMIT,100L);
   curl_easy_setopt(curl,CURLOPT_LOW_SPEED_TIME,60L);
   result=curl_easy_perform(curl);
   curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,&status);curl_easy_cleanup(curl);
  }
  curl_global_cleanup();
 }
 memset(request,0,sizeof request);
 if(!liveCancel&&liveQueued>=4&&result==CURLE_OK){
  unsigned long long end=osGetTime()+1000;
  while(osGetTime()<end&&pollLive())gspWaitForVBlank();
 }
 ndspChnWaveBufClear(2);ndspChnReset(2);linearFree(liveData);liveData=NULL;
 socExit();free(pool);
 if(liveCancel)strcpy(message,"Stop 3DS");
 else if(status==428||status==401)strcpy(message,"Profilo > Disconnetti e rifai login");
 else if(status==424)strcpy(message,"Spotify Web Player non pronto (424)");
 else if(status==403)strcpy(message,"Spotify ha negato Play (403)");
 else if(status==429)strcpy(message,"Player occupato, riprova (429)");
 else if(status==200&&liveQueued>=4&&result==CURLE_OK)strcpy(message,"Fine audio 3DS");
 else snprintf(message,sizeof message,"Audio 3DS   HTTP %ld   TLS %d",status,(int)result);
 syncAt=osGetTime()+5000;
}
