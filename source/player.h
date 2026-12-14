#include <malloc.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <strings.h>
#include <sys/stat.h>
__asm__(".pushsection .rodata\n.balign 4\nletters:\n.incbin \"packaging/font.bin\"\n.popsection");
extern const u8 letters[];
#define GREEN 0x37ed92
#define INK 0x0e1416
#define WHITE 0xf6faf8
#define GRAY 0xacb8b7
static void label(u8 *p,int x,int y,const char *s,u32 c,int big,int end){
 for(;*s;s++){
  unsigned k=(unsigned char)*s;
  if(k<32||k>126)k='?';
  const u8 *a=letters+441*(big*95+k-32);
  if(x+a[0]>end)break;
  for(int j=0;j<20;j++)for(int i=0;i<20&&x+i<end;i++){
   unsigned v=a[1+j*20+i];
   if(!v)continue;
   u8 *q=p+3*(240*(x+i)+239-y-j);
   for(int z=0;z<3;z++)q[z]=(v*((c>>(8*z))&255)+(255-v)*q[z])/255;
  }
  x+=a[0];
 }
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
 swkbdSetHintText(&kb,"Titolo o genere locale");
 swkbdSetValidation(&kb,SWKBD_ANYTHING,0,0);
 char result[32]={0};
 if(swkbdInputText(&kb,result,sizeof result)==SWKBD_BUTTON_CONFIRM)
  snprintf(query,sizeof query,"%s",result);
}
static int fd=-1,pin;
static void *pool;
static char statusLine[48]="Wi-Fi non disponibile",cloud[3][32];
static void disconnectPC(void){
 if(fd>=0){closesocket(fd);fd=-1;}
 if(pool){socExit();free(pool);pool=NULL;}
}
static void openPC(void){
 disconnectPC();
 strcpy(statusLine,"Wi-Fi non disponibile");
 pool=memalign(4096,0x100000);
 if(!pool)return;
 if(R_FAILED(socInit(pool,0x100000))){free(pool);pool=NULL;return;}
 struct in_addr ip={.s_addr=gethostid()};
 if(!ip.s_addr)return;
 fd=socket(AF_INET,SOCK_DGRAM,0);
 struct sockaddr_in addr={.sin_family=AF_INET,.sin_port=htons(43830),.sin_addr.s_addr=INADDR_ANY};
 if(fd<0||bind(fd,(struct sockaddr*)&addr,sizeof addr)<0||fcntl(fd,F_SETFL,O_NONBLOCK)<0){
  disconnectPC();return;
 }
 pin=100000+(int)(svcGetSystemTick()%900000);
 snprintf(statusLine,sizeof statusLine,"%s   PIN %06d",inet_ntoa(ip),pin);
}
static void receivePC(void){
 if(fd<0)return;
 char data[109],head[12];
 int n=recv(fd,data,sizeof data,0);
 snprintf(head,sizeof head,"NS3:%06d:",pin);
 if(n!=107||memcmp(data,head,11))return;
 for(int j=0;j<3;j++){
  char *p=data+11+j*32;
  for(int i=0;i<31;i++)cloud[j][i]=p[i]>=32&&p[i]<=126?p[i]:0;
 }
 strcpy(statusLine,"Spotify / playlist dal PC");
 disconnectPC();
}
static void navigate(int page){
 if(tab==3)disconnectPC();
 tab=page;
 if(tab==1)search();
 if(tab==3)openPC();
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
 const char *tabs[]={"Home","Cerca","Libreria","Wi-Fi"};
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
 if(tab==3){
  for(int i=0;i<3;i++)label(b,14,68+i*32,*cloud[0]?cloud[i]:(const char*[]){"Apri il programma sul PC","Inserisci IP e PIN su rete fidata","Tocca Wi-Fi per riprovare"}[i],WHITE,0,308);
 }else if(!nr)label(b,16,96,tab==1?"Nessun brano trovato":tab==2?"Tocca + per salvare un brano":"Riproduci un brano per iniziare",GRAY,0,308);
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
 label(b,15,201,"L   Prec.",WHITE,0,100);label(b,244,201,"Succ.   R",WHITE,0,316);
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
