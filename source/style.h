#pragma once
#include <stdlib.h>
#include "eq.h"
#define CFG "sdmc:/3ds/NewSpotify3DS/options.bin"
static bool offline;
static u8 quality=1,outputTone,ecoMode;
static const int rates[]={16000,24000,32000};
static int selectedRate(void){return ecoMode==2?16000:rates[quality];}
static const char *toneNames[]={"Flat","Bass","Vocal","Air"};
static u8 savedShelf,order[6]={0,1,2,3,4,5};
static u8 options[6]={1,1,1,1,0,0};
static bool newer,updateChecked,ptmReady;
static char versionNote[45]="Non verificato";
static void prefsLoad(void){
 FILE *f=fopen(CFG,"rb");
 if(f){
  u8 data[42];size_t n=fread(data,1,42,f);fclose(f);
  for(unsigned i=0;i<6&&i<n;i++)options[i]=!!data[i];
  if(n==42){quality=data[39]%3;outputTone=data[40]%4;ecoMode=data[41]%3;}else ecoMode=options[5];
  if(n>=39&&data[37]<=4&&data[38]<=4)memcpy(bands+3,data+37,2);
  if(n>=37){
   memcpy(&inks[4],data+25,4);memcpy(&customText,data+29,4);memcpy(&customMuted,data+33,4);
  }
  if(n>=25){unsigned mask=0;for(int i=19;i<25;i++)if(data[i]<6)mask|=1u<<data[i];if(mask==63)memcpy(order,data+19,6);}
  if(n>=19&&data[18]<6)savedShelf=data[18];
  if(n>=18){notifications=!!data[12];keepAwake=!!data[13];fetchLrc=!!data[14];accents[4]=(data[15]<<16)|(data[16]<<8)|data[17];}
  if(n>=12)autoNight=!!data[11];
  if(n>=11){theme=data[9]%5;motion=!!data[10];}
  if(n>=9)for(int i=0;i<3;i++)bands[i]=data[i+6]<=4?data[i+6]:2;
 }
 english=options[4];
 ptmReady=R_SUCCEEDED(ptmuInit());
 mkdir("sdmc:/3ds",0777);
 mkdir("sdmc:/3ds/NewSpotify3DS",0777);
 mkdir("sdmc:/3ds/NewSpotify3DS/lyrics",0777);
}
static void writeOptions(void){
 english=options[4];
 FILE *f=fopen(CFG,"wb");
 if(!f){strcpy(versionNote,"SD non scrivibile");return;}
 bool ok=fwrite(options,1,6,f)==6&&fwrite(bands,1,3,f)==3&&fputc(theme,f)!=EOF&&fputc(motion,f)!=EOF&&fputc(autoNight,f)!=EOF;
 u8 ext[]={notifications,keepAwake,fetchLrc,accents[4]>>16,accents[4]>>8,accents[4],savedShelf};
 ok=ok&&fwrite(ext,1,sizeof ext,f)==sizeof ext&&fwrite(order,1,6,f)==6;
 ok=ok&&fwrite(&inks[4],4,1,f)==1&&fwrite(&customText,4,1,f)==1&&fwrite(&customMuted,4,1,f)==1&&fwrite(bands+3,1,2,f)==2;
 u8 advanced[]={quality,outputTone,ecoMode};ok=ok&&fwrite(advanced,1,3,f)==3;
 if(fclose(f)||!ok)strcpy(versionNote,"Errore salvataggio SD");
}
static void checkRelease(char *notice){
 updateChecked=true;newer=false;
 long response=postPair(BASE "version","");
 int major,minor,patch;
 if(response==200&&sscanf(reply,"%3d.%3d.%3d",&major,&minor,&patch)==3){
  if(major>2||(major==2&&(minor>0||patch>0))){
   newer=true;snprintf(versionNote,sizeof versionNote,tr("Nuova versione: %.12s su GitHub"),reply);
   strcpy(notice,versionNote);
  }else strcpy(versionNote,"2.0.0 aggiornata");
 }else strcpy(versionNote,"Verifica non disponibile");
 memset(reply,0,sizeof reply);
}
static void statusBar(u8 *t){
 char s[32];
 unsigned long long m=osGetTime()/60000;
 snprintf(s,sizeof s,"%02u:%02u",(unsigned)((m/60)%24),(unsigned)(m%60));
 label(t,300,14,s,WHITE,0,350);
 static u8 battery=0,charging=0;
 static unsigned long long next;
 if(ptmReady&&osGetTime()>=next){
  PTMU_GetBatteryLevel(&battery);PTMU_GetBatteryChargeState(&charging);next=osGetTime()+15000;
 }
 if(ptmReady){
  rect(t,353,15,32,14,GRAY);rect(t,355,17,28,10,INK);rect(t,385,19,3,6,GRAY);
  for(int j=0;j<battery&&j<5;j++)rect(t,357+5*j,18,4,8,charging?GREEN:battery<2?0xff6859:WHITE);
 }
}
static void backdrop(u8 *t,const u8 *pixels){
 unsigned r=13,g=56,b=43;
 if(options[0]&&pixels){
  unsigned long a=0,c=0,d=0,sum=0;
  for(int j=0;j<112*112;j+=17){
   const u8 *q=pixels+3*j;
   int weight=1+(abs(q[0]-q[1])+abs(q[1]-q[2])+abs(q[0]-q[2]))/12;
   a+=weight*q[0];c+=weight*q[1];d+=weight*q[2];sum+=weight;
  }
  r=a/sum;g=c/sum;b=d/sum;
 }
 // Framebuffers use columns. Compute the gradient once per frame.
 u8 column[720];
 for(int j=0;j<240;j++){
  int glow=(240-j)*(240-j)/180;
  int f=night?glow/4:glow;
  int i=3*(239-j);
  column[i]=16+b*f/810;column[i+1]=14+g*f/810;column[i+2]=9+r*f/810;
 }
 for(int x=0;x<400;x++)memcpy(t+x*720,column,720);
}
