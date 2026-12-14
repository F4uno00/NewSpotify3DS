#include <curl/curl.h>
#include "pair_assets.h"
#define TRUST "sdmc:/3ds/NewSpotify3DS/isrg.pem"
#define BASE "https://srv1397421.hstgr.cloud/pair/"
static char ticket[53],statusLine[48],reply[245760];
#define BUILD_LIMIT (8*1024*1024)
static u8 *updateBuffer;
static size_t received;
static int lastPercent;
static void transferUI(const char *name,int pct){
 if(pct==lastPercent)return;
 lastPercent=pct;
 u8 *b=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
 rect(b,0,0,320,240,INK);
 char line[52];snprintf(line,sizeof line,"%s   %d%%",tr(name),pct);
 label(b,20,83,line,WHITE,1,310);
 rect(b,20,123,280,8,GRAY);rect(b,20,123,280*pct/100,8,GREEN);
 label(b,20,152,"Non spegnere",GRAY,0,310);
 gfxFlushBuffers();gfxSwapBuffers();
}
static int downloadProgress(void *ctx,curl_off_t total,curl_off_t now,curl_off_t upTotal,curl_off_t upNow){
 if(total>0&&now>=0&&now<=total&&total<=BUILD_LIMIT)transferUI("Download",(int)(now*100/total));
 return 0;
}
static size_t collect(char *s,size_t size,size_t count,void *user){
 size_t len=size*count;
 if(updateBuffer){
  if(len>BUILD_LIMIT-received)return 0;
  memcpy(updateBuffer+received,s,len);received+=len;return len;
 }
 if(len>=sizeof reply-received)return 0;
 memcpy(reply+received,s,len);
 received+=len; reply[received]=0;
 return len;
}
// The main thread owns the SOC and curl lifetime, including background playback.
static void *networkPool;
static bool networkOpen(void){
 if(networkPool)return true;
 strcpy(statusLine,"Wi-Fi non disponibile");
 mkdir("sdmc:/3ds",0777);
 mkdir("sdmc:/3ds/NewSpotify3DS",0777);
 FILE *f=fopen(TRUST,"wb");
 if(!f){strcpy(statusLine,"Errore SD / certificati");return 0;}
 bool ok=fwrite(roots,1,sizeof roots,f)==sizeof roots;
 if(fclose(f)||!ok){strcpy(statusLine,"Errore SD / certificati");return 0;}
 void *pool=memalign(4096,0x100000);
 if(!pool)return 0;
 if(R_FAILED(socInit(pool,0x100000))){free(pool);return 0;}
 if(curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK){socExit();free(pool);return false;}
 networkPool=pool;return true;
}
static void networkClose(void){
 if(networkPool){curl_global_cleanup();socExit();free(networkPool);networkPool=NULL;}
}
static long postBytes(const char *url,const char *body,size_t length){
 if(!networkOpen())return 0;
 long code=0;
 received=0;reply[0]=0;
 {
  CURL *c=curl_easy_init();
  if(c){
   if(updateBuffer){
    lastPercent=-1;
    curl_easy_setopt(c,CURLOPT_NOPROGRESS,0L);
    curl_easy_setopt(c,CURLOPT_XFERINFOFUNCTION,downloadProgress);
   }
   curl_easy_setopt(c,CURLOPT_URL,url);
   curl_easy_setopt(c,CURLOPT_POSTFIELDSIZE,(long)length);
   curl_easy_setopt(c,CURLOPT_POSTFIELDS,body);
   curl_easy_setopt(c,CURLOPT_CAINFO,TRUST);
   curl_easy_setopt(c,CURLOPT_SSL_VERIFYPEER,1L);
   curl_easy_setopt(c,CURLOPT_SSL_VERIFYHOST,2L);
   curl_easy_setopt(c,CURLOPT_NOSIGNAL,1L);
   curl_easy_setopt(c,CURLOPT_TIMEOUT,updateBuffer?180L:20L);
   curl_easy_setopt(c,CURLOPT_WRITEFUNCTION,collect);
   CURLcode result=curl_easy_perform(c);
   if(result==CURLE_OK)curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&code);
   else snprintf(statusLine,sizeof statusLine,tr("Wi-Fi / TLS: errore %d"),result);
   curl_easy_cleanup(c);
  }
 }
 return code;
}
static long postPair(const char *url,const char *body){return postBytes(url,body,strlen(body));}
static void disconnectPair(void){memset(ticket,0,sizeof ticket);}
static void startPair(void){
 disconnectPair();
 long code=postPair(BASE "start","v=7");
 if(code==200&&received==52&&reply[8]==':'&&strspn(reply,"0123456789")==8){
  memcpy(ticket,reply,53);
  snprintf(statusLine,sizeof statusLine,tr("Codice: %.8s    /    5 minuti"),ticket);
 }else if(code==503)strcpy(statusLine,"Configura Client ID sul server");
 else if(code)snprintf(statusLine,sizeof statusLine,"Pair / HTTP %ld",code);
 memset(reply,0,sizeof reply);
}
static void showPair(u8 *t){
 rect(t,0,0,400,240,INK);
 rect(t,104,24,192,192,WHITE);
 for(int y=0;y<QR_SIDE;y++)for(int x=0;x<QR_SIDE;x++)
  if(qr[y*QR_SIDE+x])rect(t,200-QR_SIDE*2+x*4,120-QR_SIDE*2+y*4,4,4,0);
}
