#include <malloc.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <strings.h>
#include <sys/stat.h>
__asm__(".pushsection .rodata\n.balign 4\nletters:\n.incbin \"packaging/font.bin\"\n.popsection");
extern const u8 letters[];
static unsigned theme;
static bool motion=true,night,autoNight=true;
static bool notifications=true,keepAwake,fetchLrc;
static u32 accents[]={0x37ed92,0x65ceff,0xe3aaff,0xffbb69,0x68dfcc};
static u32 inks[]={0x0e1416,0x071728,0x1e1126,0x241811,0x101419};
#define GREEN (night?0x84b6a4:theme==4&&((accents[4]>>16)+((accents[4]>>8)&255)+(accents[4]&255)<190)?0x92acac:accents[theme])
#define INK (night?0x050609:inks[theme])
static u32 customText=0xf6faf8,customMuted=0xacb8b7;
#define WHITE (night?0xc1bcb2:theme==4?customText:0xf6faf8)
#define GRAY (theme==4?customMuted:0xacb8b7)
static void clippedLabel(u8 *p,int x,int y,const char *s,u32 c,int big,int end,int left){

 if(y<0||y>220)return;
 for(;*s;s++){
  unsigned k=(unsigned char)*s;
  if(k==195&&s[1]){
   unsigned next=(unsigned char)*++s;
   if(next>=128&&next<=191)k="AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty"[next-128];
  }else if(k>=192){
   while(((unsigned char)s[1]&192)==128)++s;
   k='?';
  }
  if(k<32||k>126)k='?';
  const u8 *a=letters+441*(big*95+k-32);
  if(x>=end||(left==0&&x+a[0]>end))break;
  for(int j=0;j<20;j++)for(int i=0;i<20&&x+i<end;i++){
   if(x+i<left)continue;
   unsigned v=a[1+j*20+i];
   if(!v)continue;
   u8 *q=p+3*(240*(x+i)+239-y-j);
   for(int z=0;z<3;z++)q[z]=(v*((c>>(8*z))&255)+(255-v)*q[z])/255;
  }
  x+=a[0];
 }
}
static void rawLabel(u8 *p,int x,int y,const char *s,u32 c,int big,int end){
 clippedLabel(p,x,y,s,c,big,end,0);
}
static bool lowPower(void);
static bool marqueeActive;
static void movingTitle(u8 *p,int x,int y,const char *s,int end){
 static char previousTitle[49];
 static unsigned long long started;
 unsigned long long now=osGetTime();
 if(strcmp(previousTitle,s)){snprintf(previousTitle,sizeof previousTitle,"%s",s);started=now;}
 int width=0;
 for(const unsigned char *q=(const unsigned char*)s;*q;q++){
  if((*q&192)==128)continue;
  unsigned ch=*q<32||*q>126?'?':*q;
  width+=letters[441*(95+ch-32)];
 }
 int overflow=width-(end-x),shift=0;
 marqueeActive=overflow>0&&motion&&!lowPower();
 if(marqueeActive){
  int phase=((now-started)/32)%(overflow+80);
  shift=phase<40?0:phase-40>overflow?overflow:phase-40;
 }
 clippedLabel(p,x-shift,y,s,WHITE,1,end,x);
}
static void label(u8 *p,int x,int y,const char *s,u32 c,int big,int end){
 rawLabel(p,x,y,tr(s),c,big,end);
}

static const char *names[]={"Aurora","Alta marea","Orbita"};
static const char *tags[]={"Ambient","Synth pop","Elettronica"};
static int tab,group,rows[3],nr;
static u8 prefs[4]={0,3,3,3};
static bool saved=true;
static char query[32];
#define FILEPATH "sdmc:/3ds/NewSpotify3DS/library.bin"
static void storePrefs(void){
 mkdir("sdmc:/3ds",0777);
 mkdir("sdmc:/3ds/NewSpotify3DS",0777);
 FILE *f=fopen(FILEPATH,"wb");
 saved=f&&fwrite(prefs,1,4,f)==4;
 if(f&&fclose(f))saved=false;
}
static void loadPrefs(void){
 FILE *f=fopen(FILEPATH,"rb");
 if(!f)return;
 u8 v[4];
 if(fread(v,1,4,f)==4&&v[0]<8&&v[1]<=3&&v[2]<=3&&v[3]<=3)memcpy(prefs,v,4);
 fclose(f);
}
static void remember(int id){
 int i=1;
 while(i<3&&prefs[i]!=id)i++;
 while(i>1){prefs[i]=prefs[i-1];i--;}
 prefs[1]=id;
 storePrefs();
}
static bool matches(const char *s){
 if(!*query)return true;
 for(;*s;s++)if(!strncasecmp(s,query,strlen(query)))return true;
 return false;
}
static void listRows(void){
 nr=0;
 for(int k=0;k<3;k++){
  int j=tab==0&&group==1?prefs[k+1]:k;
  if(j>=3||tab==3)continue;
  if(tab==0&&((group==2&&j==2)||(group==3&&j==0)))continue;
  if(tab==1&&!matches(names[j])&&!matches(tags[j]))continue;
  if(tab==2&&!(prefs[0]&(1<<j)))continue;
  rows[nr++]=j;
 }
}
static void search(void){
 static SwkbdState kb;
 swkbdInit(&kb,SWKBD_TYPE_NORMAL,2,31);
 swkbdSetHintText(&kb,tr("Titolo o genere"));
 swkbdSetValidation(&kb,SWKBD_ANYTHING,0,0);
 char result[32]={0};
 if(swkbdInputText(&kb,result,sizeof result)==SWKBD_BUTTON_CONFIRM)
  snprintf(query,sizeof query,"%s",result);
}
#include "pair.h"
static bool demo;
static void navigate(int page){
 tab=page;
 if(tab==1)search();
 if(tab==3){demo=false;if(playing)toggle();tab=0;}
}
static int position(void){return loaded?(offset+ndspChnGetSamplePos(0))%COUNT:0;}
static void seekTo(int x){
 if(!loaded)return;
 offset=(x<12?0:x>307?295:x-12)*(COUNT-1)/295;
 ndspChnWaveBufClear(0);
 memcpy(pcm,original+offset,2*(COUNT-offset));
 memcpy(pcm+COUNT-offset,original,2*offset);
 DSP_FlushDataCache(pcm,COUNT*2);
 wave=(ndspWaveBuf){.data_vaddr=pcm,.nsamples=COUNT,.looping=true};
 ndspChnWaveBufAdd(0,&wave);
 ndspChnSetPaused(0,!playing);
}
static void draw(void){
 u8 *t=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL);
 u8 *b=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
 memcpy(t,screens+song*720*720,400*720);
 int pos=position();
 char time[12];snprintf(time,sizeof time,"0:%02d",pos/RATE);
 rect(t,12,206,40,30,INK);label(t,18,212,time,GRAY,0,54);
 rect(t,55,218,290,4,0x354342);rect(t,55,218,pos*290/COUNT,4,GREEN);
 label(t,260,165,saved?"X  Preferiti":"SD non salvata",saved?GRAY:0xff9966,0,396);
 rect(b,0,0,320,240,INK);
 const char *tabs[]={"Home","Cerca","Libreria","Spotify"};
 for(int i=0;i<4;i++){
  label(b,16+i*80,6,tabs[i],i==tab?GREEN:GRAY,0,80*i+80);
  if(tab==i)rect(b,12+i*80,26,52,2,GREEN);
 }

 if(tab==0){
  const char *groups[]={"Tutti","Recenti","Relax","Energia"};
  for(int i=0;i<4;i++){
   rect(b,8+i*78,34,70,23,i==group?0x204739:0x20292b);
   label(b,15+i*78,37,groups[i],i==group?GREEN:GRAY,0,78+i*78);
  }
 }else label(b,13,38,tab==3?statusLine:tab==2?"Preferiti   /   X per modificare":*query?query:"Tocca Cerca per scrivere",GREEN,0,310);
 listRows();
 if(!nr)label(b,16,96,tab==1?"Nessun brano trovato":tab==2?"Tocca + per salvare un brano":"Riproduci un brano per iniziare",GRAY,0,308);
 for(int i=0;i<nr;i++){
  int j=rows[i],y=62+i*34;
  rect(b,8,y,304,31,j==song?0x19392f:0x192124);
  const u8 *img=screens+j*720*720+400*720;
  for(int x=0;x<26;x++)memcpy(b+720*(12+x)+3*(240-y-28),img+720*(19+x)+3*(240-38-42*j-26),78);
  label(b,46,y+5,names[j],j==song?GREEN:WHITE,1,154);
  label(b,158,y+7,tags[j],GRAY,0,265);
  bool fav=prefs[0]&(1<<j);
  label(b,282,y+5,fav?"*":"+",fav?GREEN:WHITE,1,309);
 }
 int x=12+pos*295/COUNT;
 rect(b,12,175,296,4,0x354342);rect(b,12,175,x-12,4,GREEN);rect(b,x-3,172,7,10,GREEN);
 label(b,15,201,"ZL Prec.",WHITE,0,100);label(b,244,201,"Succ. ZR",WHITE,0,316);
 rect(b,106,191,108,38,GREEN);label(b,125,200,playing?"A  Pausa":"A  Play",INK,1,214);
 gfxFlushBuffers();gfxSwapBuffers();
}
static void favorite(int id){prefs[0]^=1<<id;storePrefs();}
static void touch(void){
 touchPosition p;hidTouchRead(&p);int x=p.px,y=p.py;
 if(y<31)navigate(x/80);
 else if(y<60&&tab==0)group=x/80;
 else if(y<163&&y>=62){
  listRows();int i=(y-62)/34;
  if(i<nr){if(x>=266)favorite(rows[i]);else selectSong(rows[i]);}
 }else if(y>=163&&y<190)seekTo(x);
 else if(y>=190){if(x<106)selectSong(song-1);else if(x>=214)selectSong(song+1);else toggle();}
}
