#pragma once
#include <dirent.h>
#include <strings.h>
#define DR_MP3_IMPLEMENTATION
#include "../vendor/dr_mp3.h"
#include "lrc.h"
#include "eq.h"
#define MUSIC "sdmc:/music/"
enum { CHUNK=4096, RING=4, MAXFILES=256 };
static char files[MAXFILES][256],mpStatus[50];
static int fileCount,cursor,currentFile=-1,producer;
static drmp3 decoder;
static ndspWaveBuf buffers[RING];
static s16 *samples;
static unsigned long long firstSample[RING],decoded;
static bool mpActive,mpPaused,mpEnd;
static u32 mpTime,mpLength;
static unsigned char peaks[RING][32],levels[32];
static void measureAudio(const s16 *pcmData,unsigned frames,unsigned channels,unsigned slot){
 memset(peaks[slot],0,32);
 for(unsigned i=0;i<frames;i++){
  int v=abs((int)pcmData[i*channels]);
  if(channels==2){int r=abs((int)pcmData[i*channels+1]);if(r>v)v=r;}
  unsigned bar=i*32/frames;
  if(v/256>peaks[slot][bar])peaks[slot][bar]=v/256;
 }
}
static int byName(const void *a,const void *b){return strcasecmp(a,b);}
static int localList,editList=1,localRepeat;
static bool localShuffle;
static char resumeName[256];
static u32 resumeMs,lastSaved;
static const char *listPath[]={"",MUSIC "NewSpotify3DS-Mix1.m3u",MUSIC "NewSpotify3DS-Mix2.m3u",MUSIC "NewSpotify3DS-Mix3.m3u"};
static void checkpoint(void){
 if(!mpActive||currentFile<0)return;
 strcpy(resumeName,files[currentFile]);lastSaved=resumeMs=mpTime;
 FILE *f=fopen(MUSIC ".newspotify3ds-resume","wb");
 if(f){
  bool ok=fwrite(resumeName,1,256,f)==256&&fwrite(&resumeMs,sizeof resumeMs,1,f)==1;
  if(fclose(f)||!ok)strcpy(mpStatus,"SD non scrivibile");
 }else strcpy(mpStatus,"SD non scrivibile");
}
static int readMix(int which,char names[][256]){
 FILE *f=fopen(listPath[which],"rb");if(!f)return 0;
 int n=0;char line[512];
 while(n<MAXFILES&&fgets(line,sizeof line,f)){
  line[strcspn(line,"\r\n")]=0;
  size_t len=strlen(line);
  if(len>4&&len<256&&!strpbrk(line,"/:\\")&&!strcasecmp(line+len-4,".mp3"))strcpy(names[n++],line);
 }
 fclose(f);return n;
}
static void toggleMix(void){
 static char names[MAXFILES][256];
 if(!fileCount)return;
 int n=readMix(editList,names),i=0;
 while(i<n&&strcasecmp(names[i],files[cursor]))i++;
 bool add=i==n;
 if(add&&n==MAXFILES){strcpy(mpStatus,"Mix pieno");return;}
 if(add)strcpy(names[n++],files[cursor]);
 else{n--;memmove(names+i,names+i+1,(n-i)*256);}
 FILE *f=fopen(listPath[editList],"wb");
 if(!f){strcpy(mpStatus,"SD non scrivibile");return;}
 bool ok=true;
 for(i=0;i<n;i++)if(fprintf(f,"%s\n",names[i])<0)ok=false;
 if(fclose(f)||!ok)strcpy(mpStatus,"SD non scrivibile");
 else strcpy(mpStatus,add?"Aggiunto al mix":"Tolto dal mix");
}
static int randomOther(int id){
 return fileCount>1?(id+1+rand()%(fileCount-1))%fileCount:id;
}
static int nextLocal(int id){
 if(localRepeat==1)return id;
 if(localShuffle&&fileCount>1)return randomOther(id);
 if(id+1<fileCount)return id+1;
 return localRepeat==2?0:-1;
}
static void scanMusic(void){
 fileCount=cursor=0;mpStatus[0]=0;
 mkdir(MUSIC,0777);
 if(localList){
  static char names[MAXFILES][256];
  int n=readMix(localList,names);
  for(int j=0;j<n;j++){
   char path[300];snprintf(path,sizeof path,MUSIC "%s",names[j]);
   struct stat st;if(!stat(path,&st)&&S_ISREG(st.st_mode))strcpy(files[fileCount++],names[j]);
  }
  if(!fileCount)strcpy(mpStatus,"Mix vuoto");
  return;
 }
 FILE *bookmark=fopen(MUSIC ".newspotify3ds-resume","rb");
 if(bookmark){
  if(fread(resumeName,1,256,bookmark)!=256||fread(&resumeMs,sizeof resumeMs,1,bookmark)!=1)resumeMs=0;
  resumeName[255]=0;fclose(bookmark);
 }
 DIR *dir=opendir(MUSIC);
 if(!dir){strcpy(mpStatus,"SD: impossibile aprire /music");return;}
 struct dirent *entry;
 while(fileCount<MAXFILES&&(entry=readdir(dir))){
  const char *name=entry->d_name;
  size_t len=strlen(name);
  if(len>4&&len<256&&name[0]!='.'&&!strcasecmp(name+len-4,".mp3"))strcpy(files[fileCount++],name);
 }
 closedir(dir);qsort(files,fileCount,sizeof files[0],byName);
 for(int i=0;i<fileCount;i++)if(!strcmp(files[i],resumeName))cursor=i;
 if(!fileCount)strcpy(mpStatus,"Copia i file MP3 in /music sulla SD");
}
static void mpStop(void){
 if(mpActive){
  ndspChnWaveBufClear(1);ndspChnSetPaused(1,false);
  drmp3_uninit(&decoder);
 }
 mpActive=mpPaused=mpEnd=false;
 currentFile=-1;mpTime=mpLength=0;lineCount=0;
 memset(buffers,0,sizeof buffers);memset(levels,0,sizeof levels);
}
#ifdef NS_DEVICE
static u8 localArt[112*112*3];
static bool artReady;
static bool readArt(const char *path){
 FILE *f=fopen(path,"rb");if(!f)return false;
 bool ok=fread(localArt,1,sizeof localArt,f)==sizeof localArt&&fgetc(f)==EOF;
 fclose(f);return ok;
}
static void localLyrics(const char *audioPath,const char *path,bool cover){
 static u8 head[65536];
 FILE *f=fopen(path,"rb");if(f){fclose(f);return;}
 f=fopen(audioPath,"rb");if(!f)return;
 size_t n=fread(head,1,sizeof head,f);fclose(f);
 u8 digest[32];char key[65];
 if(!n||mbedtls_md(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),head,n,digest))return;
 for(int i=0;i<32;i++)snprintf(key+i*2,3,"%02x",digest[i]);
 waitUI(cover?"Download cover...":"Download LRC...");
 if(cover){if(postPair(BASE "cover",key)!=200||received!=sizeof localArt)return;}
 else
 if(postPair(BASE "lyrics",key)!=200||!received||received>65536||memchr(reply,0,received))return;
 char tmp[310];snprintf(tmp,sizeof tmp,"%s.part",path);
 f=fopen(tmp,"wb");if(!f)return;
 bool ok=fwrite(reply,1,received,f)==received;
 if(fclose(f)||!ok){remove(tmp);return;}
 if(cover){if(rename(tmp,path))remove(tmp);return;}
 readLrc(tmp);
 if(!lineCount||rename(tmp,path))remove(tmp);
}
#endif
static void playFrom(int id,u32 start){
 if(!fileCount)return;
 mpStop();
 id=(id+fileCount)%fileCount;
 cursor=id;
 char path[300];snprintf(path,sizeof path,MUSIC "%s",files[id]);
 if(!audio()){strcpy(mpStatus,"Audio DSP non disponibile");error=0;return;}
 if(!samples)samples=linearAlloc(RING*CHUNK*2*sizeof(s16));
 if(!samples){strcpy(mpStatus,"Memoria audio insufficiente");return;}
 if(!drmp3_init_file(&decoder,path,NULL)){strcpy(mpStatus,"MP3 non leggibile");return;}
 if(!decoder.sampleRate||decoder.channels<1||decoder.channels>2){
  drmp3_uninit(&decoder);strcpy(mpStatus,"Formato audio non supportato");return;
 }
 ndspChnSetRate(1,decoder.sampleRate);
 ndspChnSetFormat(1,decoder.channels==2?NDSP_FORMAT_STEREO_PCM16:NDSP_FORMAT_MONO_PCM16);
 if(decoder.totalPCMFrameCount!=DRMP3_UINT64_MAX)
  mpLength=decoder.totalPCMFrameCount*1000ULL/decoder.sampleRate;
 char words[300];strcpy(words,path);strcpy(words+strlen(words)-3,"lrc");readLrc(words);
#ifdef NS_DEVICE
 if(!offline&&fetchLrc&&options[1]&&!lineCount)localLyrics(path,words,false);
 strcpy(words+strlen(words)-3,"rgb");artReady=readArt(words);
#endif
 resetEQ();decoded=producer=0;currentFile=id;mpActive=true;mpStatus[0]=0;
 if(start&&start<86400000&&(!mpLength||start<mpLength)){
  unsigned long long sample=(unsigned long long)start*decoder.sampleRate/1000;
  if(drmp3_seek_to_pcm_frame(&decoder,sample)){decoded=sample;mpTime=start;}
  else drmp3_seek_to_pcm_frame(&decoder,0);
 }
 lastSaved=mpTime;
}
static void mpPlay(int id){playFrom(id,0);}
static bool resumeLocal(void){
 for(int i=0;i<fileCount;i++)if(!strcmp(files[i],resumeName)){playFrom(i,resumeMs);return mpActive;}
 return false;
}
static void mpPump(void){
 if(!mpActive||mpPaused)return;
 for(int j=0;j<RING;j++)if(buffers[j].status==NDSP_WBUF_PLAYING){
  unsigned long long pos=firstSample[j]+ndspChnGetSamplePos(1);
  mpTime=pos*1000/decoder.sampleRate;
  if(mpTime>lastSaved+30000)checkpoint();
  for(int i=0;i<32;i++)levels[i]=(3*levels[i]+peaks[j][i])/4;
 }
 for(int j=0;j<RING&&!mpEnd;j++){
  ndspWaveBuf *buf=&buffers[producer];
  if(buf->status!=NDSP_WBUF_DONE&&buf->status!=NDSP_WBUF_FREE)break;
  s16 *dst=samples+producer*CHUNK*2;
  u32 frames=drmp3_read_pcm_frames_s16(&decoder,CHUNK,dst);
  if(!frames){mpEnd=true;break;}
  equalize(dst,frames,decoder.channels,decoder.sampleRate);
  measureAudio(dst,frames,decoder.channels,producer);
  DSP_FlushDataCache(dst,frames*decoder.channels*sizeof(s16));
  *buf=(ndspWaveBuf){.data_vaddr=dst,.nsamples=frames};
  firstSample[producer]=decoded;decoded+=frames;
  ndspChnWaveBufAdd(1,buf);producer=(producer+1)%RING;
 }
 if(mpEnd){
  for(int i=0;i<RING;i++)if(buffers[i].status==NDSP_WBUF_PLAYING||buffers[i].status==NDSP_WBUF_QUEUED)return;
  int next=nextLocal(currentFile);
  if(decoded&&next>=0)mpPlay(next);
  else{mpTime=0;checkpoint();mpStop();}
 }
}
static void mpToggle(void){
 if(!mpActive||cursor!=currentFile){mpPlay(cursor);return;}
 mpPaused=!mpPaused;ndspChnSetPaused(1,mpPaused);if(mpPaused)checkpoint();
}
