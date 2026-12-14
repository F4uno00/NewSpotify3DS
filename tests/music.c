#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
#include <sys/stat.h>
typedef uint32_t u32;
typedef int16_t s16;
enum{ NDSP_WBUF_FREE, NDSP_WBUF_PLAYING, NDSP_WBUF_QUEUED, NDSP_WBUF_DONE, NDSP_FORMAT_STEREO_PCM16, NDSP_FORMAT_MONO_PCM16 };
typedef struct {s16 *data_vaddr;u32 nsamples;int status;} ndspWaveBuf;
static int error;
static bool audio(void){return true;}
#define ndspChnWaveBufClear(...)
#define ndspChnSetPaused(...)
#define ndspChnSetRate(...)
#define ndspChnSetFormat(...)
#define ndspChnGetSamplePos(...) 0
#define linearAlloc malloc
#define DSP_FlushDataCache(...)
static int frames,peak;
static void ndspChnWaveBufAdd(int id,ndspWaveBuf *buf){
 assert(id==1);frames+=buf->nsamples;
 for(int i=0;i<buf->nsamples;i++)if(buf->data_vaddr[i]>peak)peak=buf->data_vaddr[i];
 buf->status=NDSP_WBUF_QUEUED;
}
#include "../source/mp3.h"
int main(void){
 char plain[112],active[112];
 timedWords("<00:00.00>One <00:01.20>Two",1200,plain,active);
 assert(!strcmp(plain,"One Two")&&!strcmp(active,"Two"));
 timedWords("Classic",1000,plain,active);assert(!*active&&!strcmp(plain,"Classic"));
 for(int i=0;i<5;i++){memcpy(bands,presets[i],sizeof bands);assert(currentPreset()==i);}
 memset(bands,2,sizeof bands);
 s16 peakTest[]={0,-32768,16384,0};measureAudio(peakTest,2,2,0);
 assert(peaks[0][0]==128&&peaks[0][16]==64);
 int16_t probe[]={24000,-24000};
 equalize(probe,1,2,44100);assert(probe[0]==24000&&probe[1]==-24000);
 memset(bands,4,sizeof bands);equalize(probe,1,2,44100);
 assert(probe[0]==32767&&probe[1]==-32768);
 memset(bands,2,sizeof bands);resetEQ();
 FILE *f=fopen(MUSIC "test.lrc","wb");assert(f);
 fputs("[offset:50]\n[00:00.15][00:00.650]Sample\n[00:00.4]Middle\n",f);fclose(f);
 scanMusic();assert(fileCount==1);
 fileCount=3;localShuffle=true;for(int i=0;i<32;i++)assert(nextLocal(1)!=1);localShuffle=false;fileCount=1;
 FILE *empty=fopen(listPath[1],"wb");assert(empty);fclose(empty);
 toggleMix();localList=1;scanMusic();assert(fileCount==1);toggleMix();scanMusic();assert(!fileCount);
 localList=0;scanMusic();localRepeat=2;assert(nextLocal(0)==0);localRepeat=0;assert(nextLocal(0)==-1);
 playFrom(0,200);assert(mpActive&&mpTime==200);checkpoint();mpStop();scanMusic();
 assert(resumeLocal()&&mpTime==200);mpStop();
 mpPlay(0);assert(mpActive&&lineCount==3);
 assert(currentLine(90)==-1&&currentLine(100)==0&&currentLine(350)==1&&currentLine(601)==2);
 assert(!strcmp(lyrics[1].words,"Middle"));
 mpPump();mpToggle();assert(mpPaused);mpToggle();
 for(int n=0;n<40&&mpActive;n++){
  for(int j=0;j<RING;j++)buffers[j].status=NDSP_WBUF_DONE;
  mpPump();
 }
 assert(!mpActive&&frames>40000&&frames<47000&&peak>100);
 free(samples);
 puts("Audio buffers, MP3 decode, pause, EOF and timed LRC OK");
}
