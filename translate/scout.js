// Talks to the scout: a hidden copy of the game (game.exe --scout) that plays only when told to, as fast as it can.
const {spawn}=require('child_process'),{screen}=require('./read.js');const W=240;
function scout(exe,rom,map,home,ended){let sb=[],sl=0,want=null,dead=false;const p=spawn(exe,['--home',home,'--rom',rom,'--log','NUL','--save','NUL','--scout',map],{windowsHide:true,stdio:['pipe','pipe','ignore']});
 const end=()=>{if(dead)return;dead=true;ended();if(want)want.no(new Error('scout ended'))};p.stdin.on('error',()=>{});p.on('error',end);p.on('close',end);
 p.stdout.on('data',d=>{sb.push(d);sl+=d.length;if(want&&sl>=want.size){const b=Buffer.concat(sb),w=want;sb=[b.subarray(w.size)];sl=sb[0].length;want=null;w.ok(b.subarray(0,w.size))}});
 const ask=(op,keys=0,n=0,slot=0)=>new Promise((ok,no)=>{if(dead)return no(new Error('no scout'));want={ok,no,size:op==='R'?4+W*160*4:4};const c=Buffer.alloc(8);c[0]=op.charCodeAt(0);c[1]=slot;c.writeUInt16LE(keys,2);c.writeUInt32LE(n,4);p.stdin.write(c)});
 const step=async(keys,n=4)=>{const b=await ask('R',keys,n),a=new Uint8Array(W*160*4);a.set(b.subarray(4));const q=new Uint32Array(a.buffer);return{p:q,boxes:screen(q)}};
 return{ask,step,close:()=>p.kill()}}
module.exports={scout};
