#pragma once
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
typedef struct {int ms;char words[112];} Line;
static Line lyrics[768];
static int lineCount;
static int compareLine(const void *a,const void *b){
 return ((const Line*)a)->ms-((const Line*)b)->ms;
}
static void readLrc(const char *path){
 lineCount=0;
 FILE *f=fopen(path,"rb");if(!f)return;
 char buf[640];int offsetMs=0;
 while(fgets(buf,sizeof buf,f)&&lineCount<768){
  char *s=buf;
  if(!strncmp(s,"\xef\xbb\xbf",3))s+=3;
  int adjust;
  if(sscanf(s,"[offset:%8d]",&adjust)==1){offsetMs=adjust;continue;}
  int first=lineCount;
  while(*s=='['&&lineCount<768){
   int m,sec,n=0,ms=0;
   if(sscanf(s,"[%3d:%2d%n",&m,&sec,&n)!=2||m<0||sec<0||sec>59)break;
   s+=n;
   if(*s=='.'){
    s++;int factor=100;
    while(*s>='0'&&*s<='9'){ms+=(*s++-'0')*factor;factor/=10;}
   }
   if(*s!=']')break;
   ++s;
   lyrics[lineCount++].ms=m*60000+sec*1000+ms;
  }
  s[strcspn(s,"\r\n")]=0;
  for(int j=first;j<lineCount;j++)snprintf(lyrics[j].words,sizeof lyrics[j].words,"%.111s",s);
 }
 fclose(f);
 for(int i=0;i<lineCount;i++)lyrics[i].ms-=offsetMs;
 qsort(lyrics,lineCount,sizeof(Line),compareLine);
}
static int currentLine(uint32_t pos){
 int i=-1;
 while(i+1<lineCount&&lyrics[i+1].ms<=(int)pos)++i;
 return i;
}
