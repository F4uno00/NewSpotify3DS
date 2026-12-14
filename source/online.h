#define LOGIN "sdmc:/3ds/NewSpotify3DS/session.bin"
enum { HOME, FIND, NOW, PROFILE, TRACKS, PLAYLISTS, LIKED, ALBUMS, ALBUM, DEVICES, QUEUE, ARTISTS, DISCS, MIXES, ARTIST, HISTORY, PINS, SAVED_ARTISTS };
typedef struct {char id[23],title[49],artist[48];u8 play,art,qr,pad[5],pixels[112*112*3],modules[41*41];} Card;
_Static_assert(sizeof(Card)==128+112*112*3+41*41,"wire size");
static Card cards[3];
#ifdef NS_DEVICE
static Card playingCard;
static bool hasMusic,expanded,musicPaused,showLyrics,hasResume;
static u32 musicMs,musicLength;
static void musicBar(u8 *b);
#endif
static char token[44],term[64],playlist[23],message[64],heading[49];
static bool unlocked,more,confirmLogout,showLink,volatileLogin;
static int view,indexOnPage,itemCount,offsetPage,homePage;
static const char *sections[]={"Home","Cerca","Connect","Profilo","Brani","Playlist","Preferiti","Album","Album","Dispositivi","Coda Spotify","Artisti","Album","Playlist","Discografia","Cronologia","Fissate","Artisti salvati"};
static const char *verbs[]={"picks","search","player","profile","list","home","liked","albums","record","devices","queue","artists","discs","mixes","discography","history","","savedartists"};
static const int filters[]={FIND,ARTISTS,DISCS,MIXES};
static int artistParent=ARTISTS;
static int parentView,parentPage,parentIndex,artistOrigin,filter;
static char artistId[23],artistName[49];
static bool fullPlayer,resetSlide=true,requestLocal;
static bool searchView(int v){return v==FIND||v==ARTISTS||v==DISCS||v==MIXES;}
static bool collection(int v){return v==SAVED_ARTISTS||v==PINS||v==PLAYLISTS||v==ALBUMS||v==DISCS||v==MIXES||v==ARTIST||v==ARTISTS;}
static const char *shelfNames[]={"Per te","Fisse","Recenti","Playlist","Like","Album"};
static const int shelves[]={HOME,PINS,HISTORY,PLAYLISTS,LIKED,ALBUMS};
static bool shelf(int v){return v==PINS||v==HOME||v==HISTORY||v==PLAYLISTS||v==LIKED||v==ALBUMS;}
static int activeTab(void){return searchView(view)||view==ARTIST||((view==TRACKS||view==ALBUM)&&(searchView(parentView)||parentView==ARTIST))?FIND:(view==DEVICES||view==QUEUE)?NOW:view>PROFILE?HOME:view;}
static u8 albumArt[112*112*3];
static bool hasAlbumArt;
static u32 elapsedMs,durationMs;
static unsigned long long sampleAt,syncAt;
static int volume=255,repeatMode;
static bool running,shuffle,quiet;
static u32 progress(void){
 unsigned long long ms=elapsedMs;
 if(running)ms+=osGetTime()-sampleAt;
 return ms>durationMs?durationMs:ms;
}
static void clockText(char *out,u32 ms){snprintf(out,16,"%lu:%02lu",(unsigned long)ms/60000,(unsigned long)(ms/1000%60));}
static void progressBar(u8 *p,int x,int y,int width,int filled){
 rect(p,x,y,width,4,0x354342);
 if(filled>0)rect(p,x,y,filled,4,GREEN);
 rect(p,x+filled-2,y-2,5,8,WHITE);
}
static void box(u8 *p,int x,int y,int w,int h,const char *s,bool active){
 int radius=h/4;
 for(int i=0;i<h;i++){
  int edge=i<h-1-i?i:h-1-i;
  int inset=edge<radius?(radius-edge)*(radius-edge)/(radius+1):0;
  rect(p,x+inset,y+i,w-inset*2,1,active?GREEN:0x203031);
 }
 label(p,x+8,y+(h-18)/2,s,active?INK:WHITE,0,x+w-2);
}
static void flushUI(void){gfxFlushBuffers();gfxSwapBuffers();}
static void waitUI(const char *s){
 u8 *b=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
 rect(b,0,0,320,240,INK);rect(b,18,98,5,39,GREEN);
 label(b,35,107,s,WHITE,1,315);
 flushUI();gspWaitForVBlank();
}
static int shelfTotal;
static int slideDirection;
static unsigned long long slideStart;
static int flingSteps(int distance,unsigned long long elapsed){
 if(distance<32||elapsed>260)return 0;
 return distance>=84&&elapsed<=175?3:distance>=55&&elapsed<=210?2:1;
}
static int padDirection(int x,int y){
 int ax=abs(x),ay=abs(y);
 if(ax<45&&ay<45)return 0;
 if(ax>ay+12)return x<0?KEY_LEFT:KEY_RIGHT;
 if(ay>ax+12)return y>0?KEY_UP:KEY_DOWN;
 return 0;
}
typedef struct {int v,off,total;char arg[64];size_t size;unsigned long long until;char bytes[122880];} Page;
static Page cache[4];
static int slot;
static void storePage(int v,int off,const char *arg,const char *data,size_t size,int total){
 Page *p=&cache[slot];slot=(slot+1)%4;
 p->v=v;p->off=off;p->total=total;strcpy(p->arg,arg);p->size=size;p->until=osGetTime()+(v==ARTIST||v==ALBUM||searchView(v)?120000:45000);
 memcpy(p->bytes,data,size);
}
static char details[64];
typedef struct {char id[23],title[49];} Draft;
static Draft draft[24];
static int drafts;
#define PERSONAL "sdmc:/3ds/NewSpotify3DS/personal.bin"
static struct {Draft pins[3];char recent[5][64];} personal;
static char miniTitle[49],lastId[23];
static u8 miniCover[32*32*3];
static bool miniArt;
static void rememberCover(const Card *card){
 miniArt=card&&card->art;
 if(!miniArt)return;
 for(int y=0;y<32;y++)for(int x=0;x<32;x++)
  memcpy(miniCover+3*(y*32+x),card->pixels+3*((y*112/32)*112+x*112/32),3);
}
static unsigned long long toastUntil;
static void trackChange(const char *id){
 if(*id&&*lastId&&strncmp(lastId,id,22))toastUntil=osGetTime()+4200;
 memcpy(lastId,id,22);lastId[22]=0;
}
static bool recalling;
static int recallIndex;
static void savePersonal(void){
 if(volatileLogin)return;
 FILE *f=fopen(PERSONAL,"wb");
 if(!f){strcpy(message,"SD non scrivibile");return;}
 bool ok=fwrite(&personal,sizeof personal,1,f)==1;
 if(fclose(f)||!ok)strcpy(message,"Errore salvataggio SD");
}
static void readPersonal(void){
 if(!token[0]||volatileLogin)return;
 FILE *f=fopen(PERSONAL,"rb");
 if(!f)return;
 if(fread(&personal,sizeof personal,1,f)!=1)memset(&personal,0,sizeof personal);
 fclose(f);
 for(int i=0;i<3;i++){
  Draft *d=&personal.pins[i];d->id[22]=d->title[48]=0;
  if(strlen(d->id)!=22||strspn(d->id,"0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ")!=22)memset(d,0,sizeof *d);
 }
 for(int i=0;i<5;i++){personal.recent[i][63]=0;personal.recent[i][strcspn(personal.recent[i],"\r\n")]=0;}
}
static void rememberQuery(void){
 if(!*term)return;
 int i=0;while(i<4&&strcmp(personal.recent[i],term))i++;
 memmove(personal.recent+1,personal.recent,64*i);
 strcpy(personal.recent[0],term);savePersonal();
}
static u8 portrait[112*112*3];
static bool portraitReady;
static void customCover(Card *c){
 if(strlen(c->id)!=22||strspn(c->id,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")!=22)return;
 char path[96];snprintf(path,sizeof path,"sdmc:/3ds/NewSpotify3DS/covers/%s.rgb",c->id);
 FILE *f=fopen(path,"rb");if(!f)return;
 if(!fseek(f,0,SEEK_END)&&ftell(f)==sizeof c->pixels){
  rewind(f);c->art=fread(c->pixels,sizeof c->pixels,1,f)==1;
 }
 fclose(f);
}
static void openPins(void){
 memset(cards,0,sizeof cards);view=PINS;itemCount=indexOnPage=offsetPage=0;
 more=showLink=fullPlayer=false;message[0]=0;
 for(int i=0;i<3;i++)if(*personal.pins[i].id){
  Card *c=&cards[itemCount++];strcpy(c->id,personal.pins[i].id);
  strcpy(c->title,personal.pins[i].title);strcpy(c->artist,"Playlist");customCover(c);
 }
 shelfTotal=itemCount;
}
static void pinSelected(void){
 if(!itemCount||(view!=PLAYLISTS&&view!=MIXES&&view!=PINS)){strcpy(message,"Seleziona una playlist");return;}
 Card *c=&cards[indexOnPage];
 int i=0;while(i<3&&*personal.pins[i].id&&strcmp(personal.pins[i].id,c->id))i++;
 if(i==3){strcpy(message,"Massimo 3 playlist");return;}
 bool removing=*personal.pins[i].id;
 if(removing){
  memmove(personal.pins+i,personal.pins+i+1,(2-i)*sizeof(Draft));
  memset(personal.pins+2,0,sizeof(Draft));
 }else{strcpy(personal.pins[i].id,c->id);strcpy(personal.pins[i].title,c->title);}
 if(view==PINS)openPins();
 strcpy(message,removing?"Rimossa da Home":"Fissata in Home");savePersonal();
}
static int lastRow[6];
static void rememberShelf(void){
 if(itemCount&&shelf(view))for(int j=0;j<6;j++)if(shelves[j]==view)lastRow[j]=offsetPage+indexOnPage;
}
static void forget(void){
 memset(lastRow,0,sizeof lastRow);
 remove(PERSONAL);memset(&personal,0,sizeof personal);
 miniArt=false;memset(miniCover,0,sizeof miniCover);lastId[0]=0;toastUntil=0;miniTitle[0]=0;recalling=running=false;durationMs=elapsedMs=syncAt=0;volume=255;
 memset(cache,0,sizeof cache);memset(draft,0,sizeof draft);drafts=0;

 memset(albumArt,0,sizeof albumArt);hasAlbumArt=false;
 remove(LOGIN);memset(token,0,sizeof token);memset(cards,0,sizeof cards);
 memset(term,0,sizeof term);memset(playlist,0,sizeof playlist);
 memset(heading,0,sizeof heading);memset(reply,0,sizeof reply);
 unlocked=demo=showLink=confirmLogout=volatileLogin=more=false;
 resetSlide=true;filter=0;fullPlayer=false;view=indexOnPage=itemCount=offsetPage=homePage=0;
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
 if(code==200){if(!strcmp(cmd,"save")||!strcmp(cmd,"unsave")||!strcmp(cmd,"create")||!strcmp(cmd,"rename")||!strcmp(cmd,"drop")||!strcmp(cmd,"append"))memset(cache,0,sizeof cache);message[0]=0;return true;}
 if(code==428){message[0]=0;strcpy(statusLine,"Nuovi permessi: premi X per accedere");return false;}
 if(code==401){forget();strcpy(statusLine,"Sessione scaduta. Premi A");return false;}
 snprintf(message,sizeof message,"%s",code==403?"Accesso negato / verifica Premium":code==404?"Avvia Spotify sul telefono":code==429?"Limite Spotify, attendi e riprova":code==400?"Richiesta non disponibile":!code?statusLine:"Errore Spotify. Riprova");
 if(!unlocked)snprintf(statusLine,sizeof statusLine,tr("%.33s / A riprova"),message);
 return false;
}
static bool loadView(int v,int off){
 if(off<0)return false;
 if(v==PINS){if(!unlocked)return false;openPins();return true;}
 const char *arg=searchView(v)?term:v==ARTIST?artistId:(v==TRACKS||v==ALBUM)?playlist:"";
 bool eligible=unlocked&&v!=NOW&&v!=QUEUE&&v!=DEVICES&&v!=PROFILE;
 bool hit=false;int total=0;
 if(eligible)for(int j=0;j<4;j++){
  Page *p=&cache[j];
  if(p->until>osGetTime()&&p->v==v&&p->off==off&&!strcmp(p->arg,arg)){
   total=p->total;received=p->size;memcpy(reply,p->bytes,received);message[0]=0;hit=true;break;
  }
 }
 if(!hit&&!quiet)waitUI("Caricamento Spotify...");
 if(!hit&&!callApi(verbs[v],shelf(v)?(lowPower()?"eco":"ahead"):arg,off)){
  if(v==HOME&&!unlocked&&token[0]&&strstr(message,"Accesso negato"))return loadView(PLAYLISTS,0);
  return false;
 }
 unsigned n=(unsigned char)reply[2];
 if(!hit&&shelf(v)&&!memcmp(reply,"S6",2)&&n<=6&&received==8+n*sizeof(Card)){
  u32 count;memcpy(&count,reply+received-4,4);
  total=count<=10000000?(int)count:0;
  bool tail=reply[3]!=0;
  reply[1]='5';
  if(n>3){
   // Store the second group before reusing the response buffer.
   char *part=reply+3*sizeof(Card);
   char saved[4];memcpy(saved,part,4);
   memcpy(part,"S5",2);part[2]=n-3;part[3]=tail;
   storePage(v,off+3,arg,part,4+(n-3)*sizeof(Card),total);
   memcpy(part,saved,4);
   n=3;reply[2]=3;reply[3]=1;
  }
  received=4+n*sizeof(Card);
 }
 if(received<4||memcmp(reply,"S5",2)||n>3||received!=4+n*sizeof(Card)+(v==NOW?12:v==ALBUM?64:0)){
  strcpy(message,"Risposta non valida");return false;
 }
 if(!hit&&(eligible||shelf(v)))storePage(v,off,arg,reply,received,total);
 if(shelf(v))shelfTotal=total;
 if(v==ALBUM){memcpy(details,reply+received-64,63);details[63]=0;}
 memset(cards,0,sizeof cards);
 memcpy(cards,reply+4,n*sizeof(Card));
 for(unsigned i=0;i<n;i++){cards[i].id[22]=cards[i].title[48]=cards[i].artist[47]=0;}
 if(v==PLAYLISTS||v==MIXES)for(unsigned i=0;i<n;i++)customCover(&cards[i]);
 more=reply[3]!=0;itemCount=n;indexOnPage=0;offsetPage=off;
 if(v==PLAYLISTS||v==ALBUMS)homePage=off;
 if(v==ALBUM&&hasAlbumArt)for(unsigned j=0;j<n;j++){cards[j].art=1;memcpy(cards[j].pixels,albumArt,sizeof albumArt);}
 if(v==NOW){
  rememberCover(n?cards:NULL);if(n)trackChange(cards[0].id);
  strcpy(miniTitle,n?cards[0].title:"");
  const u8 *info=(const u8*)reply+4+n*sizeof(Card);
  memcpy(&elapsedMs,info,4);memcpy(&durationMs,info+4,4);
  running=info[8];volume=info[9];shuffle=info[10];repeatMode=info[11]%3;
  sampleAt=osGetTime();syncAt=sampleAt+(lowPower()?45000:15000);
 }
 if(v!=NOW)fullPlayer=false;
 for(int f=0;f<4;f++)if(v==filters[f])filter=f;
 view=v;unlocked=true;confirmLogout=showLink=false;
 memset(reply,0,sizeof reply);
 return true;
}
static void loginStep(bool fresh){
 if(!fresh&&token[0]){
  int first=shelves[savedShelf];
  if(first==PINS)first=HOME;
  if(!loadView(first,0)&&first!=HOME&&token[0])loadView(HOME,0);
  return;
 }
 if(fresh&&token[0]){waitUI("Disconnessione...");if(!callApi("logout","",0)&&token[0])return;forget();}
 waitUI("Collegamento...");
 if(fresh||!ticket[0]){startPair();return;}
 long code=postPair(BASE "check",ticket);
 if(code==202){snprintf(statusLine,sizeof statusLine,tr("In attesa / %.8s"),ticket);return;}
 if(!code||code==429)return;
 disconnectPair();
 if(code!=200||received!=46||memcmp(reply,"V3:",3)||!validKey(reply+3)){
  strcpy(statusLine,"Accesso scaduto. Premi A");return;
 }
 remove(PERSONAL);memset(&personal,0,sizeof personal);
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
static void autoSync(void){
 if(!unlocked||demo||showLink||recalling||confirmLogout||osGetTime()<syncAt)return;
 quiet=true;
 if(view==NOW){
  if(!loadView(NOW,0))syncAt=osGetTime()+45000;
 }else{
  // Keep the visible page and selection intact during a mini player refresh.
  char old[64];strcpy(old,message);
  syncAt=osGetTime()+(lowPower()?90000:30000);
  if(callApi("player","",0)&&received>=16&&!memcmp(reply,"S5",2)){
   unsigned n=(unsigned char)reply[2];
   if(n<=3&&received==16+n*sizeof(Card)){
    const u8 *info=(const u8*)reply+received-12;
    rememberCover(n?(const Card*)(reply+4):NULL);
    if(n){trackChange(reply+4);memcpy(miniTitle,reply+27,48);}else miniTitle[0]=0;
    miniTitle[48]=0;memcpy(&elapsedMs,info,4);memcpy(&durationMs,info+4,4);
    sampleAt=osGetTime();running=info[8];volume=info[9];
    if(running&&durationMs>elapsedMs&&!lowPower()&&durationMs-elapsedMs<30000)
     syncAt=sampleAt+durationMs-elapsedMs+1200;
   }
  }else if(unlocked){miniArt=false;miniTitle[0]=0;running=false;durationMs=0;}
  if(unlocked)strcpy(message,old);
 }
 quiet=false;
}
static void section(int v){
 rememberShelf();
 confirmLogout=showLink=false;message[0]=0;
 if(v==FIND&&term[0])v=filters[filter];
 if(v==FIND&&!term[0]){
  view=FIND;itemCount=indexOnPage=offsetPage=0;more=false;return;
 }
 int row=0;
 if(v!=view&&shelf(v))for(int j=0;j<6;j++)if(shelves[j]==v)row=lastRow[j];
 if(loadView(v,row/3*3)&&shelf(v)){
  if(row&&!itemCount){if(!loadView(v,0))return;row=0;}
  if(row%3<itemCount)indexOnPage=row%3;
  for(int i=0;i<6;i++)if(shelves[i]==v&&savedShelf!=i){savedShelf=i;writeOptions();break;}
 }
}
static void mainTab(int v){section(v==HOME?shelves[savedShelf]:v);}
static void searchInput(const char *initial){
 rememberShelf();
 static SwkbdState kb;
 char input[64]={0};
 swkbdInit(&kb,SWKBD_TYPE_NORMAL,2,48);
#ifdef NS_DEVICE
 static SwkbdDictWord words[11];int dictCount=0;
 for(int i=0;i<5+2*itemCount&&i<11;i++){
  const char *entry=i<5?personal.recent[i]:((i-5)%2?cards[(i-5)/2].artist:cards[(i-5)/2].title);
  if(!*entry||strlen(entry)>39)continue;
  swkbdSetDictWord(&words[dictCount++],entry,entry);
 }
 swkbdSetFeatures(&kb,SWKBD_PREDICTIVE_INPUT);
 if(dictCount)swkbdSetDictionary(&kb,words,dictCount);
#endif
 if(initial)swkbdSetInitialText(&kb,initial);
 swkbdSetHintText(&kb,tr("Cerca su Spotify"));
 if(swkbdInputText(&kb,input,sizeof input)==SWKBD_BUTTON_CONFIRM&&input[0]){
  input[strcspn(input,"\r\n")]=0;
  char old[64];memcpy(old,term,64);memcpy(term,input,64);
  if(loadView(filters[filter],0))rememberQuery();else if(unlocked)memcpy(term,old,64);
 }
}
static void findOnline(void){searchInput(NULL);}
static void remoteControl(const char *action,const char *id){
 waitUI("Spotify Connect...");
 if(callApi(action,id,0)){
  syncAt=0;
  if(view==NOW||!strcmp(action,"transfer")||!strcmp(action,"resumeon")||!strcmp(action,"ordered")||!strcmp(action,"random")){
   quiet=true;loadView(NOW,0);quiet=false;
   syncAt=osGetTime()+(lowPower()?15000:3500);
  }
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
 if(searchView(view)&&!itemCount){findOnline();return;}
 if(view==NOW){remoteControl(running?"pause":"play","");return;}
 if(!itemCount)return;
 Card *c=&cards[indexOnPage];
 if(view==DEVICES){
  c->modules[96]=0;
  if(c->modules[0])remoteControl("transfer",(char*)c->modules);
  else strcpy(message,"Dispositivo non controllabile");
 }else if((view==ARTISTS||view==SAVED_ARTISTS)&&c->id[0]){
  artistParent=view;
  portraitReady=c->art;if(portraitReady)memcpy(portrait,c->pixels,sizeof portrait);
  artistOrigin=offsetPage;strcpy(artistId,c->id);strcpy(artistName,c->title);
  loadView(ARTIST,0);
 }else if(collection(view)&&c->id[0]){
  rememberShelf();parentView=view;parentPage=offsetPage;parentIndex=indexOnPage;
  strcpy(playlist,c->id);strcpy(heading,c->title);if(view==ALBUMS||view==DISCS||view==ARTIST){
   hasAlbumArt=c->art;memcpy(albumArt,c->pixels,sizeof albumArt);
   loadView(ALBUM,0);
  }else loadView(TRACKS,0);
 }else if(c->play)requestLocal=true;
 else strcpy(message,"Elemento non riproducibile");
}
static void changeShelf(int direction){
 for(int i=0;i<6;i++)if(shelves[order[i]]==view){
  section(shelves[order[(i+direction+6)%6]]);return;
 }
}
// The API returns batches of three. Slide the visible window by just one row.
static void scrollShelf(int direction,bool swipe){
 static Card keep[3];
 if(!shelf(view)||!itemCount)return;
 showLink=false;
 int next=indexOnPage+direction;
 if(!swipe&&next>=0&&next<itemCount){indexOnPage=next;return;}
 if((direction<0&&!offsetPage)||(direction>0&&!more)){
  if(swipe)indexOnPage=direction>0?itemCount-1:0;
  return;
 }
 int start=offsetPage,n=itemCount,selected=indexOnPage;
 int target=direction>0?start+n:start-1;
 int batch=target/3*3,within=target-batch;
 memcpy(keep,cards,sizeof keep);
 quiet=true;bool loaded=loadView(view,batch);quiet=false;
 if(!loaded)return;
 if(within>=itemCount){
  memcpy(cards,keep,sizeof keep);offsetPage=start;itemCount=n;indexOnPage=selected;
  more=false;return;
 }
 if(direction>0){
  bool hasNext=within+1<itemCount||more;
  keep[0]=keep[1];keep[1]=keep[2];keep[n-1]=cards[within];
  more=hasNext;
 }else{
  keep[2]=keep[1];keep[1]=keep[0];keep[0]=cards[within];
  more=n==3||more;
  if(n<3)n++;
 }
 memcpy(cards,keep,sizeof keep);
 offsetPage=start+direction;itemCount=n;
 if(!lowPower()&&motion){slideDirection=direction;slideStart=osGetTime();}
 indexOnPage=swipe?selected:direction>0?n-1:0;
}
static bool canLike(int i){
 return i>=0&&i<itemCount&&cards[i].id[0]&&cards[i].play&&!collection(view)&&view!=PROFILE&&view!=DEVICES&&view!=LIKED;
}
static void likeSelected(void){
 if(!canLike(indexOnPage))return;
 waitUI("Spotify...");
 if(callApi("save",cards[indexOnPage].id,0))strcpy(message,"Salvato nei preferiti");
}
static void heart(u8 *b,int y){
 static const u8 mask[]={0x66,0xff,0xff,0xff,0x7e,0x3c,0x18};
 for(int j=0;j<7;j++)for(int x=0;x<8;x++)if(mask[j]&(1<<x))rect(b,216+x*2,y+2*j,2,2,0xff7691);
}
static void tapShelf(int x,int y){
 int i=(y-62)/46;
 if(y>=62&&y<200&&i<itemCount){
  indexOnPage=i;showLink=false;
  if(x>=242)activate();else if(x>=206)likeSelected();
 }
}
static void turnPage(int dir){
 if((dir<0&&offsetPage>0)||(dir>0&&more))loadView(view,offsetPage+dir*3);
}
static void backView(void){
 if(showLink){showLink=false;return;}
 if(fullPlayer){fullPlayer=false;return;}
 if(view==TRACKS||view==ALBUM){
  if(loadView(parentView,parentPage)&&parentIndex<itemCount)indexOnPage=parentIndex;
 }
 else if(view==ARTIST)loadView(artistParent,artistOrigin);
 else if(view==DEVICES||view==QUEUE)loadView(NOW,0);
 else mainTab(HOME);
}
static void playerTouch(int x,int y){
 char value[20];
 if(y<76&&durationMs){
  int point=x<15?0:x>305?290:x-15;
  snprintf(value,sizeof value,"%lu",(unsigned long)((unsigned long long)(durationMs-1)*point/290));
  remoteControl("seek",value);
 }else if(y>=76&&y<118){
  if(volume>100){strcpy(message,"Volume non supportato");return;}
  int level=x<80?0:x>300?100:(x-80)*100/220;
  snprintf(value,sizeof value,"%d",level);remoteControl("volume",value);
 }else if(y>=118&&y<158){
  if(x<160)remoteControl("shuffle",shuffle?"false":"true");
  else remoteControl("repeat",(const char*[]){"context","track","off"}[repeatMode]);
 }else if(y>=158)loadView(x<130?DEVICES:x<217?QUEUE:NOW,0);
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
 if(recalling){
  if(k&KEY_B){recalling=false;return;}
  if(k&KEY_UP)recallIndex=(recallIndex+5)%6;
  if(k&KEY_DOWN)recallIndex=(recallIndex+1)%6;
  if(recallIndex&&(k&KEY_SELECT)){
   int pos=recallIndex-1;
   memmove(personal.recent[pos],personal.recent+pos+1,(4-pos)*64);
   memset(personal.recent[4],0,64);savePersonal();return;
  }
  if(recallIndex&&(k&KEY_RIGHT)&&personal.recent[recallIndex-1][0]){
   recalling=false;searchInput(personal.recent[recallIndex-1]);return;
  }
  if(k&KEY_X){memset(personal.recent,0,sizeof personal.recent);savePersonal();recalling=false;return;}
  if(k&KEY_TOUCH){if(y<35||y>=233){recalling=false;return;}recallIndex=(y-35)/33;}
  if(k&(KEY_A|KEY_TOUCH|KEY_Y)){
   recalling=false;
   if(!recallIndex||!personal.recent[recallIndex-1][0]||(k&KEY_Y))findOnline();
   else{
    char old[64];strcpy(old,term);strcpy(term,personal.recent[recallIndex-1]);
    if(loadView(filters[filter],0))rememberQuery();else if(unlocked)strcpy(term,old);
   }
  }
  return;
 }
 int tabId=activeTab();
 if(k&KEY_L){mainTab((tabId+3)%4);return;}
 if(k&KEY_R){mainTab((tabId+1)%4);return;}
 if(confirmLogout){
  if((k&KEY_A)||((k&KEY_TOUCH)&&y>=100&&y<149))activate();
  else confirmLogout=false;
  return;
 }
 if(k&KEY_ZL)remoteControl("previous","");
 else if(k&KEY_ZR)remoteControl("next","");

 else if((k&KEY_X)&&view==ALBUM&&itemCount){fullPlayer=!fullPlayer;showLink=false;}
 else if((k&KEY_X)&&view==DEVICES&&itemCount){
  cards[indexOnPage].modules[96]=0;
  if(*cards[indexOnPage].modules)remoteControl("resumeon",(char*)cards[indexOnPage].modules);
  else strcpy(message,"Dispositivo non controllabile");
 }
 else if(k&KEY_X)showLink=!showLink;
 else if(k&KEY_Y){
  if(personal.recent[0][0]){recalling=true;recallIndex=0;showLink=false;}
  else findOnline();
 }
 else if(k&KEY_B)backView();
 else if(view==NOW&&(k&(KEY_UP|KEY_DOWN))){
  if(volume>100){strcpy(message,"Volume non supportato");return;}
  int level=volume+((k&KEY_UP)?5:-5);char value[8];
  snprintf(value,sizeof value,"%d",level<0?0:level>100?100:level);
  remoteControl("volume",value);
 }
 else if(shelf(view)&&(k&(KEY_LEFT|KEY_RIGHT)))changeShelf(k&KEY_LEFT?-1:1);
 else if(shelf(view)&&(k&(KEY_UP|KEY_DOWN)))scrollShelf(k&KEY_UP?-1:1,false);
 else if(k&KEY_LEFT)turnPage(-1);
 else if(k&KEY_RIGHT)turnPage(1);
 else if((k&(KEY_UP|KEY_DOWN))&&itemCount){indexOnPage=(indexOnPage+(k&KEY_UP?-1:1)+itemCount)%itemCount;showLink=false;}
 else if(k&KEY_A)activate();
 else if(k&KEY_TOUCH){
  if(y<34){if(x/80==FIND)findOnline();else mainTab(x/80);}
  else if(y>=201){
   if(x<42)remoteControl("previous","");
   else if(x>=278)remoteControl("next","");
   else if(x>=218)remoteControl(running?"pause":"play","");
   else if(view==NOW)fullPlayer=!fullPlayer;
   else if(loadView(NOW,0))fullPlayer=true;
  }
  else if(view==NOW&&y<53)fullPlayer=!fullPlayer;
  else if(view==NOW)playerTouch(x,y);
  else if(searchView(view)&&y<62){
   if(*term)loadView(filters[x/80],0);
   else{filter=x/80;findOnline();}
  }
  else if(shelf(view)&&y<62){
   int v=shelves[order[x*6/320]];
   if(v==view)memset(cache,0,sizeof cache);
   section(v);
  }
  else if(shelf(view))tapShelf(x,y);
  else if(y>=161){if(x<90)turnPage(-1);else if(x>=230)turnPage(1);else if(view==TRACKS||view==ALBUM||view==QUEUE||view==ARTIST)backView();else if(view==DEVICES)loadView(DEVICES,offsetPage);else if(searchView(view))findOnline();else{memset(cache,0,sizeof cache);section(view);}}
  else if(view==PROFILE){if(y>=100&&y<149)activate();}
  else if(y>=36){
   int i=(shelf(view)||searchView(view))?(y-62)/33:(y-36)/41;
   if(i<itemCount){indexOnPage=i;showLink=false;if(x>=242)activate();else if(x>=206)likeSelected();}
   else if(searchView(view))findOnline();
  }
 }
}
static int dragging,dragX;
static void playerPanel(u8 *b){
 char left[16],right[16],vol[24];
 clockText(left,progress());clockText(right,durationMs);
 label(b,13,35,left,GRAY,0,85);label(b,255,35,right,GRAY,0,315);
 label(b,119,35,running?"In ascolto":"In pausa",GREEN,0,240);
 int fill=durationMs?(int)((unsigned long long)progress()*290/durationMs):0;
 if(dragging==1)fill=dragX<15?0:dragX>305?290:dragX-15;
 progressBar(b,15,62,290,fill);
 if(volume<=100){
  snprintf(vol,sizeof vol,"Vol %d%%",volume);label(b,11,86,vol,WHITE,0,79);
  progressBar(b,80,94,220,dragging==2?(dragX<80?0:dragX>300?220:dragX-80):volume*220/100);
 }else label(b,15,86,"Volume gestito dal dispositivo",GRAY,0,308);
 box(b,6,118,150,35,shuffle?"Casuale   ON":"Casuale   OFF",shuffle);
 box(b,162,118,152,35,(const char*[]){"Ripeti   OFF","Ripeti   tutto","Ripeti   brano"}[repeatMode],repeatMode!=0);
 box(b,6,161,121,34,"Dispositivi",false);box(b,132,161,82,34,"Coda",false);box(b,219,161,95,34,"Aggiorna",false);
}
// A list column is 138 BGR pixels stored bottom-to-top.
static void blendColumn(u8 *dst,const u8 *src,int shift,int direction){
 if(direction>0){
  memmove(dst,dst+3*shift,3*(138-shift));
  memcpy(dst+3*(138-shift),src+3*92,3*shift);
 }else{
  memmove(dst+3*shift,dst,3*(138-shift));
  memcpy(dst,src+3*(46-shift),3*shift);
 }
}
static bool liveButton(void){
 return !recalling&&itemCount>0&&indexOnPage>=0&&indexOnPage<itemCount&&
  !collection(view)&&view!=PROFILE&&view!=DEVICES&&view!=NOW;
}
static bool liveTouch(int x,int y){
 return liveButton()&&x>=43&&x<151&&y>=202&&y<234;
}
static void onlineDraw(void){
 u8 *t=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL),*b=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
 rect(t,0,0,400,240,INK);rect(b,0,0,320,240,INK);
 if(!unlocked){
  if(ticket[0])showPair(t);
  else {label(t,26,86,"NewSpotify 3DS",GREEN,1,385);label(t,26,120,"Accedi per continuare",WHITE,1,385);}
  label(b,16,12,"Accedi a Spotify",GREEN,1,305);
#ifdef NS_DEVICE
  if(newer)label(t,12,215,versionNote,GREEN,0,390);
#endif
  label(b,16,49,statusLine,WHITE,0,316);
  label(b,16,82,token[0]?"Passaggio alla versione 2.0.0":"1   Scansiona il QR e inserisci il codice",GRAY,0,315);
  label(b,16,105,token[0]?"X   Autorizza i nuovi permessi":"2   Autorizza sul telefono, poi premi Y",GRAY,0,315);
  box(b,10,140,156,43,ticket[0]?"Y   Ho autorizzato":"A   Connetti",true);
  box(b,170,140,140,43,"B   MP3 offline",false);
  box(b,14,192,292,33,"X   Nuovo codice        START   Esci",false);
  flushUI();return;
 }
 Card *c=&cards[indexOnPage];
 backdrop(t,itemCount&&c->art?c->pixels:NULL);
 for(int i=0;i<4;i++){int h=(int[]){5,10,7,4}[i];rect(t,16+5*i,22-h,3,2*h,GREEN);}
 label(t,43,12,"NewSpotify 3DS",GREEN,1,212);
 label(t,216,14,"2.0.0",GRAY,0,280);statusBar(t);
 if(showLink&&itemCount&&c->qr){
  rect(t,104,35,192,192,WHITE);
  for(int j=0;j<41;j++)for(int i=0;i<41;i++)if(c->modules[j*41+i])rect(t,118+i*4,49+j*4,4,4,0);
 }else if(fullPlayer&&(view==NOW||view==ALBUM)&&itemCount){
  if(c->art){
   for(int x=0;x<240;x++)for(int y=0;y<240;y++){
    const u8 *src=c->pixels+3*((y*112/240)*112+x*112/240);
    rect(t,x+80,y,1,1,(src[0]<<16)|(src[1]<<8)|src[2]);
   }
  }else label(t,100,100,"Spotify",GREEN,1,385);
  label(t,5,209,"B   Esci",GRAY,0,78);
 }else{
  int lift=0;
  if(!lowPower()&&motion&&itemCount&&c->art){
   unsigned phase=(osGetTime()/166)%24;
   lift=(phase>12?24-phase:phase)/2;
  }
  rect(t,9,39-lift,160,160,0x1b3831);
  if((view==ARTIST&&portraitReady)||(itemCount&&c->art)){
   for(int x=0;x<160;x++)for(int y=0;y<160;y++){
    u8 *src=(view==ARTIST&&portraitReady?portrait:c->pixels)+((y*7/10)*112+x*7/10)*3;
    rect(t,x+9,y+39-lift,1,1,(src[0]<<16)|(src[1]<<8)|src[2]);
   }
  }else label(t,34,100,"Spotify",GREEN,1,125);
  rect(t,182,43,32,3,GREEN);
  label(t,182,55,(view==TRACKS||view==ALBUM)?heading:view==ARTIST?artistName:view==HOME?"Per te":sections[view],GREEN,0,394);
  if(itemCount)movingTitle(t,182,86,c->title,394);
  else label(t,182,86,view==NOW?"Nessun player attivo":view==FIND?"Y   Cerca un brano":"Nessun risultato",WHITE,1,394);
  if(itemCount)rawLabel(t,182,116,c->artist,GRAY,0,394);
  label(t,182,151,view==ALBUM?details:view==DEVICES?"A Trasferisci   X Avvia":view==NOW?"Su/Giu volume   /   Tempo: zoom":"X   Apri su Spotify con QR",GRAY,0,394);
  label(t,12,211,*message?message:view==ALBUM?"X   Zoom    /    B   Back":shelf(view)?"Su/Giu   Scorri      Sin/Des   Categoria":volatileLogin?"Sessione non salvata sulla SD":"L/R  Menu     ZL/ZR  Brano     SELECT  Menu",GREEN,0,397);
  if(view==PROFILE){
   char stats[60];int pins=0,queries=0;
   while(pins<3&&personal.pins[pins].id[0])pins++;
   while(queries<5&&personal.recent[queries][0])queries++;
   snprintf(stats,sizeof stats,"3DS   %s %d   /   %s %d",tr("Fissate"),pins,tr("Ricerche"),queries);
   label(t,182,178,stats,GRAY,0,396);
  }else if(shelf(view)){
   char position[40];snprintf(position,sizeof position,"%d / %d",itemCount?offsetPage+indexOnPage+1:0,shelfTotal);
   rawLabel(t,182,178,position,GRAY,0,395);
  }
 }
 if(notifications&&toastUntil>osGetTime()&&!showLink&&!fullPlayer){
  rect(t,7,5,285,30,INK);rect(t,9,7,4,26,GREEN);
  rawLabel(t,20,10,miniTitle,GREEN,1,288);
 }
 rect(b,0,0,320,34,0x101e23);
 for(int i=0;i<4;i++){
  bool active=i==activeTab();
  if(active){rect(b,i*80+3,3,74,27,0x203e39);rect(b,i*80+12,30,56,3,GREEN);}
  label(b,i*80+7,7,sections[i],active?GREEN:WHITE,0,i*80+80);
 }
 if(view==NOW)playerPanel(b);
 else if(view==PROFILE){
  label(b,15,50,c->title,WHITE,1,177);box(b,177,40,134,31,"Menu  SELECT",true);
  label(b,15,77,confirmLogout?"Conferma con A. B per annullare":volatileLogin?"Accesso temporaneo":"Accesso salvato sulla SD",GRAY,0,309);
  if(!confirmLogout){
   box(b,8,152,150,42,"Y  Libreria",true);box(b,162,152,150,42,"X  Audio",false);
  }
  box(b,12,100,296,45,confirmLogout?"Conferma disconnessione":"Disconnetti",confirmLogout);
 }else{
  bool grid=shelf(view)||searchView(view);
  int width=searchView(view)?80:53;
  if(grid)for(int i=0;i<320/width;i++){
   bool on=searchView(view)?i==filter:shelves[order[i]]==view;
   if(on){
    rect(b,width*i+1,36,width-2,21,0x184536);
    rect(b,width*i+4,34,width-8,25,0x184536);
   }
   label(b,2+width*i,37,searchView(view)?(const char*[]){"Brani","Artisti","Album","Playlist"}[i]:shelfNames[order[i]],on?GREEN:GRAY,0,width*(i+1)-1);
   if(on)rect(b,8+width*i,57,width-16,2,GREEN);
  }
  if(!itemCount)label(b,13,82,view==FIND?"Y   Cerca titolo o artista":view==DEVICES?"Apri Spotify su telefono o PC":view==PINS?"SELECT > Playlist > Fissa / togli":"Pagina vuota",GRAY,0,310);
  for(int i=0;i<itemCount;i++){
   bool list=shelf(view);
   int y=list?62+i*46:grid?62+i*33:36+i*41,h=list?44:grid?31:38;
   if(list){
    rect(b,5,y,308,h,i==indexOnPage?0x194439:0x152122);
    if(i==indexOnPage)rect(b,11,y+2,294,h-4,0x184536);
   }else rect(b,6,y,308,h,i==indexOnPage?0x19312e:INK);
   if(i!=indexOnPage)rect(b,12,y+h-1,296,1,0x263533);
   if(i==indexOnPage)rect(b,4,y+3,3,h-6,GREEN);
   if(cards[i].art){
    int side=list?40:28;
    for(int v=0;v<side;v++)for(int u=0;u<side;u++){
     u8 *rgb=cards[i].pixels+(v*112/side*112+u*112/side)*3;
     rect(b,9+u,y+1+v,1,1,(rgb[0]<<16)|(rgb[1]<<8)|rgb[2]);
    }
   }
   int x=cards[i].art?(list?55:43):13;
   int end=canLike(i)?205:240;
   if(canLike(i))heart(b,y+h/2-7);
   rawLabel(b,x,y+(list?2:-1),cards[i].title,WHITE,0,end);
   rawLabel(b,x,y+(list?22:grid?13:17),cards[i].artist,GRAY,0,end);
   box(b,242,y+2,68,h-4,view==DEVICES?"Usa":collection(view)?"Apri":"3DS",i==indexOnPage);
  }
 }
 if(shelf(view)&&itemCount){
  int total=shelfTotal>offsetPage+itemCount?shelfTotal:offsetPage+itemCount;
  int height=132*itemCount/total;
  if(height<10)height=10;
  int top=total>itemCount?(int)((unsigned long long)offsetPage*(132-height)/(total-itemCount)):0;
  rect(b,314,64,4,132,0x33403e);
  rect(b,314,64+top,4,height,GREEN);
 }
 if(view!=NOW&&!shelf(view)){
  box(b,6,163,78,32,offsetPage?"< Prec.":"-",false);
  char middle[32];snprintf(middle,sizeof middle,"%s  %d",tr(view==TRACKS||view==ALBUM||view==QUEUE||view==ARTIST?"Indietro":searchView(view)?"Cerca":"Aggiorna"),offsetPage/3+1);
  if(searchView(view)){
   box(b,90,163,79,32,"Cerca",false);box(b,171,163,58,32,"Mic",true);
  }else box(b,91,163,137,32,middle,false);
  box(b,235,163,79,32,more?"Succ. >":"-",false);
 }
#ifdef NS_DEVICE
 if(hasMusic||hasResume)musicBar(b);
 else
#endif
 {
 rect(b,3,200,314,39,running?0x194539:0x1b292b);
 box(b,4,202,36,32,"|<",false);
 if(liveButton()){
  box(b,43,202,108,32,"Audio 3DS",true);
  rawLabel(b,155,208,*miniTitle?miniTitle:"Connect",WHITE,0,216);
 }else{
 if(miniArt)for(int y=0;y<32;y++)for(int x=0;x<32;x++){
  const u8 *src=miniCover+3*(y*32+x);
  rect(b,43+x,202+y,1,1,(src[0]<<16)|(src[1]<<8)|src[2]);
 }
 rawLabel(b,miniArt?80:45,208,*miniTitle?miniTitle:"Spotify Connect",WHITE,0,216);
 }
 box(b,218,202,58,32,running?"Pausa":"Play",!liveButton());
 box(b,279,202,37,32,">|",false);
 int fill=durationMs?(int)((unsigned long long)progress()*306/durationMs):0;
 rect(b,7,236,306,2,GRAY);if(fill)rect(b,7,236,fill,2,GREEN);
 }
 if(recalling){
  rect(b,0,0,320,240,INK);
  label(b,10,8,"SELECT elimina   Destra modifica   X tutto",WHITE,0,316);
  for(int j=0;j<6;j++)box(b,7,35+33*j,306,30,j?personal.recent[j-1]:"Nuova ricerca",j==recallIndex);
 }
#ifdef NS_DEVICE
 static unsigned char previous[320*720],next[320*720];
 static int last=-1;
 static unsigned long long captured;
 if(slideDirection&&(last!=view||!shelf(view)||resetSlide||recalling||!motion||lowPower()))slideDirection=0;
 if(slideDirection){
  unsigned long long elapsed=osGetTime()-slideStart;
  if(elapsed>=115)slideDirection=0;
  else{
   if(captured!=slideStart){memcpy(next,previous,sizeof next);captured=slideStart;}
   int rest=115-(int)elapsed;
   int shift=46*rest*rest*(345-2*rest)/(115*115*115);
   for(int x=0;x<313;x++)blendColumn(b+720*x+120,next+720*x+120,shift,slideDirection);
  }
 }
 if(motion&&!resetSlide&&!lowPower()&&last>=0&&last!=view){
  memcpy(next,b,sizeof next);
  for(int step=1;step<=6;step++){
   int x=320-319*(7-step)*(7-step)/49;
   memcpy(b,previous+x*720,(320-x)*720);
   memcpy(b+(320-x)*720,next,x*720);
   flushUI();gspWaitForVBlank();
   b=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
   u8 *other=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL);
   if(other!=t)memcpy(other,t,400*720);
  }
  memcpy(b,next,sizeof next);
 }
 if(!lowPower()&&motion)memcpy(previous,b,sizeof previous);
 last=view;resetSlide=lowPower();
#endif
 flushUI();
}

static bool nextPlayable(int dir){
 for(int skipped=0;skipped<60;skipped++){
  int next=indexOnPage+dir;
  if(next>=0&&next<itemCount)indexOnPage=next;
  else{
   if(dir>0?!more:!offsetPage)return false;
   int target=dir>0?offsetPage+itemCount:offsetPage-1;
   int base=target/3*3;
   if(!loadView(view,base)||target-base>=itemCount)return false;
   indexOnPage=target-base;
  }
  if(cards[indexOnPage].play&&strlen(cards[indexOnPage].id)==22)return true;
 }
 return false;
}
