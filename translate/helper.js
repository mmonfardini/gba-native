// Runs beside the game. Reads the screen, learns the game's letters, translates, and sends the text back.
// Usage: node helper.js dataFolder "Game name"      (frames come in on stdin, answers go out on stdout)
const fs=require('fs'),path=require('path'),{spawn}=require('child_process'),{Worker}=require('worker_threads');
const {screen,split,written}=require('./read.js'),fix=require('./ptbr.js');
const [,,data,name]=process.argv,log=(...a)=>console.error(new Date().toISOString().slice(11,19),...a);
const lettersFile=path.join(data,'letters.json'),seenFile=path.join(data,'text-seen.json'),work=path.join(data,'learn');
const bookDir='translations',book=path.join(bookDir,name+'.pt-BR.txt');
/* ---- letters ---- */
let known=null;const shapes=new Map,screens=[],have=new Set;let learnedAt=0,learning=false,fails=0;
const loadLetters=()=>{try{known=JSON.parse(fs.readFileSync(lettersFile,'utf8'))}catch{}};loadLetters();
const sid=s=>{let i=shapes.get(s);if(i===undefined)shapes.set(s,i=shapes.size);return i};
const lineKey=l=>l.g.map(g=>sid(g[0])+'@'+(g[1]-l.g[0][1])).join();
function remember(ls){for(const l of ls){if(l.g.length<3||screens.length>=1500)continue;const k=lineKey(l);if(have.has(k))continue;have.add(k);screens.push({f:'',lines:[{y0:l.y0,y1:l.y1,g:l.g.map(g=>[sid(g[0]),g[1],g[2]])}]})}}
try{const d=JSON.parse(fs.readFileSync(seenFile,'utf8'));d.shapes.forEach(sid);for(const s of d.screens){screens.push(s);for(const l of s.lines)have.add(l.g.map(g=>g[0]+'@'+(g[1]-l.g[0][1])).join())}learnedAt=screens.length}catch{}
/* learn again when there is an unknown letter and some new text to learn from */
let need=1;const count=()=>known?Object.values(known.letters).filter(c=>c&&c!=='□').length:0;
function maybeLearn(unknown){const fresh=screens.length-learnedAt;if(learning||fails>2||!(known?unknown&&fresh>=need||fresh>=60:fresh>=6))return;learning=true;learnedAt=screens.length;fs.writeFileSync(seenFile,JSON.stringify({shapes:[...shapes.keys()],screens}));
 const t=Date.now(),p=spawn(process.execPath,[path.join(__dirname,'learn.js'),seenFile,work,lettersFile],{windowsHide:true,stdio:['ignore','pipe','pipe']});let o='';p.stdout.on('data',d=>o+=d);p.stderr.on('data',d=>o+=d);p.on('close',c=>{learning=false;if(c){fails++;log('learning failed',o.slice(-600))}else{fails=0;const had=count();loadLetters();need=count()>had?1:Math.min(16,need*2);log('learned',Object.keys(known.letters).length,'shapes from',learnedAt,'lines in',((Date.now()-t)/1000).toFixed(1)+'s');again()}})}
/* ---- words ---- */
const dict=new Set(fs.readFileSync(path.join(__dirname,'words.txt'),'utf8').split('\n').slice(0,40000).map(l=>l.split(' ')[0]));
/* the English text of a box, or null when it is not readable enough to translate */
function english(b){if(!known)return{unknown:true};let unknown=false,arrow=null,odd=null;const out=[];for(const l of b.lines){const last=l.g[l.g.length-1];if(known.letters[last[0]]==='')arrow=last;
  let ws0=split(l,known.mono,known.cut);
  // a button icon beside the text reads as a strange first word: leave it out
  while(ws0.length>1&&/^[:;,.!?\-□][A-Za-z□]/.test(ws0[0].map(s=>known.letters[s]??'□').join(''))&&!/^\.\./.test(ws0[0].map(s=>known.letters[s]??'□').join(''))&&l===b.lines[0]&&ws0[0].length<=4&&!ws0.slice(1).flat().some(s=>!known.letters[s]&&known.letters[s]!=='')){l.g.splice(0,ws0[0].length);ws0.shift()}
  const caps=w=>w.filter(s=>/[A-Z]/.test(known.letters[s]||'')).length;
  const t=ws0.map(w=>w.map((s,i)=>{const c=known.letters[s],gu=known.guess&&known.guess[s];
   // one letter that is not certain, inside a name in capitals: the best guess will do, names are not translated
   const cap=j=>w[j]&&/[A-Z]/.test(known.letters[w[j]]||'');if(c==='□'&&gu&&/[A-Z]/.test(gu)&&cap(i-1)&&cap(i+1)&&caps(w)>=2&&(!odd||odd===s)){odd=s;return gu}if((c===undefined||c==='□')&&l===b.lines[b.lines.length-1]&&s===last[0]&&l.g.length>3&&/[.!?…]/.test(known.letters[l.g[l.g.length-2][0]]||'')){arrow=last;return ''}if(c===undefined||c==='□'){unknown=true;return '□'}return c}).join('')).filter(Boolean);
  if(t.length>3&&t.filter(w=>w.length===1).length>t.length*.6)return{unknown};out.push(t.join(' '))}
 let t=out.join(' ').replace(/""/g,'"').replace(/([,!?])(?=[A-Za-z])/g,'$1 ').replace(/\s+/g,' ').trim();const ws=t.match(/[A-Za-zé'□]+/g)||[],n=ws.join('').length,ok=ws.filter(w=>dict.has(w.toLowerCase().replace(/é/g,'e').replace(/'.*/,''))).join('').length;
 // a list of choices: its lines must stay where they are
 if(out.length>1&&(!/[.!?…]/.test(t)||!/[.!?…"]$/.test(t))&&out.every(l=>l.split(' ').length<=2))return{unknown,skip:t};
 const ended=/[.!?…"]$/.test(t);
 if(odd&&!reported.has(t)){reported.add(t);log('guessed a letter:',t)}if(unknown||/[,;:][?!]|[?!][,;:]/.test(t)||n<2||ok<n*(ended&&ws.length>1?.4:.55)||!ended&&(ws.length<2||n/ws.length<3))return{unknown,skip:t};return{text:t,arrow}}
/* ---- translations: kept in a text file anyone can correct ---- */
const saved=new Map;try{for(const l of fs.readFileSync(book,'utf8').split(/\r?\n/)){const i=l.indexOf(' => ');if(i>0&&l[0]!=='#')saved.set(l.slice(0,i),l.slice(i+4))}}catch{}
const waiting=new Map;let mt=null,seq=0;
/* the model sometimes shortens names in capitals, such as WWW */
function names(en,pt){const caps=/(?<![\p{L}])\p{Lu}{2,}(?![\p{L}])/gu,E=[...new Set((en.match(caps)||[]).filter(a=>a.length>2))];if((en.match(/[A-Z]/g)||[]).length>(en.match(/[a-z]/g)||[]).length)return pt;for(const a of E)if(!pt.includes(a)){const t=(pt.match(caps)||[]).find(x=>!(en.match(caps)||[]).includes(x));if(t)pt=pt.split(t).join(a)}return pt}
function engine(){mt=new Worker(path.join(__dirname,'mt.js'));mt.on('message',m=>{for(const [k,v] of waiting)if(v===m.id){waiting.delete(k);if(m.error){log('translator',m.error);saved.set(k,'');break}const pt=names(k,fix(m.text)).replace(/[\r\n]+/g,' ').trim();saved.set(k,pt);log(k,'=>',pt);
   if(/[.!?"…]$/.test(k))try{fs.mkdirSync(bookDir,{recursive:true});if(!fs.existsSync(book))fs.writeFileSync(book,'# English => Portugues. You can correct the right side. Close the game first.\n');fs.appendFileSync(book,k+' => '+pt+'\n')}catch(e){log(e.message)}}again()});mt.on('error',e=>log('translator',e.message))}
engine();
function translate(t){if(saved.has(t))return saved.get(t);if(!waiting.has(t)){waiting.set(t,++seq);mt.postMessage({id:seq,text:t})}return null}
/* ---- screens ---- */
const reported=new Set;
/* a big box can hold a title and several paragraphs: treat each one by itself */
function paragraphs(b){const L=b.lines,out=[];let q=[];const d=L.slice(1).map((l,i)=>l.y0-L[i].y0).sort((a,b)=>a-b),step=d[d.length>>2]||0;L.forEach((l,i)=>{if(i&&l.y0-L[i-1].y0>step*1.35+1){out.push(q);q=[]}q.push(l)});out.push(q);const icon=q=>{if(q.length<2)return q;const m=Math.min(...q.slice(1).map(l=>l.g[0][1])),g=q[0].g,i=g.findIndex(s=>Math.abs(s[1]-m)<=3);return i>0&&g[0][1]<m-10&&g[i][1]-g[i-1][2]>=4&&g.length-i>=2?[{...q[0],g:g.slice(i)},...q.slice(1)]:q};
 return out.map((q,i)=>({box:{...b.box,y0:i?q[0].y0-3:q[0].y0-b.box.y0>14?q[0].y0-6:b.box.y0,y1:out[i+1]?out[i+1][0].y0-3:b.box.y1},lines:icon(q)}))}
const W=240;
/* a text on the screen, with the exact pixels of its letters */
/* the waiting arrow at the end is not part of the text */
function trim(L){const l=L[L.length-1],n=l.g.length;if(n<4||!known)return L;const c=known.letters[l.g[n-1][0]],q=known.letters[l.g[n-2][0]]||'';return c===''||(c===undefined||c==='□')&&/[.!?…]/.test(q)?[...L.slice(0,-1),{...l,g:l.g.slice(0,-1)}]:L}
function text(b,p){const B=b.box,L=trim(b.lines.slice(0,8)),d={x0:B.x0,y0:B.y0,x1:B.x1,y1:B.y1,bg:B.c,ink:L[0].ink,tx:Math.min(...L.map(l=>l.g[0][1])),ty:L[0].y0,r:L.map(l=>[l.g[0][1],l.y0,l.g[l.g.length-1][2],l.y1]),b,sent:null};
 d.m=new Uint8Array(W*160);d.total=0;for(const [x0,y0,x1,y1] of d.r)for(let y=y0;y<y1;y++)for(let x=x0;x<x1;x++)if(p[y*W+x]===d.ink){d.m[y*W+x]=1;d.total++}
 let h='';for(let y=d.y0;y<d.y1;y++)for(let x=d.x0;x<d.x1;x+=4){let v=0;for(let k=0;k<4&&x+k<d.x1;k++)v|=d.m[y*W+x+k]<<k;h+=v.toString(16)}d.hex=h;d.id=[d.x0,d.y0,d.x1,d.y1,d.ink,h].join();return d}
/* does the screen show text d, or its beginning? (the same test as in translate.h) */
function shows(p,d){let n=0,out=0,far=0,bg=0,all=0;for(let y=d.y0;y<d.y1;y++){let row=0;for(const r of d.r)if(y>=r[1]&&y<r[3])row=r[2];for(let x=d.tx;x<d.x1;x++){const c=p[y*W+x];all++;if(c===d.bg)bg++;else if(c===d.ink){if(d.m[y*W+x])n++;else if(x<row)out++;else far++}}if(out>3||far>40)return 0}if(!n||bg*2<=all)return 0;
 let miss=0,got=n;for(const [x0,y0,x1,y1] of d.r){if(!got)break;let here=0,mx=-1;for(let y=y0;y<y1;y++)for(let x=x0;x<x1;x++)if(d.m[y*W+x]&&p[y*W+x]===d.ink){here++;if(x>mx)mx=x}for(let y=y0;y<y1;y++)for(let x=x0;x<x1;x++)if(d.m[y*W+x]&&p[y*W+x]!==d.ink&&(got>here||x<mx-1))miss++;if(miss>3)return 0;got-=here}return n}
/* is text a the beginning of text d? */
function grew(a,d){if(a.total>=d.total||a.ty!==d.ty||a.tx!==d.tx||a.ink!==d.ink)return false;for(let i=0;i<a.m.length;i++)if(a.m[i]&&!d.m[i])return false;return true}
const texts=new Map;
/* reads and translates a text, and sends it to the game when there is something to send */
function work1(d){const e=english({box:d.b.box,lines:d.b.lines.map(l=>({...l,g:l.g.slice()}))});d.unknown=!!e.unknown;let s='';if(e.text){d.en=e.text;s=translate(e.text);if(s===null)return}else if(e.skip&&!reported.has(e.skip)){reported.add(e.skip);log('not sure:',e.skip)}
 if(s===d.sent)return;d.sent=s;process.stdout.write(['B',d.x0,d.y0,d.x1,d.y1,d.bg,d.ink,e.arrow?1:0,d.tx,d.ty,d.r.length,...d.r.map(r=>r.join(' ')),d.hex,s.slice(0,850)].join(' ')+'\n')}
function take(boxes,p){return boxes.flatMap(paragraphs).slice(0,8).map(b=>{remember(b.lines);let d=text(b,p);const o=texts.get(d.id);if(o){texts.delete(d.id);d=o}texts.set(d.id,d);if(texts.size>200)texts.delete(texts.keys().next().value);work1(d);if(d.unknown)maybeLearn(true);return d})}
/* after new letters or a finished translation */
function again(){for(const d of texts.values())if(d.unknown||d.en&&d.sent===null)work1(d)}
const keyOf=written;
/* ---- the running game ---- */
let live={n:0,key:'',same:0,boxes:[],p:null,off:false,at:-1};
function frame(id,p){const boxes=screen(p),key=keyOf(boxes);live.n++;live.boxes=boxes;live.p=p;live.same=key===live.key?live.same+1:1;live.key=key;
 if(boxes.length){let at=-1;for(let i=path_.length-1;i>=0;i--)if(path_[i].some(d=>shows(p,d))){at=i;if(i<=live.at+1)break}live.off=at<0;if(at>=0)live.at=at}else live.off=false;
 if(live.same===8&&boxes.length&&(live.off||live.at<0))take(boxes,p)}
/* ---- the scout: a hidden copy of the game that plays ahead ---- */
const [,,,,exe,rom,shared]=process.argv,sleep=ms=>new Promise(r=>setTimeout(r,ms));let path_=[],sc=null;const {scout}=require('./scout.js');
async function step(keys){const r=await sc.step(keys);r.key=keyOf(r.boxes);return r}
/* nothing moved since the last look: no need to look again so soon */
let looked=null;const still=()=>{if(!looked||!live.p)return false;let n=0;for(let i=0;i<W*160;i+=3)if(live.p[i]!==looked[i])n++;return n<250};
const AHEAD=6,ahead=()=>path_.length-1-live.at;let settled='',frames=0;
/* plays on from where the scout is, pressing A whenever a text is complete */
async function follow(press,limit,stop){let last='',same=0,idle=0,tries=0,used=0;while(used<2400&&ahead()<AHEAD&&!stop()){const r=await step(press?1:0);press=false;used+=4;frames+=4;if(!r.boxes.length){same=0;last='';idle+=4;if(idle>limit)return false;continue}
  idle=0;if(r.key===last)same++;else{last=r.key;same=1}if(same<9)continue;same=0;if(r.key!==settled){settled=r.key;tries=0;const last_=path_[path_.length-1],t=take(r.boxes,r.p);if(last_&&path_.length-1>live.at&&last_.some(a=>t.some(d=>grew(a,d))))path_.pop();path_.push(t);if(path_.length>60){path_.shift();live.at--}}else if(++tries>3)return false;press=true}return true}
async function scouting(){if(!shared)return;sc=scout(exe,rom,"Local\\"+shared,".",()=>{sc=null;log("scout ended")});let seen=0,startKey=null,when=0,open=false;for(;;){await sleep(8);if(!sc)return;if(live.n===seen)continue;seen=live.n;const now=Date.now();
  try{const has=live.boxes.length>0;
   if(has&&!live.off&&path_.length){if(open&&ahead()<AHEAD-1)open=await follow(false,240,()=>live.off);continue}
   if(has?(live.key===startKey&&now-when<1000):now-when<(still()?1500:250))continue;if(!has)looked=live.p;
   startKey=live.key;when=now;const n0=live.n;await sc.ask('L');path_=[];live.at=-1;live.off=false;settled='';
   if(has)open=await follow(false,240,()=>live.off&&live.n>n0+2);
   else{await sc.ask('S');open=await follow(true,80,()=>live.off);if(!path_.length&&!live.boxes.length){await sc.ask('G');open=await follow(false,60,()=>live.off)}}
  }catch(e){log('scout',e.message);if(!sc)return}}}
const SZ=8+240*160*4;let buf=[],len=0;process.stdin.on('data',d=>{buf.push(d);len+=d.length;if(len<SZ)return;let b=Buffer.concat(buf);while(b.length>=SZ){const a=new Uint8Array(SZ-8);a.set(b.subarray(8,SZ));try{frame(b.readUInt32LE(4),new Uint32Array(a.buffer))}catch(e){log(e.stack)}b=b.subarray(SZ)}buf=[b];len=b.length});
process.stdin.on('end',()=>{if(sc)sc.close();process.exit(0)});scouting();
/* the game was prepared before translation was turned on: learn its letters now, in the background */
if(!known&&shared){learning=true;const p=spawn(process.execPath,[path.join(__dirname,'prepare.js'),exe,rom,'.',data],{windowsHide:true,stdio:'ignore'}),done=()=>{if(!learning)return;learning=false;loadLetters();log('prepared,',count(),'letters');again()};p.on('error',done);p.on('close',done)}
log('ready,',known?'letters known':'letters not learned yet',saved.size,'saved lines');
