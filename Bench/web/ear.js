// Does the page make sound at all? Goes in, walks, shoots, and measures what the mixers return. Ends with an error if one of them is silent.
// node Bench/web/ear.js (needs Playwright)
const {chromium}=require('playwright');const http=require('http'),fs=require('fs'),path=require('path');const root=process.env.ROOT||path.join(__dirname,'../../Saved/Web/page');
const T={html:'text/html',js:'text/javascript',css:'text/css',wasm:'application/wasm',json:'application/json',txt:'text/plain',webp:'image/webp',jpg:'image/jpeg',mp3:'audio/mpeg'};
const srv=http.createServer((q,r)=>{const f=path.join(root,q.url.split('?')[0].replace(/\/$/,'/index.html'));fs.readFile(f,(e,b)=>{r.writeHead(e?404:200,{'content-type':T[f.split('.').pop()]||'application/octet-stream'});r.end(b)})});
srv.listen(0,async()=>{const b=await chromium.launch({args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist','--autoplay-policy=no-user-gesture-required']});
 const p=await b.newPage({viewport:{width:640,height:360}});p.on('console',m=>{const t=m.text();if(!/ERR_|fonts|GPU stall|clear\(\)|^\s*$/.test(t))console.log('page:',t.slice(0,200))});p.on('pageerror',e=>console.log('ERROR',e.message.slice(0,300)));
 await p.goto(`http://127.0.0.1:${srv.address().port}/index.html?keep=1&aa=1&tex=16&scale=.1&mirror=0&shadow=0`);await p.waitForFunction(()=>{const g=document.querySelector('#go');return g&&!g.disabled&&!g.hidden},{timeout:60000});
 await p.click('#go');await p.waitForTimeout(1500);
 const r=await p.evaluate(async()=>{const M=App.M,say=[];const w=ms=>new Promise(f=>setTimeout(f,ms));const hear=n=>{let e=0,k=0,m=0;for(let i=0;i<n;i++){M._dw_sound(512);const q=M._dw_floats(6)>>2;for(let j=0;j<1024;j++){const v=M.HEAPF32[q+j];e+=v*v;m=Math.max(m,Math.abs(v));k++}}return Math.sqrt(e/k).toFixed(5)+' peak '+m.toFixed(3)};
  say.push('state '+(Sound.C?Sound.C.state:'none')+' banks '+(Sound.banks?Sound.banks.length:'?')+' generators '+M._dw_sound(512));say.push('menu '+hear(60));M._dw_pick(0);await w(1200);say.push('idle '+hear(90));
  const k=(n,d)=>M.ccall('dw_key',null,['string','number'],[n,d]);k('W',1);await w(900);say.push('walking '+hear(20));await w(300);say.push('walking '+hear(20));k('W',0);k('LeftMouseButton',1);await w(300);say.push('shooting '+hear(20));k('LeftMouseButton',0);return say});
 console.log(r.join('\n'));await b.close();srv.close();if(r.slice(2).some(x=>/ 0\.000\d* peak/.test(x))){console.log('SILENT');process.exitCode=1;}});
