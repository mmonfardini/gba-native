// Finds text boxes on the 240x160 screen and cuts them into letter shapes.
const fs=require('fs'),z=require('zlib');
function png(f){const b=fs.readFileSync(f);let p=8,w,h,ct,id=[];while(p<b.length){const n=b.readUInt32BE(p),t=b.toString('latin1',p+4,p+8),d=b.subarray(p+8,p+8+n);if(t==='IHDR'){w=d.readUInt32BE(0);h=d.readUInt32BE(4);ct=d[9];if(d[8]!==8||(ct!==2&&ct!==6))throw f+' format '+d[8]+' '+ct}if(t==='IDAT')id.push(d);p+=12+n}
 const c=ct===6?4:3,r=z.inflateSync(Buffer.concat(id)),s=w*c,o=Buffer.alloc(s*h),out=Buffer.alloc(w*h*3);for(let y=0;y<h;y++){const ft=r[y*(s+1)];for(let x=0;x<s;x++){const a=x>=c?o[y*s+x-c]:0,u=y?o[(y-1)*s+x]:0,q=x>=c&&y?o[(y-1)*s+x-c]:0;let v=r[y*(s+1)+1+x];if(ft===1)v+=a;else if(ft===2)v+=u;else if(ft===3)v+=(a+u)>>1;else if(ft===4){const e=a+u-q,A=Math.abs(e-a),B=Math.abs(e-u),C=Math.abs(e-q);v+=A<=B&&A<=C?a:B<=C?u:q}o[y*s+x]=v}}
 for(let i=0;i<w*h;i++){out[i*3]=o[i*c];out[i*3+1]=o[i*c+1];out[i*3+2]=o[i*c+2]}return{w,h,d:out}}
const W=240,H=160,lum=c=>((c>>16)*3+(c>>8&255)*6+(c&255))/10;
// A box is a rectangle where one colour makes long horizontal runs over many rows.
function boxes(p){const runs=new Map;for(let y=0;y<H;y++)for(let x=0;x<W;){let e=x+1;const c=p[y*W+x];while(e<W&&p[y*W+e]===c)e++;if(e-x>=70){if(!runs.has(c))runs.set(c,[]);runs.get(c).push([y,x,e])}x=e}
 const out=[];for(const [c,r] of runs){let g=[];const done=()=>{if(g.length>=6){const x0=Math.min(...g.map(a=>a[1])),x1=Math.max(...g.map(a=>a[2])),y0=g[0][0],y1=g[g.length-1][0]+1;if(y1-y0>=14&&x1-x0>=80)out.push({c,x0,x1,y0,y1})}g=[]};for(const a of r){if(g.length&&a[0]-g[g.length-1][0]>14)done();g.push(a)}done()}return out}
// Letters are drawn in one exact colour, so shadows and arrows in other colours drop out.
function lines(p,b){const n=new Map;for(let y=b.y0;y<b.y1;y++)for(let x=b.x0;x<b.x1;x++){const c=p[y*W+x];if(c!==b.c)n.set(c,(n.get(c)||0)+1)}
 const bl=lum(b.c),C=[...n].map(([c,k])=>[c,k,Math.abs(lum(c)-bl)]).filter(a=>a[1]>=6&&a[2]>=70).sort((a,b)=>b[1]*b[2]-a[1]*a[2]).slice(0,5);
 // a portrait can have more dark pixels than a short text: take another colour when it gives clearly more letters
 let best=[],most=-1;for(const [c] of C){const L=linesIn(p,b,c),k=L.reduce((a,l)=>a+(l.gl.length>1&&l.gl.every(g=>g.x1-g.x0<=24)?l.gl.length:0),0);if(most<0||k>most*1.5+1){best=L;most=k}}return best}
function linesIn(p,b,ink){
 const on=(x,y)=>p[y*W+x]===ink,out=[];
 // runs of rows (or columns) that hold ink, inside a rectangle
 const rowsOf=(x0,x1,y0,y1)=>{const r=[];let s=-1;for(let y=y0;y<=y1;y++){let k=false;if(y<y1)for(let x=x0;x<x1;x++)if(on(x,y)){k=true;break}if(k&&s<0)s=y;if(!k&&s>=0){r.push([s,y]);s=-1}}return r};
 const colsOf=(x0,x1,y0,y1)=>{const r=[];let s=-1;for(let x=x0;x<=x1;x++){let k=false;if(x<x1)for(let y=y0;y<y1;y++)if(on(x,y)){k=true;break}if(k&&s<0)s=x;if(!k&&s>=0){r.push([s,x]);s=-1}}return r};
 // a picture beside the text (button, portrait) joins lines together: cut away as little as possible from the left, or the right, until lines appear
 const read=(X0,X1,Y0,Y1,deep)=>{for(const [a,z] of rowsOf(X0,X1,Y0,Y1)){const C=colsOf(X0,X1,a,z),wide=C.some(c=>c[1]-c[0]>24);if(z-a<=16&&!wide){one(X0,X1,a,z);continue}if(deep)continue;
  const good=(x0,x1)=>rowsOf(x0,x1,a,z).every(r=>r[1]-r[0]<=16&&!colsOf(x0,x1,r[0],r[1]).some(c=>c[1]-c[0]>24));let cut=null;
  for(let k=0;k<C.length-3&&!cut&&C[k][1]<X0+(X1-X0)*.45;k++)if(good(C[k][1],X1))cut=[C[k][1],X1];for(let k=C.length-1;k>2&&!cut&&C[k][0]>X0+(X1-X0)*.55;k--)if(good(X0,C[k][0]))cut=[X0,C[k][0]];
  if(cut)for(const [u,v] of rowsOf(cut[0],cut[1],a,z)){const G=colsOf(cut[0],cut[1],u,v);if(!G.length)continue;const g0=G[0][0],g1=G[G.length-1][1];let k=0;for(let y=u;y<v;y++)for(let x=g0;x<g1;x++)if(p[y*W+x]===b.c)k++;
   // around letters there is box colour; in a face or scenery there is not
   if(k>=(v-u)*(g1-g0)*.3)read(cut[0],cut[1],u,v,true)}}};
 const one=(X0,X1,ya,yb)=>{{const G=colsOf(X0,X1,ya,yb);if(!G.length)return;const g0=G[0][0],g1=G[G.length-1][1];let k=0,m=0;for(const [u,v] of G)for(let y=ya;y<yb;y++)for(let x=Math.max(u-1,g0);x<Math.min(v+1,g1);x++){m++;if(p[y*W+x]===b.c)k++}if(k<m*.2)return}
  for(let i=0;i<1;){const j=1;if(yb-ya>=5){const y0=ya,y1=yb,gl=[];let st=-1;for(let x=X0;x<=X1;x++){let k=false;if(x<X1)for(let y=y0;y<y1;y++)if(on(x,y)){k=true;break}if(k&&st<0)st=x;if(!k&&st>=0){let t=y1,u=0;const m=[];for(let y=y0;y<y1;y++){let s='';for(let q=st;q<x;q++)s+=on(q,y)?'#':'.';if(s.includes('#')){t=Math.min(t,y);u=y+1}m.push(s)}gl.push({x0:st,x1:x,t,u,m:m.slice(t-y0,u-y0)});st=-1}}
  // a portrait can leave marks beside the text: keep the longest part, and drop a first mark that touches a picture
  let part=[],best=[];for(const q of gl){if(part.length&&q.x0-part[part.length-1].x1>=24){if(part.length>best.length)best=part;part=[]}part.push(q)}if(part.length>best.length)best=part;gl.splice(0,gl.length,...best);
  while(gl.length>1){const q=gl[0];let touch=false;for(let y=q.t;y<q.u;y++)if(q.x0>0){const c=p[y*W+q.x0-1];if(c!==b.c&&c!==ink)touch=true}if(!touch)break;gl.shift()}
  if(!gl.length){i=j;continue}
  const cnt={};for(const g of gl)cnt[g.u]=(cnt[g.u]||0)+1;let base=0,bk=0;for(const q in cnt)if(cnt[q]>bk){bk=cnt[q];base=+q}out.push({y0,y1,base,ink,gl})}i=j}};read(b.x0,b.x1,b.y0,b.y1,false);return out}
const shape=(g,base)=>(g.u-base)+':'+g.m.join('/');
/* every text line on a screen, in the form the learner uses */
function screen(p){const out=[];for(const b of boxes(p)){const L=lines(p,b).filter(l=>l.gl.length>=2&&l.gl.every(g=>g.x1-g.x0<=24));if(L.length)out.push({box:b,lines:L.map(l=>({y0:l.y0,y1:l.y1,ink:l.ink,g:l.gl.map(g=>[shape(g,l.base),g.x0,g.x1])}))})}return out}
/* splits a line into words: by cell for fixed-width fonts, by gap for the others */
function phase(l,p){let b=-1,r=0;for(let ph=0;ph<p;ph++){let c=0;for(const g of l.g)if(Math.floor((g[1]-ph)/p)===Math.floor((g[2]-1-ph)/p))c++;if(c>b){b=c;r=ph}}return r}
function split(l,mono,cut){const ph=mono?phase(l,mono.p):0,w=[[]];l.g.forEach((g,i)=>{if(i){const q=l.g[i-1],sp=mono?Math.floor((g[1]-ph)/mono.p)-Math.floor((q[1]-ph)/mono.p)>1:g[1]-q[2]>=cut;if(sp)w.push([])}w[w.length-1].push(g[0])});return w}
/* what is written on the screen, as one string; the last mark is left out, because a waiting arrow moves up and down there */
const written=boxes=>boxes.map(b=>b.lines.map((l,i)=>(i===b.lines.length-1&&l.g.length>3?l.g.slice(0,-1):l.g).map(g=>g[0]+'@'+g[1]).join()).join('|')).join('||');
module.exports={png,screen,split,written};
