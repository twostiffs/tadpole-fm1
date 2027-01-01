// SPDX-License-Identifier: GPL-3.0-only
// ---- a loop slot for other music programs: WAVs and a MIDI file, played by Tadpole itself (web_edit.c). A fresh one plays each file from PLAY on, so that CHANCE and WHEN fall the same
// way in all of them: the parts are the whole jam, taken apart. In each all starts at the very beginning, and a beat is as long as the tempo says
const RATE=44100,ENDS=[["ring","LET IT RING OUT"],["cut","CUT AT THE LAST BAR"]],TURNS=[1,2,4,8];
// the parts a slot has: a bit each, as web_edit.c ed_only counts them, and the MIDI file's channel
function partsOf(j){const p=[];if(j.long&&j.long.on)p.push(["LONG",1,2]);j.loops.forEach((l,q)=>{if(l.notes.length)p.push(["LOOP "+(q+1),2<<q,q])});if(j.beat)p.push(["DRUMS",8,9]);return p}
// once round, in sixteenths: the longest loop, or the beat's four bars
const roundOf=j=>Math.max(j.beat?64:1,...j.loops.filter(l=>l.notes.length).map(l=>l.len*PACE[l.pace]));
const KEYS=["C","C#","D","D#","E","F","F#","G","G#","A","A#","B"];
function keyOf(j){                         // the key, if all that has notes is held to the same one
  const s=[...j.loops.filter(l=>l.notes.length).map(l=>l.pre),...(j.long&&j.long.on?[j.long.pre]:[])];
  return s.length&&s.every(p=>p[49]&&p[46]&&p[46]===s[0][46]&&p[47]===s[0][47])?KEYS[s[0][47]]+" "+T.scaleNames[s[0][46]]:""}
const fileSafe=t=>t.replace(/[\\/:*?"<>|%]/g,"-").replace(/^[. ]+|[. ]+$/g,"");
function exportName(j,k,d=new Date()){const two=v=>String(v).padStart(2,"0");return [fileSafe(j.name.trim())||"JAM "+(k+1),`${d.getFullYear()}-${two(d.getMonth()+1)}-${two(d.getDate())}`,j.bpm+"BPM",keyOf(j)].filter(Boolean).join(" ")}

let stopped=false;const breathe=()=>new Promise(r=>{const c=new MessageChannel();c.port1.onmessage=()=>{c.port1.close();r()};c.port2.postMessage(0)});
// one file's sound: [left and right in 24 bits, in pieces], how many samples, and what was struck
async function take_(w,only,len,ring,pct,sound=true){
  const x=await another(),buf=b=>new Uint8Array(x.memory.buffer,x.ed_buf(),b.length).set(b),page=new Int32Array(x.memory.buffer,x.ed_page(),4),at=()=>new Int32Array(x.memory.buffer,page.byteOffset,4);
  x.web_master(4096);buf(w.data);if(!x.ed_jam(w.data.length))throw new Error("This loop can't be played.");
  if(w.long){buf(w.long);if(!x.ed_long(w.long.length))throw new Error("LONG can't be played.")}
  x.ed_only(only);for(let i=0;i<20;i++)x.web_render(512);
  const out=[],log=[];let read=at()[0],begun=-1,done=0,quiet=0,playing=true,last=performance.now();      // read: so many samples have been fetched, to the nearest block
  // (what is fetched lags what is made by less than a block: the first sample of all is found by its number)
  let taken=90*512+20*512;const most=len+(ring?12*RATE:0);
  x.ed_play(1);
  while(done<most){
    const a=at();if(a[1]>=0&&begun<0)begun=a[1];
    if(playing&&begun>=0&&a[0]-begun>=len-256){playing=false;x.ed_play(0)}
    const n=begun>=0&&len-(a[0]-begun)>1200?1024:64;x.web_render(n);
    const c=at()[3];if(c){const q=new DataView(x.memory.buffer,page.byteOffset+16,8*c);for(let i=0;i<c;i++)log.push({at:q.getInt32(8*i,true),who:q.getUint8(8*i+4),note:q.getUint8(8*i+5),hard:q.getUint8(8*i+6),on:q.getUint8(8*i+7)});at()[3]=0}
    const from=taken;taken+=n;if(begun<0&&at()[1]>=0)begun=at()[1];
    if(begun<0){if(taken>20*RATE)throw new Error("It does not begin.");continue}
    const skip=Math.max(0,begun-from);if(skip>=n)continue;
    const m=Math.min(n-skip,most-done);
    if(sound){const l=new Float32Array(x.memory.buffer,x.web_out_l(),n),r=new Float32Array(x.memory.buffer,x.web_out_r(),n),b=new Uint8Array(6*m);let top=0;
      for(let i=0;i<m;i++)for(let s=0;s<2;s++){const f=(s?r:l)[skip+i],v=Math.max(-8388608,Math.min(8388607,Math.round(f*8388608))),o=6*i+3*s;b[o]=v;b[o+1]=v>>8;b[o+2]=v>>16;top=Math.max(top,Math.abs(f))}
      out.push(b);quiet=top<2e-4?quiet+m:0}
    done+=m;
    if(!playing&&done>len&&quiet>RATE/4)break;
    if(performance.now()-last>40){pct(Math.min(1,done/len));await breathe();last=performance.now();if(stopped)throw Object.assign(new Error(),{code:"stop"})}
  }
  return{out,n:done,log,begun}}
function wav({out,n}){const h=new DataView(new ArrayBuffer(44)),t=(o,s)=>[...s].forEach((c,i)=>h.setUint8(o+i,c.charCodeAt(0))),b=6*n;
  t(0,"RIFF");h.setUint32(4,36+b,true);t(8,"WAVEfmt ");h.setUint32(16,16,true);h.setUint16(20,1,true);h.setUint16(22,2,true);h.setUint32(24,RATE,true);h.setUint32(28,6*RATE,true);h.setUint16(32,6,true);h.setUint16(34,24,true);t(36,"data");h.setUint32(40,b,true);
  return[new Uint8Array(h.buffer),...out]}
// the notes as they were played, the arpeggio's too: a track for each part. What was drawn or played on a step stands on it (the engine begins a note up to 6 ms after its step)
const TICKS=480,GM=[36,38,42,46,37,49];
function midi(j,ps,log,begun,len){
  const vlq=v=>{const b=[v&127];while(v>>=7)b.unshift(v&127|128);return b},text=(k,t)=>[0,255,k,...vlq(t.length),...[...t].map(c=>c.charCodeAt(0)&127)],sixteenth=15*RATE/j.bpm,perTick=4*sixteenth/TICKS;
  const tick=at=>{const t=Math.max(0,Math.min(len,at-begun)),g=Math.round(t/sixteenth*2)*sixteenth/2;return Math.round((t-g>-32&&t-g<300?g:t)/perTick)};
  const chunk=(k,b)=>[...[...k].map(c=>c.charCodeAt(0)),b.length>>>24,b.length>>>16&255,b.length>>>8&255,b.length&255,...b];
  const us=Math.round(60e6/j.bpm),end=[0,255,47,0],tracks=[[...text(3,j.name.trim()||"TADPOLE"),0,255,81,3,us>>16,us>>8&255,us&255,0,255,88,4,4,2,24,8,...end]];
  for(const [name,bit,ch] of ps){
    const ev=[],open=new Map(),who=Math.log2(bit);
    for(const e of log){if(e.who!==who||(e.on&&e.at-begun>=len-64))continue;
      const t=tick(e.at);
      if(who===3){ev.push([t,1,GM[e.note],e.hard],[t+TICKS/16,0,GM[e.note],0]);continue}
      if(e.on){if(open.has(e.note))ev.push([t,0,e.note,0]);open.set(e.note,ev.push([t,1,e.note,e.hard])-1)}
      else if(open.has(e.note)){const a=ev[open.get(e.note)][0];ev.push([Math.max(t,a+6),0,e.note,0]);open.delete(e.note)}}
    for(const n of open.keys())ev.push([Math.round(len/perTick),0,n,0]);
    ev.sort((a,b)=>a[0]-b[0]||a[1]-b[1]);let now=0;const b=text(3,name);for(const [t,on,n,v] of ev){b.push(...vlq(t-now),(on?144:128)|ch,n,v);now=t}
    tracks.push([...b,...end])}
  return[Uint8Array.from([...chunk("MThd",[0,1,0,tracks.length,TICKS>>8,TICKS&255]),...tracks.flatMap(t=>chunk("MTrk",t))])]}
// several files in one, as they are (ZIP, stored)
function crcOf(parts){let c=-1;for(const p of parts)for(let i=0;i<p.length;i++)c=crcT[(c^p[i])&255]^c>>>8;return(c^-1)>>>0}
const crcT=Int32Array.from({length:256},(_,n)=>{for(let k=0;k<8;k++)n=n&1?0xEDB88320^n>>>1:n>>>1;return n});
function zip(files){
  const out=[],dir=[];let at=0;const d=new Date(),day=(d.getFullYear()-1980)<<9|d.getMonth()+1<<5|d.getDate(),time=d.getHours()<<11|d.getMinutes()<<5|d.getSeconds()>>1;
  const head=(sig,f,more)=>{const central=sig===0x02014b50,b=new DataView(new ArrayBuffer(central?46:30));let o=0;const p4=v=>{b.setUint32(o,v,true);o+=4},p2=v=>{b.setUint16(o,v,true);o+=2};
    p4(sig);if(central)p2(20);p2(20);p2(0x800);p2(0);p2(time);p2(day);p4(f.crc);p4(f.size);p4(f.size);p2(f.nm.length);p2(0);if(central){p2(0);p2(0);p2(0);p4(0);p4(more)}return new Uint8Array(b.buffer)};
  for(const f of files){f.nm=new TextEncoder().encode(f.name);f.size=f.parts.reduce((n,p)=>n+p.length,0);f.crc=crcOf(f.parts);const h=head(0x04034b50,f);out.push(h,f.nm,...f.parts);dir.push(head(0x02014b50,f,at),f.nm);at+=h.length+f.nm.length+f.size}
  const size=dir.reduce((n,p)=>n+p.length,0),e=new DataView(new ArrayBuffer(22));e.setUint32(0,0x06054b50,true);e.setUint16(8,files.length,true);e.setUint16(10,files.length,true);e.setUint32(12,size,true);e.setUint32(16,at,true);
  return[...out,...dir,new Uint8Array(e.buffer)]}
function keepFile(parts,name){const a=document.createElement("a"),url=URL.createObjectURL(new Blob(parts,{type:"application/octet-stream"}));a.href=url;a.download=name;document.body.append(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(url),60000);toast(name+" is in your downloads.")}

let xr=0,xe=0;                            // how many times round; how it ends
function exporting(){
  const j=J(),ps=partsOf(j),d=$("exp");if(!ps.length){toast("There is nothing to play in this loop yet.",1);return}
  const fill=()=>{const long=j.long&&j.long.on,secs=(long?j.long.len:roundOf(j)*TURNS[xr])*15/j.bpm;
    $("xO").innerHTML=(long?"":pick("xR","Length",TURNS.map((n,i)=>[i,n+(n>1?" TIMES":" TIME")+" ROUND, "+mmss(roundOf(j)*n*15/j.bpm)]),xr))+pick("xE","The end",ENDS.map((e,i)=>[i,e[1]]),xe);
    $("xL").textContent=(long?"As long as LONG: "+mmss(secs)+". The loops go round under it. ":"")+"Parts: "+ps.map(p=>p[0]).join(", ")+"."+(j.long&&!long?" LONG is off, so it is left out.":"");
    if($("xR"))$("xR").onchange=e=>{xr=+e.target.value;fill()};$("xE").onchange=e=>{xe=+e.target.value};
    $("xGo").disabled=!["xM","xS","xD","xN"].some(i=>$(i).checked)};
  for(const i of["xM","xS","xD","xN"])$(i).onchange=fill;
  fill();$("xNo").onclick=()=>d.close();$("xGo").onclick=()=>{d.close();exportNow(j,ps)};d.showModal()}
async function exportNow(j,ps){
  if(playing)await toggle();
  const want=i=>$(i).checked,base=exportName(j,S.j),long=j.long&&j.long.on,six=long?j.long.len:roundOf(j)*TURNS[xr],len=Math.round(six*15*RATE/j.bpm),ring=ENDS[xe][0]==="ring",w=TP.jamWrite(j);
  if(!long)w.long=null;
  const jobs=[];if(want("xM")||want("xN"))jobs.push([base+".wav",w,0,want("xM")]);
  if(want("xS"))for(const p of ps)jobs.push([`${base} ${p[0]}.wav`,w,p[1],true]);
  if(want("xD"))for(const p of ps)jobs.push([`${base} ${p[0]} DRY.wav`,TP.dry(w),p[1],true]);
  const files=[];stopped=false;$("wX").hidden=false;$("wX").onclick=()=>{stopped=true};
  try{
    for(const [k,[name,what,only,sound]] of jobs.entries()){
      const say=p=>work("EXPORTING",name.slice(base.length).replace(".wav","").trim()||"ALL OF IT",100*(k+p)/jobs.length);say(0);
      const r=await take_(what,only,len,ring,say,sound);
      if(sound)files.push({name,parts:wav(r)});
      if(!only&&want("xN"))files.push({name:base+".mid",parts:midi(j,ps,r.log,r.begun,len)})}
    work();if(files.length>1)keepFile(zip(files),base+".zip");else keepFile(files[0].parts,files[0].name);
  }catch(e){work();if(e.code==="stop")toast("Stopped. Nothing was exported.");else toast(e.message||"It could not be exported.",1)}
  finally{$("wX").hidden=true}}
