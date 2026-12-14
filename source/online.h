#define LOGIN "sdmc:/3ds/NewSpotify3DS/session.bin"
enum { HOME, FIND, NOW, PROFILE, TRACKS };
typedef struct {char id[23],title[49],artist[48];u8 play,art,qr,pad[5],pixels[112*112*3],modules[41*41];} Card;
_Static_assert(sizeof(Card)==128+112*112*3+41*41,"wire size");
static Card cards[3];
static char token[44],term[64],playlist[23],message[64],heading[49];
static bool unlocked,more,confirmLogout,showLink,volatileLogin;
static int view,indexOnPage,itemCount,offsetPage,homePage;
static const char *sections[]={"Playlist","Cerca","Connect","Profilo","Brani"};
static const char *verbs[]={"home","search","now","me","list"};
static void box(u8 *p,int x,int y,int w,int h,const char *s,bool active){
 rect(p,x,y,w,h,active?GREEN:0x203031);
 label(p,x+8,y+(h-18)/2,s,active?INK:WHITE,0,x+w-2);
}
static void flushUI(void){gfxFlushBuffers();gfxSwapBuffers();}
static void waitUI(const char *s){
 u8 *b=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
 rect(b,0,0,320,240,INK);rect(b,18,98,5,39,GREEN);
 label(b,35,107,s,WHITE,1,315);
 flushUI();gspWaitForVBlank();
}
static void forget(void){
 remove(LOGIN);memset(token,0,sizeof token);memset(cards,0,sizeof cards);
 memset(term,0,sizeof term);memset(playlist,0,sizeof playlist);
 memset(heading,0,sizeof heading);memset(reply,0,sizeof reply);
 unlocked=demo=showLink=confirmLogout=volatileLogin=more=false;
 view=indexOnPage=itemCount=offsetPage=homePage=0;
 disconnectPair();
}
static bool validKey(const char *k){
 return strlen(k)==43&&strspn(k,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-")==43;
}
static bool callApi(const char *cmd,const char *arg,int offsetValue){
 char body[180];
 snprintf(body,sizeof body,"%s\n%s\n%s\n%d",token,cmd,arg,offsetValue);
 long code=postPair(BASE "api",body);
 memset(body,0,sizeof body);
 if(code==200){message[0]=0;return true;}
 if(code==401){forget();strcpy(statusLine,"Sessione scaduta. Premi A");return false;}
 snprintf(message,sizeof message,"%s",code==403?"Accesso negato / verifica Premium":code==404?"Avvia Spotify sul telefono":code==429?"Limite Spotify, attendi e riprova":code==400?"Richiesta non disponibile":!code?statusLine:"Errore Spotify. Riprova");
 if(!unlocked)snprintf(statusLine,sizeof statusLine,"%.33s / A riprova",message);
 return false;
}
static bool loadView(int v,int off){
 if(off<0)return false;
 waitUI("Caricamento Spotify...");
 if(!callApi(verbs[v],v==FIND?term:v==TRACKS?playlist:"",off))return false;
 unsigned n=(unsigned char)reply[2];
 if(received<4||memcmp(reply,"S5",2)||n>3||received!=4+n*sizeof(Card)){
  strcpy(message,"Risposta non valida");return false;
 }
 memset(cards,0,sizeof cards);
 memcpy(cards,reply+4,n*sizeof(Card));
 for(unsigned i=0;i<n;i++){cards[i].id[22]=cards[i].title[48]=cards[i].artist[47]=0;}
 more=reply[3]!=0;itemCount=n;indexOnPage=0;offsetPage=off;
 if(v==HOME)homePage=off;
 view=v;unlocked=true;confirmLogout=showLink=false;
 memset(reply,0,sizeof reply);
 return true;
}
static void loginStep(bool fresh){
 if(!fresh&&token[0]){loadView(HOME,0);return;}
 if(fresh&&token[0]){waitUI("Disconnessione...");callApi("logout","",0);forget();}
 waitUI("Collegamento...");
 if(fresh||!ticket[0]){startPair();return;}
 long code=postPair(BASE "check",ticket);
 if(code==202){snprintf(statusLine,sizeof statusLine,"In attesa / %.8s",ticket);return;}
 if(!code||code==429)return;
 disconnectPair();
 if(code!=200||received!=46||memcmp(reply,"V3:",3)||!validKey(reply+3)){
  strcpy(statusLine,"Accesso scaduto. Premi A");return;
 }
 memcpy(token,reply+3,44);memset(reply,0,sizeof reply);
 FILE *f=fopen(LOGIN,"wb");volatileLogin=true;
 if(f){size_t n=fwrite(token,1,43,f);volatileLogin=fclose(f)!=0||n!=43;}
 loadView(HOME,0);
}
static void onlineInit(void){
 FILE *f=fopen(LOGIN,"rb");
 if(f){if(fread(token,1,43,f)!=43||!validKey(token))forget();fclose(f);}
 loginStep(false);
}
static void section(int v){
 confirmLogout=showLink=false;message[0]=0;
 if(v==FIND&&!term[0]){
  view=FIND;itemCount=indexOnPage=offsetPage=0;more=false;return;
 }
 loadView(v,0);
}
static void findOnline(void){
 static SwkbdState kb;
 char input[64]={0};
 swkbdInit(&kb,SWKBD_TYPE_NORMAL,2,48);
 swkbdSetHintText(&kb,"Cerca un brano su Spotify");
 if(swkbdInputText(&kb,input,sizeof input)==SWKBD_BUTTON_CONFIRM&&input[0]){
  input[strcspn(input,"\r\n")]=0;
  char old[64];memcpy(old,term,64);memcpy(term,input,64);
  if(!loadView(FIND,0)&&unlocked)memcpy(term,old,64);
 }
}
static void remoteControl(const char *action,const char *id){
 waitUI("Spotify Connect...");
 if(callApi(action,id,0)){
  if(view==NOW)loadView(NOW,0);
  if(!message[0])strcpy(message,"Comando inviato a Spotify");
 }
}
static void activate(void){
 if(view==PROFILE){
  if(!confirmLogout){confirmLogout=true;return;}
  waitUI("Disconnessione...");
  if(callApi("logout","",0)){forget();strcpy(statusLine,"Disconnesso. A per accedere");}
  return;
 }
 if(view==FIND&&!itemCount){findOnline();return;}
 if(view==NOW){remoteControl("play","");return;}
 if(!itemCount)return;
 Card *c=&cards[indexOnPage];
 if(view==HOME&&c->id[0]){
  strcpy(playlist,c->id);strcpy(heading,c->title);loadView(TRACKS,0);
 }else if(c->play)remoteControl("play",c->id);
 else strcpy(message,"Elemento non riproducibile");
}
static void turnPage(int dir){
 if((dir<0&&offsetPage>0)||(dir>0&&more))loadView(view,offsetPage+dir*3);
}
static void onlineInput(u32 k){
 touchPosition p={0};
 if(k&KEY_TOUCH)hidTouchRead(&p);
 int x=p.px,y=p.py;
 if(!unlocked){
  if((k&KEY_X)||((k&KEY_TOUCH)&&y>=190))loginStep(true);
  else if((k&(KEY_A|KEY_Y))||((k&KEY_TOUCH)&&y>=135))loginStep(false);
  return;
 }
 int tabId=view==TRACKS?0:view;
 if(k&KEY_L){section((tabId+3)%4);return;}
 if(k&KEY_R){section((tabId+1)%4);return;}
 if(confirmLogout){
  if((k&KEY_A)||((k&KEY_TOUCH)&&y>=100&&y<149))activate();
  else confirmLogout=false;
  return;
 }
 if(k&KEY_ZL)remoteControl("previous","");
 else if(k&KEY_ZR)remoteControl("next","");
 else if(k&KEY_SELECT){demo=true;tab=group=0;}
 else if(k&KEY_X)showLink=!showLink;
 else if(k&KEY_Y)findOnline();
 else if(k&KEY_B){if(showLink)showLink=false;else loadView(HOME,view==TRACKS?homePage:0);}
 else if(k&KEY_LEFT)turnPage(-1);
 else if(k&KEY_RIGHT)turnPage(1);
 else if((k&(KEY_UP|KEY_DOWN))&&itemCount){indexOnPage=(indexOnPage+(k&KEY_UP?-1:1)+itemCount)%itemCount;showLink=false;}
 else if(k&KEY_A)activate();
 else if(k&KEY_TOUCH){
  if(y<34){if(x/80==FIND)findOnline();else section(x/80);}
  else if(y>=201)remoteControl((const char*[]){"previous","play","pause","next"}[x/80],"");
  else if(y>=161){if(x<90)turnPage(-1);else if(x>=230)turnPage(1);else if(view==TRACKS)loadView(HOME,homePage);else if(view==FIND)findOnline();else section(view);}
  else if(view==PROFILE){if(y>=100&&y<149)activate();}
  else if(y>=36){
   int i=(y-36)/41;
   if(i<itemCount){indexOnPage=i;showLink=false;if(x>=242)activate();}
   else if(view==FIND)findOnline();
  }
 }
}
static void onlineDraw(void){
 u8 *t=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL),*b=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
 rect(t,0,0,400,240,INK);rect(b,0,0,320,240,INK);
 if(!unlocked){
  if(ticket[0])showPair(t);
  else {label(t,26,86,"NewSpotify 3DS",GREEN,1,385);label(t,26,120,"Accedi per continuare",WHITE,1,385);}
  label(b,16,12,"Accedi a Spotify",GREEN,1,305);
  label(b,16,49,statusLine,WHITE,0,316);
  label(b,16,82,"1   Scansiona il QR e inserisci il codice",GRAY,0,315);
  label(b,16,105,"2   Autorizza sul telefono, poi premi Y",GRAY,0,315);
  box(b,14,140,292,43,ticket[0]?"Y   Ho autorizzato":"A   Connetti",true);
  box(b,14,192,292,33,"X   Nuovo codice        START   Esci",false);
  flushUI();return;
 }
 Card *c=&cards[indexOnPage];
 label(t,19,12,"Spotify",GREEN,1,132);
 label(t,264,14,"NewSpotify  0.5.0",GRAY,0,398);
 if(showLink&&itemCount&&c->qr){
  rect(t,104,35,192,192,WHITE);
  for(int j=0;j<41;j++)for(int i=0;i<41;i++)if(c->modules[j*41+i])rect(t,118+i*4,49+j*4,4,4,0);
 }else{
  rect(t,18,54,112,112,0x1b3831);
  if(itemCount&&c->art){
   for(int y=0;y<112;y++)for(int x=0;x<112;x++){
    u8 *src=c->pixels+(y*112+x)*3;
    rect(t,x+18,y+54,1,1,(src[0]<<16)|(src[1]<<8)|src[2]);
   }
  }else label(t,34,100,"Spotify",GREEN,1,125);
  label(t,148,55,view==TRACKS?heading:sections[view],GREEN,0,394);
  label(t,148,86,itemCount?c->title:view==NOW?"Nessun player attivo":view==FIND?"Y   Cerca un brano":"Nessun risultato",WHITE,1,394);
  if(itemCount)label(t,148,116,c->artist,GRAY,0,394);
  label(t,148,151,"X   QR per aprire su Spotify",GRAY,0,394);
  label(t,18,185,*message?message:volatileLogin?"Sessione non salvata sulla SD":"L/R  Menu     ZL/ZR  Brano     SELECT  Demo",GREEN,0,397);
  label(t,18,210,"Audio sul dispositivo Spotify attivo",GRAY,0,396);
 }
 for(int i=0;i<4;i++)box(b,i*80+2,3,76,29,sections[i],i==(view==TRACKS?0:view));
 if(view==PROFILE){
  label(b,15,53,c->title,WHITE,1,309);
  label(b,15,77,confirmLogout?"Conferma con A. B per annullare":volatileLogin?"Accesso temporaneo":"Accesso salvato sulla SD",GRAY,0,309);
  box(b,12,100,296,45,confirmLogout?"Conferma disconnessione":"Disconnetti",confirmLogout);
 }else{
  if(!itemCount)label(b,13,71,view==FIND?"Y   Cerca titolo o artista":view==NOW?"Apri Spotify su telefono o PC":"Pagina vuota",GRAY,0,310);
  for(int i=0;i<itemCount;i++){
   int y=36+i*41;
   rect(b,6,y,308,38,i==indexOnPage?0x194638:0x1b2628);
   label(b,13,y+1,cards[i].title,WHITE,0,238);
   label(b,13,y+18,cards[i].artist,GRAY,0,238);
   box(b,242,y+3,68,32,view==HOME?"Apri":"Play",i==indexOnPage);
  }
 }
 box(b,6,163,78,32,offsetPage?"< Prec.":"-",false);
 char middle[32];snprintf(middle,sizeof middle,"%s  %d",view==TRACKS?"Indietro":view==FIND?"Cerca":"Aggiorna",offsetPage/3+1);
 box(b,91,163,137,32,middle,false);
 box(b,235,163,79,32,more?"Succ. >":"-",false);
 for(int i=0;i<4;i++)box(b,2+80*i,202,76,34,(const char*[]){"|< Prec.","Play","Pausa","Succ. >|"}[i],false);
 flushUI();
}
