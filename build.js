// node build.js                         builds gba-native.exe (the game list)
// node build.js --rom game.gba --out dir  translates and compiles one game
const fs=require('fs'),path=require('path'),os=require('os'),{spawn,spawnSync,execFileSync}=require('child_process');
const arg=n=>{const i=process.argv.indexOf(n);return i>0?process.argv[i+1]:null};const start=process.cwd();
const romp=arg('--rom')&&path.resolve(start,arg('--rom')),out=arg('--out')&&path.resolve(start,arg('--out'));process.chdir(__dirname);
const die=m=>{console.error(m);process.exit(1)};
const td=fs.existsSync('toolchain')&&fs.readdirSync('toolchain').find(d=>d.startsWith('llvm-mingw'));if(!td)die('Compiler not found. Extract llvm-mingw (ucrt-x86_64) into toolchain/. See README.md.');
const bin=path.join(__dirname,'toolchain',td,'bin'),cc=path.join(bin,'clang.exe');
const LIBS=['-static','-mwindows','-lwinmm','-lgdi32','-luser32','-lshell32','-lole32'],mt=f=>fs.existsSync(f)?fs.statSync(f).mtimeMs:0;
const say=(a,b,t)=>console.log('@p '+a+' '+b+' '+t);
const res=o=>{execFileSync(path.join(bin,'llvm-windres.exe'),['app.rc','-O','coff','-o',o]);return o};
if(!romp){fs.mkdirSync('cache',{recursive:true});execFileSync(cc,['launcher.c',res('cache/app.o'),'-o','gba-native.exe','-O2','-w',...LIBS],{stdio:'inherit'});console.log('built gba-native.exe');process.exit(0)}
if(!out)die('--out is required with --rom');
const T=(()=>{const t=new Uint32Array(256);for(let i=0;i<256;i++){let v=i;for(let k=0;k<8;k++)v=v>>>1^(v&1?0xedb88320:0);t[i]=v}return t})();
const rom=fs.readFileSync(romp);let c=~0;for(const x of rom)c=c>>>8^T[(c^x)&255];c=(~c)>>>0;
const exe=path.join(out,'game.exe'),gen=path.join(out,'gen'),obj=path.join(out,'obj'),learned=path.join(out,'learned.txt');
const mark=path.join(out,'rom.crc');if(fs.existsSync(mark)&&fs.readFileSync(mark,'utf8')!==String(c))for(const d of [gen,obj,learned,exe])fs.rmSync(d,{recursive:true,force:true});
fs.mkdirSync(obj,{recursive:true});fs.writeFileSync(mark,String(c));
const F=['-w','-fno-strict-aliasing','-fwrapv','-I',__dirname,'-DROMCRC='+c+'u'];
async function compile(from,to,label){
 say(from,100,'Finding and translating the game code');const r=spawnSync(process.execPath,['recomp.js',romp,gen,learned],{encoding:'utf8',maxBuffer:1e8});if(r.status)die('translator failed\n'+r.stderr);console.log(r.stdout.trim());
 const H=Math.max(mt('cpu.h')),jobs=fs.readdirSync(gen).filter(f=>f.endsWith('.c')).map(f=>[path.join(gen,f),path.join(obj,f.replace('.c','.o')),'-O1',H]);jobs.push(['runtime.c',path.join(obj,'runtime.o'),'-O2',Math.max(H,mt('ui.h'),mt('interp.h'),mt('translate.h'))]);
 const todo=jobs.filter(j=>mt(j[1])<=Math.max(mt(j[0]),j[3])).sort((a,b)=>fs.statSync(a[0]).size-fs.statSync(b[0]).size),n=todo.length;let done=0,fail=0;
 await new Promise(ok=>{let run=0;const next=()=>{if(!todo.length&&!run)return ok();while(run<os.cpus().length&&todo.length){const [s,o,O]=todo.pop();run++;const p=spawn(cc,['-c',s,'-o',o,O,...F],{stdio:'inherit'});p.on('close',e=>{run--;done++;if(e){fail=1;fs.rmSync(o,{force:true})}say(from+Math.round((to-from)*done/n),100,label+' '+done+' of '+n);next()})}};next()});
 if(fail)die('compile failed');fs.writeFileSync(path.join(out,'link.txt'),[...jobs.map(j=>j[1]),res(path.join(obj,'app.o'))].map(f=>'"'+f.replace(/\\/g,'/')+'"').join('\n'));
 execFileSync(cc,['@'+path.join(out,'link.txt'),'-o',exe,...LIBS],{stdio:'inherit'})}
(async()=>{const t=Date.now(),first=!fs.existsSync(learned);await compile(2,first?75:95,'Compiling');
 if(first){say(78,100,'Test run, looking for missed code');const w=path.join(out,'warmup');fs.mkdirSync(w,{recursive:true});const k=[];for(let i=120;i<3600;i+=40)k.push(i+':'+(i%80?'a':'e')+':5');
  const tr=fs.existsSync('translate/model/model.enpt.intgemm.alphas.bin')&&fs.existsSync('settings.cfg')&&/^language=1/m.test(fs.readFileSync('settings.cfg','utf8'));let letters=null;
  const r=spawnSync(exe,['--home',w,'--rom',romp,'--frames','3600','--save','none.sav','--keys',k.join(',')],{encoding:'utf8',timeout:90000,windowsHide:true});console.log((r.stdout||'').trim());if(!fs.existsSync(learned))fs.writeFileSync(learned,'');
  /* for translation: a hidden copy plays the beginning and learns the letters, while the compiler works */
  if(tr){fs.copyFileSync(exe,path.join(w,'game.exe'));letters=new Promise(ok=>{let o='';const p=spawn(process.execPath,['translate/prepare.js',path.join(w,'game.exe'),romp,w,out],{windowsHide:true});p.stdout.on('data',d=>o+=d);p.on('error',()=>ok(o));p.on('close',()=>ok(o))})}
  else fs.rmSync(w,{recursive:true,force:true});await compile(85,97,'Compiling the missed code');
  if(letters){say(98,100,'Learning the letters of this game');console.log((await letters).trim());fs.rmSync(w,{recursive:true,force:true})}}
 fs.rmSync(path.join(out,'stale'),{force:true});say(100,100,'Done');console.log('built in '+((Date.now()-t)/1000).toFixed(0)+'s')})();
