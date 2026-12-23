const vm=require('vm'),fs=require('fs'),path=require('path'),assert=require('assert');
const root=path.resolve(__dirname,'..'), rules=require('../preview/game.js');
let instance, queue=[], handlers={}, labels=[];
class TrackedGame extends rules.Game { constructor(...args){super(...args);instance=this;} }
const ctx=new Proxy({},{
  get(o,k){
    if(k==='fillText') return s=>labels.push(s);
    if(!(k in o)) o[k]=()=>{};
    return o[k];
  },
  set(o,k,v){o[k]=v;return true;}
});
class AudioStub {
  constructor(){this.volume=1;} play(){return Promise.resolve();} pause(){} cloneNode(){return new AudioStub();}
}
const sandbox={
  CrystalGame:{...rules,Game:TrackedGame},Audio:AudioStub,
  document:{getElementById:()=>({getContext:()=>ctx}),querySelectorAll:()=>[]},
  localStorage:{getItem:()=>null,setItem:()=>{}},
  addEventListener:(k,f)=>handlers[k]=f,
  requestAnimationFrame:f=>queue.push(f),Date,Math,Set,Number
};
vm.runInNewContext(fs.readFileSync(path.join(root,'preview/view.js'),'utf8'),sandbox);
let t=0;
function frame(){labels=[];const f=queue.shift();assert(f);f(t+=16);}
function key(code){handlers.keydown({code,repeat:false,preventDefault(){}});handlers.keyup({code});}
frame();assert(labels.includes('CRYSTAL DESCENT'));
key('ArrowUp');key('Enter');frame();assert(labels.includes('HOW TO PLAY'));
key('Escape');key('ArrowDown');frame();
key('Enter');frame();assert(!labels.includes('CRYSTAL DESCENT'));
key('ArrowDown');assert.equal(instance.ground,-1);
key('Escape');frame();assert(labels.includes('PAUSED'));
key('Escape');frame();assert(!labels.includes('PAUSED'));
instance.y=instance.scroll+30;instance.vy=0;instance.life=2;instance.invuln=0;
frame();assert(instance.dead);assert(!labels.includes('GAME OVER'));
for(let i=0;i<65;i++) frame();
assert(labels.includes('GAME OVER'));
key('Enter');frame();assert(!instance.dead);
console.log('Browser UI smoke test passed.');
