// Offline translation, English to Portuguese: Mozilla's Bergamot engine and the model Firefox uses. Runs in its own thread.
const {parentPort,workerData}=require('worker_threads'),fs=require('fs'),path=require('path'),vm=require('vm');
const E=path.join(__dirname,'engine'),M=path.join(__dirname,'model');
const FALLBACK={int8_prepare_a:'int8PrepareAFallback',int8_prepare_b:'int8PrepareBFallback',int8_prepare_b_from_transposed:'int8PrepareBFromTransposedFallback',int8_prepare_b_from_quantized_transposed:'int8PrepareBFromQuantizedTransposedFallback',int8_prepare_bias:'int8PrepareBiasFallback',int8_multiply_and_add_bias:'int8MultiplyAndAddBiasFallback',int8_select_columns_of_b:'int8SelectColumnsOfBFallback'};
const ready=new Promise((ok,no)=>{globalThis.require=require;globalThis.__dirname=E;globalThis.__filename=path.join(E,'bergamot-translator-worker.js');
 globalThis.Module={instantiateWasm:(info,done)=>{const gemm=Object.fromEntries(Object.entries(FALLBACK).map(([k,n])=>[k,(...a)=>Module.asm[n](...a)]));WebAssembly.instantiate(fs.readFileSync(path.join(E,'bergamot-translator-worker.wasm')),{...info,wasm_gemm:gemm}).then(r=>done(r.instance)).catch(no);return {}},onRuntimeInitialized:()=>ok(Module)};
 vm.runInThisContext(fs.readFileSync(path.join(E,'bergamot-translator-worker.js'),'utf8'))}).then(m=>{
 const mem=(f,al)=>{const b=fs.readFileSync(path.join(M,f)),a=new m.AlignedMemory(b.length,al);a.getByteArrayView().set(new Int8Array(b.buffer,b.byteOffset,b.length));return a};
 const v=new m.AlignedMemoryList();v.push_back(mem('vocab.enpt.spm',64));
 const cfg='beam-size: 1\nnormalize: 1.0\nword-penalty: 0\ncpu-threads: 0\ngemm-precision: int8shiftAlphaAll\nskip-cost: true\nalignment: soft\nquiet: true\nquiet-translation: true\nmax-length-break: 128\nmini-batch-words: 1024\nworkspace: 128\nmax-length-factor: 2.0\n';
 const model=new m.TranslationModel(cfg,mem('model.enpt.intgemm.alphas.bin',256),mem('lex.50.50.enpt.s2t.bin',64),v,null),svc=new m.BlockingService({cacheSize:0});
 return t=>{const i=new m.VectorString(),o=new m.VectorResponseOptions();i.push_back(t);o.push_back({alignment:false,html:false,qualityScores:false});const r=svc.translate(model,i,o),s=r.get(0).getTranslatedText();i.delete();o.delete();r.delete();return s}});
parentPort.on('message',async({id,text})=>{try{const f=await ready;parentPort.postMessage({id,text:f(text)})}catch(e){parentPort.postMessage({id,error:String(e&&e.message||e)})}});
