#pragma once
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
typedef struct {int ms;char words[112];} Line;
static Line lyrics[768];
static int lineCount,lrcOffset;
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
 fclose(f);lrcOffset=offsetMs;
 for(int i=0;i<lineCount;i++)lyrics[i].ms-=offsetMs;
 qsort(lyrics,lineCount,sizeof(Line),compareLine);
}
static int currentLine(uint32_t pos){
 int i=-1;
 while(i+1<lineCount&&lyrics[i+1].ms<=(int)pos)++i;
 return i;
}

// Strip Enhanced LRC timing tags and isolate the active syllable.
static void timedWords(const char *s,int pos,char plain[112],char active[112]){
 int out=0,from=-1,to=-1;
 while(*s&&out<111){
  int m,sec,n=0;
  if(*s=='<'&&sscanf(s,"<%3d:%2d%n",&m,&sec,&n)==2&&m>=0&&sec>=0&&sec<60){
   int stamp=m*60000+sec*1000;
   if(s[n]=='.'){
    ++n;int scale=100;
    while(s[n]>='0'&&s[n]<='9'){stamp+=(s[n++]-'0')*scale;scale/=10;}
   }
   if(s[n]=='>'){
    if(stamp-lrcOffset<=pos){from=out;to=-1;}
    else if(from>=0&&to<0)to=out;
    s+=n+1;continue;
   }
  }
  plain[out++]=*s++;
 }
 plain[out]=0;active[0]=0;
 if(from>=0){int len=(to<0?out:to)-from;memcpy(active,plain+from,len);active[len]=0;}
}
