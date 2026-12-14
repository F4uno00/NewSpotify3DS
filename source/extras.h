#pragma once
#include "mp3.h"
enum { BASIC, TOOLS, CONFIG, LOCAL, VERSES, ASK_REMOVE, EQ, MANAGE, CHOOSE, DROP, UPDATE_CIA, ADD_TRACK, PLAN, NEWS, MORE_OPTIONS, ARRANGE, VOICE, MIXMENU, TIMER_EDIT, LIBRARY_PANEL, SOUND_PANEL };
static int panel,focus,category,colorPart;
static const int categoryItems[3][4]={{0,8,9,10},{1,3,4,5},{2,6,7,11}};
static const char *categories[]={"Aspetto","Generale","Versione"};
static const char *colors[]={"Accento","Sfondo","Testo","Secondario"};
static u32 *colorTarget(void){return (u32*[]){accents+4,inks+4,&customText,&customMuted}[colorPart];}
static bool fromMusic,visual=true;
static char selectedSong[23];
static const char *actions[]={"Coda Spotify","Aggiungi in coda","Salva nei preferiti","Togli dai preferiti","Testi Connect","MP3 dalla SD","Impostazioni","Demo locale","Playlist","Equalizzatore","Prepara brano","Coda locale"};
static const char *manage[]={"Crea privata","Rinomina","Aggiungi brano","Rimuovi brano","Fissa / togli","Fissate","In ordine","Casuale"};
static const char *settings[]={"Sfondo","Testi MP3","Avvisi","Sync Connect","English","Eco","Verifica","Installa CIA","Tema","Animazioni","Notte","Novita"};
static bool welcomeChecked;
static int timerIndex;
static const int minutes[]={0,15,30,45,60,90};
static unsigned long long deadline;
static bool timerMP3,heldAwake;
static bool editLocal,karaoke;
static int editMinutes;
static void changeTimer(bool local){
 editLocal=local;
 unsigned long long now=osGetTime();
 editMinutes=deadline>now&&timerMP3==local?(int)((deadline-now+59999)/60000):30;
 if(editMinutes<1||editMinutes>240)editMinutes=30;
 panel=TIMER_EDIT;
}
static void toggleMusic(void);
static void playDraft(int index);
static void playbackPolicy(void){
 if(deadline&&osGetTime()>=deadline){
  timerIndex=0;deadline=0;
  if(timerMP3){if(mpActive&&!mpPaused){mpPaused=true;ndspChnSetPaused(1,true);}}
  else if(hasMusic){if(!musicPaused)toggleMusic();}
  else if(unlocked)remoteControl("pause","");
 }
 bool hold=keepAwake&&((mpActive&&!mpPaused)||(hasMusic&&!musicPaused));
 if(hold!=heldAwake){aptSetSleepAllowed(!hold);heldAwake=hold;}
}
static void timerLabel(char *text){
 unsigned long long now=osGetTime();
 if(!deadline)strcpy(text,"Timer OFF");
 else snprintf(text,40,"Timer %s %u min",timerMP3?"MP3":"Connect",(unsigned)(deadline>now?(deadline-now+59999)/60000:0));
}

#define SEEN "sdmc:/3ds/NewSpotify3DS/seen.bin"
static void openNews(void){
 welcomeChecked=true;
 FILE *f=fopen(SEEN,"rb");
 if(f){char v[6]={0};size_t n=fread(v,1,5,f);fclose(f);if(n==5&&!strcmp(v,"2.0.0"))return;}
 panel=NEWS;
}
static char linkedId[23];
typedef struct {u32 day,ms;} ListenDay;
static ListenDay days[7];
#define STATS "sdmc:/3ds/NewSpotify3DS/listen.bin"
static void countMusic(bool finish){
 static unsigned long long last;
 static u32 pending;
 unsigned long long now=osGetTime();
 if(!last){
  FILE *f=fopen(STATS,"rb");
  if(f){if(fread(days,sizeof days,1,f)!=1)memset(days,0,sizeof days);fclose(f);}
 }
 u32 day=now/86400000;
 ListenDay *d=&days[day%7];
 if(d->day!=day||d->ms>86400000)*d=(ListenDay){day,0};
 if(last&&mpActive&&!mpPaused&&now-last<1500){d->ms+=now-last;pending+=now-last;}
 last=now;
 if(pending&&(finish||pending>=60000||mpPaused||!mpActive)){
  FILE *f=fopen(STATS,"wb");
  if(f){fwrite(days,sizeof days,1,f);fclose(f);}
  pending=0;
 }
}
static void showText(u8 *t,u32 ms){
 int current=currentLine(ms);
 if(!lineCount){label(t,19,123,"Nessun file LRC per questo brano",GRAY,0,390);return;}
 for(int j=-2;j<=2;j++){
  int i=current+j;
  if(i>=0&&i<lineCount){
   char line[112],word[112];timedWords(lyrics[i].words,ms,line,word);
   if(!j&&*word){
    rawLabel(t,15,120,line,WHITE,0,394);
    rawLabel(t,15,139,word,GREEN,1,394);continue;
   }
   if(!j&&strlen(line)>39){
    size_t cut=39;
    while(cut>20&&line[cut]!=' ')cut--;
    if(cut==20)cut=39;
    while(cut&&((unsigned char)line[cut]&192)==128)cut--;
    char half[41];memcpy(half,line,cut);half[cut]=0;
    rawLabel(t,15,110,half,GREEN,1,394);
    rawLabel(t,15,130,line+cut,GREEN,1,394);
   }else rawLabel(t,15,120+j*37,line,j?GRAY:GREEN,!j,394);
  }
 }
}
static void karaokeScreen(u8 *t,u32 ms){
 rect(t,0,0,400,240,INK);
 int current=currentLine(ms);
 if(!lineCount){label(t,19,110,"Nessun file LRC per questo brano",GRAY,0,390);return;}
 for(int j=-2;j<=2;j++){
  int i=current+j;if(i<0||i>=lineCount)continue;
  char line[112],word[112];timedWords(lyrics[i].words,ms,line,word);
  if(j){rawLabel(t,15,j<0?79+j*32:143+j*32,line,GRAY,0,392);continue;}
  rect(t,5,77,390,87,0x16352d);
  rect(t,5,77,4,87,GREEN);
  rawLabel(t,16,86,line,*word?WHITE:GREEN,strlen(line)<30,390);
  if(*word)rawLabel(t,16,124,word,GREEN,1,390);
  else if(strlen(line)>=30){
   int cut=30;while(cut&&((unsigned char)line[cut]&192)==128)cut--;
   char first[32];memcpy(first,line,cut);first[cut]=0;
   rect(t,14,80,378,78,0x16352d);
   rawLabel(t,16,86,first,GREEN,0,390);rawLabel(t,16,122,line+cut,GREEN,0,390);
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
 label(t,18,11,offline?"Offline   SELECT Mix   X EQ":"MP3   SELECT Mix   X EQ",GREEN,0,292);
 label(t,18,47,mpActive?files[currentFile]:fileCount?files[cursor]:"/music/",WHITE,1,387);
 if(mpActive&&visual){
  for(int j=0;j<32;j++){
   int h=2+levels[j]*84/128;
   rect(t,12+12*j,131-h/2,8,h,mpPaused?GRAY:GREEN);
   rect(t,12+12*j,127-h/2,8,2,WHITE);
  }
  if(mpPaused)label(t,150,184,"In pausa",WHITE,0,295);
 }else if(mpActive&&lineCount&&options[1])showText(t,mpTime);
 else if(mpActive&&artReady){
  for(int y=0;y<112;y++)for(int x=0;x<112;x++){
   u8 *q=localArt+3*(y*112+x);
   rect(t,144+x,78+y,1,1,(q[0]<<16)|(q[1]<<8)|q[2]);
  }
 }
 else label(t,18,112,*mpStatus?mpStatus:mpPaused?"In pausa":mpActive?"Riproduzione locale":"A   Riproduci",GRAY,1,392);
 if(mpActive&&mpLength){
  u32 progressPx=mpTime<mpLength?(unsigned long long)mpTime*360/mpLength:360;
  progressBar(t,20,205,360,progressPx);
 }
 snprintf(str,sizeof str,"%s   /   %s",stamp,mpLength?length:"--:--");
 label(t,17,213,str,GREEN,0,160);
 char timer[40];timerLabel(timer);
 label(t,170,213,"Y",GREEN,0,190);label(t,192,213,timer,GRAY,0,395);
 snprintf(str,sizeof str,tr("Musica    %d / %d"),fileCount?cursor+1:0,fileCount);
 label(b,13,7,str,WHITE,1,227);label(b,235,10,"B   Esci",GRAY,0,317);
 int base=(cursor/4)*4;
 for(int k=0;k<4&&base+k<fileCount;k++){
  box(b,7,36+k*38,306,35,files[base+k],cursor==base+k);
  if(mpActive&&base+k==currentFile)rect(b,2,43+k*38,3,21,GREEN);
 }
 box(b,6,195,81,39,"ZL  Prec.",false);
 box(b,93,195,133,39,mpActive&&!mpPaused?"A   Pausa":"A   Play",true);
 box(b,232,195,82,39,"ZR  Succ.",false);
}
static const int libraryViews[]={SAVED_ARTISTS,ALBUMS,PLAYLISTS,LIKED,PINS,HISTORY};
static void studioDraw(u8 *t,u8 *b){
 if(panel==LIBRARY_PANEL){
  label(t,14,12,"NewSpotify  /  Libreria",GREEN,1,297);
  label(t,14,50,english?"Local MP3 listening":"Ascolto MP3 sulla SD",WHITE,1,390);
  u32 today=osGetTime()/86400000,week=0,peak=60000,values[7]={0};
  for(int j=0;j<7;j++){
   ListenDay d=days[(today-6+j)%7];
   if(d.day!=today-6+j||d.ms>86400000)continue;
   values[j]=d.ms;week+=d.ms;if(d.ms>peak)peak=d.ms;
  }
  for(int j=0;j<7;j++){
   int h=2+values[j]*78ULL/peak;
   int x=18+j*53;
   rect(t,x,165-h,38,h,j==6?GREEN:0x427b79);
   char tag[12];snprintf(tag,sizeof tag,"%u",(unsigned)(values[j]/60000));
   rawLabel(t,x,168,tag,j==6?GREEN:WHITE,0,x+47);
  }
  char line[68];snprintf(line,sizeof line,english?"7 days   %u min    Today   %u min":"7 giorni   %u min    Oggi   %u min",(unsigned)(week/60000),(unsigned)(values[6]/60000));
  rawLabel(t,16,207,line,GREEN,0,395);
  for(int j=0;j<6;j++){
   int x=5+(j%2)*157,y=7+j/2*61;
   box(b,x,y,152,55,sections[libraryViews[j]],j==focus);
   rect(b,x+3,y+10,3,35,j==focus?INK:GREEN);
  }
  label(b,10,193,english?"Artists from 50 saved albums":"Artisti da 50 album salvati",GRAY,0,310);
 }else{
  label(t,14,10,"NewSpotify  /  Audio",GREEN,1,296);
  char title[48];snprintf(title,sizeof title,"Stereo   %d kHz   /   %s",selectedRate()/1000,toneNames[outputTone]);
  rawLabel(t,14,65,title,WHITE,1,390);
  label(t,14,111,english?"Rate changes on next stream":"Frequenza dal prossimo avvio audio",GRAY,0,395);
  label(t,14,144,english?"Eco+ uses 16 kHz":"Eco+ usa 16 kHz",GREEN,0,390);
  label(t,14,179,english?"LRC download sends track ID":"Download LRC invia ID brano",GRAY,0,390);
  char row[56];
  for(int j=0;j<4;j++){
   const char *names[]={"Stream","EQ 3DS",english?"Power":"Energia",tr("Audio chiuso")};
   const char *values[]={((const char*[]){"16 kHz","24 kHz","32 kHz"})[quality],toneNames[outputTone],((const char*[]){"Normal","Eco","Eco+"})[ecoMode],keepAwake?"ON":"OFF"};
   snprintf(row,sizeof row,"%s    /    %s",names[j],values[j]);
   box(b,6,8+48*j,308,43,row,j==focus);
  }
 }
 label(b,10,215,"B   Indietro",GRAY,0,310);
}
static void refreshTone(void);
static void extraDraw(void){
 u8 *t=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL),*b=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
 backdrop(t,itemCount&&cards[indexOnPage].art?cards[indexOnPage].pixels:NULL);
 rect(b,0,0,320,240,INK);statusBar(t);
 if(panel==LIBRARY_PANEL||panel==SOUND_PANEL){studioDraw(t,b);flushUI();return;}
 if(panel==LOCAL){musicDraw(t,b);if(karaoke)karaokeScreen(t,mpTime);flushUI();return;}
 label(t,16,11,"NewSpotify 3DS   /   2.0.0",GREEN,1,290);
 label(t,16,46,itemCount?cards[indexOnPage].title:"Spotify",WHITE,1,392);
 if(panel==TIMER_EDIT){
  char timeText[40];snprintf(timeText,sizeof timeText,"%s   /   %d min",editLocal?"MP3":"Connect",editMinutes);
  label(t,16,96,timeText,GREEN,1,390);
  label(t,16,143,english?"Pause playback":"Pausa riproduzione",WHITE,0,390);
  timerLabel(timeText);label(t,16,182,timeText,GRAY,0,390);
  box(b,6,9,150,46,"-1 min",false);box(b,163,9,150,46,"+1 min",false);
  box(b,6,60,150,46,"-10 min",false);box(b,163,60,150,46,"+10 min",false);
  box(b,6,113,308,46,"A   OK",true);box(b,6,165,150,42,"X   OFF",false);
  box(b,163,165,150,42,"B   Back",false);
  label(b,14,213,"L / R   Preset",GRAY,0,308);
 }else if(panel==VOICE){
  label(t,16,92,english?"English / Vosk":"Italiano / Vosk",GREEN,1,390);
  label(t,16,135,"Audio su Hostinger solo dopo conferma",WHITE,0,390);
  label(b,14,20,listening?"Parla ora":"Ricerca vocale",GREEN,1,310);
  label(b,14,58,"Massimo 5 secondi",GRAY,0,310);
  if(recording&&!listening){
   int peak=voicePeak(voiceSize);
   label(t,16,176,peak<64?(english?"Too quiet":"Volume troppo basso"):"X   Retry",GREEN,0,390);
   progressBar(b,14,98,290,peak*290/32768);
  }
  if(listening)progressBar(b,14,98,290,(int)((osGetTime()-recordStart)*290/5000)%291);
  box(b,8,121,304,47,listening?"A   Stop":recording?"A   Invia a Hostinger":"A   Registra",true);
  box(b,8,175,304,45,"B   Annulla",false);
 }else if(panel==MIXMENU){
  label(t,16,93,fileCount?files[cursor]:"/music/",WHITE,1,380);
  label(t,16,127,mpStatus,GREEN,0,388);
  label(t,16,163,*resumeName?resumeName:"-",GRAY,0,390);
  char names[6][48],stamp[16];clockText(stamp,resumeMs);
  snprintf(names[0],48,"%s",localList?(const char*[]){"","Mix 1","Mix 2","Mix 3"}[localList]:tr("Tutti"));
  snprintf(names[1],48,"Mix %d  +/-",editList);
  snprintf(names[2],48,"%s %s",tr("Casuale"),localShuffle?"ON":"OFF");
  snprintf(names[3],48,"%s",tr((const char*[]){"Ripeti   OFF","Ripeti   brano","Ripeti   tutto"}[localRepeat]));
  snprintf(names[4],48,"%s %s",tr("Riprendi"),stamp);
  snprintf(names[5],48,"%s",tr("Indietro"));
  for(int j=0;j<6;j++)box(b,6+156*(j%2),10+55*(j/2),151,49,names[j],j==focus);
  u32 day=osGetTime()/86400000,week=0;
  for(int j=0;j<7;j++)if(day-days[j].day<7&&days[j].ms<=86400000)week+=days[j].ms;
  char stats[64];snprintf(stats,sizeof stats,english?"Today %lu min   7d %lu min":"Oggi %lu min   7g %lu min",(unsigned long)days[day%7].ms/60000,(unsigned long)week/60000);
  label(b,10,180,stats,GREEN,0,312);
  label(b,10,209,offline?"L/R   Mix":"L/R Mix   X Cover (hash online)",GRAY,0,316);
 }else if(panel==ARRANGE){
  label(t,16,104,"Home   /   Ordine",GREEN,1,389);
  label(t,16,138,"Sinistra e destra per spostare",GRAY,0,390);
  label(t,16,168,"X   Ripristina",GRAY,0,390);
  for(int j=0;j<6;j++)box(b,8,6+j*33,304,30,shelfNames[order[j]],j==focus);
  label(b,12,212,"B   Indietro",GRAY,0,308);
 }else if(panel==NEWS){
  label(t,16,92,"Novita   /   2.0.0",GREEN,1,390);
  label(t,16,130,"Y   Libreria    X   Audio",WHITE,1,390);
  label(t,16,164,"Apri con SELECT",GRAY,0,390);
  label(b,14,18,"Audio 3DS",WHITE,1,310);
  label(b,14,57,"Album, artisti e playlist",WHITE,0,310);
  label(b,14,94,"Streaming 16 / 24 / 32 kHz",GREEN,0,310);
  label(b,14,131,"EQ   /   Testi   /   Eco+",WHITE,0,310);
  box(b,10,181,300,46,"A   Continua",true);
 }else if(panel==MORE_OPTIONS){
  rect(t,16,43,366,46,inks[4]);
  rect(t,22,49,34,34,accents[4]);
  rawLabel(t,69,46,"NewSpotify 3DS",customText,0,358);
  rawLabel(t,69,66,"MP3    /    Spotify Connect",customMuted,0,358);
  char colorInfo[60];snprintf(colorInfo,sizeof colorInfo,"Y  %s     X  Reset",tr(colors[colorPart]));
  label(t,16,100,colorInfo,GREEN,1,380);
  label(t,16,135,"Audio chiuso: consuma batteria",WHITE,0,390);
  label(t,16,160,"LRC: invia hash a Hostinger",GRAY,0,390);
  char timer[40];timerLabel(timer);
  label(t,16,190,timer,GREEN,0,390);
  const char *names[]={"Audio chiuso","LRC online","Notifiche",timer};
  for(int j=0;j<4;j++){
   char str[60];snprintf(str,sizeof str,"%s%s",tr(names[j]),j==3?"":(j==0?keepAwake:j==1?fetchLrc:notifications)?" ON":" OFF");
   box(b,5+157*(j%2),6+36*(j/2),152,32,str,focus==j);
  }
  for(int j=0;j<3;j++){
   int v=(*colorTarget()>>(16-8*j))&255;
   char num[14];snprintf(num,sizeof num,"%c %d","RGB"[j],v);
   label(b,9,86+39*j,num,focus==j+4?GREEN:WHITE,0,68);
   progressBar(b,72,93+39*j,230,230*v/255);
  }
  rect(b,8,194,304,10,*colorTarget());
  label(b,10,212,"B   Indietro",GRAY,0,305);
 }else if(panel==PLAN){
  label(t,16,92,"Coda locale",GREEN,1,385);
  if(drafts)rawLabel(t,16,119,draft[focus].title,WHITE,1,388);
  label(t,16,150,"L/R sposta    X elimina    B esci",GRAY,0,390);
  label(t,16,182,*message?message:"Y Shuffle    ZR + Spotify",GREEN,0,390);
  if(!drafts)label(b,12,65,"SELECT > Prepara brano",GRAY,1,310);
  for(int j=0;j<4&&focus/4*4+j<drafts;j++){
   int pos=focus/4*4+j;
   box(b,6,6+j*39,308,35,draft[pos].title,pos==focus);
  }
  box(b,6,169,308,47,"A   Riproduci su 3DS",drafts>0);
 }else if(panel==VERSES){
  if(karaoke)karaokeScreen(t,progress());else showText(t,progress());
  label(b,14,151,"L   Karaoke",GREEN,0,310);
  label(b,14,16,"Testo sincronizzato",GREEN,1,310);
  label(b,14,55,"File LRC sulla scheda SD",WHITE,0,310);
  label(b,14,83,"/3ds/NewSpotify3DS/lyrics/",GRAY,0,310);
  label(b,14,104,linkedId,WHITE,0,310);
  label(b,14,126,"Usa questo ID seguito da .lrc",GRAY,0,310);
  box(b,10,180,300,44,"B   Torna a Connect",true);
 }else if(panel==ASK_REMOVE||panel==DROP||panel==UPDATE_CIA||panel==ADD_TRACK){
  label(b,12,39,panel==DROP?"Rimuovere tutte le copie?":panel==UPDATE_CIA?versionNote:panel==ADD_TRACK?"Aggiungere alla playlist?":"Rimuovere dai preferiti?",WHITE,1,311);
  label(b,12,68,panel==DROP?heading:panel==UPDATE_CIA?"Non spegnere durante la scrittura":itemCount?cards[indexOnPage].title:"",GRAY,0,311);
  box(b,10,100,145,48,"A   OK",true);box(b,161,100,149,48,"B   Annulla",false);
 }else if(panel==EQ){
  label(t,16,112,(const char*[]){"Flat","Bass Boost","Rock","Pop","Jazz","Custom"}[currentPreset()],GREEN,1,380);
  label(t,16,148,"L / R   Preset",WHITE,0,380);
  for(int i=0;i<5;i++){
   char line[48];snprintf(line,sizeof line,"%s     %+d dB",tr((const char*[]){"<100 Hz","100-400 Hz","400-1600 Hz","1.6-6.4 kHz",">6.4 kHz"}[i]),3*(bands[bandOrder[i]]-2));
   box(b,6,5+i*32,46,30,"-",false);box(b,56,5+i*32,208,30,line,i==focus);box(b,268,5+i*32,46,30,"+",false);
  }
  box(b,6,170,148,36,"A   Reset",false);box(b,160,170,154,36,"R   Preset",true);
 }else if(panel==CHOOSE){
  label(t,16,110,"Scegli playlist",GREEN,1,390);
  label(b,12,12,"L / R    Pagine",GRAY,0,310);
  for(int i=0;i<itemCount;i++)box(b,6,40+i*52,308,48,cards[i].title,i==indexOnPage);
  if(!itemCount)label(b,12,60,"Pagina vuota",GRAY,0,310);
 }else{
  bool cfg=panel==CONFIG,edit=panel==MANAGE;
  label(t,16,108,cfg?versionNote:edit?"Playlist":"Scegli un'azione",WHITE,1,390);
  label(t,16,143,cfg?"Y   Categoria":edit?"Solo playlist personali":"SELECT   Chiudi menu",GRAY,0,391);
  label(t,16,188,message,GREEN,0,390);
  if(cfg)for(int j=0;j<3;j++)box(b,4+j*105,6,102,36,categories[j],category==j);
  int pitch=cfg?64:panel==MANAGE?39:33;
  for(int j=0;j<(cfg?4:edit?8:12);j++){
   int i=cfg?categoryItems[category][j]:j;
   char str[48];snprintf(str,sizeof str,"%s%s",tr(cfg?settings[i]:edit?manage[i]:actions[i]),cfg&&i<6?(options[i]?" ON":" OFF"):"");
   if(cfg&&i==8)snprintf(str,sizeof str,"%s %s",tr("Tema"),(const char*[]){"Mint","Ocean","Iris","Amber","RGB"}[theme]);
   if(cfg&&i==10)snprintf(str,sizeof str,"%s %s",tr("Notte"),autoNight?"AUTO":"OFF");
   if(cfg&&i==9)snprintf(str,sizeof str,"%s %s",tr("Animazioni"),motion?"ON":"OFF");
   box(b,5+(j%2)*157,(cfg?54:9)+(j/2)*pitch,152,pitch-4,str,j==focus);
  }
 }
 if(panel==TOOLS||panel==EQ||panel==CHOOSE||panel==CONFIG||panel==MANAGE)label(b,14,214,panel==CONFIG?"B   Esci       L   Home       R   Extra":panel==TOOLS?"Y   Libreria         X   Audio":"B   Indietro",GRAY,0,305);
 flushUI();
}
static void editTrack(int id){
 Card *c=&cards[indexOnPage];
 panel=BASIC;
 if(!itemCount||!c->id[0]||view==PROFILE||collection(view)||view==DEVICES||(!c->play&&id==1)){strcpy(message,"Seleziona prima un brano Spotify");return;}
 if(id==3){panel=ASK_REMOVE;return;}
 waitUI("Spotify...");
 if(callApi(id==1?"enqueue":id==2?"save":"unsave",c->id,0)){
  if(view==LIKED&&id==4)loadView(LIKED,itemCount==1&&offsetPage?offsetPage-3:offsetPage);
  strcpy(message,id==1?"Aggiunto in coda":id==2?"Salvato nei preferiti":"Rimosso dai preferiti");
 }
}
static void playlistAction(int action){
 Card *c=&cards[indexOnPage];
 panel=BASIC;
 char arg[96];
 if(action<2){
  const char *id=view==TRACKS?playlist:(view==PLAYLISTS||view==MIXES)&&itemCount?c->id:"";
  if(action&&!*id){strcpy(message,"Seleziona una playlist");return;}
  static SwkbdState kb;
  char name[61]={0};
  swkbdInit(&kb,SWKBD_TYPE_NORMAL,2,60);
  swkbdSetHintText(&kb,tr("Nome playlist"));
  if(swkbdInputText(&kb,name,sizeof name)!=SWKBD_BUTTON_CONFIRM||!*name)return;
  snprintf(arg,sizeof arg,"%s%s%s",id,action?":":"",name);
  waitUI("Spotify...");
  if(callApi(action?"rename":"create",arg,0))loadView(PLAYLISTS,0);
 }else if(action==4||action==5){
  snprintf(arg,sizeof arg,"%s:%s",action==4?playlist:c->id,selectedSong);
  waitUI("Spotify...");
  if(callApi(action==4?"drop":"append",arg,0)){
   if(action==4)loadView(TRACKS,0);
   else strcpy(message,"Aggiunto alla playlist");
  }
 }else if(!itemCount||!*c->id||collection(view)||view==PROFILE||view==DEVICES||(action==3&&view!=TRACKS)){
  strcpy(message,action==3?"Apri il brano nella playlist":"Seleziona prima un brano Spotify");
 }else{
  strcpy(selectedSong,c->id);
  if(action==3)panel=DROP;
  else if(loadView(PLAYLISTS,0))panel=CHOOSE;
 }
}
static void extraInput(u32 k){
 touchPosition p={0};if(k&KEY_TOUCH)hidTouchRead(&p);
 int x=p.px,y=p.py;bool tap=k&KEY_TOUCH;
 if(panel==TOOLS&&((k&(KEY_X|KEY_Y))||(tap&&y>=209))){
  panel=(k&KEY_Y)||(tap&&x<160)?LIBRARY_PANEL:SOUND_PANEL;focus=0;return;
 }
 if(panel==LIBRARY_PANEL||panel==SOUND_PANEL){
  if((k&(KEY_SELECT|KEY_B))||(tap&&y>=205)){panel=BASIC;focus=0;return;}
  bool library=panel==LIBRARY_PANEL;
  int n=library?6:4,step=library?2:1;
  if(k&KEY_UP){focus=(focus+n-step)%n;return;}
  if(k&KEY_DOWN){focus=(focus+step)%n;return;}
  if(library&&(k&(KEY_LEFT|KEY_RIGHT))){focus^=1;return;}
  if(tap){
   if(y<8||y>=(library?190:200))return;
   focus=library?2*((y-7)/61)+(x>=160):(y-8)/48;
  }else if(!(k&KEY_A)&&(library||!(k&(KEY_LEFT|KEY_RIGHT))))return;
  if(library){
   int v=libraryViews[focus];panel=BASIC;focus=0;
   section(v);return;
  }
  int dir=k&KEY_LEFT?-1:1;
  if(focus==0)quality=(quality+dir+3)%3;
  else if(focus==1){outputTone=(outputTone+dir+4)%4;refreshTone();}
  else if(focus==2){ecoMode=(ecoMode+dir+3)%3;options[5]=ecoMode!=0;}
  else keepAwake=!keepAwake;
  writeOptions();return;
 }
 if(panel==TIMER_EDIT){
  if(tap){
   if(y<55)k=x<160?KEY_LEFT:KEY_RIGHT;
   else if(y>=60&&y<106)k=x<160?KEY_DOWN:KEY_UP;
   else if(y>=113&&y<159)k=KEY_A;
   else if(y>=165&&y<207)k=x<160?KEY_X:KEY_B;
  }
  if(k&(KEY_B|KEY_A|KEY_X)){
   if(k&(KEY_A|KEY_X)){
    timerMP3=editLocal;timerIndex=0;
    deadline=k&KEY_X?0:osGetTime()+editMinutes*60000ULL;
   }
   panel=editLocal?LOCAL:MORE_OPTIONS;return;
  }
  if(k&KEY_LEFT)--editMinutes;
  if(k&KEY_RIGHT)++editMinutes;
  if(k&KEY_UP)editMinutes+=10;
  if(k&KEY_DOWN)editMinutes-=10;
  if(k&(KEY_L|KEY_R)){
   int j=1;while(j<6&&minutes[j]<editMinutes)j++;
   if(k&KEY_L)j=j<=1?5:j-1;
   else{if(j<6&&minutes[j]==editMinutes)j++;if(j==6)j=1;}
   editMinutes=minutes[j];
  }
  if(editMinutes<1)editMinutes=1;
  if(editMinutes>240)editMinutes=240;
  return;
 }
 if((panel==LOCAL||panel==VERSES)&&(k&KEY_L)){karaoke=!karaoke;return;}
 if(panel==VOICE){
  if((k&KEY_X)&&!listening){eraseVoice();return;}
  if((k&(KEY_B|KEY_SELECT))||(tap&&y>=175)){eraseVoice();panel=BASIC;}
  else if((k&KEY_A)||(tap&&y>=121&&y<168)){
   if(listening)finishMic();
   else if(recording){panel=BASIC;submitVoice();}
   else if(!beginMic()){strcpy(message,"Microfono non disponibile");panel=BASIC;}
  }
  return;
 }
 if(panel==LOCAL&&(k&KEY_SELECT)){panel=MIXMENU;focus=0;mpStatus[0]=0;return;}
 if(panel==MIXMENU){
  if(k&(KEY_B|KEY_SELECT)){panel=LOCAL;focus=0;return;}
  if((k&KEY_X)&&!offline&&fileCount){
   char audioPath[300],artPath[300];snprintf(audioPath,sizeof audioPath,MUSIC "%s",files[cursor]);
   strcpy(artPath,audioPath);strcpy(artPath+strlen(artPath)-3,"rgb");
   localLyrics(audioPath,artPath,true);
   FILE *f=fopen(artPath,"rb");bool ok=false;
   if(f){ok=!fseek(f,0,SEEK_END)&&ftell(f)==sizeof localArt;fclose(f);}
   if(cursor==currentFile)artReady=readArt(artPath);
   strcpy(mpStatus,ok?"Cover SD OK":"Cover N/D");return;
  }
  if(k&KEY_L)editList=editList==1?3:editList-1;
  else if(k&KEY_R)editList=editList%3+1;
  else if(k&KEY_UP)focus=(focus+4)%6;
  else if(k&KEY_DOWN)focus=(focus+2)%6;
  else if(k&(KEY_LEFT|KEY_RIGHT))focus^=1;
  else if(tap&&y>=10&&y<175)focus=2*((y-10)/55)+(x>=160);
  else if(!(k&KEY_A))return;
  if(!tap&&!(k&KEY_A))return;
  if(!focus){checkpoint();mpStop();localList=(localList+1)%4;scanMusic();}
  if(focus==1){toggleMix();if(localList==editList){checkpoint();mpStop();scanMusic();}}
  if(focus==2)localShuffle=!localShuffle;
  if(focus==3)localRepeat=(localRepeat+1)%3;
  if(focus==4){
   if(resumeLocal()){panel=LOCAL;focus=0;}else strcpy(mpStatus,"Brano non nel mix");
  }
  if(focus==5){panel=LOCAL;focus=0;}
  return;
 }
 if(panel==CONFIG&&((k&KEY_Y)||(tap&&y<44))){
  category=tap?(x/105>2?2:x/105):(category+1)%3;focus=0;return;
 }
 if(panel==ARRANGE){
  if((k&(KEY_B|KEY_SELECT))||(tap&&y>=208)){panel=CONFIG;focus=0;return;}
  if(k&KEY_UP)focus=(focus+5)%6;
  else if(k&KEY_DOWN)focus=(focus+1)%6;
  else if(tap&&y>=6&&y<204)focus=(y-6)/33;
  else if(k&KEY_X){for(int i=0;i<6;i++)order[i]=i;writeOptions();}
  else if(k&(KEY_LEFT|KEY_RIGHT)){
   int j=(focus+(k&KEY_LEFT?5:1))%6;
   u8 tmp=order[j];order[j]=order[focus];order[focus]=tmp;focus=j;writeOptions();
  }
  return;
 }
 if(panel==CONFIG&&((k&KEY_L)||(tap&&y>=208&&x>=85&&x<195))){panel=ARRANGE;focus=0;return;}
 if(panel==CONFIG&&((k&KEY_R)||(tap&&y>=208&&x>=195))){panel=MORE_OPTIONS;focus=0;return;}
 if(panel==MORE_OPTIONS){
  if(k&KEY_Y){colorPart=(colorPart+1)%4;return;}
  if(k&KEY_X){theme=0;accents[4]=0x68dfcc;inks[4]=0x101419;customText=0xf6faf8;customMuted=0xacb8b7;writeOptions();return;}
  if((k&(KEY_B|KEY_L|KEY_SELECT))||(tap&&y>=208)){panel=CONFIG;focus=0;return;}
  if(k&KEY_UP){focus=(focus+6)%7;return;}
  if(k&KEY_DOWN){focus=(focus+1)%7;return;}
  if(tap){
   if(y<6||y>=195)return;
   focus=y<78?2*((y-6)/36)+(x>=160):4+(y-78)/39;
  }
  if(focus<4){
   if(!(k&KEY_A)&&!tap)return;
   if(!focus)keepAwake=!keepAwake;
   else if(focus==1)fetchLrc=!fetchLrc;
   else if(focus==2)notifications=!notifications;
   else{changeTimer(false);return;}
  }else{
   int shift=16-(focus-4)*8;
   int v=(*colorTarget()>>shift)&255;
   if(tap)v=(x-72)*255/230;
   else if(k&KEY_RIGHT)v+=8;
   else if(k&KEY_LEFT)v-=8;
   else return;
   if(v<0)v=0;
   if(v>255)v=255;
   *colorTarget()=(*colorTarget()&~(255u<<shift))|((unsigned)v<<shift);theme=4;
  }
  writeOptions();return;
 }
 if(panel==NEWS){
  if((k&(KEY_A|KEY_B))||(tap&&y>=181)){
   FILE *f=fopen(SEEN,"wb");if(f){fwrite("2.0.0",1,5,f);fclose(f);}
   panel=BASIC;focus=0;
  }
  return;
 }
 if((k&(KEY_B|KEY_SELECT))||(tap&&((panel==LOCAL&&y<35&&x>=224)||(panel==VERSES&&y>=180)||((panel==CONFIG||panel==TOOLS||panel==EQ||panel==MANAGE||panel==CHOOSE)&&y>=208)))){
  if(panel==LOCAL){if(timerMP3)timerIndex=deadline=0;checkpoint();mpStop();linkedId[0]=0;}
  if(panel==UPDATE_CIA)discardUpdate();
  karaoke=false;panel=panel==EQ&&fromMusic?LOCAL:panel==CONFIG||panel==MANAGE||panel==EQ?TOOLS:BASIC;focus=0;return;
 }
 if(panel==PLAN){
  if(!drafts)return;
  if(k&KEY_Y){
   for(int i=drafts-1;i>0;i--){int j=rand()%(i+1);Draft tmp=draft[i];draft[i]=draft[j];draft[j]=tmp;}
   focus=0;message[0]=0;return;
  }
  if(k&KEY_UP)focus=(focus+drafts-1)%drafts;
  else if(k&KEY_DOWN)focus=(focus+1)%drafts;
  else if(k&(KEY_L|KEY_R)){
   int j=focus+((k&KEY_L)?-1:1);
   if(j>=0&&j<drafts){Draft tmp=draft[j];draft[j]=draft[focus];draft[focus]=tmp;focus=j;}
  }else if((k&(KEY_X|KEY_A|KEY_ZR))||(tap&&y>=169&&y<216)){
   if(!(k&(KEY_X|KEY_ZR))){playDraft(focus);return;}
   int j=focus;
   if(!(k&KEY_X)){
    waitUI("Spotify...");
    if(!callApi("enqueue",draft[j].id,0))return;
    strcpy(message,"Aggiunto in coda");
   }
   drafts--;memmove(draft+j,draft+j+1,(drafts-j)*sizeof(Draft));
   if(focus>=drafts)focus=drafts?drafts-1:0;
  }else if(tap&&y>=6&&y<162){
   int j=focus/4*4+(y-6)/39;if(j<drafts)focus=j;
  }
  return;
 }
 if(panel==LOCAL){
  if(k&KEY_R){visual=!visual;return;}
  if(k&KEY_Y){changeTimer(true);return;}
  if(k&KEY_X){fromMusic=true;focus=0;panel=EQ;return;}
  if(!fileCount)return;
  if(k&KEY_UP)cursor=(cursor+fileCount-1)%fileCount;
  else if(k&KEY_DOWN)cursor=(cursor+1)%fileCount;
  else if(k&KEY_LEFT)cursor=cursor>=4?cursor-4:0;
  else if(k&KEY_RIGHT)cursor=cursor+4<fileCount?cursor+4:fileCount-1;
  else if((k&KEY_ZL)||(tap&&y>=195&&x<90))mpPlay((mpActive?currentFile:cursor)-1);
  else if((k&KEY_ZR)||(tap&&y>=195&&x>228))mpPlay(localShuffle?randomOther(mpActive?currentFile:cursor):(mpActive?currentFile:cursor)+1);
  else if((k&KEY_A)||(tap&&y>=195))mpToggle();
  else if(tap&&y>=36&&y<188){int id=cursor/4*4+(y-36)/38;if(id<fileCount)mpPlay(id);}
  return;
 }
 if(panel==VERSES){if(k&KEY_ZL)remoteControl("previous","");else if(k&KEY_ZR)remoteControl("next","");else if(k&KEY_A)activate();return;}
 if(panel==ASK_REMOVE||panel==UPDATE_CIA||panel==DROP||panel==ADD_TRACK){
  if(tap&&y>=100&&y<148&&x>=161){discardUpdate();panel=BASIC;return;}
  if(!(k&KEY_A)&&!(tap&&x<157&&y>=100&&y<148))return;
  if(panel==UPDATE_CIA){installUpdate();panel=CONFIG;focus=0;}
  else if(panel==ASK_REMOVE)editTrack(4);
  else playlistAction(panel==DROP?4:5);
  return;
 }
 if(panel==CHOOSE){
  if(k&KEY_L)turnPage(-1);
  else if(k&KEY_R)turnPage(1);
  else if(itemCount){
   if(k&KEY_UP)indexOnPage=(indexOnPage+itemCount-1)%itemCount;
   else if(k&KEY_DOWN)indexOnPage=(indexOnPage+1)%itemCount;
   else if(k&KEY_A)panel=ADD_TRACK;
   else if(tap&&y>=40&&(y-40)/52<itemCount){indexOnPage=(y-40)/52;panel=ADD_TRACK;}
  }
  return;
 }
 if(panel==EQ){
  if((k&(KEY_L|KEY_R))||(tap&&y>=170&&x>=160)){
   int preset=currentPreset();
   preset=preset==5?0:(preset+(k&KEY_L?4:1))%5;
   memcpy(bands,presets[preset],sizeof bands);resetEQ();writeOptions();return;
  }
  if(k&KEY_UP)focus=(focus+4)%5;
  else if(k&KEY_DOWN)focus=(focus+1)%5;
  else{
   if(tap&&y>=5&&y<165)focus=(y-5)/32;
   if((k&KEY_A)||(tap&&y>=170))memset(bands,2,sizeof bands);
   else if(((k&KEY_LEFT)||(tap&&x<52))&&bands[bandOrder[focus]])bands[bandOrder[focus]]--;
   else if(((k&KEY_RIGHT)||(tap&&x>=268))&&bands[bandOrder[focus]]<4)bands[bandOrder[focus]]++;
   resetEQ();writeOptions();
  }
  return;
 }
 int count=panel==CONFIG?4:panel==MANAGE?8:12,pitch=panel==CONFIG?64:panel==MANAGE?39:33,top=panel==CONFIG?54:9;
 if(k&KEY_UP)focus=(focus+count-2)%count;
 else if(k&KEY_DOWN)focus=(focus+2)%count;
 else if(k&KEY_LEFT)focus=(focus+count-1)%count;
 else if(k&KEY_RIGHT)focus=(focus+1)%count;
 else if(tap&&y>=top&&y<top+pitch*count/2)focus=2*((y-top)/pitch)+(x>=160);
 else if(!(k&KEY_A))return;
 if(!(k&KEY_A)&&!tap)return;
 if(panel==MANAGE){
  panel=BASIC;
  if(focus==4)pinSelected();
  else if(focus==5)openPins();
  else if(focus==6||focus==7){
   const char *id=view==TRACKS?playlist:((view==PLAYLISTS||view==MIXES||view==PINS)&&itemCount)?cards[indexOnPage].id:"";
   if(!*id)strcpy(message,"Seleziona una playlist");
   else remoteControl(focus==6?"ordered":"random",id);
  }else playlistAction(focus);
  return;
 }
 if(panel==CONFIG){
  int item=categoryItems[category][focus];
  if(item==11)panel=NEWS;
  else if(item==10){autoNight=!autoNight;writeOptions();}
  else if(item==8){theme=(theme+1)%5;writeOptions();}
  else if(item==9){motion=!motion;writeOptions();}
  else if(item<6){options[item]^=1;if(item==5)ecoMode=options[5];writeOptions();}
  else{waitUI("Controllo versione...");checkRelease(message);if(item==7&&newer&&prepareUpdate())panel=UPDATE_CIA;}
  return;
 }
 int id=focus;focus=0;
 if(id==0){panel=BASIC;loadView(QUEUE,0);}
 else if(id<=3)editTrack(id);
 else if(id==4){
  panel=BASIC;
  if(hasMusic){expanded=true;showLyrics=true;}
  else if(loadView(NOW,0)&&itemCount){panel=VERSES;linkedId[0]=0;lineCount=0;syncedText();}
 }else if(id==5){panel=LOCAL;scanMusic();}
 else if(id==6)panel=CONFIG;
 else if(id==8)panel=MANAGE;
 else if(id==9){fromMusic=false;panel=EQ;}
 else if(id==10){
  panel=BASIC;Card *c=&cards[indexOnPage];
  if(!itemCount||!c->play||!*c->id||collection(view))strcpy(message,"Seleziona prima un brano Spotify");
  else if(drafts==24)strcpy(message,"Coda piena");
  else{strcpy(draft[drafts].id,c->id);strcpy(draft[drafts++].title,c->title);strcpy(message,"Brano preparato");}
 }else if(id==11){panel=PLAN;message[0]=0;}
 else {panel=BASIC;demo=true;tab=group=0;}
}
