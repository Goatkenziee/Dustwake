// The Wire Choir. An original 80 bpm score and synthesised Foley bank.
// node Art/score.cjs writes mono effects and phase-aligned stereo score stems.
const fs=require('fs'),path=require('path')
const hz=48000,tau=2*Math.PI
const out=path.join(__dirname,'Sound')
fs.mkdirSync(out,{recursive:true})
let seed=18313
function noise(){seed=(Math.imul(1664525,seed)+1013904223)>>>0;return seed/2147483648-1}
const note=n=>440*2**((n-69)/12)
const sine=Math.sin
class Sound{
 constructor(seconds,channels=1,loop=false){
  this.n=Math.round(hz*seconds);this.loop=loop
  this.a=Array.from({length:channels},()=>new Float32Array(this.n))
 }
 add(at,length,gain,pan,voice){
  const n=Math.floor(length*hz),off=Math.floor(at*hz),lr=this.a.length===2
  const l=gain*(lr?Math.sqrt((1-pan)*.5):1),r=gain*Math.sqrt((1+pan)*.5)
  for(let i=0;i<n;i++){
   let p=i+off;if(p>=this.n&&!this.loop)break
   if(p>=this.n)p%=this.n
   const v=voice(i/hz,i/n)*Math.min(1,(n-i)/150,i/12)
   this.a[0][p]+=v*l;if(lr)this.a[1][p]+=v*r
  }
 }
 bell(at,f,d,g,pan=0,attack=.002,edge=1){
  let phase=0
  this.add(at,d,g,pan,(t,x)=>{
   phase+=f*tau/hz*(1+.0018*sine(t*23)+.007*Math.exp(-30*t))
   return (1-Math.exp(-t/attack))*Math.exp(-4.7*x)*(sine(phase+.56*sine(phase*2.01)*Math.exp(-6*x))+edge*(.35*sine(phase*2.71)+.18*sine(phase*5.18))*Math.exp(-8*x))
  })
 }
 grit(at,d,g,brightness=.12,pan=0){
  let a=0,b=0
  this.add(at,d,g,pan,(t,x)=>{
   a+=(noise()-a)*brightness;b+=(a-b)*.024
   return (a-b)*Math.exp(-6*x)
  })
 }
 sweep(at,f,end,d,g,pan=0,decay=7){
  let phase=0
  this.add(at,d,g,pan,(t,x)=>{
   phase+=tau/hz*(end+(f-end)*Math.exp(-decay*x))
   return Math.tanh(1.9*sine(phase))*Math.exp(-6*x)
  })
 }
 space(amount=.34){
  for(let c=0;c<this.a.length;c++){
   const buf=this.a[c],dry=buf.slice()
   for(const delay of [.041,.067,.103,.149,.211,.306]){
    const m=Math.floor((delay+noise()*.009)*hz)
    let lp=0
    for(let j=0;j<buf.length;j++){
     const a=j-m
     lp+=.38*((a<0?this.loop?dry[buf.length+a]:0:dry[a])-lp)
     buf[j]+=amount*lp*(1.06-delay*2.6)
    }
   }
  }
 }
 save(name,peak=.89){
  let mx=0
  for(const a of this.a)for(let j=0;j<this.n;j++){a[j]=Math.tanh(a[j]);mx=Math.max(mx,Math.abs(a[j]))}
  const channels=this.a.length,bytes=this.n*2*channels,b=Buffer.alloc(44+bytes)
  b.write('RIFF');b.writeUInt32LE(bytes+36,4);b.write('WAVEfmt ',8);b.writeUInt32LE(16,16)
  b.writeUInt16LE(1,20);b.writeUInt16LE(channels,22);b.writeUInt32LE(hz,24);b.writeUInt32LE(hz*2*channels,28)
  b.writeUInt16LE(2*channels,32);b.writeUInt16LE(16,34);b.write('data',36);b.writeUInt32LE(bytes,40)
  let i=44
  for(let j=0;j<this.n;j++)for(const a of this.a){a[j]*=peak/mx;b.writeInt16LE(Math.round(a[j]*32766),i);i+=2}
  fs.writeFileSync(path.join(out,name+'.wav'),b)
 }
}
const beat=.75, duration=64*beat,bed=new Sound(duration,2,true),pressure=new Sound(duration,2,true)
const chords=[[38,45,53,64],[34,41,50,57],[31,38,46,53],[33,40,49,58],[38,45,52,65],[39,46,50,57],[34,41,53,57],[33,40,50,52]]
for(let k=0;k<8;k++){
 const start=k*8*beat,seq=chords[k]
 for(const [j,n] of seq.entries())for(const side of [-1,1]){
  const f=note(n)*(1+side*(.0018+j*.00062)),phase=noise()*tau
  bed.add(start+.17*j,7.9,[.21,.143,.106,.072][j],.82*side,(t,x)=>{
   const p=f*tau*t+phase+.31*sine(t*3.1+phase)
   return (sine(p)+.33*sine(2*p)+.14*sine(p*3.01)+.054*sine(p*6.02))*sine(Math.PI*x)**1.52*(.79+.15*sine(t*5.8+phase))
  })
 }
 // Distant station chimes answer the opening interval, with a pitch-worn octave.
 const line=[[74,69,75,77],[72,69,65],[67,62,70,69],[64,61,58],[74,81,75,77],[79,75,74],[69,65,62,64],[61,64,69]][k]
 for(let j=0;j<line.length;j++){
  let at=start+[0,1.5,3.75,5][j]*beat+.23
  for(let e=0;e<4;e++)bed.bell(at+e*.566,note(line[j])*(e%2?.996:1),3.4,.208*(.34**e),e%2?.59:-.46,.035,.45)
 }
 for(let step=0;step<16;step++){
  const t=start+step*.375
  const n=seq[0]+[0,0,12,7,0,0,12,-5][step%8]
  pressure.sweep(t,note(n)*1.24,note(n),.49,step%4?.112:.26)
  if([0,3,6,8,11,14].includes(step)){
   pressure.sweep(t,164,38,.67,.74);pressure.grit(t,.116,.56,.59)
   if(step%4===0)bed.sweep(t,78,31,1.5,.127)
  }
  if(step===4||step===12){
   pressure.grit(t,.49,1.9,.17,-.28);pressure.bell(t,173,.53,.32,.3)
   pressure.grit(t+.037,.58,.55,.39,.62)
  }
  if(step%2)pressure.grit(t+.02,.17,.18,.72,noise()*.78)
  if((step+3*k)%7===0)pressure.bell(t+.19,note(n+29),.69,.127,noise()*.7,.002,1.5)
 }
}
bed.space(.25);pressure.space(.098)
bed.save('LowOrbit',.71);pressure.save('WireChoir',.78)
const master=new Sound(duration,2)
for(let c=0;c<2;c++)for(let i=0;i<master.n;i++){
 const t=i/hz
 master.a[c][i]=(.82*bed.a[c][i]+.85*pressure.a[c][i]*Math.min(1,Math.max(0,(t-9)/6),Math.max(0,(44-t)/5)))*Math.min(1,t/.12,(duration-t)/2)
}
master.save('LastTransmission',.92)
for(const [id,name] of ['Cinder','Knell','Vespers'].entries()){
 for(let i=0;i<3;i++){
  const v=1+noise()*.044,s=new Sound(1.67)
  // Each fictional relic has its own resonant material and tail.
  if(id===0){
   s.grit(0,.16,3.9,.94);s.sweep(0,355*v,48,.35,.94);s.grit(.012,.38,1.65,.29)
   s.bell(.014,835*v,.23,.36);s.bell(.052,1965*v,.143,.16);s.sweep(.056,402,82,.159,.4)
  }else if(id===1){
   for(let j=0;j<3;j++){s.grit(.018*j,.74,3.8,.73-j*.23);s.sweep(.012*j,(158+32*j)*v,32+j*4,.76,1.01)}
   s.bell(.093,123*v,1.32,.43);s.grit(.362,.21,1.23,.49);s.bell(.437,220,.4,.215)
  }else{
   s.sweep(0,241,46,.51,.94);s.grit(0,.26,3.62,.69)
   for(const f of [1360,1374,694])s.sweep(.006,f*v,156,.92,.285,3)
   s.bell(.076,466*v,1.46,.31);s.bell(.17,622*v,1.3,.17)
  }
  s.grit(.094,.88,1.1,.086);s.space(.205);s.save(name+i)
 }
}
for(const [name,f] of Object.entries({Ping:660,Find:810,Alert:328,Arc:183,Hurt:96,Down:58,Charge:227,Seal:460,Step:88,Siren:114,Win:294,Lost:98,Patch:384})){
 const s=new Sound(2.7)
 if(['Down','Hurt','Step'].includes(name)){
  s.grit(0,name==='Down'?1.7:.28,2.4,.18);s.sweep(0,f*2.4,35,name==='Down'?1.55:.33,.5)
  if(name==='Down')for(let i=0;i<8;i++)s.bell(.12+.028*i,239+noise()*150,1.15,.163)
 }else if(name==='Arc'||name==='Alert'||name==='Siren'){
  s.sweep(0,f*(name==='Arc'?5:1),name==='Arc'?66:f*2,1.6,.79,0,2)
  s.bell(.043,f*1.505,1.7,.28);s.grit(0,.76,.87,.25)
 }else if(name==='Seal'||name==='Patch'){
  s.grit(0,.45,1.32,.44);s.grit(.69,.26,1.7,.33);s.bell(.726,f,.41,.27)
 }else{
  const notes=name==='Lost'?[1,.94,.75,.5]:name==='Win'?[1,1.5,2,2.37]:[1,1.5,2]
  notes.forEach((q,i)=>s.bell(i*(name==='Find'?.086:.202),f*q,1.32,.31,0,.007,.39))
  s.sweep(0,f*.46,58,1.3,.25)
 }
 s.space(.23);s.save(name,.8)
}
const reel=new Sound(13,2)
function insert(name,t,level,pan){
 const b=fs.readFileSync(path.join(out,name+'.wav'))
 reel.add(t,(b.length-44)/(hz*2),level,pan,sec=>b.readInt16LE(44+Math.round(sec*hz)*2)/32768)
}
for(let i=0;i<3;i++){
 const name=['Cinder','Knell','Vespers'][i]
 insert(name+'0',.3+4*i,.91,0);insert(name+'1',1.85+4*i,.82,-.32);insert(name+'2',1.85+4*i+[.14,.72,.56][i],.85,.36)
}
reel.save('RelicVoices',.92)
