// Cuts scanned pieces (.kit) down to three levels, keeping their outline, their seams and their shading. See scans.py.
//   echo '[["in.kit","out/name",[9000,2500,600]]]' | node slim.mjs FOLDER_WITH_MESHOPTIMIZER
import fs from 'fs';
import {pathToFileURL} from 'url';
const {MeshoptSimplifier:S}=await import(pathToFileURL(process.argv[2]+'/node_modules/meshoptimizer/index.js').href);await S.ready;
for(const [src,out,want] of JSON.parse(fs.readFileSync(0,'utf8'))){
  const b=fs.readFileSync(src),h=new Int32Array(b.buffer.slice(b.byteOffset,b.byteOffset+16)),n=h[1],m=h[2],V=new Float32Array(b.buffer.slice(b.byteOffset+16,b.byteOffset+16+n*48)),T=new Int32Array(b.buffer.slice(b.byteOffset+16+n*48,b.byteOffset+16+n*48+m*16));
  // same place, same normal, same picture place: one point
  const map=new Map(),to=new Uint32Array(n),keep=[];for(let i=0;i<n;i++){const k=[0,1,2,3,4,5,10,11].map(j=>Math.round(V[i*12+j]*(j<3?200:j<6?60:4096))).join();let q=map.get(k);if(q===undefined){map.set(k,q=keep.length);keep.push(i);}to[i]=q;}
  const P=new Float32Array(keep.length*3),A=new Float32Array(keep.length*5);let size=0;keep.forEach((i,q)=>{for(let k=0;k<3;k++){P[q*3+k]=V[i*12+k];A[q*5+k]=V[i*12+3+k];}A[q*5+3]=V[i*12+10];A[q*5+4]=V[i*12+11];});
  const slots=[...new Set(Array.from({length:m},(_,i)=>T[i*4+3]))].sort((a,b)=>a-b),I=slots.map(s=>{const o=[];for(let i=0;i<m;i++)if(T[i*4+3]===s){const [a,b,c]=[to[T[i*4]],to[T[i*4+1]],to[T[i*4+2]]];if(a!==b&&b!==c&&a!==c)o.push(a,b,c);}return new Uint32Array(o);});
  const all=I.reduce((s,x)=>s+x.length/3,0),log=[];
  want.forEach((goal,level)=>{
    const L=I.map(x=>{const share=Math.max(12,Math.round(goal*x.length/3/all))*3;if(x.length<=share)return x;
      let [r]=S.simplifyWithAttributes(x,P,3,A,5,[.6,.6,.6,.35,.35],null,share,[.006,.02,.06][level],[]);
      if(r.length>share*1.6)[r]=S.simplifyWithAttributes(x,P,3,A,5,[.25,.25,.25,.1,.1],null,share,[.012,.04,.12][level],['Prune']);
      if(level&&r.length>share*2.2)[r]=S.simplifySloppy(x,P,3,null,share,.2);
      return r;});
    const used=new Map(),pts=[],tri=[];L.forEach((x,k)=>{for(let i=0;i<x.length;i+=3){for(let j=0;j<3;j++){let q=used.get(x[i+j]);if(q===undefined){used.set(x[i+j],q=pts.length);pts.push(x[i+j]);}tri.push(q);}tri.push(slots[k]);}});
    const o=Buffer.alloc(16+pts.length*48+tri.length*4),H=new Int32Array([0x3154494B,pts.length,tri.length/4,h[3]]);Buffer.from(H.buffer).copy(o,0);const F=new Float32Array(pts.length*12);pts.forEach((q,i)=>F.set(V.subarray(keep[q]*12,keep[q]*12+12),i*12));Buffer.from(F.buffer).copy(o,16);Buffer.from(new Int32Array(tri).buffer).copy(o,16+pts.length*48);fs.writeFileSync(`${out}_${level}.kit`,o);log.push(tri.length/4);});
  console.log(out.split('/').pop().padEnd(16),m,'->',log.join(' '));
}
