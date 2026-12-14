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
static void scanMusic(void){
 fileCount=cursor=0;mpStatus[0]=0;
 mkdir(MUSIC,0777);
 DIR *dir=opendir(MUSIC);
 if(!dir){strcpy(mpStatus,"SD: impossibile aprire /music");return;}
 struct dirent *entry;
 while(fileCount<MAXFILES&&(entry=readdir(dir))){
  const char *name=entry->d_name;
  size_t len=strlen(name);
  if(len>4&&len<256&&name[0]!='.'&&!strcasecmp(name+len-4,".mp3"))strcpy(files[fileCount++],name);
 }
 closedir(dir);qsort(files,fileCount,sizeof files[0],byName);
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
static void localLyrics(const char *audioPath,const char *path){
 static u8 head[65536];
 FILE *f=fopen(path,"rb");if(f){fclose(f);return;}
 f=fopen(audioPath,"rb");if(!f)return;
 size_t n=fread(head,1,sizeof head,f);fclose(f);
 u8 digest[32];char key[65];
 if(!n||mbedtls_md(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),head,n,digest))return;
 for(int i=0;i<32;i++)snprintf(key+i*2,3,"%02x",digest[i]);
 waitUI("Download LRC...");
 if(postPair(BASE "lyrics",key)!=200||!received||received>65536||memchr(reply,0,received))return;
 char tmp[310];snprintf(tmp,sizeof tmp,"%s.part",path);
 f=fopen(tmp,"wb");if(!f)return;
 bool ok=fwrite(reply,1,received,f)==received;
 if(fclose(f)||!ok){remove(tmp);return;}
 readLrc(tmp);
 if(!lineCount||rename(tmp,path))remove(tmp);
}
#endif
static void mpPlay(int id){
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
 if(!offline&&fetchLrc&&options[1]&&!lineCount)localLyrics(path,words);
#endif
 resetEQ();decoded=producer=0;currentFile=id;mpActive=true;mpStatus[0]=0;
}
static void mpPump(void){
 if(!mpActive||mpPaused)return;
 for(int j=0;j<RING;j++)if(buffers[j].status==NDSP_WBUF_PLAYING){
  unsigned long long pos=firstSample[j]+ndspChnGetSamplePos(1);
  mpTime=pos*1000/decoder.sampleRate;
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
  if(decoded&&currentFile+1<fileCount)mpPlay(currentFile+1);
  else mpStop();
 }
}
static void mpToggle(void){
 if(!mpActive||cursor!=currentFile){mpPlay(cursor);return;}
 mpPaused=!mpPaused;ndspChnSetPaused(1,mpPaused);
}
