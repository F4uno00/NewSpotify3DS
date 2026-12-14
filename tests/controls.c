#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
typedef unsigned char u8;
typedef unsigned int u32;
typedef struct {int px,py;} touchPosition;
typedef int SwkbdState;
enum {KEY_L=1,KEY_R=2,KEY_ZL=4,KEY_ZR=8,KEY_X=16,KEY_Y=32,KEY_A=64,KEY_B=128,KEY_SELECT=256,KEY_TOUCH=512,KEY_UP=1024,KEY_DOWN=2048,KEY_LEFT=4096,KEY_RIGHT=8192};
enum {GRAY,WHITE,GREEN,INK,GFX_TOP,GFX_BOTTOM,GFX_LEFT,SWKBD_TYPE_NORMAL,SWKBD_BUTTON_CONFIRM};
static unsigned long long tick;
#define osGetTime() tick
#define statusBar(t) ((void)0)
#define backdrop(t,p) ((void)0)
#define BASE ""
#define gfxFlushBuffers()
#define gfxSwapBuffers()
#define gspWaitForVBlank()
#define swkbdInit(...)
#define swkbdSetInitialText(...)
#define swkbdSetHintText(...)
#define swkbdInputText(...) 0
static touchPosition touch;
#define hidTouchRead(p) (*(p)=touch)
#define showPair(...)
#define disconnectPair()
#define startPair()
#define remove(...) 0
#define motion 1
#define movingTitle(...)
static u8 savedShelf,order[]={0,1,2,3,4,5};
#define writeOptions() ((void)0)
#define notifications 1
#define lowPower() 0
#define tr(s) (s)
#define label(...)
#define rawLabel(...)
static u8 fb[2];
#define gfxGetFramebuffer(which,...) (fb+(which)-GFX_TOP)
static void rect(u8 *p,int x,int y,int w,int h,int color){
 assert(x>=0&&y>=0&&x+w<=(p==fb?400:320)&&y+h<=240);
}
static int tab,group,calls;
static bool demo;
static size_t received;
static char reply[245760],ticket[53],statusLine[48],last[32];
static long postPair(const char *url,const char *body);
#include "../source/online.h"
#include "../source/sequence.h"
static int requested;
static long postPair(const char *url,const char *body){
 assert(strcmp(url,"api")==0);
 calls++;
 assert(sscanf(body,"%*[^\n]\n%31[a-z]",last)==1);
 if(!strcmp(last,"volume"))assert(sscanf(body,"%*s %*s %d",&requested)==1);
 memset(reply,0,sizeof reply);
 memcpy(reply,"S5\3\1",4);
 received=4+3*sizeof(Card);
 if(!strcmp(last,"picks")){
  int first=atoi(strrchr(body,'\n')+1);
  int n=first>=6?1:first>=3?4:6;
  reply[1]='6';
  reply[2]=n;reply[3]=first+n<7;
  received=8+n*sizeof(Card);reply[received-4]=7;
  for(int j=0;j<n;j++){reply[27+j*sizeof(Card)]='a'+first+j;reply[125+j*sizeof(Card)]=1;}
 }
 if(!strcmp(last,"list")){
  int off=atoi(strrchr(body,'\n')+1);
  reply[3]=off<3;
  for(int j=0;j<3;j++){
   memset(reply+4+j*sizeof(Card),'a'+j+off,22);
   reply[124+j*sizeof(Card)]=(off+j!=2);
  }
 }
 if(!strcmp(last,"record"))received+=64;
 if(!strcmp(last,"player")){
  memcpy(reply+27,"Playing",8);
  u32 ms=2000,total=60000;
  memcpy(reply+received,&ms,4);memcpy(reply+received+4,&total,4);
  reply[received+8]=1;reply[received+9]=45;
  received+=12;
 }
 return 200;
}
int main(void){
 for(int n=1;n<100;n++)for(int seed=0;seed<100;seed++){
  int stride=musicStride(n,seed),seen[100]={0};
  for(int j=0;j<n;j++)assert(!seen[(j*stride)%n]++);
 }
 assert(flingSteps(31,20)==0&&flingSteps(88,300)==0);
 assert(flingSteps(90,110)==3&&flingSteps(60,200)==2&&flingSteps(36,150)==1);

 for(int direction=-1;direction<=1;direction+=2)for(int shift=0;shift<=46;shift++){
  u8 prev[414],dst[414];
  for(int j=0;j<414;j++){prev[j]=50+j/3;dst[j]=prev[j]-46*direction;}
  blendColumn(dst,prev,shift,direction);
  for(int j=0;j<414;j++)assert(dst[j]==prev[j]-(46-shift)*direction);
 }
 assert(padDirection(25,2)==0&&padDirection(70,70)==0&&padDirection(0,-130)==KEY_DOWN);
 assert(padDirection(90,5)==KEY_RIGHT&&padDirection(-90,5)==KEY_LEFT&&padDirection(5,90)==KEY_UP);
 onlineDraw();
 for(int k=1;k<=KEY_RIGHT;k*=2)if(k!=KEY_A&&k!=KEY_X&&k!=KEY_Y)onlineInput(k);
 assert(!calls&&!unlocked&&!demo);
 strcpy(token,"unit");
 assert(loadView(HOME,0)&&unlocked);
 onlineDraw();
 assert(liveTouch(60,213)&&!liveTouch(152,213)&&!liveTouch(60,199));
 touch=(touchPosition){120,174};onlineInput(KEY_TOUCH);assert(indexOnPage==2);
 trackChange("aaaaaaaaaaaaaaaaaaaaaa");trackChange("bbbbbbbbbbbbbbbbbbbbbb");assert(toastUntil>tick);
 onlineInput(KEY_R);assert(view==FIND&&calls==1);
 onlineInput(KEY_R);assert(view==NOW&&!strcmp(last,"player"));
 onlineDraw();assert(progress()==2000&&volume==45);
 assert(!liveTouch(60,213));
 touch=(touchPosition){135,212};onlineInput(KEY_TOUCH);assert(fullPlayer);
 onlineInput(KEY_TOUCH);assert(!fullPlayer);
 touch=(touchPosition){160,42};onlineInput(KEY_TOUCH);assert(fullPlayer);onlineDraw();
 onlineInput(KEY_B);assert(!fullPlayer&&view==NOW);
 onlineInput(KEY_UP);assert(requested==50);onlineInput(KEY_DOWN);assert(requested==40);
 tick=5000;assert(progress()==7000);
 tick=16000;autoSync();assert(progress()==2000);
 onlineInput(KEY_R);assert(view==PROFILE&&!strcmp(last,"profile"));
 onlineDraw();
 int fromProfile=calls;onlineInput(KEY_R);assert(view==HOME&&shelfTotal==7&&calls==fromProfile);
 onlineInput(KEY_L);assert(view==PROFILE&&!strcmp(last,"profile"));
 onlineInput(KEY_R);
 assert(indexOnPage==2&&cards[indexOnPage].title[0]=='c');
 onlineInput(KEY_UP);onlineInput(KEY_UP);
 assert(indexOnPage==0&&offsetPage==0);
 int baseline=calls;
 for(int i=1;i<=6;i++){
  onlineInput(KEY_DOWN);onlineDraw();
  if(i<6)assert(calls==baseline);
  assert(cards[indexOnPage].title[0]=='a'+i);
  assert(offsetPage==(i>2?i-2:0));
 }
 onlineInput(KEY_DOWN);assert(offsetPage==4&&indexOnPage==2&&!more);
 for(int i=5;i>=0;i--){onlineInput(KEY_UP);assert(cards[indexOnPage].title[0]=='a'+i);}
 onlineInput(KEY_UP);assert(offsetPage==0&&indexOnPage==0);
 scrollShelf(1,true);assert(offsetPage==1&&cards[0].title[0]=='b');
 scrollShelf(-1,true);assert(offsetPage==0&&cards[0].title[0]=='a');
 for(int i=1;i<=6;i++){onlineInput(KEY_RIGHT);assert(view==shelves[i%6]);}
 onlineInput(KEY_LEFT);assert(view==ALBUMS&&savedShelf==5);
 onlineInput(KEY_R);onlineInput(KEY_L);assert(view==ALBUMS);
 onlineInput(KEY_RIGHT);assert(view==HOME);
 onlineInput(KEY_RIGHT);assert(view==PINS&&!itemCount);onlineInput(KEY_LEFT);assert(view==HOME);
 order[1]=2;order[2]=1;onlineInput(KEY_RIGHT);assert(view==HISTORY);
 onlineInput(KEY_LEFT);assert(view==HOME);order[1]=1;order[2]=2;
 strcpy(cards[0].id,"abcdefghijklmnopqrstuv");cards[0].play=1;tapShelf(218,80);assert(!strcmp(last,"save"));
 onlineInput(KEY_ZL);assert(!strcmp(last,"previous"));
 onlineInput(KEY_ZR);assert(!strcmp(last,"next"));
 for(int i=0;i<6;i++){assert(loadView(shelves[i],0));onlineDraw();}
 int before=calls;assert(loadView(ALBUMS,0)&&calls==before);
 tick+=46000;assert(loadView(ALBUMS,0)&&calls==before+1);
 volatileLogin=true;
 assert(loadView(PLAYLISTS,0));strcpy(cards[0].id,"abcdefghijklmnopqrstuv");strcpy(cards[0].title,"Pinned");
 pinSelected();openPins();assert(itemCount==1&&!strcmp(cards[0].title,"Pinned"));
 activate();assert(view==TRACKS);
 onlineInput(KEY_A);assert(requestLocal);requestLocal=false;
 assert(nextPlayable(1)&&indexOnPage==1);
 assert(nextPlayable(1)&&offsetPage==3&&indexOnPage==0);
 assert(nextPlayable(-1)&&offsetPage==0&&indexOnPage==1);
 assert(nextPlayable(1)&&nextPlayable(1)&&nextPlayable(1)&&!nextPlayable(1));
 backView();assert(view==PINS);pinSelected();assert(!itemCount);
 tick+=90000;autoSync();assert(view==PINS&&!itemCount&&!strcmp(miniTitle,"Playing"));
 assert(loadView(SAVED_ARTISTS,0));strcpy(cards[0].id,"abc");activate();
 assert(view==ARTIST);backView();assert(view==SAVED_ARTISTS);
 assert(loadView(HOME,0));indexOnPage=2;section(ALBUMS);section(HOME);assert(indexOnPage==2);
 strcpy(term,"test");rememberQuery();strcpy(term,"other");rememberQuery();strcpy(term,"test");rememberQuery();
 assert(!strcmp(personal.recent[0],"test")&&!strcmp(personal.recent[1],"other")&&!personal.recent[2][0]);
 onlineInput(KEY_Y);assert(recalling);onlineDraw();
 onlineInput(KEY_DOWN);onlineInput(KEY_SELECT);assert(!strcmp(personal.recent[0],"other")&&!personal.recent[1][0]);
 onlineInput(KEY_X);assert(!recalling&&!personal.recent[0][0]);
 strcpy(term,"test");
 for(int i=0;i<4;i++){assert(loadView(filters[i],0));assert(filter==i);onlineDraw();}
 assert(loadView(ARTISTS,0));strcpy(cards[0].id,"abc");activate();assert(view==ARTIST);
 strcpy(cards[0].id,"def");activate();assert(view==ALBUM);onlineInput(KEY_X);assert(fullPlayer);onlineDraw();onlineInput(KEY_B);assert(!fullPlayer&&view==ALBUM);
 backView();assert(view==ARTIST);backView();assert(view==ARTISTS);
 assert(loadView(QUEUE,0));onlineDraw();assert(activeTab()==NOW);
 assert(loadView(DEVICES,0));onlineDraw();assert(activeTab()==NOW);
 assert(loadView(HOME,0));
 onlineInput(KEY_L);onlineInput(KEY_A);assert(confirmLogout&&unlocked);
 onlineInput(KEY_A);assert(!unlocked&&!demo&&!strcmp(last,"logout"));
 puts("Login gate, navigation, pages, ZL/ZR and logout OK");
}
