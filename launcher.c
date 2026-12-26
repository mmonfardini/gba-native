// The game list: finds .gba files in a folder, translates a game the first time, then starts it.
#include "ui.h"
#include <shlobj.h>
typedef struct{char file[300],name[300],title[13],code[5],dir[64];int ready,known;long size;}Game;
static Game*G;static int ng,sel,top;static char home[1024],msg[400];static HANDLE child,job;
static u32 crcn(const u8*p,size_t n,u32 c){static u32 t[256];if(!t[1])for(u32 i=0;i<256;i++){u32 v=i;for(int k=0;k<8;k++)v=v>>1^(v&1?0xedb88320:0);t[i]=v;}c=~c;while(n--)c=c>>8^t[(c^*p++)&255];return ~c;}
static int exists(const char*p){return GetFileAttributesA(p)!=INVALID_FILE_ATTRIBUTES;}
static int isready(Game*g){char p[200];snprintf(p,sizeof p,"cache/%s/game.exe",g->dir);return exists(p);}
static int cmp(const void*a,const void*b){return _stricmp(((Game*)a)->name,((Game*)b)->name);}
/* games.txt: lines of "CODE note" for games somebody has tried */
static void known(Game*g){FILE*f=fopen("games.txt","r");char l[200];if(!f)return;while(fgets(l,sizeof l,f))if(!strncmp(l,g->code,4)&&l[4]==' ')g->known=1;fclose(f);}
static void scan(void){char keep[300]="";if(ng)strcpy(keep,G[sel].file);ng=0;char pat[1100];snprintf(pat,sizeof pat,"%s\\*.gba",gamedir);WIN32_FIND_DATAA d;HANDLE h=FindFirstFileA(pat,&d);if(h!=INVALID_HANDLE_VALUE){do{if(d.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)continue;char p[1400];snprintf(p,sizeof p,"%s\\%s",gamedir,d.cFileName);FILE*f=fopen(p,"rb");if(!f)continue;static u8 b[4096];G=realloc(G,sizeof(Game)*(ng+1));Game*g=&G[ng];memset(g,0,sizeof*g);size_t n=fread(b,1,4096,f);fseek(f,0,SEEK_END);g->size=ftell(f);
  if(n<0xc0||b[0xb2]!=0x96||g->size>0x2000000){fclose(f);continue;}
  snprintf(g->file,sizeof g->file,"%s",d.cFileName);snprintf(g->name,sizeof g->name,"%s",d.cFileName);char*e=strrchr(g->name,'.');if(e)*e=0;for(int i=0;i<12;i++)g->title[i]=b[0xa0+i]>=32&&b[0xa0+i]<127?b[0xa0+i]:0;for(int i=0;i<4;i++){u8 c=b[0xac+i];g->code[i]=(c>='A'&&c<='Z')||(c>='0'&&c<='9')?c:'_';}
  u32 c=crcn(b,n,0);for(long o=0x10000;o+4096<=g->size;o+=0x10000){fseek(f,o,SEEK_SET);if(fread(b,1,4096,f)!=4096)break;c=crcn(b,4096,c);}fclose(f);c^=(u32)g->size;sprintf(g->dir,"%s-%08x",g->code,c);g->ready=isready(g);known(g);ng++;}while(FindNextFileA(h,&d));FindClose(h);}
 qsort(G,ng,sizeof(Game),cmp);sel=0;for(int i=0;i<ng;i++)if(!strcmp(G[i].file,keep))sel=i;}
static int rescan;
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l){LRESULT r;if(ui_msg(h,m,w,l,&r))return r;if(m==WM_ACTIVATE&&LOWORD(w))rescan=1;if(m==WM_KEYDOWN||(m==WM_SYSKEYDOWN&&w!=VK_F4)){keypush(w);return 0;}return DefWindowProc(h,m,w,l);}
/* ---- cartridges ---- */
static u32 hue(u32 h){static const u32 P[10]={0xd8433b,0x2f7fd6,0x2fa866,0xe39a1f,0x8a4fd0,0xd6498f,0x1fa3a8,0x7c8a2c,0xc4622d,0x4b5bd0};return P[h%10];}
static void cart(int x,int y,Game*g,double dim){u32 bg=0x070914,c=0x5a5d6b,l=hue(crcn((u8*)g->code,4,0)>>7);
#define DIM(v) mixc(v,bg,dim)
 px_rect(x+3,y+4,100,64,DIM(0x05060c));px_rect(x+1,y,98,64,DIM(0x2b2d38));px_rect(x,y+3,100,54,DIM(0x2b2d38));px_rect(x+2,y+1,96,62,DIM(c));px_rect(x+1,y+4,98,52,DIM(c));px_rect(x+2,y+1,96,1,DIM(0x9da0b0));
 for(int i=0;i<5;i++)px_rect(x+30,y+3+i*2,40,1,DIM(0x3f414d));
 px_rect(x+9,y+14,82,42,DIM(0x23252e));for(int j=0;j<40;j++)px_rect(x+10,y+15+j,80,1,DIM(mixc(mixc(l,0xffffff,.28),mixc(l,0,.38),j/40.0)));for(int j=0;j<40;j++)for(int i=0;i<80;i++)if(((i+j)/7)%5==0){u32*q=&cv[(y+15+j)*240+x+10+i];if(x+10+i>=0&&x+10+i<240&&y+15+j>=0&&y+15+j<160)*q=mixc(*q,0xffffff,.10*(1-dim));}
 px_rect(x+20,y+58,60,5,DIM(0x3f414d));for(int i=0;i<14;i++)px_rect(x+22+i*4,y+59,2,4,DIM(0xd2a94a));
 /* the name, broken into up to three lines */
 char n[300];snprintf(n,sizeof n,"%s",g->name);char*q=strchr(n,'(');if(q&&q>n+1)*q=0;char ln[3][40]={"","",""};int k=0;for(char*w=strtok(n," ");w&&k<3;w=strtok(0," ")){if(ln[k][0]&&strlen(ln[k])+strlen(w)>11){if(++k==3)break;}if(ln[k][0])strcat(ln[k]," ");strncat(ln[k],w,38-strlen(ln[k]));}if(k>2)k=2;
 for(int i=0;i<=k;i++){int yy=y+34-(k+1)*6+i*12;px_text(x+11,yy+1,80,11,1,DIM(mixc(l,0,.75)),1,ln[i]);px_text(x+10,yy,80,11,1,DIM(0xffffff),1,ln[i]);}}
static double pos;
static void home_screen(int drop){px_back();char s[64];if(ng)sprintf(s,"%d / %d",sel+1,ng);px_title("GBA Native",ng?s:0);
 if(!ng){px_panel(30,50,180,56,0x232842);px_text(30,58,180,11,1,0xffffff,1,"No games yet");px_text(30,74,180,11,0,0xc4cae2,1,"Put your .gba files in the");px_text(30,87,180,11,0,0xc4cae2,1,"games folder");px_foot("Esc: options and folder");return;}
 pos+=(sel-pos)*.22;if(fabs(sel-pos)<.004)pos=sel;static int t;t++;
 for(int pass=0;pass<2;pass++)for(int i=0;i<ng;i++){double d=i-pos,a=fabs(d);if(a>2.2||(a<.5)!=pass)continue;int y=30+(int)(a>1?8:a*8)+(i==sel&&!drop?(int)(1.5*sin(t*.06)):0)+(i==sel?drop:0);cart(70+(int)floor(d*112+.5),y,&G[i],a>1?.62:a*.62);}
 if(drop){px_rect(56,118,128,28,0x15161d);px_rect(56,118,128,2,0x4a4d5c);px_rect(64,121,112,3,0);return;}
 if(sel>0)px_text(3,56,14,14,1,0xffffff,0,"\xe2\x97\x84");if(sel<ng-1)px_text(223,56,14,14,1,0xffffff,2,"\xe2\x96\xba");
 Game*g=&G[sel];px_panel(12,104,216,39,0x1a1f38);px_text(18,107,204,11,1,0xffffff,1,g->name);if(msg[0]){px_text(16,123,208,11,0,0xffc36b,1,msg);}
 else{const char*r=g->ready?"Ready to play":"First start takes a minute";px_text(18,123,204,11,0,g->ready?0x7ff0a8:0xffc36b,1,r);}
 px_foot(padkind?(padkind==PAD_SONY?"Cross: play   Options: options":"A: play   Start: options"):"Enter: play   Esc: options");}
static void insert(void){blip(1);for(int i=0;i<26&&!quit;i++){pump();home_screen(1+i*i/6);ui_show();}for(int i=0;i<8&&!quit;i++){pump();for(int k=0;k<240*160;k++)cv[k]=mixc(cv[k],0,.35);ui_show();}}
/* ---- startup: letters slide in with a color trail ---- */
static void boot(void){cv_init();const char*W="GBANATIVE";int X[9],tw=0;for(int i=0;i<9;i++){char c[2]={W[i],0};X[i]=tw;tw+=px_text(0,0,40,30,1,0,0,c)+1+(i==2?9:0);}for(int i=0;i<9;i++)X[i]+=(240-tw)/2;blip(3);DWORD t0=GetTickCount();
 while(!quit){pump();int k=nav0();DWORD t=GetTickCount()-t0;if(k||t>2300)break;double f=t>1950?(t-1950)/350.0:0;px_rect(0,0,240,160,0xf4f5fa);
  for(int i=0;i<9;i++){double u=(t-i*70.0)/620;if(u<0)continue;if(u>1)u=1;double e=1-pow(1-u,3);char c[2]={W[i],0};for(int g=3;g>=1;g--){double v=u-g*.07;if(v<=0||u>=1)continue;double ee=1-pow(1-v,3);px_text(X[i]+(int)((1-ee)*210),56,40,30,1,mixc(hue(i+g),0xf4f5fa,.25*g),0,c);}px_text(X[i]+(int)((1-e)*210),56,40,30,1,u<1?hue(i):mixc(hue(i),accent(),t>900?(t-900)/400.0>1?1:(t-900)/400.0:0),0,c);}
  if(t>1150)px_text(0,96,240,11,0,mixc(0xf4f5fa,0x6a6f86,(t-1150)/300.0>1?1:(t-1150)/300.0),1,"your games, running as programs");
  if(f>0)for(int i=0;i<240*160;i++)cv[i]=mixc(cv[i],0x070914,f>1?1:f);ui_show();}kqr=kqw;}
static int start(char*cmd,HANDLE*out){STARTUPINFOA s={sizeof s};PROCESS_INFORMATION p;HANDLE wr=0;if(out){SECURITY_ATTRIBUTES a={sizeof a,0,1};CreatePipe(out,&wr,&a,0);SetHandleInformation(*out,HANDLE_FLAG_INHERIT,0);s.dwFlags=STARTF_USESTDHANDLES;s.hStdOutput=s.hStdError=wr;}
 int ok=CreateProcessA(0,cmd,0,0,out!=0,CREATE_NO_WINDOW|CREATE_SUSPENDED,0,0,&s,&p);if(wr)CloseHandle(wr);if(!ok){if(out)CloseHandle(*out);return 0;}
 job=CreateJobObjectA(0,0);JOBOBJECT_EXTENDED_LIMIT_INFORMATION j={0};j.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;SetInformationJobObject(job,JobObjectExtendedLimitInformation,&j,sizeof j);AssignProcessToJobObject(job,p.hProcess);ResumeThread(p.hThread);CloseHandle(p.hThread);child=p.hProcess;return 1;}
static int build(Game*g){char c[3000];snprintf(c,sizeof c,"%s build.js --rom \"%s\\%s\" --out \"cache/%s\"",GetFileAttributesA("toolchain\\node.exe")==INVALID_FILE_ATTRIBUTES?"node":"toolchain\\node.exe",gamedir,g->file,g->dir);HANDLE r;if(!start(c,&r)){strcpy(msg,"Install Node.js (nodejs.org) first");return 0;}
 char buf[4096],last[300]="Starting",line[600];int bl=0,a=0,b=1,cancel=0;line[0]=0;FILE*lg=fopen("build-log.txt","w");DWORD t0=GetTickCount();
 for(;;){pump();if(nav0()==N_BACK||quit){cancel=1;break;}DWORD av=0,n;int dead=!PeekNamedPipe(r,0,0,0,&av,0);if(av){ReadFile(r,buf,sizeof buf,&n,0);if(lg)fwrite(buf,1,n,lg);for(DWORD i=0;i<n;i++){if(buf[i]=='\n'){line[bl]=0;int x,y,k=0;if(sscanf(line,"@p %d %d %n",&x,&y,&k)==2&&k){a=x;b=y?y:1;snprintf(last,sizeof last,"%s",line+k);last[strcspn(last,"\r")]=0;}bl=0;}else if(bl<599)line[bl++]=buf[i];}continue;}if(dead)break;
  static int tk;tk++;px_back();px_title(g->ready?"Updating game":"Preparing game",0);px_text(8,26,224,11,1,0xffffff,1,g->name);px_text(8,42,224,11,0,0xc4cae2,1,g->ready?"Adding code found while you played":"Turning it into a Windows program.");if(!g->ready)px_text(8,55,224,11,0,0xc4cae2,1,"Only needed the first time.");
  px_panel(28,80,184,14,0x0b0e1c);int fill=180*a/b;for(int i=0;i<fill;i+=6)px_rect(30+i,82,i+5>fill?fill-i:5,10,mixc(mixc(accent(),0xffffff,.25),0xffffff,((i/6+tk/4)%10)==0?.5:0));
  px_text(4,100,232,11,0,0xffffff,1,last);char s[80];sprintf(s,"%lu seconds",(GetTickCount()-t0)/1000);px_text(4,114,232,11,0,0x9aa2bf,1,s);px_foot("B or Esc: cancel");ui_show();}
 if(lg)fclose(lg);DWORD code=1;if(!cancel){WaitForSingleObject(child,5000);GetExitCodeProcess(child,&code);}CloseHandle(r);CloseHandle(child);CloseHandle(job);if(cancel){snprintf(msg,sizeof msg,"Canceled.");return 0;}if(code){snprintf(msg,sizeof msg,"Failed. See build-log.txt");return 0;}g->ready=1;return 1;}
static void play(Game*g){msg[0]=0;for(int tries=0;tries<2;tries++){char p[200];snprintf(p,sizeof p,"cache/%s/stale",g->dir);if((!g->ready||exists(p))&&!build(g))return;
 char c[4000];snprintf(c,sizeof c,"\"cache/%s/game.exe\" --list%s --home \"%s\" --rom \"%s\\%s\" --save \"saves/%s.sav\"",g->dir,isfull()?" --full":"",home,gamedir,g->file,g->name);if(!start(c,0)){strcpy(msg,"Could not start the game");return;}AllowSetForegroundWindow(GetProcessId(child));
 WaitForInputIdle(child,3000);ShowWindow(wnd,SW_HIDE);while(MsgWaitForMultipleObjects(1,&child,0,INFINITE,QS_ALLINPUT)!=WAIT_OBJECT_0)pump();DWORD code=0;GetExitCodeProcess(child,&code);CloseHandle(child);CloseHandle(job);
 if(code==12){g->ready=0;continue;}if(code==0){quit=1;return;}settings_load();if((code==11)!=isfull())fullscreen();if(!isfull()&&winr[2])MoveWindow(wnd,winr[0],winr[1],winr[2],winr[3],0);sdirty=2;ShowWindow(wnd,SW_SHOW);SetForegroundWindow(wnd);navold=~0ull;if(code!=10&&code!=11)strcpy(msg,"The game stopped. See log.txt");return;}}
static void choose(void){BROWSEINFOA b={0};b.hwndOwner=wnd;b.lpszTitle="Choose the folder with your .gba files";b.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;PIDLIST_ABSOLUTE i=SHBrowseForFolderA(&b);char p[MAX_PATH];if(i){if(SHGetPathFromIDListA(i,p)){snprintf(gamedir,sizeof gamedir,"%s",p);settings_save();scan();}CoTaskMemFree(i);}kqr=kqw;}
int main(void){GetModuleFileNameA(0,home,sizeof home);*strrchr(home,'\\')=0;SetCurrentDirectoryA(home);OleInitialize(0);settings_load();CreateDirectoryA("games",0);CreateDirectoryA("saves",0);CreateDirectoryA("cache",0);
 scan();mkwindow(wp,"GBA Native",0);SetForegroundWindow(wnd);boot();
 while(!quit){pump();if(rescan){rescan=0;scan();if(pos>ng)pos=0;}int n=nav0();if(n)msg[0]=0;
  if(n==N_LEFT||n==N_UP){if(sel>0){sel--;blip(0);}}else if(n==N_RIGHT||n==N_DOWN){if(sel<ng-1){sel++;blip(0);}}
  else if(n==N_OK&&ng){settings_save();insert();if(!quit)play(&G[sel]);rescan=0;}
  else if(n==N_ALT||n==N_BACK){blip(1);int o=options(0,0,0);if(o==O_QUIT)quit=1;else if(o==O_FOLDER)choose();}
  if(quit)break;home_screen(0);ui_show();}
 settings_save();return 0;}
