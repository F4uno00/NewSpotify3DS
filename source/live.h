#pragma once
#include <stdatomic.h>
#include "sequence.h"

// Only the worker touches its TLS handle and queued NDSP buffers.
// UI code exchanges progress/cancellation with it and joins before freeing PCM.
enum { LIVE_COUNT=12 };
static int liveRate=24000;
#define LIVE_BYTES (liveRate*4/10)
static Thread receiver;
static atomic_int cancelAudio,playedMs,filled,workerDone;
static bool playbackError;
static ndspWaveBuf liveWave[LIVE_COUNT];
static u8 *liveData;
static int liveSlot,liveUsed,liveQueued,livePeak;
static long audioStatus;
static CURLcode audioResult;
static char liveRequest[84];
static u32 liveStart;
static int musicVolume=85,repeatLocal,retries;
static bool randomLocal;
static unsigned long long retryAt;
static int sourceView,sourceIndex,sourceTotal,shuffleStep,shuffleLeft;
static char sourceArg[64];
static Card sourcePage[3];
static int pageBase,pageSize;
static bool pageMore;

static void samplePosition(void){
 int pending=0;
 for(int i=0;i<LIVE_COUNT;i++)if(liveWave[i].status==NDSP_WBUF_QUEUED||liveWave[i].status==NDSP_WBUF_PLAYING)pending++;
 playedMs=liveStart+100*(liveQueued>pending?liveQueued-pending:0);
}
static int liveProgress(void *ctx,curl_off_t a,curl_off_t b,curl_off_t c,curl_off_t d){
 return cancelAudio;
}
static size_t liveWrite(char *p,size_t width,size_t count,void *arg){
 size_t len=width*count,left=len;
 long code=0;
 curl_easy_getinfo((CURL*)arg,CURLINFO_RESPONSE_CODE,&code);
 if(code!=200)return len;
 while(left){
  ndspWaveBuf *buf=&liveWave[liveSlot];
  while(buf->status!=NDSP_WBUF_DONE&&buf->status!=NDSP_WBUF_FREE){
   if(cancelAudio)return 0;
   svcSleepThread(10000000);
  }
  u8 *dst=liveData+liveSlot*LIVE_BYTES;
  size_t n=LIVE_BYTES-liveUsed;
  if(n>left)n=left;
  memcpy(dst+liveUsed,p,n);liveUsed+=n;left-=n;p+=n;
  if(liveUsed==LIVE_BYTES){
   for(int i=0;i<LIVE_BYTES/2;i+=8){
    int level=abs((int)((s16*)dst)[i]);if(level>livePeak)livePeak=level;
   }
   *buf=(ndspWaveBuf){.data_vaddr=dst,.nsamples=LIVE_BYTES/4};
   DSP_FlushDataCache(dst,LIVE_BYTES);
   ndspChnWaveBufAdd(2,buf);
   liveSlot=(liveSlot+1)%LIVE_COUNT;liveUsed=0;
   ++liveQueued;filled=liveQueued;samplePosition();
   if(liveQueued==2){
    ndspChnSetPaused(2,false);

   }
  }
 }
 return len;
}
static void liveChannel(void){
 ndspChnReset(2);ndspChnSetRate(2,liveRate);
 ndspChnSetFormat(2,NDSP_FORMAT_STEREO_PCM16);
 float mix[12]={1.0f,1.0f};ndspChnSetMix(2,mix);
 ndspChnSetPaused(2,false);
}
// Hardware output EQ. A single biquad is available on NDSP channel 2.
static void outputEQ(void){
 ndspChnIirBiquadSetEnable(2,false);
 if(!outputTone)return;
 float hz=(float[]){0,180,1800,5500}[outputTone];
 float w=6.28318530718f*hz/NDSP_SAMPLE_RATE;
 float alpha=sinf(w)/1.6f,mid=-2*cosf(w),a=1.2589254f;
 bool enabled=ndspChnIirBiquadSetParamsCustomFilter(2,1+alpha/a,mid,1-alpha/a,1+alpha*a,mid,1-alpha*a);
 ndspChnIirBiquadSetEnable(2,enabled);
}
static void applyVolume(void){
 float gain=musicVolume/100.f*(outputTone?0.63f:1.f);
 float mix[12]={gain,gain};
 ndspChnSetMix(2,mix);
}
static void refreshTone(void){if(receiver){outputEQ();applyVolume();}}
static void receiveMusic(void *unused){
 CURLcode result=CURLE_FAILED_INIT;
 long status=0;
 char *request=liveRequest;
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
 audioResult=result;audioStatus=status;
 if(!cancelAudio&&liveQueued>=2&&result==CURLE_OK){
  unsigned long long end=osGetTime()+1200;
  while(osGetTime()<end&&!cancelAudio){
   samplePosition();
   if(playedMs>=liveStart+100*liveQueued)break;
   svcSleepThread(12000000);
  }
 }
 samplePosition();workerDone=1;
}
static void releaseReceiver(void){
 if(!receiver)return;
 cancelAudio=1;
 threadJoin(receiver,UINT64_MAX);threadFree(receiver);receiver=NULL;
 musicMs=playedMs;
 if(musicLength&&musicMs>musicLength)musicMs=musicLength;
 ndspChnWaveBufClear(2);ndspChnReset(2);
 linearFree(liveData);liveData=NULL;memset(liveRequest,0,sizeof liveRequest);
}
static bool launchReceiver(void){
 if(!networkOpen()||!audio()){error=0;strcpy(message,"DSP / Wi-Fi");return false;}
 liveRate=selectedRate();
 liveData=linearAlloc(LIVE_COUNT*LIVE_BYTES);
 if(!liveData){strcpy(message,"Memoria audio insufficiente");return false;}
 liveStart=musicMs;playedMs=liveStart;
 workerDone=0;cancelAudio=0;filled=0;liveSlot=liveUsed=liveQueued=livePeak=0;
 memset(liveWave,0,sizeof liveWave);
 liveChannel();outputEQ();applyVolume();ndspChnSetPaused(2,true);
 snprintf(liveRequest,sizeof liveRequest,"%.43s%.22s:%lu:%d",token,playingCard.id,(unsigned long)musicMs,liveRate);
 receiver=threadCreate(receiveMusic,NULL,128*1024,0x2f,-2,false);
 if(!receiver){
  linearFree(liveData);liveData=NULL;memset(liveRequest,0,sizeof liveRequest);
  strcpy(message,"Thread audio non disponibile");return false;
 }
 playbackError=false;musicPaused=false;retryAt=0;return true;
}
#define BOOKMARK "sdmc:/3ds/NewSpotify3DS/last-track.bin"
typedef struct {u8 owner[32];char id[23];u32 position;} Bookmark;
static Bookmark bookmark;
static unsigned long long saveAt;
static bool checkedResume;
static bool trackId(const char *id){
 return strlen(id)==22&&strspn(id,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")==22;
}
static bool sessionDigest(u8 *out){
 return validKey(token)&&!mbedtls_md(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),(u8*)token,43,out);
}
static void saveMusic(void){
 if(!hasMusic||volatileLogin||!sessionDigest(bookmark.owner))return;
 strcpy(bookmark.id,playingCard.id);bookmark.position=musicMs;
 FILE *f=fopen(BOOKMARK,"wb");
 if(f){fwrite(&bookmark,sizeof bookmark,1,f);fclose(f);}
 saveAt=osGetTime()+30000;
}
static void loadMusic(void){
 if(volatileLogin||checkedResume||!unlocked)return;
 checkedResume=true;
 FILE *f=fopen(BOOKMARK,"rb");if(!f)return;
 u8 hash[32];
 hasResume=fread(&bookmark,sizeof bookmark,1,f)==1&&bookmark.id[22]==0&&trackId(bookmark.id)&&bookmark.position<86400000&&sessionDigest(hash)&&!memcmp(hash,bookmark.owner,32);
 fclose(f);
}
static void stopMusic(bool keep){
 releaseReceiver();
 if(keep)saveMusic();
 hasResume=keep&&hasMusic&&!volatileLogin;
 hasMusic=expanded=showLyrics=musicPaused=false;
 retryAt=0;syncAt=0;
}
static bool walkPage(int base,const char *single){
 char cmd[40];
 snprintf(cmd,sizeof cmd,"walk_%s",single?"single":verbs[sourceView]);
 if(!callApi(cmd,single?single:sourceArg,base))return false;
 int n=(u8)reply[2];
 if(n<1||n>3||received!=8+n*sizeof(Card)||memcmp(reply,"S6",2))return false;
 if(single){
  if(!reply[124]||memcmp(reply+4,single,22)){
   strcpy(message,"Brano non disponibile");return false;
  }
  memcpy(&playingCard,reply+4,sizeof playingCard);
  playingCard.id[22]=playingCard.title[48]=playingCard.artist[47]=0;
  return playingCard.play&&trackId(playingCard.id);
 }
 pageBase=base;pageSize=n;pageMore=reply[3]!=0;
 sourceTotal=le32((u8*)reply+received-4);
 if(sourceTotal>10000000||sourceTotal<base+n)sourceTotal=base+n;
 memcpy(sourcePage,reply+4,n*sizeof(Card));
 for(int i=0;i<n;i++)sourcePage[i].id[22]=sourcePage[i].title[48]=sourcePage[i].artist[47]=0;
 return true;
}
static void startCurrent(u32 pos){
 musicLength=le32(playingCard.pad+1);
 if(musicLength>86400000)musicLength=0;
 musicMs=musicLength&&pos>=musicLength?0:pos;
 hasMusic=true;hasResume=false;retries=0;retryAt=0;
 message[0]=0;showLink=fullPlayer=false;
 {
  char path[110];snprintf(path,sizeof path,"sdmc:/3ds/NewSpotify3DS/lyrics/%s.lrc",playingCard.id);
  readLrc(path);strcpy(linkedId,playingCard.id);
 }
 saveMusic();
 if(!launchReceiver())musicPaused=true;
}
static void selectMusic(void){
 if(!itemCount||collection(view)||view==PROFILE||view==DEVICES||!trackId(cards[indexOnPage].id)){
  strcpy(message,"Seleziona un brano Spotify");return;
 }
 releaseReceiver();sourceView=view==NOW?-1:view;
 strcpy(sourceArg,view==FIND?term:(view==ALBUM||view==TRACKS)?playlist:"");
 sourceIndex=offsetPage+indexOnPage;
 pageBase=offsetPage;pageSize=itemCount;pageMore=more;
 sourceTotal=shelf(view)?shelfTotal:0;
 memcpy(sourcePage,cards,sizeof cards);
 playingCard=cards[indexOnPage];expanded=true;showLyrics=false;
 shuffleStep=shuffleLeft=0;
 startCurrent(0);
}
static void playDraft(int index){
 if(index<0||index>=drafts)return;
 waitUI("Audio 3DS...");
 if(!walkPage(0,draft[index].id))return;
 releaseReceiver();
 drafts--;memmove(draft+index,draft+index+1,(drafts-index)*sizeof(Draft));
 if(!hasMusic)sourceView=-1;
 panel=BASIC;focus=0;expanded=true;startCurrent(0);
}
static void resumeMusic(void){
 if(!hasResume)return;
 waitUI("Riprendi...");
 if(!walkPage(0,bookmark.id))return;
 sourceView=-1;expanded=true;startCurrent(bookmark.position);
}
static void toggleMusic(void){
 if(!hasMusic){resumeMusic();return;}
 if(musicPaused){retries=0;if(!launchReceiver())musicPaused=true;}
 else{releaseReceiver();retryAt=0;musicPaused=true;saveMusic();}
}
static bool stepMusic(int dir,bool automatic){
 releaseReceiver();
 if(automatic&&repeatLocal==1){startCurrent(0);return true;}
 if(dir>0&&drafts){
  if(!walkPage(0,draft[0].id))return false;
  drafts--;memmove(draft,draft+1,drafts*sizeof(Draft));
  if(panel==PLAN)focus=0;
  startCurrent(0);return true;
 }
 if(sourceView<0){
  if(dir<0||repeatLocal==2){startCurrent(0);return true;}
  return false;
 }
 if(randomLocal&&!shuffleStep){
  if(!walkPage(sourceIndex/3*3,NULL))return false;
  shuffleStep=musicStride(sourceTotal,(unsigned)rand());
  shuffleLeft=sourceTotal-1;
 }
 for(int skip=0;skip<60;skip++){
  int target=sourceIndex+dir;
  if(randomLocal&&sourceTotal>0){
   if(dir>0&&shuffleLeft==0){
    if(repeatLocal!=2)return false;
    shuffleLeft=sourceTotal;
   }
   target=(sourceIndex+dir*shuffleStep+sourceTotal)%sourceTotal;
   if(dir>0)shuffleLeft--;else if(shuffleLeft<sourceTotal)shuffleLeft++;
  }else if(target<0)target=0;
  else if(target>=pageBase+pageSize&&!pageMore){
   if(repeatLocal!=2)return false;
   target=0;
  }
  if(target<pageBase||target>=pageBase+pageSize){
   if(!walkPage(target/3*3,NULL)||target>=pageBase+pageSize)return false;
  }
  sourceIndex=target;
  Card *c=&sourcePage[target-pageBase];
  if(c->play&&trackId(c->id)){playingCard=*c;startCurrent(0);return true;}
  if(!target&&dir<0)return false;
 }
 return false;
}
static void moveMusic(int dir,bool automatic){
 message[0]=0;
 if(!stepMusic(dir,automatic)){
  if(!message[0])strcpy(message,"Fine lista");
  if(automatic&&!strcmp(message,"Fine lista")){remove(BOOKMARK);stopMusic(false);}
  else{musicPaused=true;retryAt=0;}
 }
}
static void musicTick(void){
 if(!unlocked){
  if(hasMusic)stopMusic(false);
  if(checkedResume){remove(BOOKMARK);checkedResume=hasResume=false;}
  return;
 }
 loadMusic();
 if(!hasMusic)return;
 if(receiver){
  musicMs=playedMs;
  if(musicLength&&musicMs>musicLength)musicMs=musicLength;
  if(osGetTime()>=saveAt)saveMusic();
  if(workerDone){
   releaseReceiver();
   bool finished=audioStatus==200&&audioResult==CURLE_OK&&liveQueued>=2&&(!musicLength||musicMs+2200>=musicLength);
   if(finished){moveMusic(1,true);return;}
   if((!audioStatus||audioStatus==200||audioStatus==429||audioStatus>=500)&&retries<2){
    retryAt=osGetTime()+1500*(++retries);return;
   }
   playbackError=true;musicPaused=true;
   if(audioStatus==428||audioStatus==401)strcpy(message,"Rifai il login dal Profilo");
   else snprintf(message,sizeof message,"Audio HTTP %ld / TLS %d",audioStatus,(int)audioResult);
  }
 }
 if(retryAt&&osGetTime()>=retryAt){
  retryAt=0;if(!launchReceiver())musicPaused=true;
 }
}
static void musicBar(u8 *b){
 rect(b,3,200,314,39,0x174235);
 box(b,4,202,36,32,"|<",false);
 if(hasMusic&&playingCard.art){
  for(int y=0;y<32;y++)for(int x=0;x<32;x++){
   const u8 *src=playingCard.pixels+3*((y*112/32)*112+x*112/32);
   rect(b,43+x,202+y,1,1,(src[0]<<16)|(src[1]<<8)|src[2]);
  }
 }
 rawLabel(b,hasMusic&&playingCard.art?80:45,208,hasMusic?playingCard.title:tr("Riprendi"),WHITE,0,216);
 box(b,218,202,58,32,hasMusic&&!musicPaused?"Pausa":"Play",true);
 box(b,279,202,37,32,">|",false);
 int fill=hasMusic&&musicLength?(int)(musicMs*306ULL/musicLength):0;
 rect(b,7,236,306,2,GRAY);if(fill)rect(b,7,236,fill,2,GREEN);
}
static void testTone(void){
 if(!ready||receiver)return;
 s16 *tone=linearAlloc(LIVE_BYTES);if(!tone)return;
 for(int i=0;i<LIVE_BYTES/4;i++)tone[2*i]=tone[2*i+1]=(s16)(3000*sin(6.28318530718*440*i/liveRate));
 ndspWaveBuf probe={.data_vaddr=tone,.nsamples=LIVE_BYTES/4,.looping=true};
 liveChannel();DSP_FlushDataCache(tone,LIVE_BYTES);ndspChnWaveBufAdd(2,&probe);
 for(int j=0;j<24;j++)gspWaitForVBlank();
 ndspChnWaveBufClear(2);ndspChnReset(2);linearFree(tone);
}
static void downloadText(void){
 if(lineCount||!trackId(playingCard.id)||!validKey(token))return;
 char path[110],tmp[120],body[66];
 snprintf(path,sizeof path,"sdmc:/3ds/NewSpotify3DS/lyrics/%s.lrc",playingCard.id);
 FILE *f=fopen(path,"rb");if(f){fclose(f);strcpy(message,"LRC locale presente");return;}
 waitUI("Download LRC...");
 snprintf(body,sizeof body,"%.43s%.22s",token,playingCard.id);
 long status=postPair(BASE "text",body);memset(body,0,sizeof body);
 if(status!=200||!received||received>65536||memchr(reply,0,received)){
  strcpy(message,status==404?"LRC non disponibile":"Errore download LRC");return;
 }
 snprintf(tmp,sizeof tmp,"%s.part",path);
 f=fopen(tmp,"wb");if(!f){strcpy(message,"Errore SD");return;}
 bool ok=fwrite(reply,1,received,f)==received;
 if(fclose(f)||!ok){remove(tmp);strcpy(message,"Errore SD");return;}
 readLrc(tmp);
 if(!lineCount||rename(tmp,path)){remove(tmp);strcpy(message,"Errore LRC");return;}
 strcpy(message,"LRC salvato");
}
static void musicScreen(void){
 u8 *t=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL),*b=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
 backdrop(t,playingCard.art?playingCard.pixels:NULL);rect(b,0,0,320,240,INK);
 if(showLyrics){
  karaokeScreen(t,musicMs);
  if(!lineCount){
   rawLabel(t,15,151,*message?message:"R   Scarica LRC da Hostinger",GREEN,0,395);
   rawLabel(t,15,184,playingCard.id,GRAY,0,390);
  }
 }
 else{
  label(t,14,10,"NewSpotify  /  3DS",GREEN,1,290);statusBar(t);
  if(playingCard.art)for(int y=0;y<166;y++)for(int x=0;x<166;x++){
   const u8 *q=playingCard.pixels+3*((y*112/166)*112+x*112/166);
   rect(t,10+x,38+y,1,1,(q[0]<<16)|(q[1]<<8)|q[2]);
  }
  if(playbackError&&!receiver){
   char stats[64];snprintf(stats,sizeof stats,"PCM %d KB  Peak %d",liveQueued*LIVE_BYTES/1024,livePeak);
   rawLabel(t,188,174,stats,GRAY,0,397);
  }else{
   rect(t,188,177,188,3,0x354840);
   if(musicLength)rect(t,188,177,(int)(musicMs*188ULL/musicLength),3,GREEN);
  }
  char info[50];snprintf(info,sizeof info,"Spotify  /  %d kHz",liveRate/1000);
  rawLabel(t,188,42,info,GREEN,0,392);
  movingTitle(t,188,74,playingCard.title,395);
  rawLabel(t,188,109,playingCard.artist,WHITE,0,395);
  label(t,188,151,musicPaused?"In pausa":retryAt?"Riconnessione...":filled<2?"Connessione...":"In ascolto",GREEN,0,396);
  rawLabel(t,12,211,*message?message:"B   Menu     X   Testi     Y   Coda",GRAY,0,398);
 }
 char left[16],right[16],vol[24],queue[22];clockText(left,musicMs);clockText(right,musicLength);
 snprintf(vol,sizeof vol,"Vol %d%%",musicVolume);snprintf(queue,sizeof queue,"Y  %s %d",english?"Queue":"Coda",drafts);
 box(b,5,4,92,32,"B Menu",false);
 box(b,101,4,109,32,playbackError?"Y Test":queue,false);
 box(b,214,4,101,32,"X Testi",showLyrics);
 rawLabel(b,12,43,left,WHITE,0,110);rawLabel(b,248,43,musicLength?right:"--:--",WHITE,0,319);
 progressBar(b,14,69,292,musicLength?(int)(musicMs*292ULL/musicLength):0);
 rawLabel(b,12,91,vol,WHITE,0,102);
 progressBar(b,105,99,194,musicVolume*194/100);
 box(b,5,120,87,46,"ZL  |<",false);
 box(b,96,120,128,46,musicPaused?"A   Play":"A   Pausa",true);
 box(b,228,120,87,46,"ZR  >|",false);
 box(b,5,170,152,34,randomLocal?"Mix ON":"Mix OFF",randomLocal);
 box(b,161,170,154,34,(const char*[]){"Repeat OFF","Repeat 1","Repeat ALL"}[repeatLocal],repeatLocal!=0);
 char control[26];snprintf(control,sizeof control,"EQ   %s",toneNames[outputTone]);
 box(b,5,208,152,30,showLyrics&&!lineCount?"R   Scarica LRC":control,outputTone!=0);
 box(b,161,208,154,30,"Stop",false);flushUI();
}
static void musicInput(u32 k){
 if(k&KEY_TOUCH){
  touchPosition p;hidTouchRead(&p);int x=p.px,y=p.py;
  if(y<39)k=x<99?KEY_B:x<212?KEY_Y:KEY_X;
  else if(y<84&&musicLength){
   u32 pos=(u32)(musicLength*(unsigned long long)(x<14?0:x>=306?291:x-14)/292);
   releaseReceiver();musicMs=pos;retryAt=0;retries=0;
   if(!musicPaused&&!launchReceiver())musicPaused=true;
   saveMusic();return;
  }else if(y>=84&&y<117){
   musicVolume=x<=105?0:x>=299?100:(x-105)*100/194;
   if(receiver)applyVolume();return;
  }else if(y>=120&&y<168)k=x<94?KEY_ZL:x>=226?KEY_ZR:KEY_A;
  else if(y>=170&&y<206){
   if(x<160){randomLocal=!randomLocal;shuffleStep=0;}
   else repeatLocal=(repeatLocal+1)%3;
   return;
  }else if(y>=208){if(x<160)k=KEY_R;else{stopMusic(true);return;}}
 }
 if(k&KEY_R){
  if(showLyrics&&!lineCount)downloadText();
  else{outputTone=(outputTone+1)%4;writeOptions();if(receiver){outputEQ();applyVolume();}}
  return;
 }
 if(k&(KEY_B|KEY_L|KEY_SELECT)){expanded=false;if(k&KEY_SELECT){panel=TOOLS;focus=0;}}
 else if((k&KEY_Y)&&playbackError)testTone();
 else if(k&KEY_Y){expanded=false;panel=PLAN;focus=0;}
 else if(k&KEY_X){showLyrics=!showLyrics;if(!playbackError)message[0]=0;}
 else if(k&KEY_A)toggleMusic();
 else if(k&(KEY_ZL|KEY_ZR))moveMusic(k&KEY_ZL?-1:1,false);
 else if(k&(KEY_UP|KEY_DOWN)){
  musicVolume+=(k&KEY_UP)?5:-5;
  if(musicVolume>100)musicVolume=100;
  if(musicVolume<0)musicVolume=0;
  if(receiver)applyVolume();
 }
}
static bool interceptMusic(u32 k){
 if(recalling||confirmLogout||(!hasMusic&&!hasResume))return false;
 if(hasMusic&&(k&(KEY_ZL|KEY_ZR))){moveMusic(k&KEY_ZL?-1:1,false);return true;}
 if(!(k&KEY_TOUCH))return false;
 touchPosition p;hidTouchRead(&p);
 if(p.py<201)return false;
 if(!hasMusic){resumeMusic();return true;}
 if(p.px<42||p.px>=278)moveMusic(p.px<42?-1:1,false);
 else if(p.px>=218)toggleMusic();
 else expanded=true;
 return true;
}
