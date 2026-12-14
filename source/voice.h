#pragma once
// Live samples stay in memory and leave the console only after confirmation.
enum { MIC_BYTES=0x30000 };
static u8 *recording;
static u32 voiceSize;
static unsigned long long recordStart;
static bool listening;
static void finishMic(void){
 if(!listening)return;
 MICU_StopSampling();
 voiceSize=micGetLastSampleOffset()&~1u;
 if(voiceSize>MIC_BYTES-4)voiceSize=0;
 micExit();listening=false;
}
static void eraseVoice(void){
 finishMic();
 if(recording){
  volatile u8 *p=recording;
  for(unsigned i=0;i<MIC_BYTES+44;i++)p[i]=0;
  free(recording);recording=NULL;
 }
 voiceSize=0;
}
static bool beginMic(void){
 eraseVoice();recording=memalign(4096,MIC_BYTES+44);
 if(!recording)return false;
 memset(recording,0,MIC_BYTES+44);
 if(R_FAILED(micInit(recording,MIC_BYTES))){eraseVoice();return false;}
 if(R_FAILED(MICU_StartSampling(MICU_ENCODING_PCM16_SIGNED,MICU_SAMPLE_RATE_16360,0,micGetSampleDataSize(),false))){
  micExit();eraseVoice();return false;
 }
 listening=true;recordStart=osGetTime();return true;
}
static int voicePeak(u32 length){
 int peak=0;
 for(u32 j=0;j<length/2;j++){
  int amplitude=abs((int)((s16*)recording)[j]);
  if(amplitude>peak)peak=amplitude;
 }
 return peak;
}
static void submitVoice(void){
 if(!unlocked||!recording||voiceSize<8192){eraseVoice();strcpy(message,"Audio troppo breve");return;}
 int peak=voicePeak(voiceSize);
 if(peak<64){eraseVoice();strcpy(message,english?"Too quiet":"Volume troppo basso");return;}
 if(peak<12000){
  int gain=24000/peak;if(gain>4)gain=4;
  for(u32 j=0;j<voiceSize/2;j++)((s16*)recording)[j]*=gain;
 }
 waitUI("Trascrizione...");
 memmove(recording+44,recording,voiceSize);memcpy(recording,token,43);recording[43]=english;
 long code=postBytes(BASE "voice",(char*)recording,voiceSize+44);
 eraseVoice();
 if(code!=200||!received){strcpy(message,code==422?"Voce non riconosciuta":"Servizio voce non disponibile");return;}
 char text[64]={0};size_t n=received>63?63:received;
 while(n<received&&((unsigned char)reply[n]&192)==128)n--;
 memcpy(text,reply,n);memset(reply,0,received);
 searchInput(text);
}
