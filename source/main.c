#include <3ds.h>
#include <math.h>
#include <string.h>
#include <stdio.h>

__asm__(".pushsection .rodata\n.balign 4\nscreens:\n.incbin \"packaging/screens.rgb\"\n.popsection");
extern const u8 screens[];
enum { RATE=16000, STEP=4000, COUNT=64*STEP };
static s16 *pcm;
static ndspWaveBuf wave;
static int song;
static bool ready, playing, loaded;
static Result error;
static const int notes[3][16]={
 {0,7,12,16,14,7,4,7,-3,4,9,12,16,12,9,4},
 {2,9,14,17,9,12,14,9,0,7,12,16,19,16,12,7},
 {-5,2,7,10,14,10,7,2,-2,5,10,14,17,14,10,5}
};
static bool audio(void){
 if(ready)return true;
 error=ndspInit();
 if(R_FAILED(error))return false;
 pcm=linearAlloc(COUNT*sizeof(s16));
 if(!pcm){ndspExit(); error=-1;return false;}
 ndspSetOutputMode(NDSP_OUTPUT_STEREO);
 ndspChnSetRate(0,RATE);
 ndspChnSetFormat(0,NDSP_FORMAT_MONO_PCM16);
 ready=true;
 return true;
}
static void synth(void){
 static s16 sine[1024];
 for(int i=0;i<1024;i++)sine[i]=sin(i*6.28318530718/1024)*6000;
 for(int k=0;k<64;k++){
  int shift=(int[]){0,5,-2,0}[k/16];
  int note=notes[song][k%16]+shift;
  int root=notes[song][k%16&8]+shift-12;
  u32 a=0,b=0,da=220.0*4294967296.0/RATE*pow(2,note/12.0);
  u32 db=220.0*4294967296.0/RATE*pow(2,root/12.0);
  for(int j=0;j<STEP;j++,a+=da,b+=db){
   int v=sine[a>>22]+sine[b>>22]/2;
   if(song==1)v+=sine[(a*2)>>22]/4;
   if(song==2)v+=sine[(a*3)>>22]/3;
   pcm[k*STEP+j]=v*(j<100?j*39:STEP-j)/STEP;
  }
 }
 DSP_FlushDataCache(pcm,COUNT*sizeof(s16));
}
static void remember(int id);
static int offset;
static s16 original[COUNT];
static void selectSong(int n){
 song=(n+3)%3;
 if(!audio())return;
 ndspChnWaveBufClear(0);
 ndspChnSetPaused(0,false);
 synth();
 memcpy(original,pcm,sizeof original);offset=0;remember(song);
 wave=(ndspWaveBuf){.data_vaddr=pcm,.nsamples=COUNT,.looping=true};
 ndspChnWaveBufAdd(0,&wave);
 playing=loaded=true;
}
static void toggle(void){
 if(!loaded){selectSong(song);return;}
 playing=!playing;
 ndspChnSetPaused(0,!playing);
}
static void rect(u8 *p,int x,int y,int w,int h,u32 rgb){
 for(int i=x;i<x+w;i++)for(int j=y;j<y+h;j++){
  u8 *q=p+3*(240*i+239-j);
  q[0]=rgb;q[1]=rgb>>8;q[2]=rgb>>16;
 }
}
#define NS_DEVICE
#include "language.h"
#include "player.h"
#include "style.h"
static bool lowPower(void){return options[5];}
#include "online.h"
#include "update.h"
#include "voice.h"
#include "extras.h"
#include "live.h"
int main(void){
 gfxInitDefault();
 // The CIA boot logo is handled by HOME. This screen runs inside the app.
 for(int i=0;i<90;i++){
  if(!aptMainLoop()){gfxExit();return 0;}
  hidScanInput();
  u32 keys=hidKeysDown();
  if(keys&KEY_START){gfxExit();return 0;}
  if((keys|hidKeysHeld())&KEY_B){offline=true;break;}
  if(keys&(KEY_A|KEY_TOUCH))break;
  if(i<2||i%2==0){
   u8 *top=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL);
   memcpy(top,screens+3*720*720,400*720);
   int reveal=i<38?200*(38-i)*(38-i)/(38*38):0;
   if(reveal){rect(top,0,0,reveal,240,INK);rect(top,400-reveal,0,reveal,240,INK);}
   rect(top,48,222,304,3,0x243b36);
   rect(top,48,222,304*i/88,3,GREEN);
   memset(gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL),0,320*720);
   u8 *bottom=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
   for(int j=0;j<21;j++){
    int h=3+(int)(19*(1+sin(j*0.68-i*0.18))*(1-fabs(j-10)/13.0));
    rect(bottom,77+8*j,85-h/2,5,h,GREEN);
   }
   label(bottom,95,134,"B   MP3 offline",GREEN,1,314);
   gfxFlushBuffers();
   gfxSwapBuffers();
  }
  gspWaitForVBlank();
 }
 srand((unsigned)osGetTime());
 prefsLoad();
 loadPrefs();
 bool bootSkipped=offline;
 if(offline){panel=LOCAL;scanMusic();}
 else{
  if(options[2])checkRelease(message);
  onlineInit();readPersonal();
  if(unlocked&&shelves[savedShelf]==PINS)openPins();
  if(newer)strcpy(message,versionNote);
 }
 unsigned frame=0;
 bool touchingList=false,moved=false;
 int anchor=0,downX=0,downY=0;
 unsigned long long repeatAt=0;
 int padLatch=0,coast=0,direction=0;
 unsigned long long dragStart=0,coastAt=0;
 while(aptMainLoop()){
  countMusic(false);
  hidScanInput();
  unsigned hour=(osGetTime()/3600000)%24;
  night=autoNight&&(hour>=21||hour<7);
  u32 k=hidKeysDown();
  if(k&KEY_START)break;
  if(hasMusic&&(demo||panel==LOCAL||panel==UPDATE_CIA))stopMusic(true);
  musicTick();
  if(hasMusic&&expanded&&panel==BASIC){
   playbackPolicy();
   if(k)musicInput(k);
   if(expanded&&hasMusic&&(k||frame++%(ecoMode==2?40:lowPower()?24:5)==0))musicScreen();
   if(!expanded)frame=0;
   gspWaitForVBlank();continue;
  }
  if(!demo&&unlocked&&panel==BASIC&&k&&interceptMusic(k)){frame=0;k=0;}
  if(!demo&&unlocked&&panel==BASIC&&shelf(view)&&!recalling){
   u32 held=hidKeysHeld();
   circlePosition pad;hidCircleRead(&pad);
   int axis=padDirection(pad.dx,pad.dy);
   const u32 circle=KEY_CPAD_UP|KEY_CPAD_DOWN|KEY_CPAD_LEFT|KEY_CPAD_RIGHT;
   k&=~circle;held&=~circle;
   if(abs(pad.dx)<28&&abs(pad.dy)<28)padLatch=0;
   if(axis&&!padLatch&&!k){padLatch=axis;k=axis;}
   if(axis==padLatch&&axis)held|=axis;
   if(k&(KEY_UP|KEY_DOWN))repeatAt=osGetTime()+420;
   else if(!k&&(held&(KEY_UP|KEY_DOWN))&&osGetTime()>=repeatAt){
    k=held&(KEY_UP|KEY_DOWN);repeatAt=osGetTime()+(abs(pad.dy)>120?135:185);
   }
   if(k||(held&KEY_TOUCH))coast=0;
   if(coast&&osGetTime()>=coastAt){
    int before=offsetPage;
    scrollShelf(direction,true);frame=0;
    if(before==offsetPage)coast=0;
    else --coast;
    coastAt=osGetTime()+215-35*coast;
   }
   if(held&KEY_TOUCH){
    touchPosition p;hidTouchRead(&p);
    if((k&KEY_TOUCH)&&p.py>=62&&p.py<200){
     dragStart=osGetTime();direction=0;touchingList=true;moved=false;anchor=downY=p.py;downX=p.px;
    }
    if(touchingList){
     k=0;int delta=anchor-(int)p.py;
     if(abs(delta)>8)moved=true;
     if(abs(delta)>=32){
      direction=delta>0?1:-1;scrollShelf(direction,true);anchor=p.py;frame=0;
     }
    }
   }else if(touchingList){
    touchingList=false;
    if(moved&&!k&&direction&&motion&&!lowPower()&&(downY-anchor)*direction>0){
     coast=flingSteps(abs(downY-anchor),osGetTime()-dragStart);coastAt=osGetTime()+115;
    }
    if(!moved&&!k)tapShelf(downX,downY);
    frame=0;
   }
  }else{touchingList=false;coast=0;}
  if(!shelf(view))padLatch=0;
  if(!demo&&unlocked&&panel==BASIC&&view==NOW&&!recalling&&!showLink){
   if(hidKeysHeld()&KEY_TOUCH){
    touchPosition p;hidTouchRead(&p);
    if((k&KEY_TOUCH)&&p.py>=53&&p.py<118)dragging=p.py<76?1:2;
    if(dragging){dragX=p.px;k=0;}
   }else if(dragging){
    int bar=dragging;dragging=0;playerTouch(dragX,bar==1?62:94);frame=0;
   }
  }else dragging=0;
  if(!unlocked&&!offline){deadline=0;timerIndex=0;}
  playbackPolicy();
  if(!demo){
   if(!unlocked&&!offline)panel=BASIC;
   bool offlineTap=false;
   if(!unlocked&&!offline&&(k&KEY_TOUCH)){
    touchPosition p;hidTouchRead(&p);offlineTap=p.px>=170&&p.py>=140&&p.py<183;
   }
   if(!unlocked&&!offline&&((k&KEY_B)||offlineTap)){
    offline=true;panel=LOCAL;scanMusic();k=0;frame=0;
   }
   if(panel!=BASIC){
    if(panel==VOICE&&listening&&osGetTime()-recordStart>=5000){finishMic();k&=KEY_B;frame=0;}
    if(k)extraInput(k);
    if(offline&&panel==BASIC){
     offline=false;
     if(bootSkipped)strcpy(statusLine,"A   Connetti");
    }
    if(restartRequired)break;
    if(panel==LOCAL||panel==EQ||panel==MIXMENU||panel==TIMER_EDIT)mpPump();
    if(panel==VERSES){
     if(!k&&options[3])autoSync();
     if(unlocked)syncedText();
    }
   }else{
    if(unlocked&&view==PROFILE&&!recalling&&!confirmLogout){
     if(k&KEY_TOUCH){
      touchPosition p;hidTouchRead(&p);
      if(p.py>=152&&p.py<195)k=p.px<160?KEY_Y:KEY_X;
     }
     if(k&(KEY_X|KEY_Y)){panel=k&KEY_Y?LIBRARY_PANEL:SOUND_PANEL;focus=0;frame=0;continue;}
    }
    bool menuTap=false;
    if(unlocked&&view==PROFILE&&(k&KEY_TOUCH)){
     touchPosition p;hidTouchRead(&p);menuTap=p.px>=177&&p.py>=40&&p.py<72;
    }
    bool micTap=false;
    if(unlocked&&searchView(view)&&!recalling&&(k&KEY_TOUCH)){
     touchPosition p;hidTouchRead(&p);micTap=p.py>=163&&p.py<195&&p.px>=171&&p.px<229;
    }
    bool audioTap=false;
    if(unlocked&&(k&KEY_TOUCH)){
     touchPosition p;hidTouchRead(&p);audioTap=liveTouch(p.px,p.py);
    }
    if(unlocked&&!recalling&&!confirmLogout&&(audioTap||((k&KEY_A)&&(hidKeysHeld()&KEY_X)))){
     requestLocal=true;
    }else if(micTap){panel=VOICE;showLink=false;}
    else if(unlocked&&!confirmLogout&&!recalling&&((k&KEY_SELECT)||menuTap)){panel=TOOLS;focus=0;showLink=false;}
    else if(bootSkipped&&!unlocked&&(k&(KEY_A|KEY_X|KEY_Y|KEY_TOUCH))){
     bootSkipped=false;
     if(options[2])checkRelease(message);
     onlineInit();readPersonal();
     if(unlocked&&shelves[savedShelf]==PINS)openPins();
     if(newer)strcpy(message,versionNote);
    }else if(k)onlineInput(k);
    else if(!hasMusic&&options[3]&&!dragging&&!touchingList)autoSync();
    if(requestLocal){
     requestLocal=false;coast=0;touchingList=false;dragging=0;
     if(unlocked){selectMusic();}
     frame=0;
    }
   }
   if(!unlocked&&!offline)panel=BASIC;
   if(unlocked&&!welcomeChecked)openNews();
   if(unlocked&&!updateChecked&&options[2])checkRelease(message);
   if(!demo){
    if(k||(panel==VOICE&&listening)||(slideDirection&&panel==BASIC)||frame++%(panel==LOCAL&&mpActive&&!mpPaused&&visual&&!lowPower()?3:dragging?2:ecoMode==2?60:lowPower()?45:marqueeActive&&panel==BASIC?3:running?5:10)==0){if(panel==BASIC)onlineDraw();else extraDraw();}
    gspWaitForVBlank();continue;
   }
   k=0;
  }
  if(k&KEY_SELECT)navigate(3);
  else if(k&KEY_L)navigate((tab+3)%4);
  else if(k&KEY_R)navigate((tab+1)%4);
  else if(k&KEY_A)toggle();
  else if(k&(KEY_ZL|KEY_UP))selectSong(song-1);
  else if(k&(KEY_ZR|KEY_DOWN))selectSong(song+1);
  else if(k&KEY_TOUCH)touch();
  else if(k&KEY_X)favorite(song);
  else if(k&KEY_Y)navigate(1);
  else if(k&KEY_B)navigate(0);

  if(!demo){onlineDraw();continue;}
  if(R_FAILED(error)){
   consoleInit(GFX_TOP,NULL);
   printf("NewSpotify3DS 2.0.0\nAudio DSP non disponibile: %08lX\nSTART: esci\n",(unsigned long)error);
   while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}
   break;
  }
  if(k||frame++%(lowPower()?12:4)==0)draw();
  gspWaitForVBlank();
 }
 if(hasMusic)stopMusic(unlocked);networkClose();
 countMusic(true);eraseVoice();checkpoint();
 if(heldAwake)aptSetSleepAllowed(true);
 discardUpdate();mpStop();
 if(samples)linearFree(samples);
 if(ptmReady)ptmuExit();
 disconnectPair();
 if(ready){ndspChnWaveBufClear(0);ndspExit();linearFree(pcm);}
 gfxExit();return 0;
}
