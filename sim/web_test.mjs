// Copyright (c) 2026 Christopher Eslick. SPDX-License-Identifier: GPL-3.0-or-later
// Tests the phone page's map code and the browser build together. Add --live to fetch real streets for a public place (Trafalgar Square).
import fs from 'fs';import assert from 'assert';const h=fs.readFileSync('web/index.html','utf8');
const core=new Function(h.split('//<core>')[1].split('//</core>')[0]+';return{toM,prep,roadLines,nearest,query,clean}')();
const {instance:{exports:e}}=await WebAssembly.instantiate(fs.readFileSync('sim/out/dash.wasm'),{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})});e._initialize?.();e.init(240,135);
let t=1000;const run=n=>{let p;for(let i=0;i<n;i++)p=e.frame(t+=40);return p};const feed=s=>{const b=new TextEncoder().encode(s);for(let i=0;i<b.length;i+=180){const c=b.subarray(i,i+180);new Uint8Array(e.memory.buffer,e.input(),1024).set(c);e.feed(c.length)}};
const o=[51.508,-0.1281];let els=[{tags:{highway:'primary',name:'Caf\u00e9 Road',maxspeed:'30 mph'},geometry:[{lat:51.506,lon:-.1281},{lat:51.508,lon:-.1281},{lat:51.511,lon:-.1275}]},{tags:{highway:'steps'},geometry:[]}];
if(process.argv.includes('--live')){const r=await fetch('https://overpass-api.de/api/interpreter',{method:'POST',headers:{'User-Agent':'generic-map-client/1.0'},body:new URLSearchParams({data:core.query(...o,450)})});console.log('map service',r.status);if(r.ok)els=(await r.json()).elements}
const w=core.prep(els,o),L=core.roadLines(w,[0,0]);assert(L[0]=='R:c'&&L.at(-1)=='R:e');assert(L.every(l=>l.length<250),'line too long');const segs=L.slice(1,-1).reduce((n,l)=>n+(l.split(',').length-1)/2-1,0);assert(segs>0&&segs<=420);assert.equal(core.clean('Caf\u00e9|x'),'Cafe x');
const m=core.toM(o,51.509,-.1281);assert(Math.abs(m[1]-111.2)<.5&&Math.abs(m[0])<.01);const n=core.nearest(w,[0,0]);
run(150);assert.equal(e.view(),2);e.link(1);feed(L.join('\n')+`\nG:0,0,18,${process.argv.includes('--live')?200:0}\nS:${core.clean(n?.n||'')}\nT:14,20\n`);const p=run(200);fs.writeFileSync('sim/out/web.rgba',Buffer.from(e.memory.buffer,p,240*135*4));console.log(w.length,'ways',segs,'segments, street:',n?.n,'- web tests passed');
