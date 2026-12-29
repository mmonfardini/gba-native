// Shared by the game window and the game list: the console look, settings, controls, controllers, menus.
#pragma once
#include "cpu.h"
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static HWND wnd;static int quit;
static int filt=2,ui_color=0,ui_frame=1,ui_sound=1,ui_lang=0,winr[4];static char gamedir[1024]="games";
static const char*FN[3]={"Original","Light","Full"};
#define NCOL 8
static const struct{const char*n;u32 c;}SHELL[NCOL]={{"Indigo",0x5a50a6},{"Arctic",0xdfe2ea},{"Glacier",0x6fa9cf},{"Fuchsia",0xc03678},{"Orange",0xee8420},{"Black",0x2c2d35},{"Platinum",0xa9adb9},{"Forest",0x2f8a5b}};
/* ---- controls. Order matches the console's button register ---- */
static const char*BN[10]={"A","B","Select","Start","Right","Left","Up","Down","R","L"};
static const int KD[10]={'X','Z',VK_BACK,VK_RETURN,VK_RIGHT,VK_LEFT,VK_UP,VK_DOWN,'S','A'};
enum{P_A,P_B,P_X,P_Y,P_L1,P_R1,P_L2,P_R2,P_BACK,P_START,P_L3,P_R3,P_UP,P_DOWN,P_LEFT,P_RIGHT,P_HOME,P_TOUCH,P_RAW=32};
static const int PD[10]={P_A,P_B,P_BACK,P_START,P_RIGHT,P_LEFT,P_UP,P_DOWN,P_R1,P_L1};
static int kb[10],pb[10];
static void controls_default(void){memcpy(kb,KD,sizeof kb);memcpy(pb,PD,sizeof pb);}
static void settings_load(void){controls_default();FILE*f=fopen("settings.cfg","r");if(!f)return;char l[1200];while(fgets(l,sizeof l,f)){l[strcspn(l,"\r\n")]=0;int i,a,b,c,d;if(sscanf(l,"smoothing=%d",&a)==1&&a>=0&&a<3)filt=a;else if(sscanf(l,"color=%d",&a)==1&&a>=0&&a<NCOL)ui_color=a;else if(sscanf(l,"frame=%d",&a)==1)ui_frame=!!a;else if(sscanf(l,"sound=%d",&a)==1)ui_sound=!!a;else if(sscanf(l,"language=%d",&a)==1)ui_lang=a==1;else if(sscanf(l,"window=%d,%d,%d,%d",&a,&b,&c,&d)==4&&c>200&&d>150){winr[0]=a;winr[1]=b;winr[2]=c;winr[3]=d;}
 else if(!strncmp(l,"games=",6)&&l[6])snprintf(gamedir,sizeof gamedir,"%s",l+6);else if(sscanf(l,"button%d=%d,%d",&i,&a,&b)==3&&i>=0&&i<10&&a>=0&&a<256&&b>=0&&b<64){kb[i]=a;pb[i]=b;}}fclose(f);}
static int isfull(void){return wnd&&!(GetWindowLong(wnd,GWL_STYLE)&WS_OVERLAPPEDWINDOW);}
static void settings_save(void){if(wnd&&!isfull()&&!IsIconic(wnd)&&!IsZoomed(wnd)){RECT r;GetWindowRect(wnd,&r);winr[0]=r.left;winr[1]=r.top;winr[2]=r.right-r.left;winr[3]=r.bottom-r.top;}
 FILE*f=fopen("settings.cfg","w");if(!f)return;fprintf(f,"smoothing=%d\ncolor=%d\nframe=%d\nsound=%d\nlanguage=%d\nwindow=%d,%d,%d,%d\ngames=%s\n",filt,ui_color,ui_frame,ui_sound,ui_lang,winr[0],winr[1],winr[2],winr[3],gamedir);for(int i=0;i<10;i++)fprintf(f,"button%d=%d,%d\n",i,kb[i],pb[i]);fclose(f);}
/* ---- controllers: Xbox pads through XInput; DualShock 4, DualSense and others through the Windows joystick API ---- */
enum{PAD_NONE,PAD_XBOX,PAD_SONY,PAD_OTHER};static int padkind;
typedef unsigned long long PADS;
typedef struct{WORD b;BYTE lt,rt;SHORT lx,ly,rx,ry;}XPAD;typedef struct{DWORD n;XPAD p;}XST;static DWORD(WINAPI*xget)(DWORD,XST*);
#define PB(n) (1ull<<(n))
static PADS joydecode(const JOYINFOEX*j,int sony){PADS v=0;static const int S[14]={P_X,P_A,P_B,P_Y,P_L1,P_R1,P_L2,P_R2,P_BACK,P_START,P_L3,P_R3,P_HOME,P_TOUCH};
 for(int i=0;i<32;i++)if(j->dwButtons>>i&1){if(sony){if(i<14)v|=PB(S[i]);}else v|=PB(P_RAW+i);}
 if(j->dwPOV<36000){int a=j->dwPOV/4500;if(a==7||a<=1)v|=PB(P_UP);if(a>=1&&a<=3)v|=PB(P_RIGHT);if(a>=3&&a<=5)v|=PB(P_DOWN);if(a>=5&&a<=7)v|=PB(P_LEFT);}
 if(j->dwXpos<16000)v|=PB(P_LEFT);if(j->dwXpos>49500)v|=PB(P_RIGHT);if(j->dwYpos<16000)v|=PB(P_UP);if(j->dwYpos>49500)v|=PB(P_DOWN);return v;}
static PADS padread(void){static int init,wait,xi=-1,ji=-1,sony;if(!init){init=1;HMODULE m=LoadLibraryA("xinput1_4.dll");if(m)xget=(void*)GetProcAddress(m,"XInputGetState");}
 XST s;JOYINFOEX j={sizeof j,JOY_RETURNALL};
 if(xi>=0&&xget(xi,&s))xi=-1,wait=0;if(ji>=0&&joyGetPosEx(ji,&j))ji=-1,wait=0;
 if(xi<0&&ji<0&&--wait<=0){wait=120;if(xget)for(int i=0;i<4&&xi<0;i++)if(!xget(i,&s))xi=i;
  static int n;if(xi<0){if(n++)joyConfigChanged(0);for(int i=0;i<16&&ji<0;i++){JOYCAPSA c;j.dwSize=sizeof j;j.dwFlags=JOY_RETURNALL;if(!joyGetPosEx(i,&j)&&!joyGetDevCapsA(i,&c,sizeof c)){ji=i;sony=c.wMid==0x054c;}}}}
 if(xi>=0){WORD b=s.p.b;PADS v=0;static const struct{WORD m;int p;}X[]={{0x1000,P_A},{0x2000,P_B},{0x4000,P_X},{0x8000,P_Y},{0x100,P_L1},{0x200,P_R1},{0x20,P_BACK},{0x10,P_START},{0x40,P_L3},{0x80,P_R3},{1,P_UP},{2,P_DOWN},{4,P_LEFT},{8,P_RIGHT}};
  for(int i=0;i<14;i++)if(b&X[i].m)v|=PB(X[i].p);if(s.p.lt>100)v|=PB(P_L2);if(s.p.rt>100)v|=PB(P_R2);if(s.p.lx>12000)v|=PB(P_RIGHT);if(s.p.lx<-12000)v|=PB(P_LEFT);if(s.p.ly>12000)v|=PB(P_UP);if(s.p.ly<-12000)v|=PB(P_DOWN);padkind=PAD_XBOX;return v;}
 if(ji>=0){padkind=sony?PAD_SONY:PAD_OTHER;return joydecode(&j,sony);}padkind=PAD_NONE;return 0;}
static void padname(int p,char*o){static const char*X[18]={"A","B","X","Y","LB","RB","LT","RT","Back","Start","L stick","R stick","Up","Down","Left","Right","Guide","-"},*S[18]={"Cross","Circle","Square","Triangle","L1","R1","L2","R2","Share","Options","L3","R3","Up","Down","Left","Right","PS","Touchpad"};
 if(p>=P_RAW)sprintf(o,"Button %d",p-P_RAW+1);else if(p<18)strcpy(o,padkind==PAD_SONY?S[p]:X[p]);else strcpy(o,"-");}
static void keyname(int k,char*o){UINT sc=MapVirtualKeyA(k,0)<<16;if((k>=VK_PRIOR&&k<=VK_DOWN)||k==VK_INSERT||k==VK_DELETE||k==VK_RCONTROL||k==VK_RMENU||k==VK_DIVIDE)sc|=1<<24;wchar_t w[40]=L"";if(k==VK_BACK)wcscpy(w,L"Backspace");else if(k==VK_RETURN)wcscpy(w,L"Enter");else if(k==VK_SPACE)wcscpy(w,L"Space");else GetKeyNameTextW(sc,w,40);if(!w[0])swprintf(w,40,L"Key %d",k);WideCharToMultiByte(CP_UTF8,0,w,-1,o,60,0,0);}
static int mbtn;/* console buttons held with the mouse */
/* the console never sees opposite directions at once */
static unsigned gamekeys(PADS p){unsigned v=mbtn;int f=GetForegroundWindow()==wnd;for(int i=0;i<10;i++)if(f&&((GetAsyncKeyState(kb[i])&0x8000)||(p>>pb[i]&1)))v|=1u<<i;if((v&0x30)==0x30)v&=~0x30u;if((v&0xc0)==0xc0)v&=~0xc0u;return v;}
/* ---- smoothing filter: finds diagonal edges (xBR-style rules) and redraws each pixel as 4x4 ---- */
static u32 big[960*640];static s16 yy[164*244],uu[164*244],vv[164*244];static u32 pp[164*244];static u8 cov[4][4][16];
static inline int cd(int a,int b){return abs(yy[a]-yy[b])*3+abs(uu[a]-uu[b])+abs(vv[a]-vv[b]);}
static void covinit(void){for(int s=0;s<4;s++)for(int c=0;c<4;c++)for(int p=0;p<16;p++){int n=0;for(int k=0;k<64;k++){double x=((p&3)+((k&7)+.5)/8)/4,y=((p>>2)+((k>>3)+.5)/8)/4,t;/* corners: 0 bottom right, 1 top right, 2 top left, 3 bottom left */
 for(int i=0;i<c;i++){t=x;x=1-y;y=t;}
 n+=x+y>1.5||((s&1)&&y+x/2>1)||((s&2)&&y+2*x>2);}cov[s][c][p]=n*4>255?255:n*4;}}
static void smooth(const u32*fb,int lv){static int init;if(!init){covinit();init=1;}
 for(int y=0;y<164;y++)for(int x=0;x<244;x++){int sx=x-2,sy=y-2;sx=sx<0?0:sx>239?239:sx;sy=sy<0?0:sy>159?159:sy;u32 c=fb[sy*240+sx];int r=c>>16&255,g=c>>8&255,b=c&255,i=y*244+x;pp[i]=c;yy[i]=(77*r+150*g+29*b)>>8;uu[i]=(b-yy[i])/2;vv[i]=(r-yy[i])/2;}
 /* right and down directions for each corner, rotated a quarter turn each time */
 static const int DR[4]={1,-244,-1,244},DD[4]={244,1,-244,-1};
 for(int y=0;y<160;y++)for(int x=0;x<240;x++){int e=(y+2)*244+x+2;u32 o[16];for(int i=0;i<16;i++)o[i]=pp[e];
  if(pp[e]!=pp[e+1]||pp[e]!=pp[e-1]||pp[e]!=pp[e+244]||pp[e]!=pp[e-244])for(int c=0;c<4;c++){int r=DR[c],d=DD[c];
   int F=e+r,H=e+d,I=F+d,B=e-d,D=e-r,C=F-d,G=H-r;if(pp[e]==pp[F]||pp[e]==pp[H])continue;int F4=F+r,I4=I+r,H5=H+d,I5=I+d;
#define EQ(a,b) (cd(a,b)<45)
   if(cd(e,C)+cd(e,G)+cd(I,F4)+cd(I,H5)+4*cd(H,F)>=cd(H,D)+cd(H,I5)+cd(F,I4)+cd(F,B)+4*cd(e,I))continue;
   if(!((!EQ(F,B)&&!EQ(F,C))||(!EQ(H,D)&&!EQ(H,G))||(EQ(e,I)&&((!EQ(F,F4)&&!EQ(F,I4))||(!EQ(H,H5)&&!EQ(H,I5))))||EQ(e,G)||EQ(e,C)))continue;
   int s=0;if(lv>1){int k=cd(F,G),l=cd(H,C);if(2*k<=l&&pp[e]!=pp[G]&&pp[D]!=pp[G])s|=1;if(k>=2*l&&pp[e]!=pp[C]&&pp[B]!=pp[C])s|=2;}
   u32 n=pp[cd(e,F)<=cd(e,H)?F:H];const u8*m=cov[s][c];
   for(int i=0;i<16;i++)if(m[i]){u32 a=m[i]+(m[i]>>7),q=o[i];o[i]=(((q&0xff00ff)*(256-a)+(n&0xff00ff)*a)>>8&0xff00ff)|(((q&0xff00)*(256-a)+(n&0xff00)*a)>>8&0xff00);}}
  u32*w=big+y*4*960+x*4;for(int i=0;i<4;i++)memcpy(w+i*960,o+i*4,16);}}
/* ---- the console body: antialiased shapes drawn once per size and color ---- */
#define VW 1200
#define VH 720
#define SX 240
#define SY 108
static HDC sdc[2];static HBITMAP sbm[2];static u32*spx[2];static int sw,sh_,sdirty=1,sled;static double sk,sox,soy;
static u32 mixc(u32 a,u32 b,double t){int r=0;for(int s=0;s<24;s+=8){int x=a>>s&255,y=b>>s&255;r|=(int)(x+(y-x)*t+.5)<<s;}return r;}
static void rr(int b,double x,double y,double w,double h,double r,u32 c0,u32 c1,double al,double soft){x=x*sk+sox;y=y*sk+soy;w*=sk;h*=sk;r*=sk;double so=soft>0?soft*sk:1;int x0=x-so,x1=x+w+so+1,y0=y-so,y1=y+h+so+1;if(x0<0)x0=0;if(y0<0)y0=0;if(x1>sw)x1=sw;if(y1>sh_)y1=sh_;
 for(int j=y0;j<y1;j++){double t=(j+.5-y)/h;u32 c=mixc(c0,c1,t<0?0:t>1?1:t);u32*o=spx[b]+j*sw;double qy=fabs(j+.5-y-h/2)-h/2+r;for(int i=x0;i<x1;i++){double qx=fabs(i+.5-x-w/2)-w/2+r,d=(qx>0&&qy>0?sqrt(qx*qx+qy*qy):qx>qy?qx:qy)-r,a=.5-d/so;if(a<=0)continue;if(a>1)a=1;a*=al;o[i]=a>.996?c:mixc(o[i],c,a);}}}
static void stext(int b,double x,double y,double w,double px,u32 c,const wchar_t*s,int al,int sp){HFONT f=CreateFontW(-(int)(px*sk+.5),0,0,0,700,1,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Segoe UI");HGDIOBJ o=SelectObject(sdc[b],f);SetBkMode(sdc[b],TRANSPARENT);SetTextColor(sdc[b],RGB(c>>16&255,c>>8&255,c&255));SetTextCharacterExtra(sdc[b],(int)(sp*sk));x-=al==1?sp*(double)wcslen(s)/2:al==2?sp*(double)wcslen(s)+3:0;RECT r={x*sk+sox,y*sk+soy,(x+w)*sk+sox,(y+px*1.5)*sk+soy};DrawTextW(sdc[b],s,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOCLIP|(al==1?DT_CENTER:al==2?DT_RIGHT:0));SelectObject(sdc[b],o);DeleteObject(f);GdiFlush();}
static u32 bgc(int j){return mixc(0x232634,0x0f1118,(double)j/sh_);}
static void shoulder(int b,int i,int p){double x=i?880:80,y=p?42:34;rr(b,x,y,240,120,38,p?0x8f92a1:0xf0f1f6,p?0x7f8291:0x8b8e9c,1,0);rr(b,x+3,y+3,234,114,35,p?0xa4a7b4:0xd3d5df,0x8b8e9c,1,0);stext(b,x+(i?-40:40),y+5,240,14,0x4a4c58,i?L"R":L"L",1,0);}
static void shell_base(void){u32 c=SHELL[ui_color].c;int lum=(c>>16&255)*3+(c>>8&255)*6+(c&255);u32 ink=lum>1500?mixc(c,0,.55):mixc(c,0xffffff,.55);
 for(int j=0;j<sh_;j++){u32 v=bgc(j);for(int i=0;i<sw;i++)spx[0][j*sw+i]=v;}
 rr(0,40,90,1120,610,170,0,0,.55,60);
 for(int i=0;i<2;i++)shoulder(0,i,0);
 rr(0,22,62,1156,622,165,mixc(c,0xffffff,.45),mixc(c,0,.38),1,0);rr(0,26,67,1148,612,161,mixc(c,0xffffff,.16),mixc(c,0,.14),1,0);
 rr(0,196,80,808,576,46,mixc(c,0,.35),mixc(c,0xffffff,.12),1,0);rr(0,200,84,800,568,43,0x1c1d25,0x0c0d12,1,0);rr(0,SX-4,SY-4,728,488,5,0,0x000000,1,0);
 stext(0,200,601,800,25,0xc9ccda,L"GBA NATIVE",1,6);
 rr(0,38,198,148,148,74,mixc(c,0,.28),mixc(c,0xffffff,.10),1,0);rr(0,41,201,142,142,71,mixc(c,0,.10),mixc(c,0,.10),1,0);
 for(int i=0;i<2;i++)rr(0,i?1008:1076,i?247:195,84,84,42,mixc(c,0,.28),mixc(c,0xffffff,.10),1,0);
 stext(0,40,411,92,13,ink,L"START",2,1);stext(0,40,461,92,13,ink,L"SELECT",2,1);
 for(int i=0;i<6;i++)rr(0,1030+i*4,430+i*17,100,7,3.5,mixc(c,0,.62),mixc(c,0,.45),1,0);
 stext(0,1018,128,76,11,ink,L"POWER",2,1);}
static void shell_buttons(unsigned k){memcpy(spx[1],spx[0],sw*sh_*4);u32 c=SHELL[ui_color].c;
 for(int i=0;i<2;i++)if(k>>(i?8:9)&1){/* pressed: redraw it lower, then put the body back in front */
  int x0=sox+(i?876:76)*sk,x1=sox+(i?1126:326)*sk,y0=soy+28*sk,y1=soy+164*sk;if(x0<0)x0=0;if(y0<0)y0=0;if(x1>sw)x1=sw;if(y1>sh_)y1=sh_;for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++)spx[1][y*sw+x]=bgc(y);shoulder(1,i,1);
  double r=165*sk,bw=1156*sk,bh=622*sk;for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){double qx=fabs(x+.5-sox-22*sk-bw/2)-bw/2+r,qy=fabs(y+.5-soy-62*sk-bh/2)-bh/2+r,d=(qx>0&&qy>0?sqrt(qx*qx+qy*qy):qx>qy?qx:qy)-r,a=.5-d;if(a>0)spx[1][y*sw+x]=mixc(spx[1][y*sw+x],spx[0][y*sw+x],a>1?1:a);}}
 u32 d0=0x4a4c58,d1=0x2a2b34;double cx=112,cy=272;rr(1,cx-22,cy-60+3,44,120,9,0x15161b,0x15161b,.6,4);rr(1,cx-60,cy-22+3,120,44,9,0x15161b,0x15161b,.6,4);rr(1,cx-22,cy-60,44,120,8,d0,d1,1,0);rr(1,cx-60,cy-22,120,44,8,mixc(d0,d1,.3),mixc(d0,d1,.7),1,0);rr(1,cx-13,cy-13,26,26,13,d1,d0,1,0);
 static const int DX[4]={1,-1,0,0},DY[4]={0,0,-1,1};for(int i=0;i<4;i++){double x=cx+DX[i]*42,y=cy+DY[i]*42;if(k>>(4+i)&1)rr(1,x-18,y-18,36,36,8,0x8f93ff,0x6f73ee,.75,0);else rr(1,x-(DX[i]?2:9),y-(DX[i]?9:2),DX[i]?4:18,DX[i]?18:4,2,0x15161b,0x15161b,.7,0);}
 for(int i=0;i<2;i++){int p=k>>i&1;double x=i?1050:1118,y=(i?289:237)+(p?3:0);if(!p)rr(1,x-35,y-31,70,70,35,0x101116,0x101116,.5,6);rr(1,x-35,y-35,70,70,35,p?0x9a9dad:0xe3e5ee,p?0x85889a:0x9b9eae,1,0);rr(1,x-31,y-31,62,62,31,p?0x9396a8:0xc4c7d4,p?0x9fa2b3:0xd3d6e1,1,0);stext(1,x-35,y-20,70,26,0x4d4f5e,i?L"B":L"A",1,0);}
 for(int i=0;i<2;i++){int p=k>>(i?2:3)&1;double y=i?472:422;rr(1,143,y-13,28,28,14,mixc(c,0,.4),mixc(c,0,.2),1,0);rr(1,145,y-11+(p?1:0),24,24,12,p?0x777a88:0xb4b7c4,p?0x8b8e9c:0x868997,1,0);}
 u32 l=sled?0xffb03a:0x5df08a;rr(1,1094,126,28,28,14,l,l,.35,12);rr(1,1102,134,12,12,6,mixc(l,0xffffff,.6),l,1,0);}
static void shell_size(int w,int h){if(w==sw&&h==sh_&&spx[0])return;for(int i=0;i<2;i++){if(sbm[i]){DeleteDC(sdc[i]);DeleteObject(sbm[i]);}BITMAPINFO b={{sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB}};sdc[i]=CreateCompatibleDC(0);sbm[i]=CreateDIBSection(0,&b,DIB_RGB_COLORS,(void**)&spx[i],0,0);SelectObject(sdc[i],sbm[i]);}sw=w;sh_=h;sk=w*VH<h*VW?w/(double)VW:h/(double)VH;sox=(w-VW*sk)/2;soy=(h-VH*sk)/2;sdirty=2;}
static int hitbtn(int mx,int my){if(!ui_frame||isfull()||sk<=0)return 0;double x=(mx-sox)/sk,y=(my-soy)/sk;
#define NEARTO(cx,cy,r) ((x-(cx))*(x-(cx))+(y-(cy))*(y-(cy))<(r)*(r))
 if(NEARTO(1118,237,38))return 1;if(NEARTO(1050,289,38))return 2;if(NEARTO(157,473,18))return 4;if(NEARTO(157,423,18))return 8;if(y<68&&y>30){if(x>80&&x<320)return 512;if(x>880&&x<1120)return 256;}
 double dx=x-112,dy=y-272;if(fabs(dx)<64&&fabs(dy)<64&&(fabs(dx)>12||fabs(dy)>12))return fabs(dx)>fabs(dy)?(dx>0?16:32):(dy<0?64:128);return 0;}
/* ---- putting a 240x160 picture in the window, inside the console or alone ---- */
/* our own bilinear scaler: much faster than the one in Windows */
static u32*scb;static int scn;
static const u32*scale4(int w,int h){static int*xi,xw;if(w*h>scn){scb=realloc(scb,(scn=w*h)*4);}if(w!=xw){xi=realloc(xi,w*sizeof(int));xw=w;for(int i=0;i<w;i++){int v=(int)((i+.5)*960/w*256-128);xi[i]=v<0?0:v>958*256+255?958*256+255:v;}}
 for(int j=0;j<h;j++){int v=(int)((j+.5)*640/h*256-128);v=v<0?0:v>638*256+255?638*256+255:v;const u32*a=big+(v>>8)*960,*b=a+960;u32 fy=v&255,*o=scb+j*w;for(int i=0;i<w;i++){int x=xi[i]>>8;u32 fx=xi[i]&255,p=a[x],q=a[x+1],r=b[x],s=b[x+1];if(p==q&&p==r&&p==s){o[i]=p;continue;}
  u32 t1=((p&0xff00ff)*(256-fx)+(q&0xff00ff)*fx)>>8&0xff00ff,t2=((p>>8&255)*(256-fx)+(q>>8&255)*fx)>>8,b1=((r&0xff00ff)*(256-fx)+(s&0xff00ff)*fx)>>8&0xff00ff,b2=((r>>8&255)*(256-fx)+(s>>8&255)*fx)>>8;
  o[i]=((t1*(256-fy)+b1*fy)>>8&0xff00ff)|((t2*(256-fy)+b2*fy)>>8)<<8;}}return scb;}
static const u32*lastpic;static u32 blackpic[240*160];
static void present(const u32*pic){lastpic=pic;RECT r;GetClientRect(wnd,&r);int W=r.right,H=r.bottom;if(W<16||H<16)return;HDC dc=GetDC(wnd);int x,y,w,h;static unsigned ok;static int om=-1;int m=ui_frame&&!isfull();if(m!=om){om=m;sdirty=2;}
 if(m){shell_size(W,H);unsigned k=gamekeys(padkind?padread():0);x=sox+SX*sk+.5;y=soy+SY*sk+.5;w=720*sk+.5;h=480*sk+.5;if(sdirty||k!=ok){if(sdirty>1)shell_base();shell_buttons(k);ok=k;sdirty=0;SaveDC(dc);ExcludeClipRect(dc,x,y,x+w,y+h);BitBlt(dc,0,0,W,H,sdc[1],0,0,SRCCOPY);RestoreDC(dc,-1);}}
 else{int s=W*160<H*240?W*1000/240:H*1000/160;w=240*s/1000;h=160*s/1000;x=(W-w)/2;y=(H-h)/2;if(sdirty){if(x>0){PatBlt(dc,0,0,x,H,BLACKNESS);PatBlt(dc,x+w,0,W-x-w,H,BLACKNESS);}if(y>0){PatBlt(dc,0,0,W,y,BLACKNESS);PatBlt(dc,0,y+h,W,H-y-h,BLACKNESS);}sdirty=0;sw=0;}}
 int z=filt?4:1,bw=240*z,bh=160*z;const u32*src=pic;if(filt){smooth(pic,filt);src=big;if(w<=1440&&w!=960&&w>8&&h>8){src=scale4(w,h);bw=w;bh=h;}}
 BITMAPINFO bi={{sizeof(BITMAPINFOHEADER),bw,-bh,1,32,BI_RGB}};if(bw==w&&bh==h)SetDIBitsToDevice(dc,x,y,w,h,0,0,0,h,src,&bi,DIB_RGB_COLORS);else{SetStretchBltMode(dc,COLORONCOLOR);StretchDIBits(dc,x,y,w,h,0,0,bw,bh,src,&bi,DIB_RGB_COLORS,SRCCOPY);}ReleaseDC(wnd,dc);}
static void fullscreen(void){static WINDOWPLACEMENT pl={sizeof pl};DWORD s=GetWindowLong(wnd,GWL_STYLE);sdirty=2;if(s&WS_OVERLAPPEDWINDOW){MONITORINFO mi={sizeof mi};GetWindowPlacement(wnd,&pl);GetMonitorInfo(MonitorFromWindow(wnd,2),&mi);SetWindowLong(wnd,GWL_STYLE,s&~WS_OVERLAPPEDWINDOW);SetWindowPos(wnd,0,mi.rcMonitor.left,mi.rcMonitor.top,mi.rcMonitor.right-mi.rcMonitor.left,mi.rcMonitor.bottom-mi.rcMonitor.top,SWP_FRAMECHANGED);}else{SetWindowLong(wnd,GWL_STYLE,s|WS_OVERLAPPEDWINDOW);SetWindowPlacement(wnd,&pl);SetWindowPos(wnd,0,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_FRAMECHANGED);}}
/* ---- menu sounds: short square-wave notes ---- */
static void blip(int kind){if(!ui_sound)return;static u8 w[4][44+44100];static int ln[4];if(!ln[kind]){static const struct{int f[4],n,ms;}S[4]={{{1318},1,28},{{988,1318},2,55},{{784,523},2,50},{{1047,1319,1568,2093},4,95}};int n=0;u8*d=w[kind]+44;for(int i=0;i<S[kind].n;i++){int c=22050*S[kind].ms/1000,last=i==S[kind].n-1;if(last&&kind==3)c*=5;for(int j=0;j<c&&n<44100;j++){double v=1-(double)j/c;d[n++]=128+(int)(((j*S[kind].f[i]*2/22050)&1?1:-1)*14*v);}}
  u32 h[11]={0x46464952,36+n,0x45564157,0x20746d66,16,0x00010001,22050,22050,0x00080001,0x61746164,n};memcpy(w[kind],h,44);ln[kind]=n;}PlaySoundA((char*)w[kind],0,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);}
/* ---- drawing on the 240x160 menu screen ---- */
static HDC cdc;static u32*cv;
static u32 accent(void){u32 c=SHELL[ui_color].c;double l=((c>>16&255)*3+(c>>8&255)*6+(c&255))/2550.0;return l>.42?mixc(c,0x1c2140,(l-.42)*1.25+.12):c;}
static void cv_init(void){if(cv)return;BITMAPINFO b={{sizeof(BITMAPINFOHEADER),240,-160,1,32,BI_RGB}};cdc=CreateCompatibleDC(0);HBITMAP m=CreateDIBSection(0,&b,DIB_RGB_COLORS,(void**)&cv,0,0);SelectObject(cdc,m);SetBkMode(cdc,TRANSPARENT);}
static void px_rect(int x,int y,int w,int h,u32 c){for(int j=y<0?0:y;j<y+h&&j<160;j++)for(int i=x<0?0:x;i<x+w&&i<240;i++)cv[j*240+i]=c;}
/* a panel with cut corners and a light edge, like the menus of the time */
static void px_panel(int x,int y,int w,int h,u32 c){px_rect(x+1,y,w-2,h,mixc(c,0xffffff,.45));px_rect(x,y+1,w,h-2,mixc(c,0xffffff,.45));px_rect(x+1,y+1,w-2,h-2,c);px_rect(x+1,y+h-2,w-2,1,mixc(c,0,.35));}
static int px_text(int x,int y,int w,int size,int bold,u32 c,int al,const char*s){wchar_t t[600];MultiByteToWideChar(CP_UTF8,0,s,-1,t,600);HFONT f=CreateFontW(-size,0,0,0,bold?700:400,0,0,0,DEFAULT_CHARSET,0,0,NONANTIALIASED_QUALITY,0,L"Tahoma");HGDIOBJ o=SelectObject(cdc,f);SetTextColor(cdc,RGB(c>>16&255,c>>8&255,c&255));RECT r={x,y,x+w,y+size+3};DrawTextW(cdc,t,-1,&r,DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS|(al==1?DT_CENTER:al==2?DT_RIGHT:0));SIZE z;GetTextExtentPoint32W(cdc,t,wcslen(t),&z);SelectObject(cdc,o);DeleteObject(f);GdiFlush();return z.cx;}
static void px_back(void){cv_init();static int t;t++;u32 c=mixc(accent(),0x0c1024,.62);for(int y=0;y<160;y++){u32 a=mixc(c,0x070914,y/200.0),b=mixc(a,0xffffff,.035);for(int x=0;x<240;x++)cv[y*240+x]=((x+t/4)>>3^(y+t/4)>>3)&1?a:b;}}
static void px_title(const char*s,const char*right){px_rect(0,0,240,16,mixc(accent(),0,.35));px_rect(0,16,240,1,mixc(accent(),0xffffff,.4));px_text(7,1,150,11,1,0xffffff,0,s);if(right)px_text(110,1,123,11,0,0xd5d9ea,2,right);}
static void px_foot(const char*s){px_rect(0,146,240,14,0x080a14);px_text(4,146,232,11,0,0xaab1cc,1,s);}
static void ui_show(void){GdiFlush();present(cv);Sleep(12);}
/* ---- menu input ---- */
static int kq[32],kqr,kqw;static void keypush(int k){if((kqw+1)%32!=kqr){kq[kqw]=k;kqw=(kqw+1)%32;}}static int keypop(void){if(kqr==kqw)return 0;int k=kq[kqr];kqr=(kqr+1)%32;return k;}
static void pump(void){MSG m;while(PeekMessage(&m,0,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessage(&m);}}
enum{N_NONE,N_UP,N_DOWN,N_LEFT,N_RIGHT,N_OK,N_BACK,N_ALT,N_OTHER,K_MOUSE=1000};static int navkey;static PADS navold=~0ull;
static int nav0(void){static int rep;navkey=0;PADS p=GetForegroundWindow()==wnd?padread():0,e=p&~navold,dirs=PB(P_UP)|PB(P_DOWN)|PB(P_LEFT)|PB(P_RIGHT);int same=p==navold&&(p&dirs);navold=p;if(same){if(++rep>24){rep=19;e|=p&dirs;}}else rep=0;
 int k=keypop();switch(k){case VK_UP:return N_UP;case VK_DOWN:return N_DOWN;case VK_LEFT:return N_LEFT;case VK_RIGHT:return N_RIGHT;case VK_RETURN:case VK_SPACE:return N_OK;case VK_ESCAPE:return N_BACK;}
 if(k){static const int M[8]={N_OK,N_BACK,N_ALT,N_ALT,N_RIGHT,N_LEFT,N_UP,N_DOWN};for(int i=0;i<8;i++)if(k==K_MOUSE+(1<<i)||k==kb[i])return M[i];navkey=k;return N_OTHER;}
 if(e&PB(P_UP))return N_UP;if(e&PB(P_DOWN))return N_DOWN;if(e&PB(P_LEFT))return N_LEFT;if(e&PB(P_RIGHT))return N_RIGHT;
 if(padkind==PAD_OTHER){if(e&PB(P_RAW))return N_OK;if(e&PB(P_RAW+1))return N_BACK;}if(e&PB(P_A))return N_OK;if(e&PB(P_B))return N_BACK;if(e&(PB(P_START)|PB(P_BACK)|PB(P_HOME)))return N_ALT;return N_NONE;}
static int nav(void){int n=nav0();if(n>=N_UP&&n<=N_RIGHT)blip(0);else if(n==N_OK||n==N_ALT)blip(1);else if(n==N_BACK)blip(2);return n;}
static const char*padlabel(void){return padkind==PAD_XBOX?"Xbox pad":padkind==PAD_SONY?"PlayStation":padkind==PAD_OTHER?"Controller":"No pad";}
static void controls_screen(void){int s=0,col=padkind!=PAD_NONE,wait=0;navold=~0ull;while(!quit){pump();
  if(!wait){int n=nav();if(n==N_UP)s=(s+10)%11;else if(n==N_DOWN)s=(s+1)%11;else if(n==N_LEFT||n==N_RIGHT)col^=1;else if(n==N_BACK||n==N_ALT)break;else if(n==N_OK){if(s==10){if(col)break;controls_default();}else{wait=1;kqr=kqw;}}}
  else{PADS p=padread(),e=p&~navold;navold=p;int k=keypop();if(k==VK_ESCAPE)wait=0;else if(!col&&k&&k<K_MOUSE){int o=kb[s];for(int i=0;i<10;i++)if(kb[i]==k)kb[i]=o;kb[s]=k;wait=0;blip(1);}else if(col&&e){int b=__builtin_ctzll(e),o=pb[s];for(int i=0;i<10;i++)if(pb[i]==b)pb[i]=o;pb[s]=b;wait=0;blip(1);}}
  px_back();px_title("Controls",0);u32 hi=mixc(accent(),0xffffff,.10);px_text(66,1,80,11,1,col?0x9aa2bf:0xffffff,1,"Keyboard");px_text(150,1,86,11,1,col?0xffffff:0x9aa2bf,1,padlabel());
  for(int i=1;i<10;i+=2)px_rect(4,18+i*11,232,11,mixc(0x070914,0xffffff,.10));
  for(int i=0;i<10;i++){int y=18+i*11;char a[64],b[64];keyname(kb[i],a);padname(pb[i],b);if(i==s)px_rect(col?150:66,y,col?86:80,11,wait?0xb8641c:hi);px_text(9,y-1,56,11,1,0xffffff,0,BN[i]);px_text(66,y-1,80,11,0,0xffffff,1,wait&&i==s&&!col?"Press a key":a);px_text(150,y-1,86,11,0,0xffffff,1,wait&&i==s&&col?"Press a button":b);}
  px_panel(20,130,96,14,s==10&&!col?hi:0x232842);px_text(20,130,96,11,0,0xffffff,1,"Reset all");px_panel(124,130,96,14,s==10&&col?hi:0x232842);px_text(124,130,96,11,0,0xffffff,1,"Done");
  px_foot(wait?"Esc cancels":"A: change   B: back   Taken keys swap");ui_show();}
 settings_save();kqr=kqw;navold=~0ull;}
/* the options list; in a game it doubles as the pause menu */
enum{O_RESUME,O_CONTROLS,O_SMOOTH,O_COLOR,O_FRAME,O_SOUND,O_FULL,O_FOLDER,O_LIST,O_QUIT,O_LANG};
#include "translate.h"
static int options(int ingame,int haslist,const u32*behind){static const int L1[]={O_CONTROLS,O_LANG,O_SMOOTH,O_COLOR,O_FRAME,O_SOUND,O_FOLDER,O_FULL,O_QUIT},G1[]={O_RESUME,O_CONTROLS,O_LANG,O_SMOOTH,O_COLOR,O_FRAME,O_FULL,O_LIST,O_QUIT},G2[]={O_RESUME,O_CONTROLS,O_LANG,O_SMOOTH,O_COLOR,O_FRAME,O_SOUND,O_FULL,O_QUIT};const int*it=!ingame?L1:haslist?G1:G2;int s=0;navold=~0ull;kqr=kqw;sled=ingame;sdirty=1;int ret=O_RESUME;
 while(!quit){pump();int n=nav(),d=n==N_LEFT?-1:n==N_RIGHT||n==N_OK?1:0;if(n==N_UP)s=(s+8)%9;else if(n==N_DOWN)s=(s+1)%9;else if(n==N_BACK||n==N_ALT)break;
  if(d){int o=it[s],k=n==N_OK;if(o==O_LANG){if(tr_installed())ui_lang^=1;}else if(o==O_SMOOTH)filt=(filt+3+d)%3;else if(o==O_COLOR){ui_color=(ui_color+NCOL+d)%NCOL;sdirty=2;}else if(o==O_FRAME){ui_frame^=1;sdirty=2;}else if(o==O_SOUND){ui_sound^=1;blip(1);}else if(k&&o==O_CONTROLS)controls_screen();else if(k&&o==O_FULL)fullscreen();else if(k){ret=o;break;}settings_save();}
  px_back();if(behind)for(int i=0;i<240*160;i++)cv[i]=mixc(behind[i],0x070914,.72);px_title(ingame?"Paused":"Options",0);u32 hi=mixc(accent(),0xffffff,.10);
  for(int i=0;i<9;i++){static const char*NM[]={"Resume","Controls","Smoothing","Console color","Console frame","Menu sounds","Full screen","Games folder","Back to games","Quit","Game text"};int o=it[i],y=18+i*14;const char*v=o==O_SMOOTH?FN[filt]:o==O_COLOR?SHELL[ui_color].n:o==O_FRAME?(ui_frame?"On":"Off"):o==O_SOUND?(ui_sound?"On":"Off"):o==O_LANG?(!tr_installed()?"Not installed":ui_lang?"Portugu\xc3\xaas":"Original"):0;if(i==s)px_panel(24,y,192,14,hi);px_text(34,y,120,11,i==s,0xffffff,0,NM[o]);if(v){char b[40];sprintf(b,i==s?"< %s >":"%s",v);px_text(120,y,88,11,0,i==s?0xffffff:0xb9c0da,2,b);}}
  px_foot(ingame?"F2 filter  F3 frame  F11 full  Tab fast":"A: choose   B: back");ui_show();}
 settings_save();kqr=kqw;navold=~0ull;sled=0;sdirty=1;return ret;}
/* messages both windows handle the same way; returns 1 when done */
static int ui_msg(HWND h,UINT m,WPARAM w,LPARAM l,LRESULT*r){*r=0;switch(m){case WM_DESTROY:case WM_CLOSE:quit=1;return 1;case WM_ERASEBKGND:*r=1;return 1;case WM_SIZE:sdirty=2;return 0;
 case WM_PAINT:ValidateRect(h,0);if(sdirty<1)sdirty=1;present(lastpic?lastpic:blackpic);return 1;
 case WM_LBUTTONDOWN:mbtn=hitbtn((short)LOWORD(l),(short)HIWORD(l));if(mbtn){SetCapture(h);keypush(K_MOUSE+mbtn);}return 1;case WM_LBUTTONUP:case WM_CAPTURECHANGED:if(mbtn){mbtn=0;ReleaseCapture();}return 1;
 case WM_KEYDOWN:if(!(l>>30&1)){if(w==VK_F11){fullscreen();return 1;}if(w==VK_F2){filt=(filt+1)%3;settings_save();return 1;}if(w==VK_F3){ui_frame^=1;sdirty=2;settings_save();return 1;}}return 0;case WM_SYSCHAR:return 1;}return 0;}
static void mkwindow(WNDPROC proc,const char*t,int full){WNDCLASSA wc={0};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandle(0);wc.lpszClassName="gbanative";wc.hCursor=LoadCursor(0,IDC_ARROW);wc.hIcon=LoadIconA(wc.hInstance,MAKEINTRESOURCEA(1));RegisterClassA(&wc);RECT a,r={0,0,VW,VH};SystemParametersInfo(SPI_GETWORKAREA,0,&a,0);double s=1;while(s>.3&&(VW*s+20>a.right-a.left||VH*s+50>a.bottom-a.top))s-=.05;r.right*=s;r.bottom*=s;AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,0);int x=CW_USEDEFAULT,y=0,w=r.right-r.left,h=r.bottom-r.top;
 if(winr[2]){RECT q={winr[0],winr[1],winr[0]+winr[2],winr[1]+winr[3]};if(MonitorFromRect(&q,MONITOR_DEFAULTTONULL)){x=q.left;y=q.top;w=winr[2];h=winr[3];}}wnd=CreateWindowA("gbanative",t,WS_OVERLAPPEDWINDOW,x,y,w,h,0,0,wc.hInstance,0);if(full)fullscreen();ShowWindow(wnd,SW_SHOW);}
