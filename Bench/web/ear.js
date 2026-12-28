// Does the page sound right? Goes in, walks, shoots and listens to what the loudspeaker would get: from the mixer in its own thread, or with "own" from the page itself.
// Ends with an error if a scene is silent, if the sound was torn, or if sounds keep starting that should simply go on.
// node Bench/web/ear.js [own] (needs Playwright)
const {chromium}=require('playwright');const http=require('http'),fs=require('fs'),path=require('path');const root=process.env.ROOT||path.join(__dirname,'../../Saved/Web/page'),own=process.argv.includes('own');
const T={html:'text/html',js:'text/javascript',css:'text/css',wasm:'application/wasm',json:'application/json',txt:'text/plain',webp:'image/webp',jpg:'image/jpeg',mp3:'audio/mpeg'};
const srv=http.createServer((q,r)=>{const f=path.join(root,q.url.split('?')[0].replace(/\/$/,'/index.html'));fs.readFile(f,(e,b)=>{r.writeHead(e?404:200,{'content-type':T[f.split('.').pop()]||'application/octet-stream'});r.end(b)})});
srv.listen(0,async()=>{const b=await chromium.launch({args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist','--autoplay-policy=no-user-gesture-required']});let bad=[];
 const p=await b.newPage({viewport:{width:640,height:360}});p.on('console',m=>{const t=m.text();if(!/ERR_|fonts|GPU stall|clear\(\)|^\s*$/.test(t))console.log('page:',t.slice(0,200))});p.on('pageerror',e=>{console.log('ERROR',e.message.slice(0,300));bad.push('error')});
 await p.goto(`http://127.0.0.1:${srv.address().port}/index.html?keep=1&aa=1&tex=16&scale=.1&mirror=0&shadow=0${own?'&thread=0':''}`);await p.waitForFunction(()=>{const g=document.querySelector('#go');return g&&!g.disabled&&!g.hidden},{timeout:80000});
 // every message that starts a sound is counted, by its number in the bank
 await p.evaluate(()=>{window.Log={n:0,by:{},t:performance.now()};const g=Sound.give.bind(Sound);Sound.give=m=>{const s=m.n?m.a.length/m.n:0,v=new DataView(m.a.buffer,m.a.byteOffset);for(let i=0;i<m.n;i++)if(m.a[i*s]===0){Log.n++;const k=v.getInt32(i*s+8,true);Log.by[k]=(Log.by[k]||0)+1;}g(m);};});
 await p.click('#go');await p.waitForFunction(()=>Sound.node||Sound.own,{timeout:15000});
 await p.evaluate(()=>{const C=Sound.C;window.An=C.createAnalyser();An.fftSize=8192;if(Sound.node)Sound.node.connect(An);else{const f=C.createBufferSource.bind(C);C.createBufferSource=()=>{const s=f();s.connect(An);return s;};}
  window.hear=async ms=>{const D=new Float32Array(8192),t=performance.now();let e=0,k=0,m=0;const n0=Log.n,b0=Sound.beats||0;while(performance.now()-t<ms){await new Promise(f=>setTimeout(f,150));An.getFloatTimeDomainData(D);for(const v of D){e+=v*v;k++;m=Math.max(m,Math.abs(v));}}
   const s=(performance.now()-t)/1000;return{level:+(10*Math.log10(e/k+1e-12)).toFixed(1),peak:+m.toFixed(3),starts:+((Log.n-n0)/s).toFixed(1),beats:+(((Sound.beats||0)-b0)/s).toFixed(1)};};
  window.key=(n,d)=>App.M.ccall('dw_key',null,['string','number'],[n,d]);});
 const say=(n,r,low)=>{console.log(n.padEnd(12),`${r.level} dB, peak ${r.peak}, ${r.starts} sounds a second${own?'':`, ${r.beats} answers a second`}`);if(r.level<low)bad.push(n+' silent');if(r.starts>70)bad.push(n+' restarts');};
 await p.waitForTimeout(700);say('menu',await p.evaluate(()=>hear(1500)),-200);
 await p.evaluate(()=>App.M._dw_pick(0));await p.waitForTimeout(1500);say('lined up',await p.evaluate(()=>hear(2500)),-80);
 await p.evaluate(()=>key('E',1));await p.waitForTimeout(120);await p.evaluate(()=>key('E',0));await p.waitForFunction(()=>App.S.eye[21]===0,null,{timeout:40000});await p.waitForTimeout(800);say('standing',await p.evaluate(()=>hear(4000)),-70);
 await p.evaluate(()=>key('W',1));say('walking',await p.evaluate(()=>hear(3500)),-60);await p.evaluate(()=>{key('W',0);key('LeftMouseButton',1);});say('shooting',await p.evaluate(()=>hear(1800)),-40);await p.evaluate(()=>key('LeftMouseButton',0));
 await p.waitForTimeout(500);say('after',await p.evaluate(()=>hear(4000)),-75);
 const r=await p.evaluate(()=>({top:Object.entries(Log.by).sort((a,b)=>b[1]-a[1]).slice(0,8).map(x=>x.join('×')).join('  '),torn:Sound.torn,state:Sound.C.state,who:Sound.node?'thread':'page',takes:Sound.takes}));
 console.log(`${r.who}, ${r.state}, ${r.takes} sounds in the bank, torn ${r.torn} times. Most often: ${r.top}`);if(own&&r.torn>40)bad.push('torn');
 await b.close();srv.close();if(bad.length){console.log('WRONG: '+bad.join(', '));process.exitCode=1;}});
