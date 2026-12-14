#pragma once
#include <stdint.h>
#include <string.h>
// Two one-pole crossovers per channel. Flat bypass is bit-exact.
static unsigned char bands[3]={2,2,2};
static const unsigned char presets[][3]={{2,2,2},{4,2,1},{3,1,3},{2,3,3},{3,3,2}};
static int currentPreset(void){
 for(int i=0;i<5;i++)if(!memcmp(bands,presets[i],3))return i;
 return 5;
}
static int lowPass[2],midPass[2];
static void resetEQ(void){
 memset(lowPass,0,sizeof lowPass);memset(midPass,0,sizeof midPass);
}
static void equalize(int16_t *audioData,unsigned frames,unsigned channels,unsigned rate){
 if((bands[0]==2&&bands[1]==2&&bands[2]==2)||!rate||channels<1||channels>2)return;
 const int gain[5]={128,181,256,362,511};
 int a=4096*1257/(rate+1257),b=4096*18850/(rate+18850);
 for(unsigned i=0;i<frames*channels;i++){
  unsigned k=channels==1?0:i%2;
  int x=audioData[i];
  lowPass[k]+=((x-lowPass[k])*a)/4096;
  midPass[k]+=((x-midPass[k])*b)/4096;
  int y=(lowPass[k]*gain[bands[0]]+(midPass[k]-lowPass[k])*gain[bands[1]]+(x-midPass[k])*gain[bands[2]])/256;
  audioData[i]=y>32767?32767:y< -32768?-32768:y;
 }
}
