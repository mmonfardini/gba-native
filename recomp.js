// Finds a GBA game's Thumb/ARM code and translates it into C. Usage: node recomp.js rom.gba gen [learned.txt]
const fs=require('fs'),path=require('path');
const rom=fs.readFileSync(process.argv[2]),out=process.argv[3];fs.mkdirSync(out,{recursive:true});
const u16=a=>rom.readUInt16LE(a),u32=a=>rom.readUInt32LE(a),hx=x=>'0x'+(x>>>0).toString(16)+'u';
const BASE=0x08000000,CH=0x800;
const N=rom.length,VT=new Uint8Array(N+4),VA=new Uint8Array(N+4);
/* ---- code finder: follow the program from its entry point, then follow pointers to functions ---- */
const inRom=v=>v>=BASE&&v<BASE+N-3;
const badT=h=>{const t=h>>>8;return (t>=0xb1&&t<=0xb3)||(t>=0xb6&&t<=0xbb)||t===0xbe||t===0xbf||t===0xde||(h>>>11)===0x1d||(h&0xff80)===0x4780||(h&0xff00)===0xb800};
const endT=h=>(h&0xff00)===0xbd00||(h&0xff00)===0x4700||(h&0xff87)===0x4687||(h&0xf800)===0xe000;
function plausible(o){const a=u16(o),b=u16(o+2);if((a===0&&b===0)||a===0xffff)return false;for(let i=0;i<600;i++,o+=2){if(o>=N-3)return false;const h=u16(o);if(badT(h)||h===0xffff)return false;if((h&0xf800)===0xf000){if((u16(o+2)&0xf800)!==0xf800)return false;const t=o+4+(((h&0x7ff)<<21)>>9)+(u16(o+2)&0x7ff)*2;if(t<0||t>=N)return false;o+=2;continue}if((h&0xf800)===0xf800)return false;if(endT(h))return true}return false}
const work=[];const addT=o=>{o&=~1;if(o>=0&&o<N-3&&!VT[o])work.push([0,o])},addA=o=>{o&=~3;if(o>=0&&o<N-3&&!VA[o])work.push([1,o])};
const maybeA=o=>{let n=0;for(let i=0;i<8;i++)if(o+i*4<N-3&&u32(o+i*4)>>>28===14)n++;if(n>=6)addA(o)};
const addPtr=v=>{if(inRom(v)&&v&1&&plausible(v-1-BASE)){addT(v-1-BASE);return true}return false};
function literal(v,recent){if(!inRom(v))return;if(v&1){addPtr(v);return}if(v&3)return;recent.push(v-BASE);let o=v-BASE,k=0;while(o<N-3&&k<4096&&addPtr(u32(o))){o+=4;k++}}
function jumpTable(o,recent){for(const t of recent.slice(-4)){let p=t,k=0;while(p<N-3&&k<1024){const w=u32(p);if(!inRom(w)||w&1||Math.abs(w-BASE-o)>0x10000||badT(u16(w-BASE)))break;addT(w-BASE);p+=4;k++}}}
function traceT(o){const K=[],recent=[];let link=false;for(;o<N-3&&!VT[o];o+=2){const h=u16(o);if(badT(h))return;VT[o]=1;const was=link;link=h===0x46fe;
 if((h&0xf800)===0x4800){const p=((o+4)&~3)+(h&255)*4;if(p<N-3){const v=u32(p);K[h>>8&7]=v;literal(v,recent)}}
 else if((h&0xff00)===0x4600){const d=h&7|h>>4&8,s=h>>3&15;if(d===15){jumpTable(o,recent);if(K[s]!==undefined&&inRom(K[s]))addT(K[s]-BASE);if(!was)return}else K[d]=K[s]}
 else if((h&0xff87)===0x4487)return;
 else if((h&0xff80)===0x4700){const s=h>>3&15,v=s===15?BASE+((o+4)&~3):K[s];if(v!==undefined&&inRom(v)){if(v&1)addT(v-BASE);else maybeA(v-BASE)}if(!was)return}
 else if((h&0xff00)===0xbd00)return;
 else if((h&0xf000)===0xd000&&(h>>8&15)<14)addT(o+4+((h<<24)>>23));
 else if((h&0xf800)===0xe000){addT(o+4+((h<<21)>>20));if(!was)return}
 else if((h&0xf800)===0xf000&&(u16(o+2)&0xf800)===0xf800){addT(o+4+((h<<21)>>9)+(u16(o+2)&0x7ff)*2);o+=2}
 else if((h&0xf800)===0xf800)return}}
function traceA(o){const K=[],recent=[];let link=false;for(;o<N-3&&!VA[o];o+=4){const w=u32(o),cc=w>>>28,al=cc===14;if(cc===15||w===0)return;VA[o]=1;const was=link;link=(w&0x0fffffff)===0x01a0e00f;
 if((w&0x0ffffff0)===0x012fff10){const s=w&15,v=s===15?BASE+o+8:K[s];if(v!==undefined&&inRom(v)){if(v&1)addT(v-BASE);else maybeA(v-BASE)}if(al&&!was)return;continue}
 if((w&0x0e000000)===0x0a000000){addA(o+8+((w<<8)>>6));if(al&&!(w>>>24&1))return;continue}
 if((w&0x0f7f0000)===0x051f0000){const p=o+8+(w>>>23&1?1:-1)*(w&0xfff);if(p>=0&&p<N-3){const v=u32(p),d=w>>12&15;if(d===15){if(inRom(v))addA(v-BASE);if(al&&!was)return}else{K[d]=v;literal(v,recent)}}continue}
 if((w&0x0fe00000)===0x02800000&&(w>>16&15)===15&&(w>>12&15)!==15){const r=(w>>8&15)*2,i=w&255;K[w>>12&15]=(BASE+o+8+(r?((i>>>r)|(i<<(32-r)))>>>0:i))>>>0;continue}
 if((w&0x0e108000)===0x08108000){if(al)return;continue}
 if((w&0x0c000000)===0&&(w>>12&15)===15&&(w&0x01900000)!==0x01100000&&(w&0x0fb00000)!==0x01200000&&(w&0x0e000090)!==0x90){if(al&&!was)return}
 else if((w&0x0c10f000)===0x0410f000&&al&&!was)return}}
const flush=()=>{while(work.length){const [m,o]=work.pop();m?traceA(o):traceT(o)}};
addA(0);flush();
if(process.argv[4]&&fs.existsSync(process.argv[4]))for(const l of fs.readFileSync(process.argv[4],'utf8').split(/\r?\n/)){const m=/^([TA]) ([0-9a-f]+)$/.exec(l);if(m)(m[1]==='T'?addT:addA)(parseInt(m[2],16))}flush();
{const isP=o=>{if(o<0||o>=N-3)return false;const v=u32(o);return inRom(v)&&(v&1)===1&&plausible(v-1-BASE)};
 for(let o=0;o<N-3;o+=4){const v=u32(o);if(!inRom(v)||!(v&1))continue;const t=v-1-BASE;if(VT[t]||!plausible(t))continue;if((u16(t)&0xff00)===0xb500||isP(o-4)||isP(o+4))addT(t)}flush()}
const CC=['fZ','!fZ','fC','!fC','fN','!fN','fV','!fV','(fC&&!fZ)','(!fC||fZ)','(fN==fV)','(fN!=fV)','(!fZ&&fN==fV)','(fZ||fN!=fV)','1','0'];
let lo,hi,targets,pre,vis;
const jump=(t,n)=>{const o=t-BASE;if(o>=lo&&o<hi&&vis[o]){targets.add(o);return 'if((cyc-='+n+')>0)goto '+pre+o.toString(16)+';PC='+hx(t)+';return;'}return 'cyc-='+n+';PC='+hx(t)+';return;'};
function thumb(o){const h=u16(o),a=BASE+o,d=h&7,s=h>>3&7,n=h>>6&7,im=h&255,rd=h>>8&7,i5=h>>6&31,c=1;
 const R=x=>x===15?hx(a+4):'R['+x+']';
 switch(h>>12){
 case 0:case 1:{if((h&0xF800)===0x1800){const b=h&0x400?n+'u':'R['+n+']';return (h&0x200?'SUBS':'ADDS')+'(R['+d+'],R['+s+'],'+b+');'}
  const k=h>>11&3;return ['LSLI','LSRI','ASRI'][k]+'(R['+d+'],R['+s+'],'+i5+');'}
 case 2:return h&0x800?'CMP(R['+rd+'],'+im+'u);':'R['+rd+']='+im+';NZ(R['+rd+']);';
 case 3:return (h&0x800?'SUBS':'ADDS')+'(R['+rd+'],R['+rd+'],'+im+'u);';
 case 4:
  if((h&0xFC00)===0x4000){const D='R['+d+']',S='R['+s+']';return [D+'&='+S+';NZ('+D+');',D+'^='+S+';NZ('+D+');','LSLR('+D+','+S+');','LSRR('+D+','+S+');','ASRR('+D+','+S+');','ADCS('+D+','+D+','+S+');','SBCS('+D+','+D+','+S+');','RORR('+D+','+S+');','{u32 t='+D+'&'+S+';NZ(t);}','SUBS('+D+',0u,'+S+');','CMP('+D+','+S+');','CMN('+D+','+S+');',D+'|='+S+';NZ('+D+');',D+'*='+S+';NZ('+D+');',D+'&=~'+S+';NZ('+D+');',D+'=~'+S+';NZ('+D+');'][h>>6&15]}
  if((h&0xFC00)===0x4400){const D=d|(h>>4&8),S=h>>3&15,p=h>>8&3;if(p===3)return 'cyc-='+c+';BX('+R(S)+');return;';
   if(p===1)return 'CMP('+R(D)+','+R(S)+');';const e=p===2?R(S):R(D)+'+'+R(S);return D===15?'cyc-='+c+';PC=('+e+')&~1u;return;':'R['+D+']='+e+';'}
  return 'R['+rd+']='+((((a+4)&~3)+im*4-BASE)<rom.length-3?hx(u32(((a+4)&~3)+im*4-BASE)):'0')+';';
 case 5:{const A='R['+s+']+R['+n+']',D='R['+d+']';return ['wr32('+A+','+D+');','wr16('+A+','+D+');','wr8('+A+','+D+');',D+'=(s32)(s8)rd8('+A+');',D+'=ldr('+A+');',D+'=rd16('+A+');',D+'=rd8('+A+');',D+'=(s32)(s16)rd16('+A+');'][h>>9&7]}
 case 6:return h&0x800?'R['+d+']=ldr(R['+s+']+'+i5*4+');':'wr32(R['+s+']+'+i5*4+',R['+d+']);';
 case 7:return h&0x800?'R['+d+']=rd8(R['+s+']+'+i5+');':'wr8(R['+s+']+'+i5+',R['+d+']);';
 case 8:return h&0x800?'R['+d+']=rd16(R['+s+']+'+i5*2+');':'wr16(R['+s+']+'+i5*2+',R['+d+']);';
 case 9:return h&0x800?'R['+rd+']=ldr(R[13]+'+im*4+');':'wr32(R[13]+'+im*4+',R['+rd+']);';
 case 10:return 'R['+rd+']='+(h&0x800?'R[13]+'+im*4:hx(((a+4)&~3)+im*4))+';';
 case 11:{if((h&0xFF00)===0xB000)return 'R[13]'+(h&128?'-':'+')+'='+(h&127)*4+';';
  const L=[];for(let i=0;i<8;i++)if(h>>i&1)L.push(i);
  if((h&0xFE00)===0xB400){if(h&256)L.push(14);return '{u32 p=R[13]-='+L.length*4+';'+L.map((r,i)=>'wr32(p+'+i*4+',R['+r+']);').join('')+'}'}
  if((h&0xFE00)===0xBC00)return '{u32 p=R[13];R[13]+='+(L.length+(h>>8&1))*4+';'+L.map((r,i)=>'R['+r+']=rd32(p+'+i*4+');').join('')+(h&256?'cyc-='+c+';PC=rd32(p+'+L.length*4+')&~1u;return;':'')+'}';
  return 'bad('+hx(a)+');return;'}
 case 12:{const L=[];for(let i=0;i<8;i++)if(h>>i&1)L.push(i);const wb=!(h&0x800)||!(im>>rd&1);
  return '{u32 p=R['+rd+'];'+(h&0x800?L.map((r,i)=>'R['+r+']=rd32(p+'+i*4+');').join(''):L.map((r,i)=>'wr32(p+'+i*4+',R['+r+']);').join(''))+(wb?'R['+rd+']=p+'+L.length*4+';':'')+'}'}
 case 13:{const k=h>>8&15;if(k===15)return 'cyc-='+c+';PC='+hx(a+2)+';swi('+im+');return;';if(k===14)return 'bad('+hx(a)+');return;';return 'if('+CC[k]+'){'+jump(a+4+((im<<24)>>23),c)+'}'}
 case 14:return h&0x800?'bad('+hx(a)+');return;':jump(a+4+(((h&0x7FF)<<21)>>20),c);
 case 15:{if(h&0x800)return '{u32 t=R[14]+'+(h&0x7FF)*2+';R[14]='+hx(a+3)+';cyc-='+c+';PC=t&~1u;return;}';const l=u16(o+2);const f=((h&0x7FF)<<21)>>9;
  if((l&0xF800)===0xF800)return 'R[14]='+hx(a+5)+';cyc-='+(c+3)+';PC='+hx(a+4+f+(l&0x7FF)*2)+';return;';return 'R[14]='+hx(a+4+f)+';'}
 }}
function arm(o){const w=u32(o),a=BASE+o,cc=w>>>28,c=1;const rn=w>>16&15,rd=w>>12&15,rs=w>>8&15,rm=w&15;const R=(x,p=8)=>x===15?hx(a+p):'R['+x+']';let b;
 if(cc===15)return 'bad('+hx(a)+');return;';
 const setpc=e=>'cyc-='+c+';PC=('+e+')&~3u;return;';
 if((w&0x0ffffff0)===0x012fff10)b='cyc-='+c+';BX('+R(rm)+');return;';
 else if((w&0x0fc000f0)===0x00000090){const S=w>>20&1;b='R['+rn+']=R['+rm+']*R['+rs+']'+(w>>21&1?'+R['+rd+']':'')+';'+(S?'NZ(R['+rn+']);':'')}
 else if((w&0x0f8000f0)===0x00800090){const sg=w>>22&1,acc=w>>21&1;b='{u64 t='+(sg?'(u64)((s64)(s32)R['+rm+']*(s32)R['+rs+'])':'(u64)R['+rm+']*R['+rs+']')+(acc?'+(((u64)R['+rn+']<<32)|R['+rd+'])':'')+';R['+rd+']=(u32)t;R['+rn+']=(u32)(t>>32);'+(w>>20&1?'fN=(u32)(t>>63);fZ=t==0;':'')+'}'}
 else if((w&0x0fb00ff0)===0x01000090)b=w>>22&1?'{u32 p=R['+rn+'],t=rd8(p);wr8(p,R['+rm+']);R['+rd+']=t;}':'{u32 p=R['+rn+'],t=ldr(p);wr32(p,R['+rm+']);R['+rd+']=t;}';
 else if((w&0x0e000090)===0x00000090){const P=w>>24&1,U=w>>23&1,I=w>>22&1,W=w>>21&1,L=w>>20&1,k=w>>5&3;const off=I?((w>>4&0xf0)|rm)+'u':'R['+rm+']';
  if(!k||(!L&&k!==1))return 'bad('+hx(a)+');return;';
  b='{u32 b='+R(rn)+',n=b'+(U?'+':'-')+off+',p='+(P?'n':'b')+';'+(L?'u32 v='+['','rd16(p)','(u32)(s32)(s8)rd8(p)','(u32)(s32)(s16)rd16(p)'][k]+';':'wr16(p,'+R(rd,12)+');')+(!P||W?'R['+rn+']=n;':'')+(L?'R['+rd+']=v;':'')+'}'}
 else if((w&0x0fbf0fff)===0x010f0000)b='R['+rd+']='+(w>>22&1?'get_spsr()':'get_cpsr()')+';';
 else if((w&0x0db0f000)===0x0120f000){const v=w>>25&1?hx(((w&255)>>>(rs*2))|((w&255)<<(32-rs*2)&-(rs>0))):'R['+rm+']';let m=0;for(let i=0;i<4;i++)if(w>>(16+i)&1)m|=255<<(i*8);b=(w>>22&1?'set_spsr':'set_cpsr')+'('+v+','+hx(m)+');cyc-='+c+';PC='+hx(a+4)+';return;'}
 else switch(w>>25&7){
 case 0:case 1:{const op=w>>21&15,S=w>>20&1;let pre2='',v;
  if(w>>25&1){const r=rs*2,i=w&255,x=r?((i>>>r)|(i<<(32-r)))>>>0:i;pre2='u32 c='+(r?(x>>>31):'fC')+',y='+hx(x)+';'}
  else{const ty=w>>5&3;if(w>>4&1)pre2='u32 c=fC,y=shr'+ty+'('+R(rm,12)+',R['+rs+']&255,&c);';else{const n=w>>7&31;pre2='u32 c=fC,y=shi'+ty+'('+R(rm)+','+n+',&c);'}}
  const pp=(!(w>>25&1)&&(w>>4&1))?12:8,x=R(rn,pp),D='R['+rd+']';const lg=e=>{return '{'+pre2+'u32 t='+e+';'+(S&&rd!==15?'NZ(t);fC=c;':'(void)c;')+D2('t')+'}'};
  const D2=e=>rd===15?(S?'cyc-='+c+';ret_spsr('+e+');return;':setpc(e)):D+'='+e+';';
  const ar=(m,p,q)=>'{'+pre2+'(void)c;'+(S&&rd!==15?m+'('+D+','+p+','+q+');':D2({SUBS:p+'-'+q,ADDS:p+'+'+q,ADCS:p+'+'+q+'+fC',SBCS:p+'-'+q+'-!fC'}[m]))+'}';
  b=[()=>lg(x+'&y'),()=>lg(x+'^y'),()=>ar('SUBS',x,'y'),()=>ar('SUBS','y',x),()=>ar('ADDS',x,'y'),()=>ar('ADCS',x,'y'),()=>ar('SBCS',x,'y'),()=>ar('SBCS','y',x),()=>'{'+pre2+'u32 t='+x+'&y;NZ(t);fC=c;}',()=>'{'+pre2+'u32 t='+x+'^y;NZ(t);fC=c;}',()=>'{'+pre2+'(void)c;CMP('+x+',y);}',()=>'{'+pre2+'(void)c;CMN('+x+',y);}',()=>lg(x+'|y'),()=>lg('y'),()=>lg(x+'&~y'),()=>lg('~y')][op]();break}
 case 2:case 3:{if(w>>25&1&&w>>4&1){b='bad('+hx(a)+');return;';break}const P=w>>24&1,U=w>>23&1,B=w>>22&1,W=w>>21&1,L=w>>20&1;const off=w>>25&1?'shi'+(w>>5&3)+'(R['+rm+'],'+(w>>7&31)+',&c)':(w&0xfff)+'u';
  b='{u32 c=fC;(void)c;u32 b='+R(rn)+',n=b'+(U?'+':'-')+off+',p='+(P?'n':'b')+';'+(L?'u32 v='+(B?'rd8':'ldr')+'(p);':(B?'wr8':'wr32')+'(p,'+R(rd,12)+');')+(!P||W?'R['+rn+']=n;':'')+(L?(rd===15?setpc('v'):'R['+rd+']=v;'):'')+'}';break}
 case 4:{const P=w>>24&1,U=w>>23&1,S=w>>22&1,W=w>>21&1,L=w>>20&1;const l=[];for(let i=0;i<16;i++)if(w>>i&1)l.push(i);const n=l.length*4;const st=U?(P?4:0):(P?-n:4-n);const usr=S&&!(L&&l.includes(15));
  b='{u32 b=R['+rn+'],p=b+'+hx(st)+';'+(L?(W?'R['+rn+']=b+'+hx(U?n:-n)+';':'')+l.map((r,i)=>r===15?'u32 v=rd32(p+'+i*4+');'+(S?'cyc-='+c+';ret_spsr(v);return;':setpc('v')):(usr&&r>12&&r<15?'*usr_reg('+r+')':'R['+r+']')+'=rd32(p+'+i*4+');').join(''):l.map((r,i)=>'wr32(p+'+i*4+','+(usr&&r>12&&r<15?'*usr_reg('+r+')':R(r,12))+');').join('')+(W?'R['+rn+']=b+'+hx(U?n:-n)+';':''))+'}';break}
 case 5:{const t=a+8+((w<<8)>>6);b=(w>>24&1?'R[14]='+hx(a+4)+';cyc-='+c+';PC='+hx(t)+';return;':jump(t,c));break}
 case 7:if(w>>24&1){b='cyc-='+c+';PC='+hx(a+4)+';swi('+(w>>16&255)+');return;';break}
 default:b='bad('+hx(a)+');return;'}
 return cc===14?b:'if('+CC[cc]+'){'+b+'}'}
let decl='',tT='',tA='',nT=0,nA=0;const NF=48,bufs=Array.from({length:NF},()=>[]);
function gen(kind,V,step,fn){vis=V;for(let c0=0;c0<N;c0+=CH){let any=false;for(let o=c0;o<c0+CH&&o<N;o+=step)if(V[o]){any=true;break}if(!any)continue;
 lo=c0;hi=Math.min(N,c0+CH);targets=new Set();pre='L';const ls=[];
 for(let o=lo;o<hi;o+=step)if(V[o]){let c='cyc--;'+(fn(o)||'bad('+hx(BASE+o)+');return;');kind==='T'?nT++:nA++;if(!(o+step<hi&&V[o+step]))c+='PC='+hx(BASE+o+step)+';return;';ls.push([o,c])}
 const nm=kind+c0.toString(16);let t='void '+nm+'(void){switch((PC-'+hx(BASE+c0)+')>>'+(step>>1)+'){\n';for(const [o,c] of ls)t+='case '+((o-c0)/step)+':'+(targets.has(o)?'L'+o.toString(16)+':;':'')+c+'\n';
 t+='default:miss();}}\n';bufs[(c0/CH)%NF].push(t);decl+='void '+nm+'(void);\n';const e='['+(c0/CH)+']='+nm+',';if(kind==='T')tT+=e;else tA+=e}}
gen('T',VT,2,thumb);gen('A',VA,4,arm);
const put=(f,s)=>{f=path.join(out,f);if(!fs.existsSync(f)||fs.readFileSync(f,'utf8')!==s)fs.writeFileSync(f,s)};
bufs.forEach((b,i)=>put('g'+i+'.c','#include "cpu.h"\n'+b.join('')));
put('table.c','#include "cpu.h"\n'+decl+'void(*const tabT[16384])(void)={'+tT+'};\nvoid(*const tabA[16384])(void)={'+tA+'};\n');
console.log('found '+nT+' Thumb and '+nA+' ARM instructions');
