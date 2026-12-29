// Learns a game's letters before the first play. A hidden copy of the game plays from the start as fast as it can, reads every
// text it finds and moves on. Usage: node prepare.js game.exe game.gba homeFolder dataFolder [seconds]
const fs=require('fs'),path=require('path'),{spawnSync}=require('child_process'),{scout}=require('./scout.js'),{written}=require('./read.js');const [,,exe,rom,home,data,secs]=process.argv;
const ids=new Map,screens=[],have=new Set,sid=s=>{let i=ids.get(s);if(i===undefined)ids.set(s,i=ids.size);return i};
const A=1,B=2,START=8,RIGHT=16,LEFT=32,UP=64,DOWN=128;const ways=[UP,DOWN,LEFT,RIGHT,UP|LEFT,UP|RIGHT,DOWN|LEFT,DOWN|RIGHT],end=Date.now()+(+secs||30)*1000;let total=0;
/* one hidden copy, one route; the seed decides where it goes. The first may skip scenes with START, the others read them */
async function route(seed){let rnd=seed*7919+7,over=false;const pick=a=>a[(rnd=(rnd*1103515245+12345)&0x7fffffff)%7919%a.length];const sc=scout(exe,rom,'none',home,()=>{over=true});
 let news=0,kept=0,last='',same=0,settled='',tries=0,quiet=0,frames=0,any=false,fresh=false;
 const play=async(k,n)=>{for(let i=0;i<n;i+=4){await sc.step(k);frames+=4}};
 /* new text: keep a copy of the game there. Nothing new for a while: go back to one of the last copies and try another way */
 const back=async()=>{if(fresh){fresh=false;await sc.ask('S',0,0,kept++%4)}else if(frames-news>5000&&kept){await sc.ask('G',0,0,pick([0,1,2,3].slice(0,Math.min(4,kept))));news=frames;last=settled='';same=tries=0}};
 try{while(Date.now()<end&&screens.length<400){const {boxes}=await sc.step(0);frames+=4;
  if(!boxes.length){last='';same=0;quiet+=4;if(quiet<1500){if(quiet%48===0)await play(quiet%240===0&&(!any||!seed)?START:A,4)}else if(quiet%12===0){await play(pick(ways),pick([12,24,48,80]));await play(A,4);await back()}continue}
  const L=boxes.flatMap(b=>b.lines),key=written(boxes);if(key===last)same++;else{last=key;same=1}if(same<9)continue;same=0;
  if(key!==settled){settled=key;tries=0;for(const l of L){if(l.g.length<3)continue;any=true;const k=l.g.map(g=>sid(g[0])+'@'+(g[1]-l.g[0][1])).join();if(!have.has(k)){have.add(k);quiet=Math.min(quiet,1200);news=frames;fresh=true;screens.push({f:'',lines:[{y0:l.y0,y1:l.y1,g:l.g.map(g=>[sid(g[0]),g[1],g[2]])}]})}}}else tries++;
  if(tries<3)await play(A,4);else{const k=pick([B,START,DOWN,UP,RIGHT,LEFT,...ways]);await play(k,k>=16?pick([4,12,24,48]):4);await play(0,8);await play(A,4)}
  await back()}}catch(e){if(!over)console.log(e.message)}
 sc.close();total+=frames}
(async()=>{await Promise.all([0,1,2].map(route));console.log('text lines found',screens.length,'in',total,'frames');
 if(screens.length>=5){const s=path.join(data,'text-seen.json');fs.writeFileSync(s,JSON.stringify({shapes:[...ids.keys()],screens}));const r=spawnSync(process.execPath,[path.join(__dirname,'learn.js'),s,path.join(data,'learn'),path.join(data,'letters.json')],{encoding:'utf8',windowsHide:true});console.log((r.stdout||'').trim().split('\n').pop(),r.stderr||'')}
 process.exit(0)})();
