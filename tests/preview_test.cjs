const assert=require('assert');
const {Game,T,E}=require('../preview/game.js');
const a=new Game(42,20),b=new Game(42,20);
assert.deepStrictEqual(a,b);
assert.deepStrictEqual([a.speed(0),a.speed(1),a.speed(2)],[50,68,86]);
a.depth=6; assert.equal(a.speed(0),50);
a.depth=7; assert.equal(a.speed(0),56);
a.depth=999; assert.equal(a.speed(2),160);
function fixture(type) {
  const g=new Game(123);
  g.platforms=[{x:200,y:130,w:160,type,timer:-1,id:0,dir:1}];
  Object.assign(g,{lastY:10000,ground:-1,x:240,y:129.9,vy:50,life:5});
  return g;
}
let g=fixture(T.STONE); assert(g.step(0,1/120)&E.LAND); assert.equal(g.life,6);
g=fixture(T.SPIKES); assert(g.step(0,1/120)&E.HURT); assert.equal(g.life,3);
g=fixture(T.SPRING); assert(g.step(0,1/120)&E.SPRING); assert(g.vy<0);
g=fixture(T.CRUMBLE); assert(g.step(0,1/120)&E.CRUMBLE);
for(let i=0;i<100;i++) g.step(0,1/120);
assert.equal(g.platforms.length,0);
g=fixture(T.STONE); g.y=30; g.life=2;
assert(g.step(0,1/120)&E.DEAD); assert.equal(g.reason,'life');
g=fixture(T.STONE); g.y=500; g.vy=480; g.platforms[0].y=1000; g.invuln=10;
for(let i=0;i<79;i++) {
  assert(!(g.step(0,1/120)&(E.HURT|E.DEAD)));
  assert(g.y-g.scroll<=300.01);
}
assert.equal(g.life,5);
assert(g.step(0,1/120)&E.HURT); assert.equal(g.life,4);
let fallEvent=0;
for(let i=0;i<40;i++) fallEvent=g.step(0,1/120);
assert(fallEvent&E.HURT); assert.equal(g.life,3);
for(let i=0;i<10;i++) g.step(0,1/120);
assert.equal(g.ground,0); assert.equal(g.life,3); assert.equal(g.fallDistance,0); assert.equal(g.fallHits,0);
g=fixture(T.STONE); g.life=1; g.fallDistance=319.95;
assert(g.step(0,1/120)&E.DEAD); assert.equal(g.life,0);
g=fixture(T.STONE); g.y=500; g.vy=480; g.platforms[0].y=5000; g.life=2;
for(let i=0;i<150 && !g.dead;i++) g.step(0,1/120);
assert(g.dead); assert.equal(g.reason,'life');
const clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
let straight=0,left=0,right=0,branches=0;
for(let seed=1;seed<=100;seed++) for(let d=0;d<3;d++) {
  g=new Game(seed);
  for(let i=0;i<100000 && g.depth<160 && !g.dead;i++) {
    let target=null;
    for(const p of g.platforms)
      if(p.route && p.y>g.y+.001 && (!target || p.y<target.y)) target=p;
    let following=null;
    if(target) for(const p of g.platforms)
      if(p.route && p.y>target.y && (!following || p.y<following.y)) following=p;
    let aim=target?target.x+target.w/2-9:g.x;
    if(target && following) aim=clamp(following.x+following.w/2-9,target.x+12,target.x+target.w-18-12);
    const ground=g.platforms.find(p=>p.id===g.ground);
    if(ground && target) {
      aim=clamp(aim,ground.x+12,ground.x+ground.w-18-12);
      if(Math.abs(aim-g.x)<=3) {
        g.drop();
        aim=following?clamp(following.x+following.w/2-9,target.x+12,target.x+target.w-18-12):target.x+target.w/2-9;
      }
    }
    const delta=aim-g.x;
    assert(!(g.step(Math.abs(delta)>3?Math.sign(delta):0,1/120,d)&E.HURT),
      'Unavoidable damage at seed '+seed+' difficulty '+d);
  }
  assert(!g.dead && g.depth>=160,'Unreachable route at seed '+seed+' difficulty '+d);
}
for(let seed=1;seed<=100;seed++) {
  const map=new Game(seed);
  let prev=map.platforms.find(p=>p.id===map.lastRoute);
  for(let i=0;i<100;i++) {
    map.platforms=[]; map.row();
    const p=map.platforms.find(p=>p.id===map.lastRoute);
    const dx=p.x+p.w/2-prev.x-prev.w/2;
    assert(Math.abs(dx)<=152,'Excessive route shift');
    if(Math.abs(dx)<=28)straight++;else if(dx<0)left++;else right++;
    branches+=map.platforms.filter(q=>!q.route).length;
    prev=p;
  }
}
assert(straight>100 && left>100 && right>100 && branches>100);
console.log('Browser game rules passed.');
