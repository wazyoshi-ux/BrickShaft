const fs=require('fs'), path=require('path'), zlib=require('zlib');
const root=path.resolve(__dirname,'..');
const sounds=path.join(root,'assets','sounds'), cover=path.join(root,'assets','cover');
fs.mkdirSync(sounds,{recursive:true}); fs.mkdirSync(cover,{recursive:true});
const rate=22050;
function wav(name,samples) {
  const b=Buffer.alloc(44+samples.length*2);
  b.write('RIFF'); b.writeUInt32LE(b.length-8,4); b.write('WAVEfmt ',8);
  b.writeUInt32LE(16,16); b.writeUInt16LE(1,20); b.writeUInt16LE(1,22);
  b.writeUInt32LE(rate,24); b.writeUInt32LE(rate*2,28); b.writeUInt16LE(2,32);
  b.writeUInt16LE(16,34); b.write('data',36); b.writeUInt32LE(samples.length*2,40);
  samples.forEach((v,i)=>b.writeInt16LE(Math.round(Math.max(-1,Math.min(1,v))*30000),44+i*2));
  fs.writeFileSync(path.join(sounds,name+'.wav'),b);
}
function note(out,start,d,n,amp,wave='tri') {
  const at=Math.floor(start*rate), f=440*2**((n-69)/12);
  for(let i=0;i<d*rate && at+i<out.length;i++) {
    const t=i/rate, p=(t*f)%1;
    const v=wave==='square'?(p<.25?.8:-.35):1-4*Math.abs(p-.5);
    const env=Math.max(0,Math.min(1,t/.008,(d-t)/.035))*Math.exp(-t*2.5);
    out[at+i]+=amp*env*v;
  }
}
function effect(name,seq) {
  const out=new Float64Array(Math.ceil((seq.reduce((a,v)=>a+v[1],0)+.06)*rate));
  let t=0; for(const [n,d] of seq) { note(out,t,d,n,.48); t+=d; } wav(name,out);
}
effect('select',[[76,.07]]);
effect('land',[[57,.065],[64,.07]]);
effect('hurt',[[62,.09],[55,.14]]);
effect('spring',[[62,.05],[69,.05],[76,.05],[81,.12]]);
effect('break',[[52,.05],[48,.07],[45,.1]]);
effect('crash',[[55,.13],[51,.13],[46,.26]]);
effect('start',[[62,.08],[69,.08],[74,.16]]);
const beat=60/120, music=new Float64Array(Math.round(32*beat*rate));
const chords=[[50,57,62,65],[46,53,58,62],[48,55,60,64],[45,52,57,61],
 [50,57,62,65],[43,50,55,58],[46,53,58,62],[45,52,57,61]];
const melody=[[74,0,77,76,74,0,69,72],[70,0,74,72,70,0,65,69],
 [72,0,76,74,72,0,67,71],[69,0,73,76,73,0,69,0],
 [74,77,81,79,77,74,69,72],[67,70,74,72,70,67,62,65],
 [70,74,77,76,74,70,65,69],[69,73,76,73,69,67,64,61]];
for(let bar=0;bar<8;bar++) {
  const t=bar*4*beat,c=chords[bar];
  for(let k=0;k<4;k++) {
    note(music,t+k*beat,beat*.83,c[k%2?1:0]-12,.14);
    note(music,t+(k+.5)*beat,beat*.4,c[2+k%2],.06,'square');
  }
  for(let k=0;k<8;k++) if(melody[bar][k])
    note(music,t+k*beat/2,beat*.45,melody[bar][k],.13);
}
wav('music',music);
// Pixel illustration, rendered at 256 then enlarged with nearest-neighbor sampling.
const N=256, pix=new Uint8Array(N*N*3);
function dot(x,y,c) { if(x>=0&&y>=0&&x<N&&y<N) { const i=(y*N+x)*3; pix.set(c,i); } }
function rect(x,y,w,h,c) { for(let j=y;j<y+h;j++) for(let i=x;i<x+w;i++) dot(i,j,c); }
function poly(points,c) {
  for(let y=0;y<N;y++) for(let x=0;x<N;x++) {
    let inside=false;
    for(let i=0,j=points.length-1;i<points.length;j=i++) {
      const [a,b]=points[i],[d,e]=points[j];
      if((b>y)!=(e>y) && x<(d-a)*(y-b)/(e-b)+a) inside=!inside;
    }
    if(inside) dot(x,y,c);
  }
}
for(let y=0;y<N;y++) for(let x=0;x<N;x++) {
  const k=((x>>4)*17+(y>>4)*31)%7;
  dot(x,y,[17+Math.floor(y/32)+k,22+k,44+k*2]);
}
for(let y=0;y<256;y+=18) for(let x=0;x<256;x+=25) {
  rect(x+2,y+2,19,1,[43,42,73]); rect(x+2,y+3,1,11,[38,38,68]);
}
poly([[0,0],[47,0],[32,35],[43,63],[25,93],[36,130],[17,165],[24,210],[0,245]],[48,39,75]);
poly([[256,0],[220,0],[229,36],[215,68],[233,104],[216,143],[232,173],[218,215],[256,256]],[48,39,75]);
function gem(x,y,s,teal) {
  const c=teal?[[35,107,135],[57,186,185],[144,245,214]]:[[93,61,153],[142,93,213],[200,160,245]];
  poly([[x,y],[x+s/3|0,y+s/3|0],[x+(s*.24|0),y+(s*.8|0)],[x,y+s],[x-(s*.3|0),y+(s*.5|0)]],c[0]);
  poly([[x,y],[x,y+s],[x-(s*.3|0),y+(s*.5|0)]],c[1]);
  poly([[x,y],[x-(s*.15|0),y+(s*.48|0)],[x,y+(s*.34|0)]],c[2]);
}
gem(18,57,43,true); gem(29,76,25,false); gem(238,42,49,false);
gem(225,73,29,true); gem(20,159,36,false); gem(238,143,41,true);
for(const [x,y] of [[53,50],[197,62],[73,91],[185,107],[49,139],[206,157]]) {
  rect(x-2,y,5,1,[155,226,218]); rect(x,y-2,1,5,[155,226,218]);
}
function ledge(x,y,w,c) {
  rect(x-2,y+2,w+4,10,[13,19,37]); rect(x,y,w,8,c);
  rect(x+2,y+1,w-4,2,[133,225,202]); rect(x+2,y+6,w-4,2,[42,91,106]);
  for(let i=8;i<w-3;i+=12) rect(x+i,y+4,2,2,[29,72,86]);
}
ledge(27,142,75,[58,150,151]); ledge(139,166,85,[58,150,151]);
ledge(47,190,90,[58,150,151]); ledge(160,216,71,[58,150,151]);
const miner=['....HHHHH...','..HHLLLLHH..','.HLLHHHHHHH.','HHHHHHHHHHHH',
 '..HSSSFFH...','..HSEEFFH...','...SFFFFH...','...RRRRR....',
 '..RCCCRR....','.RRCCCRCC...','..RCCCRCC...','...CCCCT....','...DDDD.....','..DDD.DDD...'];
const pal={H:[190,112,54],L:[255,218,113],S:[58,39,58],F:[242,170,113],E:[40,35,55],
 R:[235,83,110],C:[76,202,190],T:[115,240,212],D:[104,70,88]};
for(let y=0;y<14;y++) for(let x=0;x<12;x++) if(pal[miner[y][x]])
  rect(106+x*3,99+y*3,3,3,pal[miner[y][x]]);
// Title plate.
rect(12,9,232,46,[79,65,114]); rect(14,11,228,42,[22,24,48]);
rect(18,13,220,1,[91,77,135]);
const header=fs.readFileSync(path.join(root,'src','font.h'),'utf8');
const glyph=[...header.matchAll(/\{([\d,]+)\}/g)].map(m=>m[1].split(',').map(Number)).filter(a=>a.length===7);
function title(s,y,c) {
  const scale=2, x0=Math.floor((N-(s.length*6-1)*scale)/2);
  for(let k=0;k<s.length;k++) {
    const n=s.charCodeAt(k)-65+10;
    for(let j=0;j<7;j++) for(let i=0;i<5;i++)
      if(glyph[n][j]&(1<<(4-i))) rect(x0+k*12+i*2,y+j*2,2,2,c);
  }
}
title('CRYSTAL',17,[155,242,218]); title('DESCENT',34,[255,213,130]);
function crc(b) { let c=0xffffffff; for(const v of b) { c^=v; for(let k=0;k<8;k++) c=(c>>>1)^((c&1)?0xedb88320:0); } return (c^0xffffffff)>>>0; }
function chunk(t,b) { const tag=Buffer.from(t), o=Buffer.alloc(b.length+12); o.writeUInt32BE(b.length); tag.copy(o,4); b.copy(o,8); o.writeUInt32BE(crc(Buffer.concat([tag,b])),8+b.length); return o; }
const size=512, raw=Buffer.alloc(size*(1+size*3));
for(let y=0;y<size;y++) for(let x=0;x<size;x++) {
  const src=((y>>1)*N+(x>>1))*3, dst=y*(1+size*3)+1+x*3;
  raw.set(pix.subarray(src,src+3),dst);
}
const ih=Buffer.alloc(13); ih.writeUInt32BE(size); ih.writeUInt32BE(size,4); ih[8]=8; ih[9]=2;
fs.writeFileSync(path.join(cover,'Crystal Descent.png'),Buffer.concat([
 Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',ih),chunk('IDAT',zlib.deflateSync(raw)),chunk('IEND',Buffer.alloc(0))]));
console.log('Generated eight WAV files and cover PNG.');

