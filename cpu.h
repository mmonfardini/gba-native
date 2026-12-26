#pragma once
#include <stdint.h>
#include <string.h>
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef uint64_t u64;typedef int8_t s8;typedef int16_t s16;typedef int32_t s32;typedef int64_t s64;
extern u32 R[16],PC,fN,fZ,fC,fV,Tbit;extern s32 cyc;
u32 rd8(u32),rd16(u32),rd32(u32);void wr8(u32,u32),wr16(u32,u32),wr32(u32,u32);
void swi(u32),bad(u32),miss(void);u32 get_cpsr(void),get_spsr(void);void set_cpsr(u32,u32),set_spsr(u32,u32),ret_spsr(u32);u32*usr_reg(int);
static inline u32 ldr(u32 a){u32 v=rd32(a),s=(a&3)*8;return s?(v>>s)|(v<<(32-s)):v;}
#define NZ(x) (fN=(u32)(x)>>31,fZ=(x)==0)
#define BX(x) do{u32 q=(x);Tbit=q&1;PC=q&(Tbit?~1u:~3u);}while(0)
#define ADDS(D,A,B) do{u32 a_=(A),b_=(B),d_=a_+b_;NZ(d_);fC=d_<a_;fV=(~(a_^b_)&(a_^d_))>>31;D=d_;}while(0)
#define SUBS(D,A,B) do{u32 a_=(A),b_=(B),d_=a_-b_;NZ(d_);fC=a_>=b_;fV=((a_^b_)&(a_^d_))>>31;D=d_;}while(0)
#define ADCS(D,A,B) do{u32 a_=(A),b_=(B);u64 t_=(u64)a_+b_+fC;u32 d_=(u32)t_;NZ(d_);fC=(u32)(t_>>32);fV=(~(a_^b_)&(a_^d_))>>31;D=d_;}while(0)
#define SBCS(D,A,B) ADCS(D,A,~(B))
#define CMP(A,B) do{u32 x_;SUBS(x_,A,B);(void)x_;}while(0)
#define CMN(A,B) do{u32 x_;ADDS(x_,A,B);(void)x_;}while(0)
static inline u32 shi0(u32 v,u32 n,u32*c){if(!n)return v;*c=(v>>(32-n))&1;return v<<n;}
static inline u32 shi1(u32 v,u32 n,u32*c){if(!n){*c=v>>31;return 0;}*c=(v>>(n-1))&1;return v>>n;}
static inline u32 shi2(u32 v,u32 n,u32*c){if(!n){*c=v>>31;return (u32)((s32)v>>31);}*c=(v>>(n-1))&1;return (u32)((s32)v>>n);}
static inline u32 shi3(u32 v,u32 n,u32*c){if(!n){u32 r=(v>>1)|(*c<<31);*c=v&1;return r;}*c=(v>>(n-1))&1;return (v>>n)|(v<<(32-n));}
static inline u32 shr0(u32 v,u32 n,u32*c){if(!n)return v;if(n<32)return shi0(v,n,c);*c=n==32?v&1:0;return 0;}
static inline u32 shr1(u32 v,u32 n,u32*c){if(!n)return v;if(n<32)return shi1(v,n,c);*c=n==32?v>>31:0;return 0;}
static inline u32 shr2(u32 v,u32 n,u32*c){if(!n)return v;if(n<32)return shi2(v,n,c);*c=v>>31;return (u32)((s32)v>>31);}
static inline u32 shr3(u32 v,u32 n,u32*c){if(!n)return v;n&=31;if(!n){*c=v>>31;return v;}return shi3(v,n,c);}
#define SH(D,F,S,N) do{u32 c_=fC,d_=F(S,N,&c_);fC=c_;NZ(d_);D=d_;}while(0)
#define LSLI(D,S,N) SH(D,shi0,S,N)
#define LSRI(D,S,N) SH(D,shi1,S,N)
#define ASRI(D,S,N) SH(D,shi2,S,N)
#define LSLR(D,S) SH(D,shr0,D,(S)&255)
#define LSRR(D,S) SH(D,shr1,D,(S)&255)
#define ASRR(D,S) SH(D,shr2,D,(S)&255)
#define RORR(D,S) SH(D,shr3,D,(S)&255)
