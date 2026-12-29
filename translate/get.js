// Downloads the translation engine and the English-Portuguese model (about 41 MB). Usage: node translate/get.js
const fs=require('fs'),path=require('path'),zlib=require('zlib'),crypto=require('crypto');
const B='https://storage.googleapis.com/moz-fx-translations-data--303e-prod-translations-data/',V='0.4.9';
const get=async u=>{const r=await fetch(u);if(!r.ok)throw new Error(u+' '+r.status);return Buffer.from(await r.arrayBuffer())};
(async()=>{const E=path.join(__dirname,'engine'),M=path.join(__dirname,'model');fs.mkdirSync(E,{recursive:true});fs.mkdirSync(M,{recursive:true});
 const info=JSON.parse(await get('https://registry.npmjs.org/@browsermt/bergamot-translator/'+V)),tgz=await get(info.dist.tarball);if('sha512-'+crypto.createHash('sha512').update(tgz).digest('base64')!==info.dist.integrity)throw new Error('the engine download is damaged');
 const t=zlib.gunzipSync(tgz);for(let p=0;p+512<=t.length;){const name=t.toString('utf8',p,p+100).replace(/\0.*$/s,''),size=parseInt(t.toString('utf8',p+124,p+136),8)||0;const f=path.basename(name);if(/worker\/bergamot-translator-worker\.(js|wasm)$/.test(name))fs.writeFileSync(path.join(E,f),t.subarray(p+512,p+512+size));p+=512+Math.ceil(size/512)*512}
 const m=JSON.parse(await get(B+'db/models.json')).models['en-pt'].find(x=>x.releaseStatus==='Release');for(const f of Object.values(m.files)){const d=zlib.gunzipSync(await get(B+f.path));if(f.uncompressedHash&&crypto.createHash('sha256').update(d).digest('hex')!==f.uncompressedHash)throw new Error('the model download is damaged');fs.writeFileSync(path.join(M,path.basename(f.path,'.gz')),d)}
 console.log('translation files ready')})().catch(e=>{console.error(e.message);process.exit(1)});
