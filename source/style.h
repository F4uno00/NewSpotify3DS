#pragma once
#include <stdlib.h>
#define CFG "sdmc:/3ds/NewSpotify3DS/options.bin"
static u8 options[4]={1,1,1,1};
static bool updateChecked,ptmReady;
static char versionNote[45]="Non verificato";
static void prefsLoad(void){
 FILE *f=fopen(CFG,"rb");
 if(f){u8 data[4];if(fread(data,1,4,f)==4)for(int i=0;i<4;i++)options[i]=!!data[i];fclose(f);}
 ptmReady=R_SUCCEEDED(ptmuInit());
 mkdir("sdmc:/3ds",0777);
 mkdir("sdmc:/3ds/NewSpotify3DS",0777);
 mkdir("sdmc:/3ds/NewSpotify3DS/lyrics",0777);
}
static void toggleOption(int i){
 options[i]^=1;
 FILE *f=fopen(CFG,"wb");
 if(!f){strcpy(versionNote,"SD non scrivibile");return;}
 bool ok=fwrite(options,1,4,f)==4;
 if(fclose(f)||!ok)strcpy(versionNote,"Errore salvataggio SD");
}
static void checkRelease(char *notice){
 updateChecked=true;
 long response=postPair(BASE "version","");
 int major,minor,patch;
 if(response==200&&sscanf(reply,"%3d.%3d.%3d",&major,&minor,&patch)==3){
  if(major>0||minor>7||(minor==7&&patch>0)){
   snprintf(versionNote,sizeof versionNote,"Nuova versione: %.12s su GitHub",reply);
   strcpy(notice,versionNote);
  }else strcpy(versionNote,"0.7.0 aggiornata");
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
 for(int j=0;j<240;j++){
  int f=240-j;
  rect(t,0,j,400,1,((10+r*f/740)<<16)|((16+g*f/740)<<8)|(18+b*f/740));
 }
}
