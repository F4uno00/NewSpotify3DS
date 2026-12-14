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
static void selectSong(int n){
 song=(n+3)%3;
 if(!audio())return;
 ndspChnWaveBufClear(0);
 ndspChnSetPaused(0,false);
 synth();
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
static void draw(void){
 u8 *t=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL);
 u8 *b=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
 const u8 *src=screens+song*720*720;
 memcpy(t,src,400*720);memcpy(b,src+400*720,320*720);
 rect(t,55,218,290,4,0x354342);
 int pos=loaded?ndspChnGetSamplePos(0)%COUNT:0;
 rect(t,55,218,pos*290/COUNT,4,0x37ed92);
 if(playing){
  rect(b,152,181,5,20,0x0e1416);rect(b,163,181,5,20,0x0e1416);
 }else for(int i=0;i<18;i++)rect(b,154+i,180+i*6/10,1,22-i*12/10,0x0e1416);
 gfxFlushBuffers();gfxSwapBuffers();
}
int main(void){
 gfxInitDefault();
 // The CIA boot logo is handled by HOME. This screen runs inside the app.
 for(int i=0;i<90;i++){
  if(!aptMainLoop()){gfxExit();return 0;}
  hidScanInput();
  u32 keys=hidKeysDown();
  if(keys&KEY_START){gfxExit();return 0;}
  if(keys&(KEY_A|KEY_TOUCH))break;
  if(i<2){
   memcpy(gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL),screens+3*720*720,400*720);
   memset(gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL),0,320*720);
   gfxFlushBuffers();
   gfxSwapBuffers();
  }
  gspWaitForVBlank();
 }
 unsigned frame=0;
 while(aptMainLoop()){
  hidScanInput();
  u32 k=hidKeysDown();
  if(k&KEY_START)break;
  if(k&KEY_A)toggle();
  else if(k&(KEY_L|KEY_LEFT|KEY_UP))selectSong(song-1);
  else if(k&(KEY_R|KEY_RIGHT|KEY_DOWN))selectSong(song+1);
  else if(k&KEY_TOUCH){
   touchPosition p;hidTouchRead(&p);
   if(p.py>=31&&p.py<157&&p.px>=10&&p.px<311)selectSong((p.py-31)/42);
   else if(p.py>=161&&p.py<=219&&p.px>=60&&p.px<=260){
    if(p.px<126)selectSong(song-1);
    else if(p.px>194)selectSong(song+1);
    else toggle();
   }
  }
  if(R_FAILED(error)){
   consoleInit(GFX_TOP,NULL);
   printf("NewSpotify3DS 0.2.2\nAudio DSP non disponibile: %08lX\nSTART: esci\n",(unsigned long)error);
   while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}
   break;
  }
  if(k||frame++%4==0)draw();
  gspWaitForVBlank();
 }
 if(ready){ndspChnWaveBufClear(0);ndspExit();linearFree(pcm);}
 gfxExit();return 0;
}
