typedef struct {char title[41],artist[31];} Track;
typedef struct {char name[32]; Track tracks[20];int count;bool unavailable;} Playlist;
static Playlist lists[3];
static bool synced,online;
static int total,opened=-1,pageNo,chosen;
static void importLists(char *data){
 total=0;opened=-1;pageNo=chosen=0;
 memset(lists,0,sizeof lists);
 for(char *s=strtok(data,"\n");s;s=strtok(NULL,"\n")){
  if(*s=='P'&&total<3){
   snprintf(lists[total++].name,32,"%.31s",s+1);
  }else if(total){
   Playlist *p=&lists[total-1];
   if(*s=='E')p->unavailable=true;
   if(*s=='T'&&p->count<20){
    Track *t=&p->tracks[p->count++];
    char *a=strchr(s,'\t');
    if(a){*a++=0;snprintf(t->artist,31,"%.30s",a);}
    snprintf(t->title,41,"%.40s",s+1);
   }
  }
 }
 synced=online=true;
}
static int filtered(int *ids){
 int n=0;
 for(int i=0;i<total;i++)if(tab!=1||matches(lists[i].name))ids[n++]=i;
 return n;
}
static void openList(int index){
 int ids[3],n=filtered(ids);
 if(index>=0&&index<n){opened=ids[index];chosen=index;pageNo=0;}
}
static void changePage(int delta){
 if(opened<0){
  int ids[3],n=filtered(ids);
  if(n)chosen=(chosen+n+delta)%n;
 }else{
  int n=(lists[opened].count+2)/3;
  if(n)pageNo=(pageNo+n+delta)%n;
 }
}
