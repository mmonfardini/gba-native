// node release.js   packs a ready-to-run zip into release/
// It takes gba-native.exe, our source files, Node.js and only the compiler files that are needed.
const fs=require('fs'),path=require('path'),crypto=require('crypto'),{execFileSync,spawnSync}=require('child_process');
process.chdir(__dirname);
const NAME='gba-native-windows-x64',out=path.join('release',NAME),td=fs.readdirSync('toolchain').find(d=>d.startsWith('llvm-mingw'));
const T=fs.realpathSync.native(path.join('toolchain',td)),D=path.join(out,'toolchain',td),cc=path.join(T,'bin','clang.exe');
const copy=(a,b)=>{fs.mkdirSync(path.dirname(b),{recursive:true});fs.copyFileSync(a,b)},tool=f=>copy(path.join(T,f),path.join(D,f));
const get=async u=>{const r=await fetch(u);if(!r.ok)throw new Error(u+' '+r.status);return r.text()};
(async()=>{
 if(process.platform!=='win32'||process.arch!=='x64')throw new Error('run this with 64-bit Node.js on Windows');
 execFileSync(process.execPath,['build.js'],{stdio:'inherit'});
 fs.rmSync(out,{recursive:true,force:true});fs.mkdirSync(path.join(out,'games'),{recursive:true});
 const src=['launcher.c','runtime.c','ui.h','interp.h','cpu.h','translate.h','recomp.js','build.js','app.rc','app.ico','app.manifest','games.txt'];
 for(const f of ['gba-native.exe','LICENSE',...src])copy(f,path.join(out,f));
 if(!fs.existsSync('translate/model')||!fs.existsSync('translate/engine'))throw new Error('run node translate/get.js first');
 fs.cpSync('translate',path.join(out,'translate'),{recursive:true});
 // compiler programs and settings
 for(const f of fs.readdirSync(path.join(T,'bin')))if(/^(clang(-\d+)?\.exe|ld\.lld\.exe|llvm-windres\.exe|libLLVM-\d+\.dll|libclang-cpp\.dll|libc\+\+\.dll|libunwind\.dll|mingw32-common\.cfg|x86_64-.*\.cfg)$/.test(f))tool('bin/'+f);
 // headers our C files use
 const deps=execFileSync(cc,['-M','-w','-DROMCRC=1u','runtime.c','launcher.c'],{encoding:'utf8',maxBuffer:1e8}).replace(/\\\r?\n/g,' ').replace(/\\ /g,'|').split(/\s+/).map(s=>s.replace(/\|/g,' '));
 for(const d of new Set(deps)){const r=path.relative(T,path.resolve(d));if(d&&!r.startsWith('..')&&!path.isAbsolute(r))tool(r)}
 // libraries the linker is given
 const line=spawnSync(cc,['-###','launcher.c','-o','x.exe','-static','-mwindows','-lwinmm','-lgdi32','-luser32','-lshell32','-lole32'],{encoding:'utf8'}).stderr.trim().split('\n').pop();
 const args=[...line.matchAll(/"([^"]*)"/g)].map(m=>m[1].replace(/\\\\/g,'\\')),dirs=args.filter(a=>a.startsWith('-L')).map(a=>a.slice(2));
 for(const a of args){let f=null;if(a.startsWith('-l')){const n=a[2]===':'?a.slice(3):'lib'+a.slice(2)+'.a';f=dirs.map(d=>path.join(d,n)).find(p=>fs.existsSync(p));if(!f)throw new Error('library not found: '+n)}else if(/crt\w*\.o$|\.a$/.test(a))f=a;if(f)tool(path.relative(T,path.resolve(f)))}
 // the packed compiler must work by itself, using only what was copied
 const test=path.join(out,'test.exe');execFileSync(path.resolve(D,'bin','clang.exe'),['launcher.c','-o','test.exe','-O2','-w','-static','-mwindows','-lwinmm','-lgdi32','-luser32','-lshell32','-lole32'],{cwd:out,stdio:'inherit'});fs.rmSync(test);
 execFileSync(path.resolve(D,'bin','clang.exe'),['-c','runtime.c','-o','test.o','-w','-DROMCRC=1u'],{cwd:out,stdio:'inherit'});fs.rmSync(path.join(out,'test.o'));
 // Node.js, checked against the official list, and the licenses
 const v=process.version,sum=crypto.createHash('sha256').update(fs.readFileSync(process.execPath)).digest('hex');
 if(!(await get('https://nodejs.org/dist/'+v+'/SHASUMS256.txt')).includes(sum+'  win-x64/node.exe'))throw new Error('this node.exe is not the official build');
 copy(process.execPath,path.join(out,'toolchain','node.exe'));
 const L=path.join(out,'licenses');fs.mkdirSync(L);
 fs.writeFileSync(path.join(L,'nodejs.txt'),await get('https://raw.githubusercontent.com/nodejs/node/'+v+'/LICENSE'));
 fs.writeFileSync(path.join(L,'mpl-2.0.txt'),await get('https://www.mozilla.org/media/MPL/2.0/index.txt'));copy('translate/CREDITS.txt',path.join(L,'translation.txt'));
 copy(path.join(T,'LICENSE.TXT'),path.join(L,'llvm-mingw.txt'));
 const M=path.join(T,'x86_64-w64-mingw32','share','mingw32');for(const f of fs.readdirSync(M))if(f.startsWith('COPYING'))copy(path.join(M,f),path.join(L,'mingw-w64-'+f.replace(/\.txt$/,'')+'.txt'));
 fs.writeFileSync(path.join(L,'README.txt'),'This download includes parts of these projects, unchanged:\r\n\r\nNode.js '+v+'  https://nodejs.org\r\n'+td+'  https://github.com/mstorsjo/llvm-mingw\r\n');
 fs.writeFileSync(path.join(out,'HOW TO USE.txt'),String.fromCharCode(0xfeff)+['GBA NATIVE','','ENGLISH','1. Extract the whole zip to a normal folder. Do not run it from inside the zip.','2. Put your .gba files in the "games" folder. No games are included.','3. Open gba-native.exe, pick a game and press Enter.','The first start of each game takes about a minute.','BETA: to see game text in Brazilian Portuguese, open Options and set Game text to Português. It works offline.','If Windows shows a warning, it is because the app is not signed. Only continue if you got it from the project page.','','PORTUGUÊS','1. Extraia o zip inteiro para uma pasta normal. Não abra de dentro do zip.','2. Coloque seus arquivos .gba na pasta "games". Nenhum jogo vem junto.','3. Abra o gba-native.exe, escolha um jogo e aperte Enter.','A primeira vez de cada jogo leva cerca de um minuto.','BETA: pra ver o texto dos jogos em português, abra Options e mude Game text para Português. Funciona sem internet.','Se o Windows mostrar um aviso, é porque o programa não é assinado. Só continue se você baixou da página do projeto.','','https://github.com/mmonfardini/gba-native',''].join('\r\n'));
 const zip=path.join('release',NAME+'.zip');fs.rmSync(zip,{force:true});
 execFileSync(path.join(process.env.SystemRoot,'System32','tar.exe'),['-a','-cf',NAME+'.zip',NAME],{cwd:'release',stdio:'inherit'});
 console.log(zip+' '+(fs.statSync(zip).size/1048576).toFixed(1)+' MB\nSHA-256 '+crypto.createHash('sha256').update(fs.readFileSync(zip)).digest('hex'));
})().catch(e=>{console.error(e.message);process.exit(1)});
