// The game mixes its own sound (Source/Dustwake/WrenTrack.cpp). This file brings it the recordings and plays what it makes.
'use strict';
const Sound={
  // The bank comes as MP3 in pieces. They are decoded one after the other and written straight into the memory of the game, before it starts.
  // A phone gets one channel at half the rate: a quarter of the memory, and its speaker does not notice.
  async load(M,note){
    const J=await(await fetch('data/sounds.json')).json(),Rate=TOUCH?24000:48000,Ways=TOUCH?1:2,F=Rate/J.rate,lens=J.takes.map(n=>Math.floor(n*F)),at=[];let size=12;for(const n of lens){at.push(size);size+=4+n*2*Ways;}
    const raw=J.parts.map(p=>fetch('data/'+p.file).then(r=>r.arrayBuffer()).then(a=>{note(a.byteLength);return a;}).catch(()=>null));let P=0,Good=0;
    for(let i=0;i<J.parts.length;i++){
      const part=J.parts[i],a=await raw[i];raw[i]=null;if(!a)continue;let d;try{d=await new OfflineAudioContext(2,1,Rate).decodeAudioData(a);}catch(e){console.log('sound '+part.file+': '+e);continue;}
      const L=d.getChannelData(0),R=d.numberOfChannels>1?d.getChannelData(1):L;let top=0,click=-1;const to=Math.floor((J.lead+5000)*F);for(let k=0;k<to;k++)top=Math.max(top,Math.abs(L[k]));for(let k=0;k<to;k++)if(Math.abs(L[k])>top*.6){click=k;break;}   // every decoder adds its own silence in front: the click tells how much
      if(click<0||top<.1)continue;
      if(!P){P=M._dw_bank(size);const w=new DataView(M.HEAPU8.buffer,P,size);w.setUint32(0,Ways===1?0x31594D46:0x31594446,true);w.setUint32(4,Rate,true);w.setUint32(8,lens.length,true);for(let t=0;t<lens.length;t++)w.setUint32(at[t],lens[t],true);}
      const H=new Int16Array(M.HEAPU8.buffer);let p=click+(J.lead-J.click)*F;const cut=x=>x>32767?32767:x<-32768?-32768:x;
      for(let t=part.first;t<part.first+part.count;t++){const n=lens[t],q=Math.round(p);let s=(P+at[t]+4)>>1;if(Ways===1)for(let k=0;k<n;k++)H[s++]=cut(((L[q+k]||0)+(R[q+k]||0))*16383);else for(let k=0;k<n;k++){H[s++]=cut((L[q+k]||0)*32767);H[s++]=cut((R[q+k]||0)*32767);}p+=(J.takes[t]+J.gap)*F;Good++;}
    }
    if(P)M._dw_bank_done();this.takes=Good;},
  start(){if(this.C){this.C.resume();return;}const A=window.AudioContext||window.webkitAudioContext;if(!A)return;this.C=new A({latencyHint:'interactive',sampleRate:48000});this.out=this.C.createGain();this.out.connect(this.C.destination);this.t=0;},
  // Called every frame: keeps a little sound ahead of the clock.
  // The slower the picture, the further ahead the sound is made: a late frame must not tear it. "torn" counts the times it did.
  slow:.017,torn:0,loud:0,
  pump(M){const C=this.C;if(!C||C.state!=='running')return;const N=512,now=C.currentTime,gap=Math.min(.5,now-(this.was??now));this.was=now;this.slow=Math.max(gap,this.slow*.99);const ahead=Math.min(.42,(TOUCH?.05:.03)+this.slow*1.8);if(this.t<now){if(this.t>.2)this.torn++;this.t=now+.02;}let k=0;
    while(this.t<now+ahead&&k++<44){M._dw_sound(N);const p=M._dw_floats(6)>>2,F=M.HEAPF32,b=C.createBuffer(2,N,48000),l=b.getChannelData(0),r=b.getChannelData(1);let e=0;for(let i=0;i<N;i++){const x=F[p+i*2],y=F[p+i*2+1];l[i]=x;r[i]=y;e+=x*x+y*y;}this.loud=Math.max(this.loud*.995,Math.sqrt(e/N/2));const s=C.createBufferSource();s.buffer=b;s.connect(this.out);s.start(this.t);this.t+=N/48000;}},
  rest(){if(this.C)this.C.suspend();}
};
