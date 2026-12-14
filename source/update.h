#pragma once
#include <mbedtls/pk.h>
#include <mbedtls/md.h>
#include "public_key.h"
static bool restartRequired;
static u8 *pending;
static size_t pendingSize;
static unsigned le32(const u8 *p){
 return (unsigned)p[0]|((unsigned)p[1]<<8)|((unsigned)p[2]<<16)|((unsigned)p[3]<<24);
}
static void discardUpdate(void){free(pending);pending=NULL;pendingSize=0;}
static bool verifyBuild(const u8 *buf,size_t len){
 // Signature over the 8-byte release header and CIA, with a fixed key for this application.
 if(len<0x4000||memcmp(buf,"NS3D",4)||le32(buf+4)<=1007002)return false;
 mbedtls_pk_context pk;mbedtls_pk_init(&pk);
 u8 digest[32];
 bool ok=!mbedtls_pk_parse_public_key(&pk,releasePublicKey,sizeof releasePublicKey)
  &&!mbedtls_md(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),buf,len-256,digest)
  &&!mbedtls_pk_verify(&pk,MBEDTLS_MD_SHA256,digest,sizeof digest,buf+len-256,256);
 mbedtls_pk_free(&pk);
 if(!ok)return false;
 const u8 *cia=buf+8;
 size_t size=len-264;
 if(le32(cia)!=0x2020)return false;
 size_t tmd=0x2040;
 for(int i=8;i<=12;i+=4){
  unsigned n=le32(cia+i);
  if(n>size)return false;
  tmd+=(n+63)&~63u;
 }
 static const u8 title[8]={0,4,0,0,15,18,52,0};
 return tmd+0x200<size&&!memcmp(cia+tmd,"\0\1\0\4",4)&&!memcmp(cia+tmd+0x18c,title,8);
}
static bool prepareUpdate(void){
 discardUpdate();
 waitUI("Download...");
 pending=malloc(BUILD_LIMIT);
 if(!pending){strcpy(versionNote,"Memoria insufficiente");return false;}
 updateBuffer=pending;
 long code=postPair(BASE "build","");
 updateBuffer=NULL;waitUI("Verifica firma...");
 if(code!=200||!verifyBuild(pending,received)){
  discardUpdate();strcpy(versionNote,"Aggiornamento non verificato");return false;
 }
 pendingSize=received-264;
 unsigned v=le32(pending+4);
 snprintf(versionNote,sizeof versionNote,tr("Installa %u.%u.%u?"),v/1000000,(v/1000)%1000,v%1000);
 return true;
}
static void installUpdate(void){
 if(!pending)return;
 waitUI("Installazione - non spegnere");
 Result rc=amInit();
 if(R_SUCCEEDED(rc)){
  Handle handle;
  rc=AM_StartCiaInstall(MEDIATYPE_SD,&handle);
  if(R_SUCCEEDED(rc)){
   lastPercent=-1;transferUI("Installazione",0);
   for(size_t n=0;n<pendingSize;){
    u32 count=pendingSize-n>65536?65536:pendingSize-n,done=0;
    rc=FSFILE_Write(handle,&done,n,pending+8+n,count,0);
    if(R_FAILED(rc)||done!=count){if(!R_FAILED(rc))rc=-1;break;}
    n+=done;transferUI("Installazione",(int)(n*99/pendingSize));
   }
   if(R_SUCCEEDED(rc))rc=AM_FinishCiaInstall(handle);
   else AM_CancelCIAInstall(handle);
  }
  amExit();
 }
 discardUpdate();
 if(R_SUCCEEDED(rc)){transferUI("Installazione",100);restartRequired=true;strcpy(versionNote,"Aggiornato. Riavvia l'app");}
 else snprintf(versionNote,sizeof versionNote,tr("FBI / errore %08lX"),(unsigned long)rc);
}
