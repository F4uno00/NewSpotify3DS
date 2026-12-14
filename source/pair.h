#include <curl/curl.h>
#include "pair_assets.h"
#define TRUST "sdmc:/3ds/NewSpotify3DS/isrg.pem"
#define BASE "https://srv1397421.hstgr.cloud/pair/"
static char ticket[53],statusLine[48],cloud[3][32],reply[256];
static size_t received;
static size_t collect(char *s,size_t size,size_t count,void *user){
 size_t len=size*count;
 if(len>=sizeof reply-received)return 0;
 memcpy(reply+received,s,len);
 received+=len; reply[received]=0;
 return len;
}
static long postPair(bool check){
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
 long code=0;
 received=0;reply[0]=0;
 if(curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK){
  CURL *c=curl_easy_init();
  if(c){
   curl_easy_setopt(c,CURLOPT_URL,check?BASE "check":BASE "start");
   curl_easy_setopt(c,CURLOPT_POSTFIELDS,check?ticket:"");
   curl_easy_setopt(c,CURLOPT_CAINFO,TRUST);
   curl_easy_setopt(c,CURLOPT_SSL_VERIFYPEER,1L);
   curl_easy_setopt(c,CURLOPT_SSL_VERIFYHOST,2L);
   curl_easy_setopt(c,CURLOPT_NOSIGNAL,1L);
   curl_easy_setopt(c,CURLOPT_TIMEOUT,12L);
   curl_easy_setopt(c,CURLOPT_WRITEFUNCTION,collect);
   CURLcode result=curl_easy_perform(c);
   if(result==CURLE_OK)curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&code);
   else snprintf(statusLine,sizeof statusLine,"Wi-Fi / TLS: errore %d",result);
   curl_easy_cleanup(c);
  }
  curl_global_cleanup();
 }
 socExit();free(pool);
 return code;
}
static void disconnectPair(void){memset(ticket,0,sizeof ticket);}
static void startPair(void){
 disconnectPair();memset(cloud,0,sizeof cloud);
 long code=postPair(false);
 if(code==200&&received==52&&reply[8]==':'&&strspn(reply,"0123456789")==8){
  memcpy(ticket,reply,53);
  snprintf(statusLine,sizeof statusLine,"Codice: %.8s    /    5 minuti",ticket);
 }else if(code==503)strcpy(statusLine,"Configura Client ID sul server");
 else if(code)snprintf(statusLine,sizeof statusLine,"Pair / HTTP %ld",code);
 memset(reply,0,sizeof reply);
}
static void checkPair(void){
 if(!ticket[0]){startPair();return;}
 long code=postPair(true);
 if(code==202){snprintf(statusLine,sizeof statusLine,"In attesa / codice %.8s",ticket);return;}
 if(!code||code==429)return;
 disconnectPair();
 if(code!=200||strncmp(reply,"OK\n",3)){strcpy(statusLine,"Riprova toccando Wi-Fi");return;}
 char *s=strtok(reply+3,"\n");
 for(int i=0;i<3&&s;i++,s=strtok(NULL,"\n"))snprintf(cloud[i],32,"%.31s",s);
 strcpy(statusLine,"Spotify / le tue playlist");
 memset(reply,0,sizeof reply);
}
static void showPair(u8 *t){
 rect(t,0,0,400,240,INK);
 rect(t,104,24,192,192,WHITE);
 for(int y=0;y<QR_SIDE;y++)for(int x=0;x<QR_SIDE;x++)
  if(qr[y*QR_SIDE+x])rect(t,200-QR_SIDE*2+x*4,120-QR_SIDE*2+y*4,4,4,0);
}
