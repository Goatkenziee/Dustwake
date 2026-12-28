// The mixer of the game, a small program of its own (mixer.wasm). In the thread of the loudspeakers it is a processor, without one the page calls it itself.
'use strict';
class Mixer{
  static needs(module){const im={};for(const q of WebAssembly.Module.imports(module)){im[q.module]=im[q.module]||{};if(q.kind==='function')im[q.module][q.name]=()=>0;}return im;}
  constructor(instance){this.w=instance.exports;if(this.w._initialize)this.w._initialize();}
  bank(b){const p=this.w.mix_bank(b.byteLength);new Uint8Array(this.w.memory.buffer,p,b.byteLength).set(new Uint8Array(b));return this.w.mix_open();}
  take(b,n,all,talk){if(n){const p=this.w.mix_asks(n);new Uint8Array(this.w.memory.buffer,p,b.byteLength).set(b instanceof Uint8Array?b:new Uint8Array(b));}this.w.mix_take(n,all,talk);}
  render(n){const p=this.w.mix_render(n);if(!this.F||this.F.buffer!==this.w.memory.buffer)this.F=new Float32Array(this.w.memory.buffer);return p>>2;}
}
if(typeof registerProcessor==='function')registerProcessor('dustwake',class extends AudioWorkletProcessor{
  constructor(o){super();const m=o.processorOptions.module;this.m=new Mixer(new WebAssembly.Instance(m,Mixer.needs(m)));this.n=0;this.on=false;
    this.port.onmessage=e=>{const d=e.data;if(d.bank){this.on=this.m.bank(d.bank)>0;this.port.postMessage({ready:this.on});}else this.m.take(d.a,d.n,d.all,d.talk);};}
  process(_,outs){const o=outs[0],L=o[0],R=o[1]||L;if(!L||!this.on)return true;const N=L.length,p=this.m.render(N),F=this.m.F;for(let i=0;i<N;i++){L[i]=F[p+i*2];R[i]=F[p+i*2+1];}if((this.n+=N)>1500){this.n=0;this.port.postMessage({peak:this.m.w.mix_peak()});}return true;}
});
