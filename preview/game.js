(function(root,factory) {
  if(typeof module==='object' && module.exports) module.exports=factory();
  else root.CrystalGame=factory();
})(typeof globalThis!=='undefined'?globalThis:this,function(){
  const W=640,H=448,WALL=20,PW=18,PH=24,MAX=6,FALL_SAFE=320,FALL_STEP=160;
  const T={STONE:0,SPIKES:1,CRUMBLE:2,BELT:3,SPRING:4};
  const E={LAND:1,HURT:2,SPRING:4,CRUMBLE:8,DEPTH:16,DEAD:32};
  const clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
  class Game {
    constructor(seed=1,best=0) { this.reset(seed,best); }
    rand(a,b) {
      let x=this.rng|0; x^=x<<13; x^=x>>>17; x^=x<<5;
      this.rng=x>>>0; return a+this.rng%(b-a+1);
    }
    add(x,y,w,type,dir,route=0) {
      if(this.platforms.length>=48) return -1;
      const id=this.next++;
      this.platforms.push({x,y,w,type,dir,route,guide:0,timer:-1,id});
      return id;
    }
    side(lo,hi,y) {
      if(hi-lo<64) return;
      const w=this.rand(64,Math.min(110,Math.floor(hi-lo)));
      const x=lo+this.rand(0,Math.floor(hi-lo-w)),roll=this.rand(0,99);
      const type=roll<28?0:roll<45?2:roll<60?3:roll<83?1:4;
      this.add(x,y,w,type,this.rand(0,1)?1:-1);
    }
    row() {
      const y=this.lastY+this.rand(68,94),w=this.rand(120,174);
      if(this.patternLeft<=0) {
        this.pattern=this.rand(0,3); this.patternLeft=this.rand(2,5);
        this.drift=this.rand(0,1)?1:-1;
      }
      let dx=0;
      if(this.pattern===0) dx=this.rand(-18,18);
      if(this.pattern===1) dx=this.drift*this.rand(35,85);
      if(this.pattern===2) {dx=this.drift*this.rand(80,140);this.drift=-this.drift;}
      if(this.pattern===3) dx=this.rand(-120,120);
      this.patternLeft--;
      const lo=WALL+w/2+12,hi=W-WALL-w/2-12;
      let center=this.lastCenter+dx;
      if(center<lo||center>hi) {
        center=this.lastCenter-dx;
        if(this.pattern===1) this.drift=-this.drift;
      }
      center=clamp(center,lo,hi);
      const previous=this.platforms.find(p=>p.id===this.lastRoute);
      if(previous) {
        const shift=center-this.lastCenter;
        previous.guide=shift>28?1:shift< -28?-1:0;
      }
      const roll=this.rand(0,99),type=roll<64?0:roll<82?2:3;
      const id=this.add(center-w/2,y,w,type,this.rand(0,1)?1:-1,1);
      if(id<0) return;
      const leftHi=Math.min(this.lastCenter-this.lastWidth/2,center-w/2)-24;
      const rightLo=Math.max(this.lastCenter+this.lastWidth/2,center+w/2)+24;
      const leftOK=leftHi-WALL>=64,rightOK=W-WALL-rightLo>=64;
      if(this.rand(0,99)<72 && (leftOK||rightOK)) {
        const useLeft=leftOK&&(!rightOK||!!this.rand(0,1));
        this.side(useLeft?WALL:rightLo,useLeft?leftHi:W-WALL,y);
        if(leftOK&&rightOK&&this.rand(0,99)<25)
          this.side(useLeft?rightLo:WALL,useLeft?W-WALL:leftHi,y);
      }
      this.lastY=y; this.lastCenter=center; this.lastWidth=w; this.lastRoute=id;
    }
    reset(seed,best=0) {
      Object.assign(this,{x:311,y:130,vy:0,scroll:0,invuln:0,deepest:130,fallDistance:0,fallHits:0,
        life:MAX,depth:1,best,ground:0,dead:false,reason:'',platforms:[],
        next:0,lastY:130,lastCenter:320,lastWidth:120,pattern:0,patternLeft:0,drift:0,rng:(seed>>>0)||1});
      this.lastRoute=this.add(260,130,120,0,0,1);
      while(this.lastY<H+170) this.row();
    }
    speed(d) { const base=[50,68,86][d]||68; return clamp(base+Math.floor((this.depth-1)/6)*6,base,160); }
    drop() {
      if(this.dead || this.ground<0 || !this.platforms.some(p=>p.id===this.ground)) return;
      this.y+=1; this.vy=60; this.ground=-1;
    }
    step(input,dt,d=1) {
      if(this.dead || dt<=0 || dt>.05) return 0;
      let e=0; this.scroll+=this.speed(d)*dt; this.invuln=Math.max(0,this.invuln-dt);
      for(let i=0;i<this.platforms.length;) {
        const p=this.platforms[i];
        if(p.type===2 && p.timer>=0) p.timer-=dt;
        if(p.y-this.scroll< -48 || (p.type===2 && p.timer<0 && p.dir===2)) {
          this.platforms[i]=this.platforms[this.platforms.length-1]; this.platforms.pop();
        } else i++;
      }
      while(this.lastY<this.scroll+H+150 && this.platforms.length<46) this.row();
      const under=this.platforms.find(p=>p.id===this.ground);
      let dx=Math.sign(input)*235+(under&&under.type===3?under.dir*66:0);
      this.x=clamp(this.x+dx*dt,WALL,W-WALL-PW);
      const oldY=this.y,oldGround=this.ground;
      this.vy=clamp(this.vy+900*dt,-400,480);
      const nextY=this.y+this.vy*dt; this.ground=-1;
      let land=null;
      if(this.vy>=0) for(const p of this.platforms)
        if(this.x+PW>p.x && this.x<p.x+p.w && oldY<=p.y+.12 && nextY>=p.y && (!land || p.y<land.y)) land=p;
      const endY=land?land.y:nextY;
      if(endY>oldY) this.fallDistance+=endY-oldY;
      while(this.fallDistance>=FALL_SAFE+this.fallHits*FALL_STEP && this.life>0) {
        this.life--; this.fallHits++; e|=E.HURT;
      }
      if(land) {
        const hardLanding=this.fallHits>0;
        this.fallDistance=0; this.fallHits=0;
        this.y=land.y;
        if(land.type===1) {
          this.vy=-180;
          if(this.invuln<=0) { this.life-=2; this.invuln=1.15; e|=E.HURT; }
        } else if(land.type===4) {
          this.vy=-280; e|=E.SPRING; if(!hardLanding && this.life>0) this.life=Math.min(MAX,this.life+1);
        } else {
          this.vy=0; this.ground=land.id;
          if(oldGround!==land.id) {
            e|=E.LAND; if(!hardLanding && this.life>0) this.life=Math.min(MAX,this.life+1);
            if(land.type===2 && land.timer<0) { land.timer=.72; land.dir=2; e|=E.CRUMBLE; }
          }
        }
      } else {
        this.y=nextY;
      }
      if(this.y-this.scroll>300) this.scroll=this.y-300;
      if(this.y-this.scroll-PH<18) {
        this.y=this.scroll+18+PH+3; this.vy=150; this.ground=-1;
        if(this.invuln<=0) { this.life-=2; this.invuln=1.15; e|=E.HURT; }
      }
      this.deepest=Math.max(this.deepest,this.y);
      const depth=1+Math.floor(clamp(this.deepest-130,0,10000000)/78);
      if(depth>this.depth) { this.depth=depth; e|=E.DEPTH; }
      this.best=Math.max(this.best,this.depth);
      if(this.life<=0) { this.life=0; this.dead=true; this.reason='life'; }
      if(this.dead) e|=E.DEAD;
      return e;
    }
  }
  return {Game,T,E,W,H,WALL,PW,PH,MAX,FALL_SAFE,FALL_STEP};
});
