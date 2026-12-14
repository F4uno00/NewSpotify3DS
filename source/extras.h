#pragma once
#include "mp3.h"
enum { BASIC, TOOLS, CONFIG, LOCAL, VERSES, ASK_REMOVE };
static int panel,focus;
static char linkedId[23];
static void showText(u8 *t,u32 ms){
 int current=currentLine(ms);
 if(!lineCount){label(t,19,123,"Nessun file LRC per questo brano",GRAY,0,390);return;}
 for(int j=-2;j<=2;j++){
  int i=current+j;
  if(i>=0&&i<lineCount){
   const char *line=lyrics[i].words;
   if(!j&&strlen(line)>39){
    size_t cut=39;
    while(cut>20&&line[cut]!=' ')cut--;
    if(cut==20)cut=39;
    while(cut&&((unsigned char)line[cut]&192)==128)cut--;
    char half[41];memcpy(half,line,cut);half[cut]=0;
    label(t,15,110,half,GREEN,1,394);
    label(t,15,130,line+cut,GREEN,1,394);
   }else label(t,15,120+j*33,line,j?GRAY:GREEN,!j,394);
  }
 }
}
static void syncedText(void){
 const char *id=itemCount?cards[0].id:"";
 if(!strcmp(id,linkedId))return;
 strcpy(linkedId,id);lineCount=0;
 if(strlen(id)!=22||strspn(id,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")!=22)return;
 char path[110];
 snprintf(path,sizeof path,"sdmc:/3ds/NewSpotify3DS/lyrics/%s.lrc",id);readLrc(path);
}
static void musicDraw(u8 *t,u8 *b){
 char str[72],stamp[16],length[16];clockText(stamp,mpTime);clockText(length,mpLength);
 label(t,18,11,"MP3    /    Scheda SD",GREEN,1,292);
 label(t,18,47,mpActive?files[currentFile]:fileCount?files[cursor]:"/music/",WHITE,1,387);
 if(mpActive&&lineCount&&options[1])showText(t,mpTime);
 else label(t,18,112,*mpStatus?mpStatus:mpPaused?"In pausa":mpActive?"Riproduzione locale":"A   Riproduci",GRAY,1,392);
 snprintf(str,sizeof str,"%s   /   %s",stamp,mpLength?length:"--:--");
 label(t,17,213,str,GREEN,0,382);
 snprintf(str,sizeof str,"Musica    %d / %d",fileCount?cursor+1:0,fileCount);
 label(b,13,7,str,WHITE,1,227);label(b,235,10,"B   Esci",GRAY,0,317);
 int base=(cursor/4)*4;
 for(int k=0;k<4&&base+k<fileCount;k++)box(b,7,36+k*38,306,35,files[base+k],cursor==base+k);
 box(b,6,195,81,39,"ZL  Prec.",false);
 box(b,93,195,133,39,mpActive&&!mpPaused?"A   Pausa":"A   Play",true);
 box(b,232,195,82,39,"ZR  Succ.",false);
}
static void extraDraw(void){
 u8 *t=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL),*b=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
 backdrop(t,itemCount&&cards[indexOnPage].art?cards[indexOnPage].pixels:NULL);
 rect(b,0,0,320,240,INK);statusBar(t);
 if(panel==LOCAL){musicDraw(t,b);flushUI();return;}
 label(t,16,11,"NewSpotify 3DS   /   0.7.0",GREEN,1,290);
 label(t,16,46,itemCount?cards[indexOnPage].title:"Spotify",WHITE,1,392);
 if(panel==VERSES){
  showText(t,progress());
  label(b,14,16,"Testo sincronizzato",GREEN,1,310);
  label(b,14,55,"File LRC sulla scheda SD",WHITE,0,310);
  label(b,14,83,"/3ds/NewSpotify3DS/lyrics/",GRAY,0,310);
  label(b,14,104,linkedId,WHITE,0,310);
  label(b,14,126,"Usa questo ID seguito da .lrc",GRAY,0,310);
  box(b,10,180,300,44,"B   Torna a Connect",true);
 }else if(panel==ASK_REMOVE){
  label(b,12,39,"Rimuovere il brano dai preferiti?",WHITE,1,311);
  box(b,10,100,145,48,"A   Rimuovi",true);box(b,161,100,149,48,"B   Annulla",false);
 }else if(panel==CONFIG){
  label(t,16,110,versionNote,WHITE,1,390);
  label(t,16,158,"Le opzioni sono salvate sulla SD",GRAY,0,390);
  const char *names[]={"Sfondo da copertina","Testi MP3","Aggiornamenti automatici","Sincronizza Connect","Controlla versione"};
  for(int i=0;i<5;i++){
   char s[56];snprintf(s,sizeof s,"%s   %s",names[i],i==4?"":options[i]?"ON":"OFF");
   box(b,9,8+i*40,302,36,s,focus==i);
  }
  label(b,14,214,"B   Indietro",GRAY,0,305);
 }else{
  label(t,16,108,"Scegli un'azione",WHITE,1,390);
  label(t,16,138,"I preferiti modificano la libreria Spotify",GRAY,0,391);
  label(t,16,188,*message?message:"SELECT   Chiudi menu",GREEN,0,390);
  const char *actions[]={"Coda Spotify","Aggiungi in coda","Salva nei preferiti","Togli dai preferiti","Testi Connect","MP3 dalla SD","Impostazioni","Demo locale"};
  for(int i=0;i<8;i++)box(b,5+(i%2)*157,9+(i/2)*49,152,44,actions[i],i==focus);
  label(b,12,213,"A   Scegli       B   Chiudi",GRAY,0,315);
 }
 flushUI();
}
static void editTrack(int id){
 Card *c=&cards[indexOnPage];
 panel=BASIC;
 if(!itemCount||!c->id[0]||view==PROFILE||view==PLAYLISTS||view==ALBUMS||view==DEVICES||(!c->play&&id==1)){strcpy(message,"Seleziona prima un brano Spotify");return;}
 if(id==3){panel=ASK_REMOVE;return;}
 waitUI("Spotify...");
 if(callApi(id==1?"enqueue":id==2?"save":"unsave",c->id,0)){
  if(view==LIKED&&id==4)loadView(LIKED,itemCount==1&&offsetPage?offsetPage-3:offsetPage);
  strcpy(message,id==1?"Aggiunto in coda":id==2?"Salvato nei preferiti":"Rimosso dai preferiti");
 }
}
static void extraInput(u32 k){
 touchPosition p={0};if(k&KEY_TOUCH)hidTouchRead(&p);
 int x=p.px,y=p.py;bool tap=k&KEY_TOUCH;
 if((k&(KEY_B|KEY_SELECT))||(tap&&((panel==LOCAL&&y<35&&x>=224)||(panel==VERSES&&y>=180)||(panel==CONFIG&&y>=208)||(panel==TOOLS&&y>=205)))){
  if(panel==LOCAL){mpStop();linkedId[0]=0;}
  panel=panel==CONFIG?TOOLS:BASIC;focus=0;return;
 }
 if(panel==LOCAL){
  if(!fileCount)return;
  if(k&KEY_UP)cursor=(cursor+fileCount-1)%fileCount;
  else if(k&KEY_DOWN)cursor=(cursor+1)%fileCount;
  else if(k&KEY_LEFT)cursor=cursor>=4?cursor-4:0;
  else if(k&KEY_RIGHT)cursor=cursor+4<fileCount?cursor+4:fileCount-1;
  else if((k&KEY_ZL)||(tap&&y>=195&&x<90))mpPlay((mpActive?currentFile:cursor)-1);
  else if((k&KEY_ZR)||(tap&&y>=195&&x>228))mpPlay((mpActive?currentFile:cursor)+1);
  else if((k&KEY_A)||(tap&&y>=195))mpToggle();
  else if(tap&&y>=36&&y<188){int id=cursor/4*4+(y-36)/38;if(id<fileCount)mpPlay(id);}
  return;
 }
 if(panel==VERSES){if(k&KEY_ZL)remoteControl("previous","");else if(k&KEY_ZR)remoteControl("next","");else if(k&KEY_A)activate();return;}
 if(panel==ASK_REMOVE){
  if((k&KEY_A)||(tap&&x<157&&y>=100&&y<148))editTrack(4);
  else panel=BASIC;
  return;
 }
 int count=panel==CONFIG?5:8,step=panel==CONFIG?1:2;
 if(k&KEY_UP)focus=(focus+count-step)%count;
 else if(k&KEY_DOWN)focus=(focus+step)%count;
 else if(k&KEY_LEFT)focus=(focus+count-1)%count;
 else if(k&KEY_RIGHT)focus=(focus+1)%count;
 else if(tap&&panel==CONFIG&&y>=8&&y<208)focus=(y-8)/40;
 else if(tap&&panel==TOOLS&&y>=9&&y<205)focus=2*((y-9)/49)+(x>=160);
 else if(!(k&KEY_A))return;
 if(panel==CONFIG){if(focus==4){waitUI("Controllo versione...");checkRelease(message);}else toggleOption(focus);return;}
 int id=focus;focus=0;
 if(id==0){panel=BASIC;loadView(QUEUE,0);}
 else if(id<=3)editTrack(id);
 else if(id==4){
  panel=BASIC;
  if(loadView(NOW,0)&&itemCount){panel=VERSES;linkedId[0]=0;lineCount=0;syncedText();}
 }else if(id==5){panel=LOCAL;scanMusic();}
 else if(id==6)panel=CONFIG;
 else {panel=BASIC;demo=true;tab=group=0;}
}
