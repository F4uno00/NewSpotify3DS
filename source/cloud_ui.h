static void drawCloud(u8 *t,u8 *b){
 int ids[3],n=filtered(ids);
 if(chosen>=n)chosen=0;
 rect(t,0,0,400,240,INK);
 rect(t,20,24,5,23,GREEN);
 label(t,35,26,"NewSpotify 3DS   /   Spotify",GREEN,1,385);
 label(t,20,72,opened>=0?lists[opened].name:tab==1?"Cerca playlist":tab==2?"La tua libreria":"Le tue playlist",WHITE,1,390);
 const char *title=opened>=0?"Anteprima dei primi 20 elementi":n?lists[ids[chosen]].name:"Nessuna playlist";
 label(t,20,111,title,GRAY,1,388);
 label(t,20,173,"Solo anteprima  /  audio locale in Demo",GRAY,0,390);
 label(t,20,200,"X  Demo       Y  Cerca       START  Esci",GREEN,0,390);
 rect(b,0,30,320,210,INK);
 label(b,13,35,opened>=0?"<  Playlist":tab==1&&*query?query:"Spotify",GREEN,0,202);
 label(b,225,35,"Demo  X",GRAY,0,315);
 if(opened<0){
  for(int k=0;k<n;k++){
   Playlist *p=&lists[ids[k]];int y=61+43*k;
   rect(b,8,y,304,39,chosen==k?0x19392f:0x192124);
   label(b,17,y+9,p->name,chosen==k?GREEN:WHITE,1,281);
   label(b,288,y+9,">",GREEN,1,310);
  }
  if(!n)label(b,15,99,"Nessuna playlist trovata",GRAY,0,310);
  label(b,12,204,"Apri con A o tocca una playlist",GRAY,0,309);
 }else{
  Playlist *p=&lists[opened];
  for(int k=0;k<3&&pageNo*3+k<p->count;k++){
   Track *a=&p->tracks[pageNo*3+k];int y=57+46*k;
   rect(b,8,y,304,43,0x192124);
   label(b,14,y+3,a->title,WHITE,0,307);
   label(b,14,y+21,a->artist,GREEN,0,307);
  }
  if(!p->count)label(b,12,99,p->unavailable?"Brani non disponibili da Spotify":"Nessun brano disponibile",GRAY,0,310);
  if(p->count>3){
   char v[16];snprintf(v,sizeof v,"%d / %d",pageNo+1,(p->count+2)/3);
   label(b,13,205,"<  Prec.",GREEN,0,105);label(b,135,205,v,WHITE,0,200);label(b,244,205,"Succ.  >",GREEN,0,315);
  }
 }
}
static void showLocal(void){online=false;opened=-1;pageNo=chosen=0;group=0;tab=0;}
static bool cloudInput(u32 k){
 if(!online||tab==3)return false;
 if(k&KEY_X)showLocal();
 else if(k&KEY_Y)navigate(1);
 else if(k&KEY_B){if(opened>=0)opened=-1;else navigate(0);}
 else if(k&KEY_A){if(opened<0)openList(chosen);}
 else if(k&(KEY_L|KEY_LEFT|KEY_UP))changePage(-1);
 else if(k&(KEY_R|KEY_RIGHT|KEY_DOWN))changePage(1);
 else if(k&KEY_TOUCH){
  touchPosition p;hidTouchRead(&p);int x=p.px,y=p.py;
  if(y<31)navigate(x/80);
  else if(y<57){if(x>=210)showLocal();else if(opened>=0)opened=-1;}
  else if(opened<0&&y>=61&&y<190)openList((y-61)/43);
  else if(opened>=0&&y>=195)changePage(x<160?-1:1);
 }
 return true;
}
