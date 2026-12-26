// Fallback for code the finder missed: runs one block, an instruction at a time.
static int ithumb(void){u32 a=PC,h=rd16(a);int d=h&7,s=h>>3&7,n=h>>6&7,rd=h>>8&7,i5=h>>6&31;u32 im=h&255;PC=a+2;
#define HR(x) ((x)==15?a+4:R[x])
 switch(h>>12){
 case 0:case 1:if((h&0xf800)==0x1800){u32 b=h&0x400?(u32)n:R[n];if(h&0x200)SUBS(R[d],R[s],b);else ADDS(R[d],R[s],b);}else switch(h>>11&3){case 0:LSLI(R[d],R[s],i5);break;case 1:LSRI(R[d],R[s],i5);break;default:ASRI(R[d],R[s],i5);}return 0;
 case 2:if(h&0x800)CMP(R[rd],im);else{R[rd]=im;NZ(im);}return 0;
 case 3:if(h&0x800)SUBS(R[rd],R[rd],im);else ADDS(R[rd],R[rd],im);return 0;
 case 4:if((h&0xfc00)==0x4000){u32 S=R[s];switch(h>>6&15){case 0:R[d]&=S;NZ(R[d]);break;case 1:R[d]^=S;NZ(R[d]);break;case 2:LSLR(R[d],S);break;case 3:LSRR(R[d],S);break;case 4:ASRR(R[d],S);break;case 5:ADCS(R[d],R[d],S);break;case 6:SBCS(R[d],R[d],S);break;case 7:RORR(R[d],S);break;case 8:NZ(R[d]&S);break;case 9:SUBS(R[d],0u,S);break;case 10:CMP(R[d],S);break;case 11:CMN(R[d],S);break;case 12:R[d]|=S;NZ(R[d]);break;case 13:R[d]*=S;NZ(R[d]);break;case 14:R[d]&=~S;NZ(R[d]);break;default:R[d]=~S;NZ(R[d]);}return 0;}
  if((h&0xfc00)==0x4400){int D=d|(h>>4&8),S=h>>3&15,p=h>>8&3;if(p==3){BX(HR(S));return 1;}if(p==1){CMP(HR(D),HR(S));return 0;}u32 e=p==2?HR(S):HR(D)+HR(S);if(D==15){PC=e&~1u;return 1;}R[D]=e;return 0;}
  R[rd]=rd32(((a+4)&~3u)+im*4);return 0;
 case 5:{u32 A=R[s]+R[n];switch(h>>9&7){case 0:wr32(A,R[d]);break;case 1:wr16(A,R[d]);break;case 2:wr8(A,R[d]);break;case 3:R[d]=(s32)(s8)rd8(A);break;case 4:R[d]=ldr(A);break;case 5:R[d]=rd16(A);break;case 6:R[d]=rd8(A);break;default:R[d]=(s32)(s16)rd16(A);}return 0;}
 case 6:if(h&0x800)R[d]=ldr(R[s]+i5*4);else wr32(R[s]+i5*4,R[d]);return 0;
 case 7:if(h&0x800)R[d]=rd8(R[s]+i5);else wr8(R[s]+i5,R[d]);return 0;
 case 8:if(h&0x800)R[d]=rd16(R[s]+i5*2);else wr16(R[s]+i5*2,R[d]);return 0;
 case 9:if(h&0x800)R[rd]=ldr(R[13]+im*4);else wr32(R[13]+im*4,R[rd]);return 0;
 case 10:R[rd]=(h&0x800?R[13]:((a+4)&~3u))+im*4;return 0;
 case 11:if((h&0xff00)==0xb000){u32 v=(h&127)*4;R[13]+=h&128?-v:v;return 0;}
  if((h&0xfe00)==0xb400){int c=__builtin_popcount(h&0x1ff);u32 p=R[13]-=c*4;for(int i=0;i<8;i++)if(h>>i&1){wr32(p,R[i]);p+=4;}if(h&256)wr32(p,R[14]);return 0;}
  if((h&0xfe00)==0xbc00){int c=__builtin_popcount(h&0x1ff);u32 p=R[13];R[13]+=c*4;for(int i=0;i<8;i++)if(h>>i&1){R[i]=rd32(p);p+=4;}if(h&256){PC=rd32(p)&~1u;return 1;}return 0;}
  bad(a);return 1;
 case 12:{u32 p=R[rd];int wb=!(h&0x800)||!(im>>rd&1);if(h&0x800){for(int i=0;i<8;i++)if(h>>i&1){R[i]=rd32(p);p+=4;}}else for(int i=0;i<8;i++)if(h>>i&1){wr32(p,R[i]);p+=4;}if(wb)R[rd]=p;return 0;}
 case 13:{int k=h>>8&15;if(k==15){swi(im);return 1;}if(k==14){bad(a);return 1;}if(cond(k)){PC=a+4+(s32)(s8)im*2;return 1;}return 0;}
 case 14:if(h&0x800){bad(a);return 1;}PC=a+4+((s32)(h<<21)>>20);return 1;
 default:if(h&0x800){u32 t=R[14]+(h&0x7ff)*2;R[14]=a+3;PC=t&~1u;return 1;}{u32 l=rd16(a+2);R[14]=a+4+((s32)(h<<21)>>9);if((l&0xf800)==0xf800){u32 t=R[14]+(l&0x7ff)*2;R[14]=a+5;PC=t&~1u;cyc-=3;return 1;}return 0;}
 }}
static int iarm(void){u32 a=PC,w=rd32(a);PC=a+4;int cc=w>>28;if(cc==15){bad(a);return 1;}if(!cond(cc))return 0;int rn=w>>16&15,rd=w>>12&15,rs=w>>8&15,rm=w&15;
#define AR(x,p) ((x)==15?a+(p):R[x])
 if((w&0x0ffffff0)==0x012fff10){BX(AR(rm,8));return 1;}
 if((w&0x0fc000f0)==0x90){u32 v=R[rm]*R[rs]+(w>>21&1?R[rd]:0);R[rn]=v;if(w>>20&1)NZ(v);return 0;}
 if((w&0x0f8000f0)==0x00800090){u64 t=w>>22&1?(u64)((s64)(s32)R[rm]*(s32)R[rs]):(u64)R[rm]*R[rs];if(w>>21&1)t+=((u64)R[rn]<<32)|R[rd];R[rd]=(u32)t;R[rn]=(u32)(t>>32);if(w>>20&1){fN=(u32)(t>>63);fZ=t==0;}return 0;}
 if((w&0x0fb00ff0)==0x01000090){u32 p=R[rn],t;if(w>>22&1){t=rd8(p);wr8(p,R[rm]);}else{t=ldr(p);wr32(p,R[rm]);}R[rd]=t;return 0;}
 if((w&0x0e000090)==0x90){int P=w>>24&1,U=w>>23&1,W=w>>21&1,L=w>>20&1,k=w>>5&3;if(!k||(!L&&k!=1)){bad(a);return 1;}u32 off=w>>22&1?((w>>4&0xf0)|rm):R[rm],b=AR(rn,8),e=U?b+off:b-off,p=P?e:b,v=0;if(L)v=k==1?rd16(p):k==2?(u32)(s32)(s8)rd8(p):(u32)(s32)(s16)rd16(p);else wr16(p,AR(rd,12));if(!P||W)R[rn]=e;if(L)R[rd]=v;return 0;}
 if((w&0x0fbf0fff)==0x010f0000){R[rd]=w>>22&1?get_spsr():get_cpsr();return 0;}
 if((w&0x0db0f000)==0x0120f000){u32 v=w>>25&1?(rs?((w&255)>>(rs*2))|((w&255)<<(32-rs*2)):(w&255)):R[rm],m=0;for(int i=0;i<4;i++)if(w>>(16+i)&1)m|=255u<<(i*8);if(w>>22&1)set_spsr(v,m);else set_cpsr(v,m);return 1;}
 switch(w>>25&7){
 case 0:case 1:{int op=w>>21&15,S=w>>20&1,pp=8;u32 c=fC,y,x,t=0;if(w>>25&1){y=w&255;if(rs){y=(y>>(rs*2))|(y<<(32-rs*2));c=y>>31;}}else{int ty=w>>5&3;if(w>>4&1){pp=12;u32 q=R[rs]&255,v=AR(rm,12);y=ty==0?shr0(v,q,&c):ty==1?shr1(v,q,&c):ty==2?shr2(v,q,&c):shr3(v,q,&c);}else{u32 q=w>>7&31,v=AR(rm,8);y=ty==0?shi0(v,q,&c):ty==1?shi1(v,q,&c):ty==2?shi2(v,q,&c):shi3(v,q,&c);}}
  x=AR(rn,pp);int f=S&&rd!=15;u32 oc=fC;
  switch(op){case 8:t=x&y;NZ(t);fC=c;return 0;case 9:t=x^y;NZ(t);fC=c;return 0;case 10:CMP(x,y);return 0;case 11:CMN(x,y);return 0;
  case 2:if(f)SUBS(t,x,y);else t=x-y;break;case 3:if(f)SUBS(t,y,x);else t=y-x;break;case 4:if(f)ADDS(t,x,y);else t=x+y;break;case 5:if(f)ADCS(t,x,y);else t=x+y+oc;break;case 6:if(f)SBCS(t,x,y);else t=x-y-!oc;break;case 7:if(f)SBCS(t,y,x);else t=y-x-!oc;break;
  default:t=op==0?x&y:op==1?x^y:op==12?x|y:op==13?y:op==14?x&~y:~y;if(f){NZ(t);fC=c;}}
  if(rd==15){if(S)ret_spsr(t);else PC=t&~3u;return 1;}R[rd]=t;return 0;}
 case 2:case 3:{if((w>>25&1)&&(w>>4&1)){bad(a);return 1;}int P=w>>24&1,U=w>>23&1,B=w>>22&1,W=w>>21&1,L=w>>20&1;u32 c=fC,off=w&0xfff;if(w>>25&1){u32 q=w>>7&31;int ty=w>>5&3;off=ty==0?shi0(R[rm],q,&c):ty==1?shi1(R[rm],q,&c):ty==2?shi2(R[rm],q,&c):shi3(R[rm],q,&c);}
  u32 b=AR(rn,8),e=U?b+off:b-off,p=P?e:b,v=0;if(L)v=B?rd8(p):ldr(p);else if(B)wr8(p,AR(rd,12));else wr32(p,AR(rd,12));if(!P||W)R[rn]=e;if(L){if(rd==15){PC=v&~3u;return 1;}R[rd]=v;}return 0;}
 case 4:{int P=w>>24&1,U=w>>23&1,S=w>>22&1,W=w>>21&1,L=w>>20&1,n=__builtin_popcount(w&0xffff)*4;u32 b=R[rn],p=b+(U?(P?4:0):(P?-n:4-n)),e=U?b+n:b-n;int usr=S&&!(L&&(w>>15&1));
  if(L){if(W)R[rn]=e;for(int i=0;i<15;i++)if(w>>i&1){u32 v=rd32(p);p+=4;if(usr&&(i==13||i==14))*usr_reg(i)=v;else R[i]=v;}if(w>>15&1){u32 v=rd32(p);if(S)ret_spsr(v);else PC=v&~3u;return 1;}}
  else{for(int i=0;i<16;i++)if(w>>i&1){wr32(p,usr&&(i==13||i==14)?*usr_reg(i):AR(i,12));p+=4;}if(W)R[rn]=e;}return 0;}
 case 5:if(w>>24&1)R[14]=a+4;PC=a+8+((s32)(w<<8)>>6);return 1;
 case 7:if(w>>24&1){swi(w>>16&255);return 1;}
 }bad(a);return 1;}
