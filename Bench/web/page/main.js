// Starts the game code (WebAssembly), feeds it keys, mouse and touch, and shows what it says.
'use strict';
const $=q=>document.querySelector(q),Q=new URLSearchParams(location.search),TOUCH=matchMedia('(pointer:coarse)').matches;
const App={ready:false,running:false,sense:.5,frame:0,ms:16};
// The locker: what the game saves is kept in this browser, so that it is still there the next time.
const Keep={at:'Saved/Bench/play/any/SaveGames',name:'dustwake.locker',was:'',
  back(FS){try{const o=JSON.parse(localStorage.getItem(this.name)||'{}');let n=0;for(const k in o){put(FS,this.at+'/'+k,Uint8Array.from(atob(o[k]),c=>c.charCodeAt(0)));n++;}return n>0;}catch(e){return false;}},
  look(FS){try{const L=FS.readdir(this.at).filter(f=>f.endsWith('.sav')),now=L.map(f=>{const s=FS.stat(this.at+'/'+f);return f+s.size+'.'+(+s.mtime);}).join();if(now===this.was)return;this.was=now;
    const o={};for(const f of L){let s='';for(const c of FS.readFile(this.at+'/'+f))s+=String.fromCharCode(c);o[f]=btoa(s);}localStorage.setItem(this.name,JSON.stringify(o));}catch(e){}}};
// The collision of the level, written in the form Bench/hospital.py uses, from the same triangles the page draws.
function soup(W,rooms,pieces){
  const SOFT=['d_','c_lantern','c_glassroof','c_tiers','h_curtain','h_drip','h_mobile','h_oplamp','h_tube','s_truss','s_purlin','s_ridge','s_lamp','s_crane','s_main','s_brace'],SMALL=new Set(['binder','binder_open','clipboard','books','radio','desklamp','microscope','medbox','tape','bleach','stool_b','gasmask','alarm','clock_a','clock_b','camera','extinguisher','fan','tube_a','tube_b','tube_c','lamp_cage','fusebox','switchbox_a','switchbox_b']);
  const names=Object.keys(W.kinds),kinds=Object.values(W.kinds),meshes=[],stand=[];const tri=(m,at,n,lo,hi,s)=>{const o=new Float32Array(n*3),H=new DataView(m.v.buffer,m.v.byteOffset),k=[0,1,2].map(i=>(hi[i]-lo[i])/65535);for(let i=0;i<n;i++){const v=m.I[at+i]*m.stride;for(let c=0;c<3;c++)o[i*3+c]=(lo[c]+H.getUint16(v+c*2,true)*k[c])*s[c];}return o;};
  for(const r of W.rooms){meshes.push([r.name,tri(rooms,r.i,r.n,r.a,r.b,[1,1,1])]);stand.push([meshes.length-1,1,0,0,0,0,0,0,1]);}
  const index=new Map();for(const s of W.spots){const n=names[s[0]],key=s[0]+'/'+s[9]+'/'+s[10]+'/'+s[11];if(!index.has(key)){const K=kinds[s[0]],L=K.lod[0];index.set(key,meshes.length);meshes.push([n,tri(pieces,L[1],L[2]+L[3],K.lo,K.hi,[s[9],s[10],s[11]])]);}const soft=SOFT.some(q=>n.startsWith(q))||SMALL.has(n);stand.push([index.get(key),(soft?0:1)|(s[12]===2?2:0),s[2],s[3],s[4],s[5],s[6],s[7],s[8]]);}
  let size=16;for(const [n,t] of meshes)size+=8+n.length+t.byteLength;size+=stand.length*64+W.lights.length*44;const b=new Uint8Array(size),d=new DataView(b.buffer);let p=0;const i4=v=>{d.setInt32(p,v,true);p+=4;},f8=v=>{d.setFloat64(p,v,true);p+=8;};i4(0x50554F53);i4(meshes.length);i4(stand.length);i4(W.lights.length);
  for(const [n,t] of meshes){i4(n.length);for(let i=0;i<n.length;i++)b[p++]=n.charCodeAt(i);i4(t.length/9);b.set(new Uint8Array(t.buffer,t.byteOffset,t.byteLength),p);p+=t.byteLength;}for(const s of stand){i4(s[0]);i4(s[1]);for(let i=2;i<9;i++)f8(s[i]);}for(const l of W.lights){i4(l[16]);f8(l[2]);f8(l[3]);f8(l[4]);f8(l[14]);f8(l[15]);}return b;}
function put(FS,path,data){const a=path.split('/');let q='';for(let i=0;i<a.length-1;i++){q+=(i?'/':'')+a[i];try{FS.mkdir(q);}catch(e){}}FS.writeFile(path,data);}
class Screen{ // the words of the game's own screen, letter by letter where the game put them. The shapes under them are drawn by the renderer
  constructor(c){this.c=c;this.x=c.getContext('2d');}
  size(w,h,k){this.w=w;this.h=h;this.k=k;this.c.width=Math.round(w*k);this.c.height=Math.round(h*k);}
  col(H,o){const f=v=>{v=Math.max(0,Math.min(1,v));return Math.round((v<=.0031308?v*12.92:1.055*Math.pow(v,1/2.4)-.055)*255);};return`rgba(${f(H[o])},${f(H[o+1])},${f(H[o+2])},${Math.max(0,Math.min(1,H[o+3])).toFixed(3)})`;}
  draw(H,n,words){const x=this.x;x.setTransform(this.k,0,0,this.k,0,0);x.clearRect(0,0,this.w,this.h);x.textBaseline='alphabetic';let font='';
    for(let i=0;i<n;i++){const o=i*24;if(H[o]!==0)continue;const s=words.slice(H[o+22],H[o+22]+H[o+23]);if(!s)continue;const fl=H[o+20]|0,face=(fl>>4)-1,px=H[o+19]*96/72;
      const f=face<0?`500 ${px.toFixed(1)}px Roboto,Arial,sans-serif`:`${FACES[face][1]} ${px.toFixed(2)}px "${FACES[face][0]}",${face>3?'"Courier New",monospace':'"Arial Narrow",Arial,sans-serif'}`;if(f!==font)x.font=font=f;
      x.textAlign=fl&1?'center':'left';const y=H[o+2]+(face<0?(fl&2?px*.36:px*.93):px*FACES[face][2]);if(fl&4){x.fillStyle=`rgba(0,0,0,${(.62*Math.min(1,H[o+10])).toFixed(3)})`;x.fillText(s,H[o+1]+1,y+1);}x.fillStyle=this.col(H,o+7);x.fillText(s,H[o+1],y);}}}
// The same files the game uses. The last number is how far the foot of the letters lies under the top of the line.
const FACES=[['Dustwake Sign',400,1],['Dustwake Sign',500,1],['Dustwake Sign',600,1],['Dustwake Sign',700,1],['Dustwake Type',400,.782],['Dustwake Type',700,.782]];
function letters(note){return Promise.all(FACES.map(async(f,i)=>{const t=new FontFace(f[0],await unzip(`data/type${i}.txt`,note),{weight:String(f[1])});await t.load();document.fonts.add(t);}));}
const LETTERS=letters();   // at once, the first page is set in them too
const KEYS={KeyW:'W',KeyA:'A',KeyS:'S',KeyD:'D',KeyE:'E',KeyQ:'Q',KeyR:'R',KeyF:'F',KeyX:'X',KeyC:'C',KeyV:'V',KeyT:'T',KeyH:'H',KeyJ:'J',KeyM:'M',KeyB:'B',KeyG:'G',KeyZ:'Z',KeyI:'I',KeyU:'U',KeyL:'L',KeyP:'P',KeyY:'Y',KeyN:'N',KeyK:'K',KeyO:'O',Space:'SpaceBar',ShiftLeft:'LeftShift',ControlLeft:'LeftControl',AltLeft:'LeftAlt',Tab:'Tab',Escape:'Escape',Enter:'Enter',Digit1:'One',Digit2:'Two',Digit3:'Three',Digit4:'Four',Digit5:'Five',Digit6:'Six',Digit7:'Seven',Digit8:'Eight',Digit9:'Nine',Digit0:'Zero',ArrowUp:'Up',ArrowDown:'Down',ArrowLeft:'Left',ArrowRight:'Right'};
async function boot(say){
  const total=+(document.body.dataset.bytes||32e6);let got=0;const note=n=>{got+=n;say(Math.min(.86,got/total*.86),`${(got/1e6).toFixed(1)} of ${(total/1e6).toFixed(0)} MB`);};
  const R=App.R=new Renderer($('#view'),{pictures:+(Q.get('tex')||(TOUCH?512:1024)),samples:+(Q.get('aa')||(TOUCH?1:4)),scale:+(Q.get('scale')||1),keep:Q.has('keep'),mirrors:Q.get('mirror')!=='0',shadow:+(Q.get('shadow')??(TOUCH?512:1024))});
  const bytes=u=>fetch(u).then(async r=>{if(!r.ok)throw new Error(u);const b=await r.arrayBuffer();note(b.byteLength);return b;}),code=bytes('game.wasm'),paths=unzip('data/walk.txt',note).catch(()=>null);const real=R.mesh.bind(R),kept={};R.mesh=(n,m,...a)=>{kept[n]=m;return real(n,m,...a);};
  const M=App.M=await Dustwake({wasmBinary:await code,print:s=>console.log(s),printErr:s=>console.log(s)});const list=await(await fetch('data/content.txt')).text(),later=await(await fetch('data/later.txt')).text();
  for(const l of list.trim().split('\n'))put(M.FS,l,'');put(M.FS,'Content/Wardrobe/Kitbag.dwm',await unzip('data/kitbag.txt',note));put(M.FS,'Bench/later.txt',later);put(M.FS,Keep.at+'/x','');App.known=Keep.back(M.FS);
  await Promise.all([R.load('data/',note),LETTERS,Q.get('sound')==='0'?0:Sound.load(M,note)]);say(.9,'building the walls');await new Promise(r=>setTimeout(r));
  put(M.FS,'Saved/Bench/cecilia.soup',soup(R.world,kept.rooms,kept.pieces));const w=await paths;if(w)put(M.FS,'Saved/walk.bin',w);
  say(.95,'calling the crews');await new Promise(r=>setTimeout(r));const ok=M.ccall('dw_start','number',['number','string','string'],[1,Q.get('options')||'?Bots=1?Gate=0','-InPage']);if(!ok)throw new Error('The game did not start.');
  R.sharpen();App.places=w?M._dw_walk_load():0;for(let i=0;i<30;i++)M._dw_tick(1/30);for(const f of [...(Sound.files||[]),'Saved/Bench/cecilia.soup','Saved/walk.bin'])try{M.FS.unlink(f);}catch(e){}
  Keep.look(M.FS);App.H=new Screen($('#hud'));App.key=(n,d)=>M.ccall('dw_key',null,['string','number'],[n,d?1:0]);App.axis=(n,v)=>M.ccall('dw_axis',null,['string','number'],[n,v]);App.inGame=()=>!!App.S&&App.S.eye[16]===0;size();addEventListener('resize',size);say(1,'ready');App.ready=true;}
function size(){const w=innerWidth,h=innerHeight,k=Math.min(devicePixelRatio||1,TOUCH?1.25:Q.has('dpr')?+Q.get('dpr'):1.5);App.R.resize(w*k,h*k);App.H.size(w,h,Math.min(2,devicePixelRatio||1));App.M._dw_size(w,h);if(TOUCH)Touch.fit(w,h);}
function state(){const M=App.M,F=M.HEAPF32,get=k=>{const p=M._dw_floats(k)>>2;return F.subarray(p,p+M._dw_count(k));};M._dw_draw();const n=M._dw_words_size(1);if(n!==App.nameSize){App.nameSize=n;App.R.names=M.UTF8ToString(M._dw_words(1)).split('\n');}return{draws:get(0),bones:get(1),looks:get(2),lamps:get(3),eye:get(4)};}
function show(dt){const M=App.M,S=state();App.S=S;App.R.draw(S,dt);const n=M._dw_hud(),p=M._dw_floats(5)>>2;App.R.paper(M.HEAPF32.subarray(p,p+n*24),n,App.H.w,App.H.h);const a=M._dw_words(0),l=M._dw_words_size(0);let words='';const U=M.HEAPU8;for(let i=0;i<l;i++)words+=String.fromCharCode(U[a+i]);App.H.draw(M.HEAPF32.subarray(p,p+n*24),n,words);}
function loop(t){if(!App.running)return;const dt=Math.min(.05,Math.max(.001,(t-App.last)/1000));pace(t-App.last);App.last=t;App.ms+=(dt*1000-App.ms)*.05;const a=performance.now();Touch.pads();App.M._dw_tick(dt);Sound.pump(App.M);const b=performance.now();show(dt);const c=performance.now();App.game=(App.game||0)*.95+(b-a)*.05;App.drawn=(App.drawn||0)*.95+(c-b)*.05;App.frame++;Sound.pump(App.M);if(App.frame%120===0)Keep.look(App.M.FS);
  const inside=App.inGame();if(inside!==App.inside){App.inside=inside;document.body.classList.toggle('inside',inside);if(!inside&&document.pointerLockElement)document.exitPointerLock();}
  if(App.wantLock&&inside){App.wantLock=false;lock();}if(Q.has('fps')&&App.frame%20===0)$('#fps').textContent=`${(1000/App.ms).toFixed(0)} fps  game ${App.game.toFixed(1)} ms  drawing ${App.drawn.toFixed(1)} ms  ${App.R.calls} draws  ${(App.R.tris/1e6).toFixed(2)} M triangles`;requestAnimationFrame(loop);}
// When the computer cannot keep up, the rooms are drawn with fewer points. Words and icons stay sharp. If that does not help, it is left alone.
const Pace={n:0,sum:0,top:1,good:0,was:0,vain:0};
function pace(ms){if(Q.has('scale')||document.hidden||Pace.off||ms>400)return;Pace.sum+=ms;if(++Pace.n<60)return;const a=Pace.sum/Pace.n,o=App.R.opt,s=o.scale;Pace.n=Pace.sum=0;
  if(Pace.was){if(a>Pace.was*.95){if(++Pace.vain>1){Pace.off=true;o.scale=1;size();return;}}else Pace.vain=0;Pace.was=0;}
  if(a>21.5&&App.game+App.drawn<a*.8&&s>.5){Pace.was=a;Pace.top=s;Pace.good=0;o.scale=Math.max(.5,s*.84);size();}
  else if(a<17.4&&s<Pace.top*.98&&++Pace.good>9){Pace.good=0;o.scale=Math.min(Pace.top*.97,s*1.07);size();}}
function lock(){const s=$('#stage');if(TOUCH||App.free||!s.requestPointerLock)return;try{const p=s.requestPointerLock();if(p&&p.catch)p.catch(()=>{});}catch(e){}}
function play(){if(!App.ready)return;$('#cover').hidden=true;document.body.classList.add('on');Sound.start();if(TOUCH){const d=document.documentElement;try{const f=d.requestFullscreen&&d.requestFullscreen();if(f&&f.then)f.then(()=>screen.orientation&&screen.orientation.lock&&screen.orientation.lock('landscape').catch(()=>{})).catch(()=>{});}catch(e){}}
  if(!App.in){App.in=true;if(TOUCH){Touch.start();App.M._dw_thumbs(1);}}if(!App.running){App.running=true;App.last=performance.now();requestAnimationFrame(loop);}if(App.inGame())lock();}
function hands(){
  const stage=$('#stage'),locked=()=>document.pointerLockElement===stage,soon=()=>{App.wantLock=true;clearTimeout(App.soon);App.soon=setTimeout(()=>App.wantLock=false,1200);};
  addEventListener('keydown',e=>{if(!App.running)return;const k=KEYS[e.code];if(!k||e.metaKey)return;e.preventDefault();if(e.repeat)return;if(!App.inGame())soon();App.key(k,true);});addEventListener('keyup',e=>{const k=KEYS[e.code];if(k&&App.running){e.preventDefault();App.key(k,false);}});
  const B=['LeftMouseButton','MiddleMouseButton','RightMouseButton'];if(!TOUCH){
  stage.addEventListener('mousedown',e=>{if(!App.running)return;if(App.inGame()&&!locked()&&!App.free){lock();return;}if(!App.inGame()){App.M._dw_cursor(e.clientX,e.clientY);soon();}App.key(B[e.button],true);});addEventListener('mouseup',e=>{if(App.running)App.key(B[e.button],false);});
  addEventListener('mousemove',e=>{if(!App.running)return;if(locked()||(App.free&&App.inGame()))App.M._dw_mouse(e.movementX*App.sense,-e.movementY*App.sense);else App.M._dw_cursor(e.clientX,e.clientY);});
  document.addEventListener('pointerlockchange',()=>{if(!locked()&&App.running&&App.inGame()){App.key('Escape',true);setTimeout(()=>App.key('Escape',false),60);}});
  let failed=0;document.addEventListener('pointerlockerror',()=>{if(++failed>2&&!App.everLocked)App.free=true;});document.addEventListener('pointerlockchange',()=>{if(locked())App.everLocked=true;});}
  stage.addEventListener('contextmenu',e=>e.preventDefault());stage.addEventListener('wheel',e=>{if(!App.running)return;const k=e.deltaY<0?'MouseScrollUp':'MouseScrollDown';App.key(k,true);setTimeout(()=>App.key(k,false),40);e.preventDefault();},{passive:false});
  try{const v=+localStorage.getItem('dustwake.mouse');if(v)App.sense=v;}catch(e){}   // from the time when the page had its own slider
  $('#fresh').addEventListener('click',()=>{App.M._dw_fresh();Keep.look(App.M.FS);$('#fresh').hidden=true;});addEventListener('pagehide',()=>{if(App.M)Keep.look(App.M.FS);});
  addEventListener('blur',()=>{if(App.running)for(const k of ['W','A','S','D','LeftShift','C','LeftMouseButton','RightMouseButton'])App.key(k,false);});document.addEventListener('visibilitychange',()=>{if(document.hidden){Sound.rest();if(App.M)Keep.look(App.M.FS);}else{App.last=performance.now();if(App.running)Sound.start();}});}
if(!Q.has('bare')){hands();const bar=$('#bar'),note=$('#note'),go=$('#go');go.addEventListener('click',play);boot((f,t)=>{bar.style.transform=`scaleX(${f})`;note.textContent=t;}).then(()=>{go.disabled=false;go.textContent='Play';$('#fresh').hidden=!App.known;note.textContent='';document.body.classList.add('ready');}).catch(e=>{console.error(e);note.textContent='It did not start: '+e.message;});}

$('#credits')?.addEventListener('toggle',async e=>{const p=$('#credits pre');if(e.target.open&&!p.textContent)try{p.textContent=await(await fetch('data/credits.txt')).text();}catch(x){p.textContent='The list could not be loaded.';}});
