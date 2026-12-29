// Live translation, the game's side. A helper (translate/helper.js) reads copies of the screen, and also plays ahead with a
// hidden second copy of the game. It sends back texts, often before they appear here. For every text it sends the exact
// pixels of the original letters, so this file can tell in the same frame which text is being typed and how far it is.
#define TRN 256
typedef struct{int b[4],x1;u32 bg,ink;int arrow,tx,ty,n,seq,total;short r[8][4];char s[900];u8*m;}TRBOX;
static u32 trf[240*160];static int trnext=1,tron,trseq;static volatile LONG trbusy,trdead;static char trrom[1200];
static HANDLE trin_,trout_,trev,trjob;static CRITICAL_SECTION trcs;static TRBOX tre[TRN];static u32 trpic[240*160];static u8 trmask[240*160];
static int tr_installed(void){return GetFileAttributesA("translate\\helper.js")!=INVALID_FILE_ATTRIBUTES&&GetFileAttributesA("translate\\model\\model.enpt.intgemm.alphas.bin")!=INVALID_FILE_ATTRIBUTES;}
static DWORD WINAPI tr_writer(void*x){for(;;){WaitForSingleObject(trev,INFINITE);DWORD n;u32 h[2]={0x4d524647,trnext++};if(!WriteFile(trin_,h,8,&n,0)||!WriteFile(trin_,trf,sizeof trf,&n,0)){trdead=1;return 0;}InterlockedExchange(&trbusy,0);}}
/* one line per text: B x0 y0 x1 y1 bg ink arrow tx ty n, n line rectangles, letter pixels of the box in hex, text (may be empty) */
static void tr_line(char*l){TRBOX b={0};int at=0;if(sscanf(l,"B %d %d %d %d %u %u %d %d %d %d%n",b.b,b.b+1,b.b+2,b.b+3,&b.bg,&b.ink,&b.arrow,&b.tx,&b.ty,&b.n,&at)<10||b.n<1||b.n>8||b.b[0]<0||b.b[1]<0||b.b[2]>240||b.b[3]>160||b.b[0]>=b.b[2]||b.b[1]>=b.b[3])return;
 char*p=l+at;for(int j=0;j<b.n;j++)for(int q=0;q<4;q++){int v=strtol(p,&p,10);b.r[j][q]=v<0?0:v>(q&1?160:240)?(q&1?160:240):v;}while(*p==' ')p++;b.m=calloc(1,240*160);if(!b.m)return;
 for(int y=b.b[1];y<b.b[3];y++)for(int x=b.b[0];x<b.b[2];x+=4){int c=*p++,v=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;if(v<0){free(b.m);return;}for(int k=0;k<4&&x+k<b.b[2];k++)if(v>>k&1){b.m[y*240+x+k]=1;b.total++;}}
 if(*p==' ')p++;snprintf(b.s,sizeof b.s,"%s",p);if(!b.total){free(b.m);return;}
 EnterCriticalSection(&trcs);int at2=-1;for(int i=0;i<TRN;i++)if(tre[i].m&&tre[i].total==b.total&&!memcmp(tre[i].b,b.b,sizeof b.b)&&tre[i].ink==b.ink&&!memcmp(tre[i].m,b.m,240*160))at2=i;
 if(at2<0){at2=0;for(int i=0;i<TRN;i++){if(!tre[i].m){at2=i;break;}if(tre[i].seq<tre[at2].seq)at2=i;}}free(tre[at2].m);b.seq=++trseq;tre[at2]=b;LeaveCriticalSection(&trcs);}
static DWORD WINAPI tr_reader(void*x){static char l[32768];int k=0;static char buf[8192];DWORD n;while(ReadFile(trout_,buf,sizeof buf,&n,0)&&n)for(DWORD i=0;i<n;i++){if(buf[i]!='\n'){if(k<sizeof l-1)l[k++]=buf[i];continue;}l[k]=0;k=0;tr_line(l);}trdead=1;return 0;}
static void tr_start(const char*data,const char*name){tron=-1;if(!tr_installed())return;SECURITY_ATTRIBUTES sa={sizeof sa,0,1};HANDLE cr,cw;if(!CreatePipe(&cr,&trin_,&sa,1<<20)||!CreatePipe(&trout_,&cw,&sa,0))return;SetHandleInformation(trin_,HANDLE_FLAG_INHERIT,0);SetHandleInformation(trout_,HANDLE_FLAG_INHERIT,0);
 STARTUPINFOA s={sizeof s};PROCESS_INFORMATION p;s.dwFlags=STARTF_USESTDHANDLES;s.hStdInput=cr;s.hStdOutput=cw;HANDLE lg=s.hStdError=CreateFileA("translate-log.txt",GENERIC_WRITE,FILE_SHARE_READ,&sa,CREATE_ALWAYS,0,0);
 char exe[1024];GetModuleFileNameA(0,exe,sizeof exe);static char c[6000];snprintf(c,sizeof c,"%s translate/helper.js \"%s\" \"%s\" \"%s\" \"%s\" gba-native-%lu",GetFileAttributesA("toolchain\\node.exe")==INVALID_FILE_ATTRIBUTES?"node":"toolchain\\node.exe",data,name,exe,trrom,GetCurrentProcessId());int ok=CreateProcessA(0,c,0,0,1,CREATE_NO_WINDOW|CREATE_SUSPENDED|BELOW_NORMAL_PRIORITY_CLASS,0,0,&s,&p);CloseHandle(cr);CloseHandle(cw);CloseHandle(lg);if(!ok)return;
 trjob=CreateJobObjectA(0,0);JOBOBJECT_EXTENDED_LIMIT_INFORMATION j={0};j.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;SetInformationJobObject(trjob,JobObjectExtendedLimitInformation,&j,sizeof j);AssignProcessToJobObject(trjob,p.hProcess);ResumeThread(p.hThread);CloseHandle(p.hThread);CloseHandle(p.hProcess);
 InitializeCriticalSection(&trcs);trev=CreateEventA(0,0,0,0);CloseHandle(CreateThread(0,0,tr_writer,0,0,0));CloseHandle(CreateThread(0,0,tr_reader,0,0,0));tron=1;}
static void tr_fill(const TRBOX*b,int x0,int y0,int x1,int y1){if(x0<b->b[0])x0=b->b[0];if(y0<b->b[1])y0=b->b[1];if(x1>b->b[2])x1=b->b[2];if(y1>b->b[3])y1=b->b[3];for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){trmask[y*240+x]=1;cv[y*240+x]=b->bg;}}
static HFONT tr_font(int size){static HFONT f[20];if(!f[size])f[size]=CreateFontW(-size,0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,NONANTIALIASED_QUALITY,0,L"Tahoma");return f[size];}
/* breaks the text into lines that fit, with smaller letters if there is no other way, and draws the first part of it */
static void tr_draw(const TRBOX*b,int now){static wchar_t t[900];MultiByteToWideChar(CP_UTF8,0,b->s,-1,t,900);int len=wcslen(t),big=b->r[0][3]-b->r[0][1]+2,W=b->b[2]-4-b->tx,H=b->b[3]-b->b[1]-2,st[12],en[12],nl=0,size,pitch,full=now*50>=b->total*49,show=full?len:(len*now+b->total-1)/b->total;SIZE z;HGDIOBJ o=SelectObject(cdc,tr_font(11));
 for(size=big<11?11:big>14?14:big;;size--){SelectObject(cdc,tr_font(size));pitch=size+2;nl=0;int i=0;while(i<len&&nl<12){int e=i,k=i;while(k<len){int q=k;while(q<len&&t[q]!=' ')q++;GetTextExtentPoint32W(cdc,t+i,q-i,&z);if(z.cx>W&&e>i)break;e=q;k=q;while(k<len&&t[k]==' ')k++;if(z.cx>W)break;}st[nl]=i;en[nl++]=e;i=k;if(k==e&&i<len)i=e;while(i<len&&t[i]==' ')i++;}if(nl*pitch<=H||size==8)break;}
 for(int i=0;i<b->n;i++)tr_fill(b,b->r[i][0]-2,b->r[i][1]-2,b->r[i][2]+3,b->r[i][3]+3);
 if(b->arrow){const short*q=b->r[b->n-1];tr_fill(b,q[2],q[1]-3,q[2]+16,q[3]+5);}
 int y=b->ty-2;if(y+nl*pitch>b->b[3]-1)y=b->b[3]-1-nl*pitch;if(y<b->b[1]+1)y=b->b[1]+1;SetTextColor(cdc,RGB(b->ink>>16&255,b->ink>>8&255,b->ink&255));
 for(int i=0;i<nl&&st[i]<show;i++){int e=en[i]<show?en[i]:show;GetTextExtentPoint32W(cdc,t+st[i],e-st[i],&z);GdiFlush();tr_fill(b,b->tx-1,y,b->tx+z.cx+2,y+pitch);TextOutW(cdc,b->tx,y-1,t+st[i],e-st[i]);GdiFlush();if(i==nl-1&&full&&b->arrow){int ax=b->tx+z.cx+4;if(ax+8<b->b[2]){tr_fill(b,ax-1,y+3,ax+8,y+9);for(int r=0;r<4;r++)px_rect(ax+r,y+4+r,7-2*r,1,0xd83030);}}y+=pitch;}
 SelectObject(cdc,o);GdiFlush();}
/* how much of text b is on the screen now, in pixels; 0 when the screen shows something else */
static int tr_match(const TRBOX*b,const u32*f){int in=0,out=0,far_=0,bg=0,all=0;for(int x=b->tx;x<b->b[2];x+=3)bg+=f[(b->ty>0?b->ty-1:0)*240+x]==b->bg;if(bg*6<b->b[2]-b->tx)return 0;bg=0;for(int y=b->b[1];y<b->b[3];y++){int row=0;for(int k=0;k<b->n;k++)if(y>=b->r[k][1]&&y<b->r[k][3])row=b->r[k][2];for(int x=b->tx;x<b->b[2];x++){int q=y*240+x;u32 c=f[q];all++;if(c==b->bg)bg++;else if(c==b->ink){if(b->m[q])in++;else if(x<row)out++;else far_++;}}if(out>3||far_>40)return 0;}if(!in||bg*2<=all)return 0;
 /* letters come in reading order: nothing may be missing before the last one */
 int miss=0,got=in;for(int k=0;k<b->n&&got;k++){int here=0,mx=-1;for(int p=0;p<2;p++)for(int y=b->r[k][1];y<b->r[k][3];y++)for(int x=b->r[k][0];x<b->r[k][2];x++){int q=y*240+x;if(!b->m[q])continue;if(f[q]==b->ink){if(!p){here++;if(x>mx)mx=x;}}else if(p&&(got>here||x<mx-1))miss++;}if(miss>3)return 0;got-=here;}
 return in;}
static int tr_blank(const TRBOX*b,const u32*f){int bg=0,all=0;for(int y=b->b[1];y<b->b[3];y++)for(int x=b->tx;x<b->b[2];x++){all++;bg+=f[y*240+x]==b->bg;}return bg*2>all;}
/* returns the picture to show: the game's own, or a copy with translated text */
static const u32*tr_pic(const u32*f,const char*data,const char*name){static int tick;if(!ui_lang)return f;if(!tron)tr_start(data,name);if(tron<0||trdead)return f;
 if(++tick%3==0&&!trbusy){memcpy(trf,f,sizeof trf);trbusy=1;SetEvent(trev);}
 static struct{int seq,t;TRBOX b;}was[8];static int still,lastk;int used[8]={0},any=0;cv_init();memset(trmask,0,sizeof trmask);EnterCriticalSection(&trcs);
 /* candidates that fit the screen; for each place keep one: the text already shown there, then the next expected one */
 static TRBOX*pick[8];static int amt[8];int np=0,sum=0;for(int i=0;i<TRN;i++){TRBOX*b=&tre[i];if(!b->m)continue;int k=tr_match(b,f);if(!k)continue;sum+=k;int s=0;for(;s<np;s++){TRBOX*c=pick[s];if(b->b[0]<c->b[2]&&c->b[0]<b->b[2]&&b->b[1]<c->b[3]&&c->b[1]<b->b[3])break;}
  if(s==np){if(np<8){pick[np]=b;amt[np++]=k;}continue;}int last=0;for(int w=0;w<8;w++)if(was[w].seq&&was[w].b.b[1]<b->b[3]&&b->b[1]<was[w].b.b[3])last=was[w].seq;TRBOX*c=pick[s];int fb_=k==b->total,fc=amt[s]==c->total;if(still<=30)fb_^=1,fc^=1;int db=b->seq-last,dc=c->seq-last;if(db<0)db=100000-db;if(dc<0)dc=100000-dc;if(k>amt[s]||(k==amt[s]&&(fb_>fc||(fb_==fc&&db<dc)))){pick[s]=b;amt[s]=k;}}
 if(sum==lastk)still++;else still=0;lastk=sum;/* while letters still come in, prefer the text that goes on; when they stop, the one that ends here */
 for(int s=0;s<np;s++){TRBOX*b=pick[s];int w=-1;for(int i=0;i<8;i++)if(was[i].seq&&was[i].b.b[1]<b->b[3]&&b->b[1]<was[i].b.b[3])w=i;if(w<0)for(int i=0;i<8;i++)if(!was[i].seq){w=i;break;}if(w<0)continue;used[w]=1;if(!b->s[0]){was[w].seq=0;continue;}was[w].seq=b->seq;was[w].t=0;was[w].b=*b;was[w].b.m=0;tr_draw(b,amt[s]);any=1;}
 LeaveCriticalSection(&trcs);
 /* between two texts, while lines scroll, the box stays empty for a moment instead of flashing the original */
 for(int w=0;w<8;w++)if(was[w].seq&&!used[w]){TRBOX*b=&was[w].b;if(++was[w].t>20||!tr_blank(b,f)){was[w].seq=0;continue;}for(int y=b->b[1];y<b->b[3];y++)for(int x=b->tx;x<b->b[2];x++)if(f[y*240+x]==b->ink)tr_fill(b,x-1,y-1,x+2,y+2);any=1;}
 if(!any)return f;for(int i=0;i<240*160;i++)trpic[i]=trmask[i]?cv[i]:f[i];return trpic;}
