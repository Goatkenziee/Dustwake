// node Bench/web/film.js SCRIPT OUT.mp4 [from] [to]: a film of the game as the page draws it, picture by picture, with the sound the game makes at the same moment.
// The clock of the film is the game's own: every picture is one thirtieth of a second of the game, however long it takes to draw. So it runs smoothly on a computer without a graphics card too.
// SCRIPT exports {options, size:[w,h], scenes:[{name, run(F)}]}. A scene is an async function that is given F, the director (see below).
const {chromium}=require('playwright');const http=require('http'),fs=require('fs'),path=require('path'),{spawn}=require('child_process');
const root=process.env.ROOT||path.join(__dirname,'../../Saved/Web/page');const T={html:'text/html',js:'text/javascript',css:'text/css',wasm:'application/wasm',webp:'image/webp',json:'application/json',mp3:'audio/mpeg'};
const srv=http.createServer((q,r)=>{const f=path.join(root,decodeURIComponent(q.url.split('?')[0]).replace(/\/$/,'/index.html'));fs.readFile(f,(e,b)=>{if(e){r.writeHead(404);r.end();return;}r.writeHead(200,{'content-type':T[f.split('.').pop()]||'application/octet-stream'});r.end(b);});});
const [,,script,out,from='0',to='99']=process.argv,S=require(path.resolve(script)),quick=!!process.env.QUICK,every=quick?3:1;   // QUICK=1: small, rough and only every third picture, to rehearse the scenes
(async()=>{
 await new Promise(r=>srv.listen(0,r));const [w,h]=quick?[640,360]:S.size||[1280,720];
 const b=await chromium.launch({args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist','--autoplay-policy=no-user-gesture-required']});
 const p=await b.newPage({viewport:{width:w,height:h},deviceScaleFactor:1});const seen=new Set();p.on('pageerror',e=>console.log('page error:',String(e).slice(0,300)));
 p.on('console',m=>{const t=m.text();if(/GPU stall|fonts|ERR_|^\s*$/.test(t)||seen.has(t))return;seen.add(t);if(/error|tick:|hud:|Broken/i.test(t))console.log('page:',t.slice(0,300));});
 await p.goto(`http://127.0.0.1:${srv.address().port}/index.html?bare=1&keep=1&aa=${quick?1:process.env.AA||S.aa||4}&dpr=1&scale=${S.scale||1}&tex=${quick?256:process.env.TEX||S.tex||1024}${quick?'&shadow=0':''}&thread=0&options=${encodeURIComponent(S.options||'?Bots=1?Gate=0?Muster=11?Guns=0')}`);
 await p.evaluate(()=>boot(()=>{}));
 // the page stands still and does only what the director says
 await p.evaluate(async()=>{App.running=false;App.in=true;document.body.classList.add('on');const c=document.querySelector('#cover');if(c)c.hidden=true;
  // the mixer that otherwise runs in the thread of the loudspeakers: here it is asked for exactly the sound that belongs to a picture
  if(Sound.bank){const m=new Mixer(await WebAssembly.instantiate(Sound.program,Mixer.needs(Sound.program)));m.bank(Sound.bank);Sound.bank=null;
   window.heard=n=>{const M=App.M,k=M._dw_asks(),q=M._dw_floats(7)>>2,all=M.HEAPF32[q],talk=M.HEAPF32[q+1],a=M._dw_asked();m.take(M.HEAPU8.slice(a,a+k*M._dw_ask_size()),k,all,talk);const o=new Float32Array(n*2);for(let i=0;i<n;i+=320){const g=Math.min(320,n-i),t=m.render(g);o.set(m.F.subarray(t,t+g*2),i*2);}M._dw_peak(m.w.mix_peak());return o;};}
  const c2=window.Reel=document.createElement('canvas');c2.width=innerWidth;c2.height=innerHeight;});
 await p.addScriptTag({path:path.join(__dirname,'act.js')});
 console.log('ready');
 const pcm=fs.createWriteStream(out+'.f32'),ff=spawn('ffmpeg',['-y','-loglevel','error','-f','image2pipe','-framerate',String(30/every),'-c:v','mjpeg','-i','-','-c:v','libx264','-preset','medium','-crf','18','-pix_fmt','yuv420p',out+'.video.mp4'],{stdio:['pipe','inherit','inherit']});
 let n=0;const t0=Date.now();const fresh=()=>new Promise(r=>ff.stdin.once('drain',r));
 const F={p,
  // one picture: two steps of the game, its sound, what one sees
  async picture(){const [jpg,snd]=await p.evaluate(draws=>{const M=App.M,pack=a=>{let s='';if(!a)return s;const b=new Uint8Array(a.buffer);for(let i=0;i<b.length;i+=8192)s+=String.fromCharCode.apply(null,b.subarray(i,i+8192));return btoa(s);};for(let i=0;i<2;i++){Act.step();M._dw_tick(1/60);}const a=window.heard?heard(1600):null;if(!draws){App.S=state();M._dw_hud();return[null,pack(a)];}show(1/30);const c=window.Reel,x=c.getContext('2d');
     x.drawImage(document.querySelector('#view'),0,0,c.width,c.height);if(!window.Bare)x.drawImage(document.querySelector('#hud'),0,0,c.width,c.height);return[c.toDataURL('image/jpeg',.95).slice(23),pack(a)];},n%every===0);
     if(jpg&&!ff.stdin.write(Buffer.from(jpg,'base64')))await fresh();pcm.write(snd?Buffer.from(snd,'base64'):Buffer.alloc(1600*8));if(++n%60===0)console.log((n/30).toFixed(0)+' s of film after '+((Date.now()-t0)/1000).toFixed(0)+' s');},
  async roll(seconds,each){const m=Math.round(seconds*30);for(let i=0;i<m;i++){if(each&&await each(i/30,i)===false)return;await F.picture();}},
  do:(code,arg)=>p.evaluate(({c,a})=>(0,eval)('(A=>{'+c+'})')(a),{c:code,a:arg}),
  // without pictures: the clock runs on, for what nobody has to see
  skip:seconds=>p.evaluate(m=>{for(let i=0;i<m;i++){App.M._dw_tick(1/60);if(window.heard&&i%2)heard(1600);}},Math.round(seconds*60)),
  down:k=>p.evaluate(k=>App.key(k,true),k),up:k=>p.evaluate(k=>App.key(k,false),k),async tap(k,s=.07){await F.down(k);await F.roll(s);await F.up(k);},
  // after a jump to another place: the fine models and pictures that belong there have to arrive, and the eye gets used to the light
  settle:()=>p.evaluate(async()=>{const R=App.R,nap=ms=>new Promise(r=>setTimeout(r,ms));for(let n=0;n<4;n++){R.first=true;show(.001);let quiet=0;for(let i=0;i<120&&quiet<5;i++){const had=(R.forgeNew||[]).length;let k=0;while(R.settle&&R.settle())k++;while((R.forgeNew||[]).length)R.forgeSettle();quiet=had||k||(R.waiting&&R.waiting()>0)?0:quiet+1;await nap(50);}}R.first=true;show(.001);}),
  // the scripted player (act.js): what the eyes, the feet and the trigger want from now on
  act:o=>p.evaluate(o=>{Object.assign(Act,o);},o),stop:()=>p.evaluate(()=>Act.stop()),
  // runs until something is true in the page, at most so many seconds
  async until(code,most){const f='('+code+')';for(let i=0;i<most*30;i++){if(await p.evaluate(f))return true;await F.picture();}return false;},
  place:(x,y,z,yaw,pitch)=>p.evaluate(a=>{App.M._dw_place(...a);Act.v=[0,0];},[x,y,z,yaw,pitch]),
  post:(x,y,z,yaw,grade)=>p.evaluate(a=>App.M._dw_post(...a),[x,y,z,yaw,grade]),
  get:code=>p.evaluate('('+code+')'),
 };
 let k=0;for(const s of S.scenes){if(k>=+from&&k<=+to){console.log('scene '+k+' '+s.name+' at '+(n/30).toFixed(1));try{await s.run(F);}catch(e){console.log('scene '+s.name+': '+e.message.slice(0,300));}}k++;}
 ff.stdin.end();pcm.end();await new Promise(r=>ff.on('close',r));await b.close();srv.close();
 await new Promise(r=>spawn('ffmpeg',['-y','-loglevel','error','-i',out+'.video.mp4','-f','f32le','-ar','48000','-ac','2','-i',out+'.f32','-c:v','copy','-c:a','aac','-b:a','192k','-shortest','-movflags','+faststart',out],{stdio:'inherit'}).on('close',r));
 fs.unlinkSync(out+'.video.mp4');fs.unlinkSync(out+'.f32');console.log('film '+(n/30).toFixed(1)+' s, '+(fs.statSync(out).size/1e6).toFixed(1)+' MB, made in '+((Date.now()-t0)/1000).toFixed(0)+' s');
})();
