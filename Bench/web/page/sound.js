// The game mixes its own sound (Source/Dustwake/WrenTrack.cpp). This file brings it the recordings and plays what it makes.
'use strict';
const Sound={
  // The banks come as MP3. They are decoded and written back in the form the game reads, before it starts.
  async load(M,note){const list=await(await fetch('data/sounds.json')).json(),C=new OfflineAudioContext(2,1,48000);const raw=list.map(b=>fetch('data/'+b.name+'.mp3').then(r=>r.arrayBuffer()).then(a=>{note(a.byteLength);return a;}).catch(()=>null));
    for(let i=0;i<list.length;i++){const b=list[i],a=await raw[i];if(!a)continue;let d;try{d=await C.decodeAudioData(a);}catch(e){console.log('sound '+b.name+': '+e);continue;}
      const L=d.getChannelData(0),R=d.numberOfChannels>1?d.getChannelData(1):L;let at=-1;for(let k=1000;k<b.lead+5000;k++)if(Math.abs(L[k])>.25){at=k;break;}if(at<0)continue;   // every decoder adds its own silence in front: the click tells how much
      let n=b.head.length*4,p=at-b.click+b.lead;for(const t of b.takes)n+=4+t*4;const o=new Uint8Array(n),w=new Int32Array(o.buffer),h=new Int16Array(o.buffer);let q=0;for(const v of b.head)w[q++]=v;
      for(const t of b.takes){w[q++]=t;let s=q*2;for(let k=0;k<t;k++){const x=(L[p+k]||0)*32767,y=(R[p+k]||0)*32767;h[s++]=x>32767?32767:x<-32768?-32768:x;h[s++]=y>32767?32767:y<-32768?-32768:y;}q+=t;p+=t+b.gap;}
      put(M.FS,b.file,o);}
    this.files=list.map(b=>b.file);},
  start(){if(this.C){this.C.resume();return;}const A=window.AudioContext||window.webkitAudioContext;if(!A)return;this.C=new A({latencyHint:'interactive',sampleRate:48000});this.out=this.C.createGain();this.out.connect(this.C.destination);this.t=0;},
  // Called every frame: keeps a little sound ahead of the clock.
  // The slower the picture, the further ahead the sound is made: a late frame must not tear it. "torn" counts the times it did.
  slow:.017,torn:0,loud:0,
  pump(M){const C=this.C;if(!C||C.state!=='running')return;const N=512,now=C.currentTime,gap=Math.min(.5,now-(this.was??now));this.was=now;this.slow=Math.max(gap,this.slow*.99);const ahead=Math.min(.42,(TOUCH?.05:.03)+this.slow*1.8);if(this.t<now){if(this.t>.2)this.torn++;this.t=now+.02;}let k=0;
    while(this.t<now+ahead&&k++<44){M._dw_sound(N);const p=M._dw_floats(6)>>2,F=M.HEAPF32,b=C.createBuffer(2,N,48000),l=b.getChannelData(0),r=b.getChannelData(1);let e=0;for(let i=0;i<N;i++){const x=F[p+i*2],y=F[p+i*2+1];l[i]=x;r[i]=y;e+=x*x+y*y;}this.loud=Math.max(this.loud*.995,Math.sqrt(e/N/2));const s=C.createBufferSource();s.buffer=b;s.connect(this.out);s.start(this.t);this.t+=N/48000;}},
  rest(){if(this.C)this.C.suspend();}
};
