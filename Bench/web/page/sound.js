// The sounds of the page. The bank is unpacked here and handed to the mixer (mixer.js), which runs in the thread of the loudspeakers.
// The game only says what begins, moves and ends: once a frame its messages are passed on.
'use strict';
const Sound={
  // The bank comes as MP3 in pieces. A phone gets one channel at half the rate: a quarter of the memory, and its speaker does not notice.
  async load(M,note){
    const program=fetch('mixer.wasm').then(r=>r.arrayBuffer()).then(b=>WebAssembly.compile(b)),J=await(await fetch('data/sounds.json')).json(),Rate=TOUCH?24000:48000,Ways=TOUCH?1:2,F=Rate/J.rate,lens=J.takes.map(n=>Math.floor(n*F)),at=[];let size=12;for(const n of lens){at.push(size);size+=4+n*2*Ways;}
    const bank=new ArrayBuffer(size),w=new DataView(bank),H=new Int16Array(bank);w.setUint32(0,Ways===1?0x31594D46:0x31594446,true);w.setUint32(4,Rate,true);w.setUint32(8,lens.length,true);for(let t=0;t<lens.length;t++)w.setUint32(at[t],lens[t],true);
    const raw=J.parts.map(p=>fetch('data/'+p.file).then(r=>r.arrayBuffer()).then(a=>{note(a.byteLength);return a;}).catch(()=>null)),cut=x=>x>32767?32767:x<-32768?-32768:x;let good=0;
    for(let i=0;i<J.parts.length;i++){
      const part=J.parts[i],a=await raw[i];raw[i]=null;if(!a)continue;let d;try{d=await new OfflineAudioContext(2,1,Rate).decodeAudioData(a);}catch(e){console.log('sound '+part.file+': '+e);continue;}
      const L=d.getChannelData(0),R=d.numberOfChannels>1?d.getChannelData(1):L;let top=0,click=-1;const to=Math.floor((J.lead+5000)*F);for(let k=0;k<to;k++)top=Math.max(top,Math.abs(L[k]));for(let k=0;k<to;k++)if(Math.abs(L[k])>top*.6){click=k;break;}   // every decoder adds its own silence in front: the click tells how much
      if(click<0||top<.1)continue;let p=click+(J.lead-J.click)*F;
      for(let t=part.first;t<part.first+part.count;t++){const n=lens[t],q=Math.round(p);let s=(at[t]+4)>>1;if(Ways===1)for(let k=0;k<n;k++)H[s++]=cut(((L[q+k]||0)+(R[q+k]||0))*16383);else for(let k=0;k<n;k++){H[s++]=cut((L[q+k]||0)*32767);H[s++]=cut((R[q+k]||0)*32767);}p+=(J.takes[t]+J.gap)*F;good++;}
    }
    this.takes=good;if(!good)return;this.bank=bank;this.program=await program;
    // the game itself only has to know how long everything is
    const n=lens.length,P=M._dw_bank(12+n*4),t=new DataView(M.HEAPU8.buffer,P,12+n*4);t.setUint32(0,0x31545744,true);t.setUint32(4,Rate,true);t.setUint32(8,n,true);lens.forEach((x,i)=>t.setUint32(12+i*4,x,true));M._dw_bank_done();},
  start(){if(this.C){this.C.resume();return;}const A=window.AudioContext||window.webkitAudioContext;if(!A||!this.bank)return;this.C=new A({latencyHint:'interactive',sampleRate:48000});this.C.resume();
    const alone=async()=>{this.own=new Mixer(await WebAssembly.instantiate(this.program,Mixer.needs(this.program)));this.own.bank(this.bank);this.bank=null;this.t=0;this.late();};
    if(!this.C.audioWorklet||new URLSearchParams(location.search).get('thread')==='0'){alone();return;}
    this.C.audioWorklet.addModule('mixer.js').then(()=>{const n=new AudioWorkletNode(this.C,'dustwake',{numberOfInputs:0,outputChannelCount:[2],processorOptions:{module:this.program}});n.port.onmessage=e=>{if(e.data.ready!==undefined)this.runs=e.data.ready;if(e.data.peak!==undefined){this.peak=e.data.peak;this.beats=(this.beats||0)+1;}};n.onprocessorerror=()=>{this.node=null;console.log('the thread of the sound has stopped');};n.port.postMessage({bank:this.bank},[this.bank]);this.bank=null;n.connect(this.C.destination);this.node=n;this.late();}).catch(e=>{console.log('sound without a thread: '+e);alone();});},
  wait:[],late(){for(const m of this.wait.splice(0))this.give(m);},
  give(m){if(this.node)this.node.port.postMessage(m,[m.a.buffer]);else if(this.own)this.own.take(m.a,m.n,m.all,m.talk);else if(this.wait.length<600)this.wait.push(m);},
  asked:0,slow:.017,torn:0,loud:0,
  // Called every frame: what the game wants to be heard.
  pump(M){const n=M._dw_asks(),p=M._dw_floats(7)>>2,all=M.HEAPF32[p],talk=M.HEAPF32[p+1];this.asked+=n;if(this.C&&(n||all!==this.all||talk!==this.talk)){this.all=all;this.talk=talk;const q=M._dw_asked();this.give({a:M.HEAPU8.slice(q,q+n*M._dw_ask_size()),n,all,talk});}if(this.peak!==undefined)M._dw_peak(this.peak);
    const C=this.C;if(!this.own||!C||C.state!=='running')return;
    // Without a thread the page mixes a little ahead of the clock. The slower the picture, the further ahead: a late frame must not tear it. "torn" counts the times it did.
    const N=512,now=C.currentTime,gap=Math.min(.5,now-(this.was??now));this.was=now;this.slow=Math.max(gap,this.slow*.99);const ahead=Math.min(.42,(TOUCH?.05:.03)+this.slow*1.8);if(this.t<now){if(this.t>.2)this.torn++;this.t=now+.02;}let k=0;
    while(this.t<now+ahead&&k++<44){const p=this.own.render(N),F=this.own.F,b=C.createBuffer(2,N,48000),l=b.getChannelData(0),r=b.getChannelData(1);for(let i=0;i<N;i++){l[i]=F[p+i*2];r[i]=F[p+i*2+1];}const s=C.createBufferSource();s.buffer=b;s.connect(C.destination);s.start(this.t);this.t+=N/48000;}},
  rest(){if(this.C)this.C.suspend();}
};
