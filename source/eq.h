#pragma once
#include <stdint.h>
#include <string.h>
// Keep legacy bass, mid and treble at indices 0..2.
static unsigned char bands[5]={2,2,2,2,2};
static const unsigned char bandOrder[]={0,3,1,4,2};
static const unsigned char presets[][5]={{2,2,2,2,2},{4,2,1,3,2},{3,1,3,2,2},{2,3,3,2,3},{3,3,2,3,2}};
static int currentPreset(void){
 for(int i=0;i<5;i++)if(!memcmp(bands,presets[i],sizeof bands))return i;
 return 5;
}
static int poles[2][4];
static void resetEQ(void){memset(poles,0,sizeof poles);}
static void equalize(int16_t *audioData,unsigned frames,unsigned channels,unsigned rate){
 if(currentPreset()==0||!rate||channels<1||channels>2)return;
 const int gain[]={128,181,256,362,511},omega[]={628,2513,10053,40212};
 int a[4],g[5];
 for(int j=0;j<4;j++)a[j]=4096*omega[j]/(rate+omega[j]);
 for(int j=0;j<5;j++)g[j]=gain[bands[bandOrder[j]]];
 for(unsigned i=0;i<frames*channels;i++){
  int *state=poles[channels==1?0:i%2],x=audioData[i],y=x*g[4];
  for(int j=0;j<4;j++){
   state[j]+=(x-state[j])*a[j]/4096;
   y+=state[j]*(g[j]-g[j+1]);
  }
  y/=256;
  audioData[i]=y>32767?32767:y< -32768?-32768:y;
 }
}
