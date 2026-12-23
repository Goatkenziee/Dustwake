// Measures the walk map once, in the page itself and with the page's own walls, and stores it beside the other data.
// node Bench/web/walk.js   (web.sh calls it)
const {chromium}=require('playwright'),http=require('http'),fs=require('fs'),path=require('path'),zlib=require('zlib');const root=path.resolve(__dirname,'../../Saved/Web/page'),out=path.join(root,'data/walk.txt');
const T={html:'text/html',js:'text/javascript',css:'text/css',wasm:'application/wasm',webp:'image/webp',json:'application/json'};if(fs.existsSync(out))fs.unlinkSync(out);
const srv=http.createServer((q,r)=>fs.readFile(path.join(root,q.url.split('?')[0].replace(/\/$/,'/index.html')),(e,b)=>{r.writeHead(e?404:200,{'content-type':T[q.url.split('?')[0].split('.').pop()]||'application/octet-stream'});r.end(b);}));
srv.listen(0,async()=>{const b=await chromium.launch({args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']}),p=await b.newPage({viewport:{width:320,height:180}});await p.goto(`http://127.0.0.1:${srv.address().port}/index.html?bare=1&sound=0&tex=64&aa=1&mirror=0`);
  const r=await p.evaluate(async()=>{await boot(()=>{});const n=App.M._dw_walk_save(),f=App.M.FS.readFile('Saved/walk.bin');let s='';for(let i=0;i<f.length;i+=32768)s+=String.fromCharCode.apply(null,f.subarray(i,i+32768));return [n,btoa(s)];});
  const z=zlib.gzipSync(Buffer.from(r[1],'base64'),{level:9});fs.writeFileSync(out,z.toString('base64'));console.log(r[0],'places,',z.length>>10,'kB');await b.close();srv.close();});
