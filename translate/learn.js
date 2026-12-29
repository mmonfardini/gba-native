// Learns which letter each shape is: the Windows text reader votes, and an English word list settles the doubts.
// Usage: node learn.js shapes.json workdir out.json
const fs=require('fs'),path=require('path'),{execFileSync}=require('child_process');
const [,,inf,work,outf]=process.argv,D=JSON.parse(fs.readFileSync(inf)),S=D.shapes.map(s=>{const i=s.indexOf(':');return{off:+s.slice(0,i),m:s.slice(i+1).split('/')}});
let L=[];for(const s of D.screens)for(const l of s.lines)L.push({f:s.f,...l});
// keep each distinct line once
{const k=new Set;L=L.filter(l=>{const q=l.g.map(g=>g[0]+'@'+(g[1]-l.g[0][1])).join();if(k.has(q))return false;k.add(q);return true})}
// fixed-width font? then every letter sits inside one cell
function mono(){let best=null;for(let p=6;p<=12;p++){let ok=0,n=0;for(const l of L){let b=0;for(let ph=0;ph<p;ph++){let c=0;for(const g of l.g)if(Math.floor((g[1]-ph)/p)===Math.floor((g[2]-1-ph)/p))c++;b=Math.max(b,c)}ok+=b;n+=l.g.length}if(ok/n>.97&&(!best||ok/n>best.r+.005))best={p,r:ok/n}}return best}
const M=mono();
const phase=l=>{let b=-1,r=0;for(let ph=0;ph<M.p;ph++){let c=0;for(const g of l.g)if(Math.floor((g[1]-ph)/M.p)===Math.floor((g[2]-1-ph)/M.p))c++;if(c>b){b=c;r=ph}}return r};
let cut=5;if(!M){const h=[];for(const l of L)l.g.forEach((g,i)=>{if(i){const q=g[1]-l.g[i-1][2];h[q]=(h[q]||0)+1}});let lo=1e9;for(let q=3;q<=7;q++)if((h[q]||0)<lo){lo=h[q]||0;cut=q}}
const split=L=>{for(const l of L){const ph=M?phase(l):0;l.w=[[]];l.g.forEach((g,i)=>{if(i){const p=l.g[i-1],sp=M?Math.floor((g[1]-ph)/M.p)-Math.floor((p[1]-ph)/M.p)>1:g[1]-p[2]>=cut;if(sp)l.w.push([])}l.w[l.w.length-1].push(g[0])})}};split(L);
// scenery is not text: most of its shapes are hardly ever used
const use=S.map(()=>0);
// the "next page" arrow is a filled triangle, not a letter
const arrow=S.map(s=>{const w=s.m.map(r=>r.replace(/[^#]/g,'').length),solid=s.m.every(r=>/^\.*#+\.*$/.test(r)),n=s.m[0].length;if(!solid||n<5||s.m.length>8||s.m.length<3)return false;let dn=1,rt=1;for(let i=1;i<w.length;i++)if(w[i]>w[i-1])dn=0;const sym=s.m.every(r=>r===[...r].reverse().join(''));rt=s.m.every(r=>r[0]==='#')&&w.join()===w.slice().reverse().join()&&w[0]<w[w.length>>1];return dn&&sym&&w[0]===n&&new Set(w).size>=3&&w[w.length-1]<=3||rt&&new Set(w).size>=3});
for(const l of L){l.w=l.w.map(w=>w.filter(g=>!arrow[g])).filter(w=>w.length);l.g=l.g.filter(g=>!arrow[g[0]])}
for(const l of L)for(const g of l.g)use[g[0]]++;L=L.filter(l=>l.g.length>=3&&l.g.every((g,i)=>!i||g[1]-l.g[i-1][2]<30));
// draw every line clean and big for the Windows reader
fs.rmSync(work,{recursive:true,force:true});fs.mkdirSync(work,{recursive:true});const votes=S.map(()=>({}));
for(const Z of [2,3,4]){const dir=path.join(work,'z'+Z);fs.mkdirSync(dir);L.forEach((l,n)=>{const x0=l.g[0][1],w=((l.g[l.g.length-1][2]-x0+16)*Z+3)&~3,h=32*Z,px=Buffer.alloc(w*h,255);for(const g of l.g){const s=S[g[0]];s.m.forEach((r,j)=>{for(let i=0;i<r.length;i++)if(r[i]==='#')for(let a=0;a<Z;a++)for(let b=0;b<Z;b++){const X=(g[1]-x0+8+i)*Z+a,Y=(22+s.off-s.m.length+j)*Z+b;if(Y>=0&&Y<h)px[(h-1-Y)*w+X]=0}})}
 const hd=Buffer.alloc(54+1024);hd.write('BM');hd.writeUInt32LE(hd.length+px.length,2);hd.writeUInt32LE(hd.length,10);hd.writeUInt32LE(40,14);hd.writeInt32LE(w,18);hd.writeInt32LE(h,22);hd.writeUInt16LE(1,26);hd.writeUInt16LE(8,28);hd.writeUInt32LE(256,46);for(let i=0;i<256;i++)hd.fill(i,54+i*4,57+i*4);fs.writeFileSync(path.join(dir,String(n).padStart(5,'0')+'.bmp'),Buffer.concat([hd,px]))});
 const js=path.join(work,'z'+Z+'.json');console.log(execFileSync('powershell',['-NoProfile','-ExecutionPolicy','Bypass','-File',path.join(__dirname,'ocr.ps1'),dir,js],{encoding:'utf8'}).trim());
 for(const w of JSON.parse(fs.readFileSync(js))){const l=L[+w.f],x0=l.g[0][1],a=w.x/Z-8+x0-1.5,b=a+w.w/Z+3,gs=l.g.filter(g=>(g[1]+g[2])/2>=a&&(g[1]+g[2])/2<=b),t=[...w.t.normalize('NFC')];if(gs.length===t.length)gs.forEach((g,i)=>votes[g[0]][t[i]]=(votes[g[0]][t[i]]||0)+1)}}
// scenery: the reader finds next to nothing in it
const seen=S.map((_,g)=>Object.entries(votes[g]).reduce((a,[c,n])=>a+(/[a-zA-Z0-9]/.test(c)?n:0),0)),all=L;L=L.filter(l=>{const d=new Set(l.g.map(g=>g[0]));return l.g.filter(g=>seen[g[0]]>=1).length/l.g.length>=.7&&(l.g.length<8||d.size>=l.g.length*.3)});console.log('lines kept',L.length,'of',all.length);use.fill(0);for(const l of L)for(const g of l.g)use[g[0]]++;
// word list
const dict=new Map;fs.readFileSync(path.join(__dirname,'words.txt'),'utf8').split('\n').forEach((l,i)=>{const w=l.split(' ')[0];if(/^[a-z]+$/.test(w)&&(w.length>1||w==='a'||w==='i'))dict.set(w,i)});for(const w of ['s','t','ll','re','ve','d','m'])dict.set("'"+w,50);
const A=[...'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,!?\'":-é…¤'],low=c=>c>='a'&&c<='z'||c==='é',up=c=>c>='A'&&c<='Z';
function wordScore(t){let s=0;t=t.replace(/¤/g,'').replace(/([a-z]{2})([A-Z])(?=[a-z]{2})/g,'$1~$2');const m=t.split(/([^a-zA-Zé0-9])/);m.forEach((q,i)=>{if(!q)return;if(q==='~'){s-=1;return}if(q.length===1&&!/[a-zA-Z0-9é]/.test(q)){if(q!=="'"&&q!=='-'&&/[a-zA-Z0-9]/.test(m[i-1]||'')&&m[i+1]&&/[a-zA-Z0-9]/.test(m[i+1][0]))s-=(q===','||q==='.')?.7:5;if((q==='.'||q===','||q==='!'||q==='?')&&i===1&&!m[0]&&m.length>3&&m[2])s-=2;return}
  if(q.length>1&&new Set(q).size===1)return;if(/^[0-9]+$/.test(q)){s-=1.5;return}const c=q.toLowerCase().replace(/é/g,'e');q=q.replace(/é/g,q.replace(/é/g,'')===q.replace(/é/g,'').toUpperCase()&&q.length>1?'E':'e');const a=m[i-1]==="'"&&dict.has("'"+c);const body=q.slice(1);if(q.length>1&&!(q===q.toUpperCase()||body===body.toLowerCase()))s-=3;if(a)s+=2;else if(dict.has(c))s+=q.length*(dict.get(c)<4000?1.2:dict.get(c)<15000?.8:.3)+(dict.get(c)<3000?1:0)-(c.length===1&&q!=='a'&&q!=='A'&&q!=='I'?4:0);else s-=/^[A-Z]/.test(q)?1:1.5+q.length*.5});return s}
// rows of single letters (name entry screens) say nothing about words
const words=new Map;for(const l of L)for(const w of l.w){if(l.w.length>3&&l.w.filter(q=>q.length===1).length>l.w.length*.6)continue;const k=w.join();if(!words.has(k))words.set(k,{w,n:0});words.get(k).n++}const WL=[...words.values()],by=S.map(()=>[]);WL.forEach((w,i)=>new Set(w.w).forEach(g=>by[g].push(i)));
// small letters all share one height: the most common one
const hs={};L.forEach(l=>l.g.forEach(g=>{const h=S[g[0]].m.length;if(h>=4)hs[h]=(hs[h]||0)+1}));const xh=+Object.keys(hs).sort((a,b)=>hs[b]-hs[a])[0];console.log('small letter height',xh);
const prior=S.map((s,g)=>{const v=votes[g],n=Object.values(v).reduce((a,b)=>a+b,0),h=s.m.length;return A.map(c=>{if(c==='¤')return -9;const gap=s.m.slice(1,-1).some(r=>!r.includes('#'));if(gap!==/[ijé!?:";…%]/.test(c)&&(gap||/[!?:ijé]/.test(c)))v[c]=Math.min(v[c]||0,0);let p=2.2*Math.log(((v[c]||0)+.5)/(n+1));if(/[A-PR-Za-fh-ik-or-xz0-9!?.é]/.test(c)&&s.off!==0)p-=12;const wd=s.m[0].length;if('.,'.includes(c)&&s.off<-2||(c==="'"||c==='"')&&s.off>-xh/2)p-=60;if('.,:'.includes(c)&&wd>4||'!\''.includes(c)&&wd>6||c==="'"&&h>xh)p-=60;if('!?'.includes(c)&&h<=xh)p-=60;if('acemnorsuvwxz'.includes(c)&&h!==xh)p-=8;if(/[A-Zbdfhklt0-9é]/.test(c)&&s.off-h>=-xh)p-=8;if('gpqy'.includes(c)&&s.off<=0)p-=5;if(c==='"'&&(wd>7||h>5))p-=60;if('-…'.includes(c)&&h>4)p-=60;if(c==='-'&&s.off>-2)p-=60;if(/[a-zA-Z0-9?]/.test(c)&&h<5)p-=60;if(/[0-9]/.test(c)&&!v[c])p-=4;if(h<=3&&s.m[0].length<=4&&/[a-zA-Z0-9]/.test(c))p-=6;if(s.off-h>-4&&/[A-Z0-9]/.test(c))p-=3;if(h<=4&&s.off<=-4&&!/['"]/.test(c))p-=4;return p})});
// what was known before weighs in, so letters do not change their mind easily
try{const old=JSON.parse(fs.readFileSync(outf,'utf8')).letters;D.shapes.forEach((s,g)=>{const i=A.indexOf(old[s]);if(old[s]&&i>=0)prior[g][i]+=5})}catch{}
const map=S.map((_,g)=>{let b=0;prior[g].forEach((p,i)=>{if(p>prior[g][b])b=i});return b});const first=map.slice(),val=WL.map(()=>0),rd=(w,m)=>w.w.map(g=>A[m[g]]).join('');
// a name that comes back as Lan, Lan! and Lan's is one piece of evidence, not three
const kin={};for(const w of WL){const k=w.w.slice(0,3).join();kin[k]=(kin[k]||0)+1}
const ws=i=>wordScore(rd(WL[i],map))*(1+Math.log(WL[i].n))/(WL[i].w.length>2?kin[WL[i].w.slice(0,3).join()]:1);WL.forEach((_,i)=>val[i]=ws(i));const holders=(c,g)=>map.reduce((n,x,j)=>n+(x===c&&j!==g&&use[j]?1:0),0);
const gain=(ch)=>{const old=ch.map(([g])=>map[g]);let d=0;ch.forEach(([g,c])=>{d+=prior[g][c]-prior[g][map[g]]-2.5*((A[c]==='¤'?0:holders(c,g))-(A[map[g]]==='¤'?0:holders(map[g],g)));map[g]=c});const T=new Set;ch.forEach(([g])=>by[g].forEach(i=>T.add(i)));for(const i of T)d+=ws(i)-val[i];ch.forEach(([g],i)=>map[g]=old[i]);return d};
const apply=ch=>{ch.forEach(([g,c])=>map[g]=c);const T=new Set;ch.forEach(([g])=>by[g].forEach(i=>T.add(i)));for(const i of T)val[i]=ws(i)};
let moves=0;for(let r=0;r<40;r++){let any=false;for(let g=0;g<S.length;g++){if(!use[g])continue;let b=1e-6,bc=null;for(let c=0;c<A.length;c++)if(c!==map[g]){const d=gain([[g,c]]);if(d>b){b=d;bc=[[g,c]]}const j=map.findIndex((x,q)=>x===c&&q!==g&&use[q]);if(j>=0){const e=gain([[g,c],[j,map[g]]]);if(e>b){b=e;bc=[[g,c],[j,map[g]]]}}}if(bc){apply(bc);moves++;any=true}}if(!any)break}
// no word ever confirmed it and the reader disagrees: say so instead of guessing
map.forEach((c,g)=>{const t=Object.entries(votes[g]).sort((a,b)=>b[1]-a[1])[0];if(use[g]&&!by[g].length&&A[c]!=='¤'&&(!t||t[0]!==A[c])){if(!A.includes('□'))A.push('□');map[g]=A.indexOf('□')}});
const guess={};S.forEach((s,g)=>{const t=Object.entries(votes[g]).sort((a,b)=>b[1]-a[1])[0],c=A[map[g]];if(use[g])guess[D.shapes[g]]=/[A-Za-z0-9]/.test(c)?c:t&&/^[A-Za-z0-9]$/.test(t[0])?t[0]:''});
// a guess counts only when the reader agrees, or when it completes a real word made mostly of letters that count already
const sure=S.map((s,g)=>{if(A[map[g]]==='?'&&s.m[0].length>=5&&s.off===0&&s.m.slice(1,-1).some(r=>!r.includes('#')))return true;const t=Object.entries(votes[g]).sort((a,b)=>b[1]-a[1])[0];return !!t&&t[1]>0&&t[0]===A[map[g]]});
for(let r=0;r<4;r++)for(const {w} of WL){const t=w.map(g=>A[map[g]]).join('').replace(/^[^A-Za-zé]+|[^A-Za-zé]+$/g,'').toLowerCase().replace(/é/g,'e').split("'")[0];if(t.length<3||!dict.has(t))continue;const lt=w.filter(g=>/[A-Za-zé']/.test(A[map[g]])),k=lt.filter(g=>sure[g]).length;if(k>=2&&k*2>=lt.length)lt.forEach(g=>sure[g]=true)}
map.forEach((c,g)=>{if(use[g]&&!sure[g]&&/[A-Za-z0-9?!é]/.test(A[c])){if(!A.includes('□'))A.push('□');map[g]=A.indexOf('□')}});
const text=(l,m)=>l.w.map(w=>w.map(g=>A[m[g]]).join('')).join(' ');
const kept={};S.forEach((s,g)=>{if(arrow[g])kept[D.shapes[g]]='';else if(use[g])kept[D.shapes[g]]=A[map[g]]==='¤'?'':A[map[g]]});fs.writeFileSync(outf,JSON.stringify({mono:M,cut,letters:kept,guess}));fs.rmSync(work,{recursive:true,force:true});
console.log('lines',L.length,'fixed width',M?M.p:'no, space from '+cut+'px','shapes',S.length,'corrections',moves)