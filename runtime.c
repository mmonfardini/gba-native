// PC layer for translated games: memory, screen, sound, input, saves. Win32 only.
#include "cpu.h"
#include "ui.h"
u32 R[16],PC,fN,fZ,fC,fV,Tbit;s32 cyc;
extern void(*const tabT[])(void);extern void(*const tabA[])(void);
static u8 *rom,ewram[0x40000],iwram[0x8000],pal[0x400],vram[0x18000],oam[0x400],sram[0x20000],io[0x400];
static u32 romsz,mode=0x13,Ibit=1,bank[6][3];static int halted,sram_dirty,headless,frame;static u16 keys=0x3ff;static u32 fb[240*160];static FILE*lg;
#define IO16(o) (*(u16*)(io+(o)))
#define IO32(o) (*(u32*)(io+(o)))
static void logf_(const char*f,...){static int n;if(n++>400)return;va_list v;va_start(v,f);vfprintf(lg,f,v);va_end(v);fflush(lg);}
/* ---- processor modes ---- */
static int bk(u32 m){switch(m&31){case 0x12:return 1;case 0x13:return 2;case 0x17:return 3;case 0x1b:return 4;case 0x11:return 5;}return 0;}
static void setmode(u32 m){int a=bk(mode),b=bk(m);if(a!=b){bank[a][0]=R[13];bank[a][1]=R[14];R[13]=bank[b][0];R[14]=bank[b][1];}mode=m&31;}
u32 get_cpsr(void){return fN<<31|fZ<<30|fC<<29|fV<<28|Ibit<<7|Tbit<<5|mode;}
u32 get_spsr(void){return bank[bk(mode)][2];}
void set_cpsr(u32 v,u32 m){if(m>>24){fN=v>>31;fZ=v>>30&1;fC=v>>29&1;fV=v>>28&1;}if(m&255){Ibit=v>>7&1;setmode(v);}}
void set_spsr(u32 v,u32 m){u32*p=&bank[bk(mode)][2];*p=(*p&~m)|(v&m);}
void ret_spsr(u32 pc){u32 s=get_spsr();set_cpsr(s,~0u);Tbit=s>>5&1;PC=pc&(Tbit?~1u:~3u);}
u32*usr_reg(int r){return bk(mode)?&bank[0][r-13]:&R[r];}
static void finish(void);
void bad(u32 a){static int once;if(once++)return;logf_("frame %d: invalid instruction at %08x lr=%08x\n",frame,a,R[14]);finish();if(headless){printf("STOP invalid instruction %08x frame %d\n",a,frame);fflush(stdout);ExitProcess(3);}MessageBoxA(wnd,"The game ran into something this program does not support yet. Details are in log.txt.","gba-native",0);ExitProcess(3);}
/* ---- save chips ---- */
enum{SV_NONE,SV_SRAM,SV_FLASH64,SV_FLASH128,SV_EEPROM};static int stype;static u32 svsz=0x8000;static int fstate,fid,farm,fbank;
static void savedetect(void){stype=SV_NONE;for(u32 i=0;i+12<romsz;i+=4){const char*p=(char*)rom+i;if(*p!='S'&&*p!='F'&&*p!='E')continue;if(!memcmp(p,"SRAM_V",6)||!memcmp(p,"SRAM_F_V",8)){stype=SV_SRAM;break;}if(!memcmp(p,"FLASH1M_V",9)){stype=SV_FLASH128;break;}if(!memcmp(p,"FLASH_V",7)||!memcmp(p,"FLASH512_V",10)){stype=SV_FLASH64;break;}if(!memcmp(p,"EEPROM_V",8)){stype=SV_EEPROM;break;}}svsz=stype==SV_FLASH128?0x20000:stype==SV_FLASH64?0x10000:stype==SV_EEPROM?0x2000:0x8000;}
static u32 sv_rd(u32 a){if(stype==SV_FLASH64||stype==SV_FLASH128){a&=0xffff;if(fid&&a<2)return stype==SV_FLASH128?(a?0x09:0xc2):(a?0x1b:0x32);return sram[fbank<<16|a];}return stype==SV_EEPROM?0xff:sram[a&0x7fff];}
static void sv_wr(u32 a,u32 v){if(stype==SV_EEPROM)return;if(stype!=SV_FLASH64&&stype!=SV_FLASH128){if(sram[a&0x7fff]!=v){sram[a&0x7fff]=v;sram_dirty=30;}return;}a&=0xffff;
 if(fstate==3){sram[fbank<<16|a]=v;sram_dirty=30;fstate=0;return;}if(fstate==4){if(!a&&stype==SV_FLASH128)fbank=v&1;fstate=0;return;}
 if(fstate==0){if(a==0x5555&&v==0xaa)fstate=1;else if(v==0xf0)fid=farm=0;return;}if(fstate==1){fstate=a==0x2aaa&&v==0x55?2:0;return;}
 fstate=0;if(farm&&v==0x30){memset(sram+(fbank<<16|(a&0xf000)),0xff,0x1000);sram_dirty=30;farm=0;return;}if(a!=0x5555)return;switch(v){case 0x90:fid=1;break;case 0xf0:fid=farm=0;break;case 0x80:farm=1;break;case 0x10:if(farm){memset(sram,0xff,svsz);sram_dirty=30;}farm=0;break;case 0xa0:fstate=3;break;case 0xb0:fstate=4;break;}}
static u32 eadr;static int eeprom_dma(u32 s,u32 d,u32 n,int ss){if(stype!=SV_EEPROM)return 0;if(d>>24==13){int w=n>40?64:0,ab=(int)n-3-w;if(ab!=6&&ab!=14)return 0;u32 cmd=(rd16(s)&1)<<1|(rd16(s+ss)&1),a=0;for(int i=0;i<ab;i++)a=a<<1|(rd16(s+ss*(2+i))&1);a&=1023;if(cmd==3)eadr=a;else if(cmd==2&&w){for(int i=0;i<64;i++){u8*q=&sram[a*8+i/8],m=0x80>>(i&7);if(rd16(s+ss*(2+ab+i))&1)*q|=m;else *q&=~m;}sram_dirty=30;}return 1;}
 if(s>>24==13&&n==68){for(int i=0;i<68;i++)wr16(d+i*2,i<4?0:sram[eadr*8+(i-4)/8]>>(7-((i-4)&7))&1);return 1;}return 0;}
/* ---- sound ---- */
static s8 fifo[2][32];static int fr[2],fcnt[2];static s8 fcur[2];
typedef struct{int on,len,vol,envt,freq,sw,swf,pos,tim,lfsr;}Ch;static Ch ch[4];static int seqt,seqn,outt;
#define ABUF 1024
static s16 abuf[ABUF*2];static int an;static u64 totsamp;static double sumsq;
static void audio_push(void);
static void fifo_wr(int f,u32 v,int n){for(int i=0;i<n;i++){if(fcnt[f]<32){fifo[f][(fr[f]+fcnt[f])&31]=(s8)(v>>(i*8));fcnt[f]++;}}}
static void trig(int c){Ch*h=&ch[c];static const int env[4]={0x63,0x69,0,0x79},len[4]={0x62,0x68,0x70,0x78};h->on=1;if(!h->len)h->len=c==2?256:64;(void)len;
 if(c!=2){u8 e=io[env[c]];h->vol=e>>4;h->envt=e&7;if(!(e&0xf8))h->on=0;}else{h->pos=0;if(!(io[0x70]&0x80))h->on=0;}
 h->tim=0;if(c==3)h->lfsr=0x7fff;if(c==0){h->swf=IO16(0x64)&0x7ff;h->sw=(io[0x60]>>4)&7;}}
static void snd_wr(u32 o){switch(o){case 0x62:ch[0].len=64-(io[0x62]&63);break;case 0x68:ch[1].len=64-(io[0x68]&63);break;case 0x72:ch[2].len=256-io[0x72];break;case 0x78:ch[3].len=64-(io[0x78]&63);break;
 case 0x63:if(!(io[0x63]&0xf8))ch[0].on=0;break;case 0x69:if(!(io[0x69]&0xf8))ch[1].on=0;break;case 0x79:if(!(io[0x79]&0xf8))ch[3].on=0;break;case 0x70:if(!(io[0x70]&0x80))ch[2].on=0;break;
 case 0x65:if(io[o]&0x80)trig(0);break;case 0x6d:if(io[o]&0x80)trig(1);break;case 0x75:if(io[o]&0x80)trig(2);break;case 0x7d:if(io[o]&0x80)trig(3);break;
 case 0x83:for(int f=0;f<2;f++)if(io[0x83]&(8<<(f*4))){fcnt[f]=fr[f]=0;fcur[f]=0;}break;}}
static u8 wave[2][16];
static void seq(void){seqn=(seqn+1)&7;static const int cr[4]={0x65,0x6d,0x75,0x7d},ev[4]={0x63,0x69,0,0x79};
 if(!(seqn&1))for(int c=0;c<4;c++)if(io[cr[c]]&0x40&&ch[c].on&&--ch[c].len<=0){ch[c].on=0;ch[c].len=0;}
 if((seqn&3)==2&&ch[0].on&&(io[0x60]&0x70)&&--ch[0].sw<=0){ch[0].sw=io[0x60]>>4&7;int d=ch[0].swf>>(io[0x60]&7);int f=ch[0].swf+(io[0x60]&8?-d:d);if(f>2047)ch[0].on=0;else if(io[0x60]&7&&f>=0){ch[0].swf=f;IO16(0x64)=(IO16(0x64)&~0x7ff)|f;}}
 if(seqn==7)for(int c=0;c<4;c++)if(c!=2){u8 e=io[ev[c]];if((e&7)&&--ch[c].envt<=0){ch[c].envt=e&7;if(e&8){if(ch[c].vol<15)ch[c].vol++;}else if(ch[c].vol>0)ch[c].vol--;}}}
static int scouting,nodraw;
static void sample(void){if(scouting)return;int o[4]={0};static const u8 duty[4]={0x01,0x81,0x87,0x7e};
 for(int c=0;c<2;c++)if(ch[c].on){int f=IO16(c?0x6c:0x64)&0x7ff,p=(2048-f)*16;ch[c].tim+=512;while(ch[c].tim>=p){ch[c].tim-=p;ch[c].pos=(ch[c].pos+1)&7;}o[c]=(duty[io[c?0x68:0x62]>>6]>>ch[c].pos&1)?ch[c].vol:-ch[c].vol;}
 if(ch[2].on){int p=(2048-(IO16(0x74)&0x7ff))*8,dim=io[0x70]>>5&1,b=io[0x70]>>6&1;ch[2].tim+=512;while(ch[2].tim>=p){ch[2].tim-=p;ch[2].pos=(ch[2].pos+1)&(dim?63:31);}int q=ch[2].pos;u8 v=wave[b^(q>>5&1)][(q&31)>>1];int s=(q&1?v&15:v>>4)*2-15;int vc=io[0x73]>>5;o[2]=vc&4?s*3/4:(vc&3)==0?0:s>>((vc&3)-1);}
 if(ch[3].on){u8 n=io[0x7c];int p=((n&7)?64*(n&7):32)<<(n>>4);ch[3].tim+=512;while(ch[3].tim>=p){ch[3].tim-=p;int x=(ch[3].lfsr^(ch[3].lfsr>>1))&1;ch[3].lfsr=(ch[3].lfsr>>1)|(x<<14);if(n&8)ch[3].lfsr=(ch[3].lfsr&~0x40)|(x<<6);}o[3]=ch[3].lfsr&1?-ch[3].vol:ch[3].vol;}
 u16 m=IO16(0x80),d=IO16(0x82);int l=0,r=0;for(int c=0;c<4;c++){if(m>>(12+c)&1)l+=o[c];if(m>>(8+c)&1)r+=o[c];}
 int sh=(d&3)>2?0:2-(d&3);l=(l*((m>>4&7)+1)*4)>>sh;r=(r*((m&7)+1)*4)>>sh;
 for(int f=0;f<2;f++){int v=fcur[f]*(d>>(2+f)&1?4:2);if(d>>(9+f*4)&1)l+=v*2;if(d>>(8+f*4)&1)r+=v*2;}
 if(!(io[0x84]&0x80))l=r=0;l*=12;r*=12;l=l>32767?32767:l<-32768?-32768:l;r=r>32767?32767:r<-32768?-32768:r;
 abuf[an*2]=l;abuf[an*2+1]=r;sumsq+=(double)l*l;totsamp++;if(++an==ABUF){audio_push();an=0;}}
/* ---- interrupts, timers, DMA ---- */
static void irq(int b){IO16(0x202)|=1<<b;}
static u32 tcnt[4];static int tpre[4];static u32 dsrc[4],ddst[4];
static void dma_run(int c){u32 b=0xb0+c*12;u16 k=IO16(b+10);u32 n=IO16(b+8)&(c==3?0xffff:0x3fff);if(!n)n=c==3?0x10000:0x4000;int w=k>>10&1,sz=w?4:2;int sm=k>>12&3,dm=k>>12>=0?(k>>5&3):0;sm=k>>7&3;int ds=dm==1?-sz:dm==2?0:sz,ss=sm==1?-sz:sm==2?0:sz;
 int ff=(k>>12&3)==3&&(c==1||c==2);if(ff){n=4;w=1;sz=4;ds=0;ss=sm==1?-4:sm==2?0:4;}
 u32 s=dsrc[c]&~(sz-1),d=ddst[c]&~(sz-1);if(c==3&&(s>>24==13||d>>24==13)&&eeprom_dma(s,d,n,ss))n=0;for(u32 i=0;i<n;i++){if(w)wr32(d,rd32(s));else wr16(d,rd16(s));s+=ss;d+=ds;}
 dsrc[c]=s;ddst[c]=dm==3&&!ff?IO32(b+4):d;if(!ff)cyc-=n*2;if(k&0x4000)irq(8+c);if(!(k&0x200))IO16(b+10)&=~0x8000;}
static void dma_ev(int t){for(int c=0;c<4;c++){u16 k=IO16(0xba+c*12);if((k&0x8000)&&(k>>12&3)==t)dma_run(c);}}
static void ovf(int t){if(IO16(0x102+t*4)&0x40)irq(3+t);if(t<2)for(int f=0;f<2;f++)if((IO16(0x82)>>(10+f*4)&1)==t){if(fcnt[f]<=16){u32 a=f?0x040000a4:0x040000a0;for(int c=1;c<3;c++){u16 k=IO16(0xba+c*12);if((k&0x8000)&&(k>>12&3)==3&&ddst[c]==a)dma_run(c);}}if(fcnt[f]){fcur[f]=fifo[f][fr[f]];fr[f]=(fr[f]+1)&31;fcnt[f]--;}}
 if(t<3&&(IO16(0x106+t*4)&0x84)==0x84){if(++tcnt[t+1]>0xffff){tcnt[t+1]=IO16(0x104+t*4);ovf(t+1);}}}
static void advance(int c){static const int ps[4]={1,64,256,1024};while(c>0){int n=c>64?64:c;c-=n;
 for(int t=0;t<4;t++){u16 k=IO16(0x102+t*4);if(!(k&0x80)||(t&&k&4))continue;int p=ps[k&3];tpre[t]+=n;int s=tpre[t]/p;tpre[t]%=p;tcnt[t]+=s;while(tcnt[t]>0xffff){tcnt[t]-=0x10000-IO16(0x100+t*4);ovf(t);}}
 seqt+=n;if(seqt>=32768){seqt-=32768;seq();}outt+=n;while(outt>=512){outt-=512;sample();}}}
/* ---- memory ---- */
static s32 refx[2],refy[2];
static u32 io_rd16(u32 o){switch(o){case 0x130:return keys;case 0x100:case 0x104:case 0x108:case 0x10c:return tcnt[(o-0x100)/4]&0xffff;case 0x84:return (IO16(0x84)&0x80)|ch[0].on|ch[1].on<<1|ch[2].on<<2|ch[3].on<<3;case 0x128:return (IO16(0x128)&~0x80)|4;}
 if(o>=0x90&&o<0xa0){u8*w=wave[!(io[0x70]>>6&1)]+(o-0x90);return w[0]|w[1]<<8;}if(o>=0xb0&&o<0xe0&&(o-0xb0)%12<10)return 0;return o<0x400?IO16(o):0;}
static void io_wr8(u32 o,u32 v){if(o>=0x400)return;if(o>=0x90&&o<0xa0){wave[!(io[0x70]>>6&1)][o-0x90]=v;return;}if(o>=0xa0&&o<0xa8){fifo_wr(o>=0xa4,v,1);return;}
 if(o==0x202||o==0x203){io[o]&=~v;return;}if(o==0x301){halted=1;cyc=0;return;}if(o==6||o==7||o==0x130||o==0x131)return;if(o==4){io[4]=(io[4]&7)|(v&0xf8);return;}
 u8 old=io[o];io[o]=v;
 if(o>=0x60&&o<0x90)snd_wr(o);
 else if(o>=0x28&&o<0x40){int i=(o>>4)-2,r=o&15;if(r>=8&&r<12)refx[i]=(s32)(IO32(0x28+i*16)<<4)>>4;else if(r>=12)refy[i]=(s32)(IO32(0x2c+i*16)<<4)>>4;}
 else if(o>=0xb0&&o<0xe0&&(o-0xb0)%12==11){int c=(o-0xb0)/12;if((v&0x80)&&!(old&0x80)){u32 b=0xb0+c*12;dsrc[c]=IO32(b)&(c?0xfffffff:0x7ffffff);ddst[c]=IO32(b+4)&(c==3?0xfffffff:0x7ffffff);if(!(v&0x30))dma_run(c);}}
 else if(o>=0x100&&o<0x110&&(o&3)==2){int t=(o-0x100)/4;if((v&0x80)&&!(old&0x80)){tcnt[t]=IO16(0x100+t*4);tpre[t]=0;}}
 else if(o==0x128&&(v&0x81)==0x81&&!(IO16(0x128)&0x2000)){IO32(0x120)=0xffffffff;IO16(0x12a)=0xffff;io[0x128]&=0x7f;if(IO16(0x128)&0x4000)irq(7);}else if(o==0x129){}else if(o==0x128&&(v&0x80)&&IO16(0x128)&0x4000){IO16(0x120)=IO16(0x122)=IO16(0x124)=IO16(0x126)=0xffff;io[0x128]&=0x7f;irq(7);}}
static inline u32 va(u32 a){a&=0x1ffff;return a>=0x18000?a-0x8000:a;}
u32 rd8(u32 a){switch(a>>24){case 2:return ewram[a&0x3ffff];case 3:return iwram[a&0x7fff];case 4:return io_rd16(a&0xfffffe)>>((a&1)*8)&255;case 5:return pal[a&0x3ff];case 6:return vram[va(a)];case 7:return oam[a&0x3ff];case 8:case 9:case 10:case 11:case 12:case 13:a&=0x1ffffff;return a<romsz?rom[a]:0;case 14:case 15:return sv_rd(a);}return 0;}
u32 rd16(u32 a){a&=~1u;switch(a>>24){case 2:return *(u16*)(ewram+(a&0x3ffff));case 3:return *(u16*)(iwram+(a&0x7fff));case 4:return io_rd16(a&0xffffff);case 5:return *(u16*)(pal+(a&0x3ff));case 6:return *(u16*)(vram+va(a));case 7:return *(u16*)(oam+(a&0x3ff));case 8:case 9:case 10:case 11:case 12:case 13:if(a>>24==13&&stype==SV_EEPROM)return 1;a&=0x1ffffff;return a<romsz?*(u16*)(rom+a):(a>>1)&0xffff;case 14:case 15:return sv_rd(a)*0x101;}return 0;}
u32 rd32(u32 a){a&=~3u;switch(a>>24){case 2:return *(u32*)(ewram+(a&0x3ffff));case 3:return *(u32*)(iwram+(a&0x7fff));case 8:case 9:case 10:case 11:case 12:a&=0x1ffffff;if(a<romsz)return *(u32*)(rom+a);a|=0x8000000;}return rd16(a)|rd16(a+2)<<16;}
void wr8(u32 a,u32 v){v&=255;switch(a>>24){case 2:ewram[a&0x3ffff]=v;return;case 3:iwram[a&0x7fff]=v;return;case 4:io_wr8(a&0xffffff,v);return;case 5:*(u16*)(pal+(a&0x3fe))=v*0x101;return;case 6:if(va(a)<((io[0]&7)>2?0x14000:0x10000))*(u16*)(vram+(va(a)&~1u))=v*0x101;return;case 14:case 15:sv_wr(a,v);return;}}
void wr16(u32 a,u32 v){a&=~1u;v&=0xffff;switch(a>>24){case 2:*(u16*)(ewram+(a&0x3ffff))=v;return;case 3:*(u16*)(iwram+(a&0x7fff))=v;return;case 4:a&=0xffffff;if(a>=0xa0&&a<0xa8){fifo_wr(a>=0xa4,v,2);return;}io_wr8(a,v&255);io_wr8(a+1,v>>8);return;case 5:*(u16*)(pal+(a&0x3ff))=v;return;case 6:*(u16*)(vram+va(a))=v;return;case 7:*(u16*)(oam+(a&0x3ff))=v;return;case 14:case 15:wr8(a,v);return;}}
void wr32(u32 a,u32 v){a&=~3u;switch(a>>24){case 2:*(u32*)(ewram+(a&0x3ffff))=v;return;case 3:*(u32*)(iwram+(a&0x7fff))=v;return;}wr16(a,v);wr16(a+2,v>>16);}
/* ---- system calls ---- */
static void lz77(u32 s,u32 d,int v16){u32 n=rd32(s)>>8,i=0;s+=4;static u8 b[0x200000];if(n>sizeof b){logf_("lz size %x\n",n);return;}while(i<n){u8 f=rd8(s++);for(int k=0;k<8&&i<n;k++,f<<=1)if(f&0x80){u32 x=rd8(s),y=rd8(s+1);s+=2;u32 l=(x>>4)+3,o=((x&15)<<8|y)+1;while(l--&&i<n){b[i]=i>=o?b[i-o]:0;i++;}}else b[i++]=rd8(s++);}
 if(v16)for(i=0;i<n;i+=2)wr16(d+i,b[i]|b[i+1]<<8);else for(i=0;i<n;i++)wr8(d+i,b[i]);cyc-=n*4;}
static s16 sn(u32 a){extern double sin(double);return (s16)(sin((a&255)*3.14159265358979/128)*16384);}
void swi(u32 n){switch(n){
 case 0:memset(iwram+0x7e00,0,0x200);setmode(0x1f);R[13]=0x03007f00;bank[1][0]=0x03007fa0;bank[2][0]=0x03007fe0;R[14]=0;Ibit=0;PC=0x08000000;Tbit=0;halted=0;return;
 case 2:case 3:halted=1;cyc=0;return;
 case 4:case 5:{if(n==5){R[0]=1;R[1]=1;}IO16(0x208)=1;u16*f=(u16*)(iwram+0x7ff8);if(R[0]){*f&=~R[1];R[0]=0;}if(*f&R[1]){*f&=~R[1];return;}PC-=Tbit?2:4;halted=1;cyc=0;if(n==5){R[0]=0;}return;}
 case 6:case 7:{s32 a=R[n==7],b=R[n!=7];if(!b){logf_("div by 0\n");R[0]=a<0?-1:1;R[1]=a;R[3]=1;return;}if(a==INT32_MIN&&b==-1){R[0]=a;R[1]=0;R[3]=a;return;}R[0]=a/b;R[1]=a%b;R[3]=abs(a/b);return;}
 case 8:{u32 v=R[0],r=0,b=1u<<30;while(b>v)b>>=2;while(b){if(v>=r+b){v-=r+b;r=(r>>1)+b;}else r>>=1;b>>=2;}R[0]=r;return;}
 case 9:case 10:{extern double atan2(double,double);double x=n==9?16384.0:(s16)R[0],y=n==9?(s16)R[0]:(s16)R[1];R[0]=(u32)(s32)(atan2(y,x)*32768/3.14159265358979)&0xffff;return;}
 case 11:{u32 s=R[0],d=R[1],c=R[2]&0x1fffff;int fx=R[2]>>24&1;if(R[2]>>26&1){s&=~3u;d&=~3u;while(c--){wr32(d,rd32(s));d+=4;if(!fx)s+=4;cyc-=4;}}else while(c--){wr16(d,rd16(s));d+=2;if(!fx)s+=2;cyc-=4;}return;}
 case 12:{u32 s=R[0]&~3u,d=R[1]&~3u,c=((R[2]&0x1fffff)+7)&~7u;int fx=R[2]>>24&1;while(c--){wr32(d,rd32(s));d+=4;if(!fx)s+=4;cyc-=2;}return;}
 case 14:{u32 s=R[0],d=R[1];for(u32 i=0;i<R[2];i++,s+=20,d+=16){s32 ox=rd32(s),oy=rd32(s+4);s16 cx=rd16(s+8),cy=rd16(s+10),sx=rd16(s+12),sy=rd16(s+14);u32 a=rd16(s+16)>>8;s32 c=sn(a+64),q=sn(a);s32 pa=sx*c>>14,pb=-(sx*q>>14),pc=sy*q>>14,pd=sy*c>>14;wr16(d,pa);wr16(d+2,pb);wr16(d+4,pc);wr16(d+6,pd);wr32(d+8,ox-pa*cx-pb*cy);wr32(d+12,oy-pc*cx-pd*cy);}return;}
 case 15:{u32 s=R[0],d=R[1],o=R[3];for(u32 i=0;i<R[2];i++,s+=8){s16 sx=rd16(s),sy=rd16(s+2);u32 a=rd16(s+4)>>8;s32 c=sn(a+64),q=sn(a);wr16(d,sx*c>>14);wr16(d+o,-(sx*q>>14));wr16(d+o*2,sy*q>>14);wr16(d+o*3,sy*c>>14);d+=o*4;}return;}
 case 17:lz77(R[0],R[1],0);return;case 18:lz77(R[0],R[1],1);return;
 case 0x19:return;
 case 1:{u32 f=R[0];if(f&1)memset(ewram,0,sizeof ewram);if(f&2)memset(iwram,0,0x7e00);if(f&4)memset(pal,0,sizeof pal);if(f&8)memset(vram,0,sizeof vram);if(f&16)memset(oam,0,sizeof oam);IO16(0)=0x80;return;}
 case 13:R[0]=0xbaae187f;return;
 case 16:{u32 s=R[0],d=R[1],p=R[2],n=rd16(p),sb=rd8(p+2),db=rd8(p+3),o=rd32(p+4),v=0,k=0;if(!sb||!db)return;for(u32 i=0;i<n;i++){u32 b=rd8(s+i);for(u32 q=0;q<8;q+=sb){u32 x=b>>q&((1u<<sb)-1);if(x||o>>31)x+=o&0x7fffffff;v|=x<<k;k+=db;if(k>=32){wr32(d,v);d+=4;v=k=0;}}}return;}
 case 19:{u32 s=R[0],d=R[1],h=rd32(s),n=h>>8,bits=h&15,tr=s+5,p=s+4+(rd8(s+4)+1)*2,nd=tr,v=0,k=0,w=0,left=0;if(!bits||n>0x1000000)return;for(u32 done=0;done<n;){if(!left){w=rd32(p);p+=4;left=32;}u32 b=w>>31;w<<=1;left--;u32 q=rd8(nd),c=(nd&~1u)+(q&63)*2+2+b;if(q&(b?0x40:0x80)){v|=(rd8(c)&((1u<<bits)-1))<<k;k+=bits;nd=tr;if(k>=32){wr32(d,v);d+=4;done+=4;v=k=0;}}else nd=c;}cyc-=n*8;return;}
 case 20:case 21:{u32 s=R[0],d=R[1],n=rd32(s)>>8,i=0;static u8 b[0x100000];s+=4;if(n>sizeof b)return;while(i<n){u32 f=rd8(s++),l=(f&127)+(f&128?3:1);if(f&128){u8 v=rd8(s++);while(l--&&i<n)b[i++]=v;}else while(l--&&i<n)b[i++]=rd8(s++);}if(n&1)b[n]=0;for(i=0;i<n;i+=2)wr16(d+i,b[i]|b[i+1]<<8);return;}
 case 22:case 23:{u32 s=R[0],d=R[1],c=rd32(s)>>8;u8 v=0;static u8 b[0x100000];s+=4;if(c>=sizeof b)return;for(u32 i=0;i<c;i++)b[i]=v+=rd8(s+i);b[c]=0;for(u32 i=0;i<c;i+=2)wr16(d+i,b[i]|b[i+1]<<8);return;}
 case 24:{u32 s=R[0],d=R[1],c=rd32(s)>>8;u16 v=0;s+=4;for(u32 i=0;i<c;i+=2)wr16(d+i,v+=rd16(s+i));return;}
 case 0x1f:{extern double pow(double,double);R[0]=(u32)(rd32(R[0]+4)/pow(2,(180-(double)R[1]-R[2]/256.0)/12));return;}
 }logf_("frame %d: system call %02x not implemented, from %08x r0=%08x\n",frame,n,PC,R[0]);}
/* ---- dispatcher ---- */
static int cond(int c){switch(c){case 0:return fZ;case 1:return !fZ;case 2:return fC;case 3:return !fC;case 4:return fN;case 5:return !fN;case 6:return fV;case 7:return !fV;case 8:return fC&&!fZ;case 9:return !fC||fZ;case 10:return fN==fV;case 11:return fN!=fV;case 12:return !fZ&&fN==fV;case 13:return fZ||fN!=fV;case 14:return 1;}return 0;}
#include "interp.h"
static u8*seen;static u32 lrn[65536];static int nlrn;static u64 slow;static int pure;
static void interp(void){for(int i=0;i<2000;i++){cyc--;slow++;if(Tbit?ithumb():iarm()){cyc--;return;}}}
/* a game function jumped somewhere the finder did not reach: note it for the next translation, then run it anyway */
void miss(void){u32 o=PC&0x1ffffff;if(PC>>24>=8&&PC>>24<14&&o<romsz&&!pure){u8 m=1<<((o>>1&3)*2+(Tbit&1));if(!(seen[o>>3]&m)){seen[o>>3]|=m;if(nlrn<65536)lrn[nlrn++]=o|(Tbit&1);}}interp();}
/* code copied to RAM: find where it came from in the ROM */
typedef struct{u32 sig[2],rom;int tries;}RC;static RC*rc;
static u32 ramcode(u32 pc){u32 off=pc>>24==3?0x40000+(pc&0x7fff):pc&0x3ffff,lim=pc>>24==3?0x8000-(pc&0x7fff):0x40000-off;u8*m=pc>>24==3?iwram+(pc&0x7fff):ewram+off;RC*e=&rc[off>>1];if(lim<32)return ~0u;
 if(e->tries&&!memcmp(m,e->sig,8))return e->rom;if(e->tries>=32)return ~0u;e->tries++;memcpy(e->sig,m,8);e->rom=~0u;u32 best=0,w=*(u16*)m;if(lim>1024)lim=1024;
 for(u32 o=pc&2;o+1024<romsz;o+=4)if(*(u16*)(rom+o)==w&&!memcmp(rom+o,m,32)){u32 l=32;while(l<lim&&rom[o+l]==m[l])l++;if(l>best){best=l;e->rom=o;}}return e->rom;}
static u32 trace[64];static int tn;
static void dispatch(void){u32 r=PC>>24;trace[tn++&63]=PC|Tbit;
 if(pure&&(r==2||r==3||(r>=8&&r<14))){interp();return;}
 if(r==2||r==3){u32 o=ramcode(PC);if(o==~0u){miss();return;}PC=0x08000000+o;r=8;}
 if(r>=8&&r<14&&(PC&0x1ffffff)<romsz){PC=0x08000000|(PC&0x1ffffff);void(*f)(void)=(Tbit?tabT:tabA)[(PC&0x1ffffff)>>11];if(f)f();else miss();return;}
 if(PC==0x138){R[0]=rd32(R[13]);R[1]=rd32(R[13]+4);R[2]=rd32(R[13]+8);R[3]=rd32(R[13]+12);R[12]=rd32(R[13]+16);u32 l=rd32(R[13]+20);R[13]+=24;ret_spsr(l-4);return;}
 if(PC<4){swi(0);return;}
 for(int i=20;i>0;i--)logf_("  trace %08x\n",trace[(tn-i)&63]);bad(PC);cyc=0;}
static void run(int n){cyc+=n;while(cyc>0){
 if((IO16(0x200)&IO16(0x202)&0x3fff)){halted=0;if(!Ibit&&(IO16(0x208)&1)){u32 s=get_cpsr(),l=PC+4;setmode(0x12);bank[1][2]=s;Ibit=1;Tbit=0;R[14]=l;R[13]-=24;wr32(R[13],R[0]);wr32(R[13]+4,R[1]);wr32(R[13]+8,R[2]);wr32(R[13]+12,R[3]);wr32(R[13]+16,R[12]);wr32(R[13]+20,R[14]);R[0]=0x04000000;R[14]=0x138;u32 h=rd32(0x03007ffc);Tbit=h&1;PC=h&~1u;}}
 if(halted){cyc=0;return;}dispatch();}}
/* ---- picture ---- */
static void txtbg(int b,int y,u16*o){u16 c=IO16(8+b*2);int w=c>>14&1?512:256,h=c>>15?512:256,sx=IO16(0x10+b*4)&511,sy;if(c&0x40){y-=y%((io[0x4c]>>4)+1);}sy=(y+(IO16(0x12+b*4)&511))&(h-1);u32 cb=(c>>2&3)*0x4000,mb=(c>>8&31)*0x800;int mz=c&0x40?(io[0x4c]&15)+1:1;
 for(int x=0;x<240;x++){int px=(x-x%mz+sx)&(w-1);u32 m=mb+((sy&255)>>3)*64+((px&255)>>3)*2;if(px>255)m+=0x800;if(sy>255)m+=w==512?0x1000:0x800;u16 t=*(u16*)(vram+(m&0xffff));int fx=px&7,fy=sy&7;if(t&0x400)fx=7-fx;if(t&0x800)fy=7-fy;u32 p;
 if(c&0x80){u32 a=cb+(t&1023)*64+fy*8+fx;p=a<0x10000?vram[a]:0;if(p)o[x]=*(u16*)(pal+p*2)&0x7fff;}else{u32 a=cb+(t&1023)*32+fy*4+(fx>>1);p=a<0x10000?(vram[a]>>((fx&1)*4))&15:0;if(p)o[x]=*(u16*)(pal+((t>>12)*16+p)*2)&0x7fff;}}}
static void affbg(int b,u16*o){u16 c=IO16(8+b*2);int i=b-2,sz=128<<(c>>14),wr=c>>13&1;s16 pa=IO16(0x20+i*16),pc=IO16(0x24+i*16);u32 cb=(c>>2&3)*0x4000,mb=(c>>8&31)*0x800;s32 X=refx[i],Y=refy[i];for(int x=0;x<240;x++,X+=pa,Y+=pc){int px=X>>8,py=Y>>8;if(wr){px&=sz-1;py&=sz-1;}else if(px<0||py<0||px>=sz||py>=sz)continue;u32 t=vram[(mb+(py>>3)*(sz>>3)+(px>>3))&0xffff];u8 p=vram[(cb+t*64+(py&7)*8+(px&7))&0xffff];if(p)o[x]=*(u16*)(pal+p*2)&0x7fff;}}
static void bmp(int md,int y,u16*o){u32 pg=io[0]&0x10?0xa000:0;s16 pa=IO16(0x20),pc=IO16(0x24);s32 X=refx[0],Y=refy[0];int W=md==5?160:240,H=md==5?128:160;(void)y;for(int x=0;x<240;x++,X+=pa,Y+=pc){int px=X>>8,py=Y>>8;if(px<0||py<0||px>=W||py>=H)continue;if(md==4){u8 p=vram[pg+py*240+px];if(p)o[x]=*(u16*)(pal+p*2)&0x7fff;}else o[x]=*(u16*)(vram+(md==5?pg:0)+(py*W+px)*2)&0x7fff;}}
static void line(int y){static u16 L[5][240];static u8 op[240],os[240],ow[240];u16 dc=IO16(0);int md=dc&7;u32*out=fb+y*240;
 if(nodraw)goto done;
 if(dc&0x80){for(int x=0;x<240;x++)out[x]=0xffffff;goto done;}
 memset(L,0xff,sizeof L);memset(op,4,sizeof op);memset(os,0,sizeof os);memset(ow,0,sizeof ow);
 for(int b=0;b<4;b++)if(dc>>(8+b)&1){if(md==0||(md==1&&b<2))txtbg(b,y,L[b]);else if((md==1&&b==2)||(md==2&&b>=2))affbg(b,L[b]);else if(md>2&&md<6&&b==2)bmp(md,y,L[b]);}
 if(dc&0x1000)for(int i=0;i<128;i++){u16 a0=*(u16*)(oam+i*8),a1=*(u16*)(oam+i*8+2),a2=*(u16*)(oam+i*8+4);int af=a0>>8&1;if(!af&&(a0&0x200))continue;int gm=a0>>10&3;if(gm==3)continue;static const u8 SW[3][4]={{8,16,32,64},{16,32,32,64},{8,8,16,32}},SH_[3][4]={{8,16,32,64},{8,8,16,32},{16,32,32,64}};int sh=a0>>14;if(sh==3)continue;int w=SW[sh][a1>>14],h=SH_[sh][a1>>14],bw=w,bh=h;if(af&&(a0&0x200)){bw*=2;bh*=2;}
  int oy=a0&255,ly=(y-oy)&255;if(ly>=bh)continue;if(oy+bh>256&&0)continue;int ox=a1&511;if(ox>=240)ox-=512;int c8=a0>>13&1,pr=a2>>10&3;u32 tb=a2&1023;if(md>2&&tb<512)continue;s16 pa=256,pb=0,pc=0,pd=256;if(af){int g=(a1>>9&31)*32;pa=*(s16*)(oam+g+6);pb=*(s16*)(oam+g+14);pc=*(s16*)(oam+g+22);pd=*(s16*)(oam+g+30);}
  if(a0&0x1000&&!af){int mv=(io[0x4d]>>4)+1;ly-=y%mv;if(ly<0)ly=0;}
  for(int k=0;k<bw;k++){int x=ox+k;if(x<0||x>=240)continue;int px,py;if(af){int dx=k-bw/2,dy=ly-bh/2;px=((pa*dx+pb*dy)>>8)+w/2;py=((pc*dx+pd*dy)>>8)+h/2;if(px<0||py<0||px>=w||py>=h)continue;}else{px=a1&0x1000?w-1-k:k;py=a1&0x2000?h-1-ly:ly;}
   u32 t=tb+(dc&0x40?(py>>3)*(w>>3)*(c8+1):(py>>3)*32)+(px>>3)*(c8+1);u32 ad=0x10000+((t*32)&0x7fff);u32 p;if(c8)p=vram[ad+(py&7)*8+(px&7)];else p=vram[ad+(py&7)*4+((px&7)>>1)]>>((px&1)*4)&15;if(!p)continue;if(gm==2){ow[x]=1;continue;}if(pr<op[x]){op[x]=pr;os[x]=gm==1;L[4][x]=*(u16*)(pal+0x200+(c8?p:(a2>>12)*16+p)*2)&0x7fff;}}}
 {u16 bd=*(u16*)pal&0x7fff,bc=IO16(0x50);int ea=io[0x52]&31,eb=io[0x53]&31,ey=io[0x54]&31;if(ea>16)ea=16;if(eb>16)eb=16;if(ey>16)ey=16;int win=dc>>13,bm=bc>>6&3;int in0=0,in1=0;
  {int t=io[0x45],b=io[0x44];in0=(win&1)&&(t<=b?y>=t&&y<b:y>=t||y<b);t=io[0x47];b=io[0x46];in1=(win&2)&&(t<=b?y>=t&&y<b:y>=t||y<b);}
  int ordn=0,ord[4];for(int p=0;p<4;p++)for(int b=0;b<4;b++)if((dc>>(8+b)&1)&&(IO16(8+b*2)&3)==p)ord[ordn++]=b;
  for(int x=0;x<240;x++){int m=63;if(win){int l=io[0x41],r=io[0x40];if(in0&&(l<=r?x>=l&&x<r:x>=l||x<r))m=io[0x48];else{l=io[0x43];r=io[0x42];if(in1&&(l<=r?x>=l&&x<r:x>=l||x<r))m=io[0x49];else m=(win&4)&&ow[x]?io[0x4b]:io[0x4a];}}
   int id[2]={5,5},n=0;u16 c[2]={bd,bd};int objd=!(m&16)||L[4][x]==0xffff;for(int i=0;i<ordn&&n<2;i++){int b=ord[i];if(!objd&&op[x]<=(IO16(8+b*2)&3)){id[n]=4;c[n++]=L[4][x];objd=1;if(n==2)break;}if((m>>b&1)&&L[b][x]!=0xffff){id[n]=b;c[n++]=L[b][x];}}if(n<2&&!objd){id[n]=4;c[n++]=L[4][x];}
   int r=c[0]&31,g=c[0]>>5&31,b=c[0]>>10;int semi=id[0]==4&&os[x];int t2=bc>>(8+id[1])&1;
   if(semi&&t2){goto alpha;}else if((m&32)&&(bc>>id[0]&1)){if(bm==1&&t2){alpha:r=(r*ea+(c[1]&31)*eb)>>4;g=(g*ea+(c[1]>>5&31)*eb)>>4;b=(b*ea+(c[1]>>10)*eb)>>4;if(r>31)r=31;if(g>31)g=31;if(b>31)b=31;}else if(bm==2){r+=(31-r)*ey>>4;g+=(31-g)*ey>>4;b+=(31-b)*ey>>4;}else if(bm==3){r-=r*ey>>4;g-=g*ey>>4;b-=b*ey>>4;}}
   out[x]=(r<<3|r>>2)<<16|(g<<3|g>>2)<<8|(b<<3|b>>2);}}
 done:for(int i=0;i<2;i++){refx[i]+=(s16)IO16(0x22+i*16);refy[i]+=(s16)IO16(0x26+i*16);}}
int lagf;static void doframe(void){for(int y=0;y<228;y++){io[6]=y;u16 st=IO16(4)&~7;if(y>=160&&y<227)st|=1;if(y==(st>>8)){st|=4;if(st&0x20)irq(2);}IO16(4)=st;
 if(y==160){extern int lagf;if(PC<0x08000318||PC>0x08000340)lagf++;if(st&8)irq(0);dma_ev(1);for(int i=0;i<2;i++){refx[i]=(s32)(IO32(0x28+i*16)<<4)>>4;refy[i]=(s32)(IO32(0x2c+i*16)<<4)>>4;}}
 run(1006);advance(1006);if(y<160){line(y);}IO16(4)|=2;if(IO16(4)&0x10)irq(1);if(y<160)dma_ev(2);run(226);advance(226);}frame++;}
/* ---- the whole machine as one block, for the scout (see translate.h) ---- */
#define PARTS X(R)X(PC)X(fN)X(fZ)X(fC)X(fV)X(Tbit)X(cyc)X(ewram)X(iwram)X(pal)X(vram)X(oam)X(sram)X(io)X(mode)X(Ibit)X(bank)X(halted)X(fstate)X(fid)X(farm)X(fbank)X(eadr)X(fifo)X(fr)X(fcnt)X(fcur)X(ch)X(seqt)X(seqn)X(outt)X(wave)X(tcnt)X(tpre)X(dsrc)X(ddst)X(refx)X(refy)
#define X(v) +sizeof v
enum{STATESZ=0 PARTS};
#undef X
static void state_get(u8*p){
#define X(v) memcpy(p,&v,sizeof v);p+=sizeof v;
PARTS
#undef X
}
static void state_put(const u8*p){
#define X(v) memcpy(&v,p,sizeof v);p+=sizeof v;
PARTS
#undef X
}
/* the running game leaves a copy of itself here a few times per second */
typedef struct{volatile LONG seq;u32 frame;u8 d[STATESZ];}SHARE;static SHARE*shm;
static void share(void){static int t;if(!ui_lang||tron<1)return;if(!shm){char n[80];sprintf(n,"Local\\gba-native-%lu",GetCurrentProcessId());HANDLE h=CreateFileMappingA(INVALID_HANDLE_VALUE,0,PAGE_READWRITE,0,sizeof(SHARE),n);shm=h?MapViewOfFile(h,FILE_MAP_ALL_ACCESS,0,0,sizeof(SHARE)):0;if(!shm)return;}
 if(++t%6)return;InterlockedIncrement(&shm->seq);state_get(shm->d);shm->frame=frame;InterlockedIncrement(&shm->seq);}
/* The scout: a second, hidden copy of the game that plays ahead to find the next texts. It never writes saves or any other file.
   Orders on stdin, 8 bytes each: letter, slot, keys (2 bytes), frames (4 bytes). L loads the running game, S and G keep and
   bring back a copy, R plays. Each order is answered with the frame number; R adds the picture. */
static int scout(const char*name){HANDLE in=GetStdHandle(STD_INPUT_HANDLE),out=GetStdHandle(STD_OUTPUT_HANDLE),h=0;static u8 slot[4][STATESZ],tmp[STATESZ];struct{u8 op,slot;u16 k;u32 n;}c;DWORD n;SHARE*m=0;
 for(;;){DWORD k=0;while(k<8){if(!ReadFile(in,(u8*)&c+k,8-k,&n,0)||!n)ExitProcess(0);k+=n;}u32 r=frame;
  if(c.op=='L'){while(!m){h=OpenFileMappingA(FILE_MAP_READ,0,name);if(h)m=MapViewOfFile(h,FILE_MAP_READ,0,0,sizeof(SHARE));if(!m)Sleep(50);}for(;;){LONG a=m->seq;if(a>1&&!(a&1)){r=m->frame;memcpy(tmp,m->d,STATESZ);MemoryBarrier();if(m->seq==a)break;}Sleep(1);}state_put(tmp);frame=r;an=0;}
  else if(c.op=='S')state_get(slot[c.slot&3]);else if(c.op=='G')state_put(slot[c.slot&3]);
  else if(c.op=='R'){keys=~c.k&0x3ff;for(u32 i=0;i<c.n;i++){nodraw=i+1<c.n;doframe();}r=frame;}
  if(!WriteFile(out,&r,4,&n,0)||(c.op=='R'&&!WriteFile(out,fb,sizeof fb,&n,0)))ExitProcess(0);}}
/* ---- PC side ---- */
static HWAVEOUT wo;static WAVEHDR wh[8];static s16 wb[8][ABUF*2];static int wi;static FILE*wavf;
static void audio_push(void){if(wavf)fwrite(abuf,4,ABUF,wavf);if(!wo)return;WAVEHDR*h=&wh[wi];int t=0;while(!(h->dwFlags&WHDR_DONE)&&(h->dwFlags&WHDR_PREPARED)&&t++<200)Sleep(1);if(h->dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(wo,h,sizeof*h);memcpy(wb[wi],abuf,sizeof abuf);memset(h,0,sizeof*h);h->lpData=(char*)wb[wi];h->dwBufferLength=sizeof abuf;waveOutPrepareHeader(wo,h,sizeof*h);waveOutWrite(wo,h,sizeof*h);wi=(wi+1)&3;}
static void savesram(const char*p){FILE*f=fopen(p,"wb");if(f){fwrite(sram,1,svsz,f);fclose(f);}}
static u32 crc(const u8*p,int n,u32 c){c=~c;while(n--){c^=*p++;for(int k=0;k<8;k++)c=c>>1^(c&1?0xedb88320:0);}return ~c;}
static const u32*pngsrc=fb;static void png(const char*fn){FILE*f=fopen(fn,"wb");if(!f)return;static u8 b[8+2+(240*3+6)*160*1+64];u8*p=b;
#define BE(q,v) ((q)[0]=(v)>>24,(q)[1]=(v)>>16,(q)[2]=(v)>>8,(q)[3]=(v))
 fwrite("\x89PNG\r\n\x1a\n",1,8,f);u8 h[25]={0,0,0,13,'I','H','D','R',0,0,0,240,0,0,0,160,8,2,0,0,0};u32 c=crc(h+4,17,0);BE(h+21,c);fwrite(h,1,25,f);
 u32 s1=1,s2=0;u8*q=p+8;memcpy(p+4,"IDAT",4);*q++=0x78;*q++=1;for(int y=0;y<160;y++){int n=721;*q++=y==159;*q++=n&255;*q++=n>>8;*q++=~n&255;*q++=(~n>>8)&255;u8*z=q;*q++=0;for(int x=0;x<240;x++){u32 v=pngsrc[y*240+x];*q++=v>>16;*q++=v>>8;*q++=v;}for(;z<q;z++){s1=(s1+*z)%65521;s2=(s2+s1)%65521;}}BE(q,s2<<16|s1);q+=4;int n=q-p-8;BE(p,n);c=crc(p+4,n+4,0);BE(q,c);q+=4;fwrite(p,1,q-p,f);fwrite("\0\0\0\0IEND\xae\x42\x60\x82",1,12,f);fclose(f);}
static void bmp4(const char*fn){FILE*f=fopen(fn,"wb");if(!f)return;BITMAPFILEHEADER h={0x4d42,54+sizeof big,0,0,54};BITMAPINFOHEADER b={40,960,-640,1,32};fwrite(&h,1,14,f);fwrite(&b,1,40,f);fwrite(big,1,sizeof big,f);fclose(f);}
static char gname[300]="GBA game";static int paused;
static LRESULT CALLBACK wp(HWND h,UINT m,WPARAM w,LPARAM l){LRESULT r;if(ui_msg(h,m,w,l,&r))return r;if(m==WM_KEYDOWN){if(paused||w==VK_ESCAPE)keypush(w);return 0;}if(m==WM_SYSKEYDOWN&&paused&&w!=VK_F4){keypush(w);return 0;}return DefWindowProc(h,m,w,l);}
static int inlist;
static void pausemenu(void){static u32 shot[240*160];memcpy(shot,fb,sizeof shot);paused=1;int o=options(1,inlist,shot);if(o==O_LIST)quit=2;else if(o==O_QUIT)quit=1;paused=0;}
static void input(void){PADS p=padread();keys=~gamekeys(p)&0x3ff;static int was;int m=(p&PB(P_HOME))||((p&PB(P_L3))&&(p&PB(P_R3))),k,esc=0;while((k=keypop()))if(k==VK_ESCAPE)esc=1;if(esc||(m&&!was)){if(wo)waveOutPause(wo);blip(1);pausemenu();if(wo)waveOutRestart(wo);keys=0x3ff;}was=m;}
/* test aid: call one translated function from outside, then continue */
static void callfn(u32 a,const u32*r){u32 s[16],pc=PC,t=Tbit,z=fZ,n=fN,c=fC,v=fV;s32 k=cyc;memcpy(s,R,sizeof s);memcpy(R,r,28);R[14]=0x08000001;Tbit=1;PC=a;cyc=100000;while(PC!=0x08000000&&cyc>0)dispatch();if(cyc<=0)logf_("callfn did not return\n");memcpy(R,s,sizeof s);PC=pc;Tbit=t;fZ=z;fN=n;fC=c;fV=v;cyc=k;}
static int fightat=-1,fightbg;static u32 fighte;static int god,dumpat=-1;static void dump(void){FILE*f=fopen("dump.bin","wb");fwrite(oam,1,0x400,f);fwrite(vram,1,0x18000,f);fwrite(pal,1,0x400,f);fwrite(io,1,0x400,f);fwrite(ewram,1,0x40000,f);fwrite(iwram,1,0x8000,f);fclose(f);}static void godmode(void){static int at=-1;if(at<0){for(int i=0x66b0;i<0x6cb0;i+=2)if(*(u16*)(ewram+i)==100&&*(u16*)(ewram+i+2)==100){at=i;fprintf(lg,"player hp at slot %d offset %x\n",(i-0x66b0)/0xc0,(i-0x66b0)%0xc0);break;}}else if(*(u16*)(ewram+at+2)==100)*(u16*)(ewram+at)=100;}
static void fight(void){u32 r[7]={fighte};callfn(0x080098cc,r);u32 q[7]={fightbg,0,0,1,1,0,0};callfn(0x08004610,q);}
/* script: "frame:keys[:hold],..." keys from abselrudRL (e=start,s=select); shots: "f1,f2" */
static char learnf[1200];static const char*svname;
static void finish(void){if(scouting)return;if(sram_dirty)savesram(svname);if(nlrn&&!pure){FILE*f=fopen(learnf,"a");if(f){for(int i=0;i<nlrn;i++)fprintf(f,"%c %x\n",lrn[i]&1?'T':'A',lrn[i]&~1u);fclose(f);}nlrn=0;/* enough missed code to be worth another translation pass */
 if(!headless&&frame&&slow*100.0/(frame*280896.0)>0.5){char s[1200];snprintf(s,sizeof s,"%s",learnf);strcpy(strrchr(s,'\\'),"\\stale");if((f=fopen(s,"w")))fclose(f);}}}
int main(int ac,char**av){char dir[1024],path[1200]="rom.gba";GetModuleFileNameA(0,dir,sizeof dir);*strrchr(dir,'\\')=0;snprintf(learnf,sizeof learnf,"%s\\learned.txt",dir);u32 hash0=0;int hashes=0;
 for(int i=1;i<ac;i++)if(!strcmp(av[i],"--home")&&i+1<ac)snprintf(dir,sizeof dir,"%s",av[i+1]);SetCurrentDirectoryA(dir);settings_load();const char*lgn=0;const char*scr="",*sh="",*od="shots",*sv="mmbn1.sav";int nf=0,allf=0,full=0,live=0;const char*scoutmap=0;char dataf[1024];snprintf(dataf,sizeof dataf,"%s",learnf);*strrchr(dataf,'\\')=0;double fms=0;int fnc=0;
 for(int i=1;i<ac;i++){if(!strcmp(av[i],"--frames"))nf=atoi(av[++i]),headless=1;else if(!strcmp(av[i],"--rom"))snprintf(path,sizeof path,"%s",av[++i]);else if(!strcmp(av[i],"--list"))inlist=1;else if(!strcmp(av[i],"--full"))full=1;else if(!strcmp(av[i],"--live"))live=1;else if(!strcmp(av[i],"--scout"))scoutmap=av[++i],scouting=headless=1;else if(!strcmp(av[i],"--interp"))pure=1;else if(!strcmp(av[i],"--hashes"))hashes=1;else if(!strcmp(av[i],"--keys"))scr=av[++i];else if(!strcmp(av[i],"--shots"))sh=av[++i];else if(!strcmp(av[i],"--out"))od=av[++i];else if(!strcmp(av[i],"--save"))sv=av[++i];else if(!strcmp(av[i],"--fight")){fightat=atoi(av[++i]);fighte=strtoul(av[++i],0,16);fightbg=atoi(av[++i]);}else if(!strcmp(av[i],"--dump"))dumpat=atoi(av[++i]);else if(!strcmp(av[i],"--filters"))allf=1;else if(!strcmp(av[i],"--god"))god=1;else if(!strcmp(av[i],"--log"))lgn=av[++i];else if(!strcmp(av[i],"--wav"))wavf=fopen(av[++i],"wb");}
 lg=fopen(lgn?lgn:headless?"log-test.txt":"log.txt","w");FILE*f=fopen(path,"rb");if(!f){MessageBoxA(0,"The game file could not be opened.","gba-native",0);return 1;}rom=calloc(1,0x2000010);romsz=fread(rom,1,0x2000000,f);fclose(f);
 if(crc(rom,romsz,0)!=ROMCRC){if(headless)printf("wrong rom\n");return 12;}
 {const char*b=path;for(const char*c=path;*c;c++)if(*c=='\\'||*c=='/')b=c+1;snprintf(gname,sizeof gname,"%s",b);char*e=strrchr(gname,'.');if(e)*e=0;}seen=calloc(romsz/8+1,1);rc=calloc((0x48000>>1)+1,sizeof*rc);savedetect();svname=sv;
 memset(sram,0xff,sizeof sram);if((f=fopen(sv,"rb"))){fread(sram,1,svsz,f);fclose(f);}
 PC=0x08000000;R[13]=0x03007f00;bank[1][0]=0x03007fa0;bank[2][0]=0x03007fe0;mode=0x1f;Ibit=0;IO16(0)=0x80;IO16(0x88)=0x200;IO16(0x20)=IO16(0x26)=IO16(0x30)=IO16(0x36)=0x100;IO16(0x134)=0x8000;IO16(0x130)=0x3ff;
 snprintf(trrom,sizeof trrom,"%s",path);if(scouting)return scout(scoutmap);
 if(headless){CreateDirectoryA(od,0);LARGE_INTEGER a,b,q;QueryPerformanceCounter(&a);for(int i=0;i<nf;i++){u16 v=0;for(const char*p=scr;*p;){int fr0=strtol(p,(char**)&p,10),hold=6;u16 kk=0;if(*p==':')p++;while(*p&&*p!=','&&*p!=':'){switch(*p){case 'a':kk|=1;break;case 'b':kk|=2;break;case 's':kk|=4;break;case 'e':kk|=8;break;case 'r':kk|=16;break;case 'l':kk|=32;break;case 'u':kk|=64;break;case 'd':kk|=128;break;case 'R':kk|=256;break;case 'L':kk|=512;break;}p++;}if(*p==':')hold=strtol(p+1,(char**)&p,10);if(*p==',')p++;if(i>=fr0&&i<fr0+hold)v|=kk;}keys=~v&0x3ff;if(i==fightat)fight();doframe();pngsrc=fb;if(live){ui_lang=1;share();pngsrc=tr_pic(fb,dataf,gname);Sleep(14);}if(hashes)hash0=crc((u8*)fb,sizeof fb,hash0);if(i==dumpat)dump();if(god&&i>fightat+60)godmode();
   for(const char*p=sh;*p;){int s=strtol(p,(char**)&p,10);if(*p==',')p++;if(s==i){char n[300];sprintf(n,"%s/%05d.png",od,i);png(n);if(allf)for(int k=1;k<3;k++){LARGE_INTEGER p0,p1;QueryPerformanceCounter(&p0);smooth(fb,k);QueryPerformanceCounter(&p1);QueryPerformanceFrequency(&q);fms+=(p1.QuadPart-p0.QuadPart)*1000.0/q.QuadPart;fnc++;sprintf(n,"%s/%05d_%d.bmp",od,i,k);bmp4(n);}}}}
  QueryPerformanceCounter(&b);QueryPerformanceFrequency(&q);int nlrn0=nlrn;finish();if(hashes)printf("hash %08x\n",hash0);if(fnc)printf("filter %.2f ms\n",fms/fnc);printf("frames %d pc %08x mode %d dispcnt %04x rms %.1f fps %.0f late %d fallback %.3f%% learned %d save %d\n",frame,PC,rd8(0x02006cb8),IO16(0),sumsq/(totsamp?totsamp:1),nf*(double)q.QuadPart/(b.QuadPart-a.QuadPart),lagf,slow*100.0/(nf*280896.0),nlrn0,stype);return 0;}
 SetProcessDPIAware();timeBeginPeriod(1);mkwindow(wp,gname,full);SetForegroundWindow(wnd);
 WAVEFORMATEX wf={WAVE_FORMAT_PCM,2,32768,131072,4,16,0};if(waveOutOpen(&wo,WAVE_MAPPER,&wf,0,0,0))wo=0;
 LARGE_INTEGER q,t0,t;QueryPerformanceFrequency(&q);QueryPerformanceCounter(&t0);double next=t0.QuadPart,per=q.QuadPart/59.7275;
 while(!quit){pump();input();if(quit)break;int ff=GetForegroundWindow()==wnd&&(GetAsyncKeyState(VK_TAB)&0x8000);HWAVEOUT kw=wo;if(ff)wo=0;for(int i=0;i<(ff?4:1);i++)doframe();wo=kw;share();present(tr_pic(fb,dataf,gname));if(sram_dirty&&!--sram_dirty)savesram(sv);
  next+=per;QueryPerformanceCounter(&t);if(t.QuadPart>next+per*6)next=t.QuadPart;while(t.QuadPart<next){double ms=(next-t.QuadPart)*1000/q.QuadPart;Sleep(ms>2?(DWORD)(ms-1):0);QueryPerformanceCounter(&t);}}
 finish();settings_save();if(wo)waveOutReset(wo);return quit==2?(isfull()?11:10):0;}
