const assert=require('assert'),fs=require('fs'),path=require('path'),zlib=require('zlib');
const root=path.resolve(__dirname,'..');
for(const name of ['select','land','hurt','spring','break','crash','start','music']) {
  const b=fs.readFileSync(path.join(root,'assets/sounds',name+'.wav'));
  assert.equal(b.toString('ascii',0,4),'RIFF');
  assert.equal(b.toString('ascii',8,16),'WAVEfmt ');
  assert.equal(b.readUInt16LE(20),1); assert.equal(b.readUInt16LE(22),1);
  assert.equal(b.readUInt32LE(24),22050); assert.equal(b.readUInt16LE(34),16);
  assert.equal(b.readUInt32LE(40),b.length-44); assert(b.length>1000);
}
const b=fs.readFileSync(path.join(root,'assets/cover/Crystal Descent.png'));
assert.equal(b.subarray(0,8).toString('hex'),'89504e470d0a1a0a');
assert.equal(b.readUInt32BE(16),512); assert.equal(b.readUInt32BE(20),512);
let pos=8,parts=[];
while(pos<b.length) {
  const len=b.readUInt32BE(pos),type=b.toString('ascii',pos+4,pos+8);
  if(type==='IDAT') parts.push(b.subarray(pos+8,pos+8+len));
  pos+=12+len;
}
assert.equal(zlib.inflateSync(Buffer.concat(parts)).length,512*(1+512*3));
console.log('Audio and cover assets passed.');
