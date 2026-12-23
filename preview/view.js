(()=>{
  const {Game,T,E,W,H}=CrystalGame, canvas=document.getElementById('game'), c=canvas.getContext('2d');
  const game=new Game(1), names=['EASY','NORMAL','HARD'];
  let screen='title', selected=0,difficulty=1,sound=true,music=true,bests=[0,0,0],facing=1;
  let particles=[],flash=0,clock=0,acc=0,last=0,deathWait=0;
  const keys=new Set(), touch=new Set(), clips={};
  let song=null, audioReady=false;
  try {
    const s=JSON.parse(localStorage.getItem('crystal-descent')||'{}');
    if(Number.isInteger(s.difficulty)&&s.difficulty>=0&&s.difficulty<3) difficulty=s.difficulty;
    if(typeof s.sound==='boolean') sound=s.sound;
    if(typeof s.music==='boolean') music=s.music;
    if(Array.isArray(s.bests)&&s.bests.length===3) bests=s.bests.map(v=>Math.max(0,Number(v)||0));
  } catch {}
  function save(){try{localStorage.setItem('crystal-descent',JSON.stringify({difficulty,sound,music,bests}));}catch{}}
  function audio(){
    if(audioReady) return;
    audioReady=true;
    const base=typeof CRYSTAL_AUDIO!=='undefined'?CRYSTAL_AUDIO:null;
    for(const n of ['select','land','hurt','spring','break','crash','start','music']) {
      const a=new Audio(base?base[n]:'../assets/sounds/'+n+'.wav');
      a.preload='auto'; clips[n]=a;
    }
    song=clips.music; song.loop=true; song.volume=.20;
  }
  function play(n){
    audio(); if(!sound) return;
    try {const a=clips[n].cloneNode();a.volume=.55;a.play().catch(()=>{});}catch{}
  }
  function musicUpdate(){
    if(!song) return;
    if(music && audioReady) song.play().catch(()=>{}); else song.pause();
  }
  function start(){
    game.reset((Date.now()^Math.floor(Math.random()*0xffffffff))>>>0,bests[difficulty]);
    particles=[];flash=0;screen='play';selected=0;facing=1;play('start');
  }
  function menu(){
    if(screen==='title') return ['START','DIFFICULTY '+names[difficulty],sound?'SOUND ON':'SOUND OFF',music?'MUSIC ON':'MUSIC OFF','HOW TO PLAY'];
    if(screen==='pause') return ['RESUME','RESTART','TITLE',sound?'SOUND ON':'SOUND OFF',music?'MUSIC ON':'MUSIC OFF'];
    return ['RETRY','TITLE'];
  }
  function action(k){
    audio();musicUpdate();
    if(screen==='play' && k==='down') {game.drop();return;}
    if(k==='back') {
      if(screen==='play') {screen='pause';selected=0;}
      else if(screen==='pause') screen='play';
      else if(screen==='end') {screen='title';selected=0;}
      else if(screen==='help') {screen='title';selected=4;}
      play('select');return;
    }
    if(screen==='help' && k==='ok') {screen='title';selected=4;return;}
    if(screen==='play'||screen==='dying'||screen==='help') return;
    if(k==='up'||k==='down') {
      const n=menu().length; selected=(selected+(k==='up'?-1:1)+n)%n;play('select');return;
    }
    if(k!=='ok') return;
    if(screen==='title'){
      if(selected===0){start();return;}
      if(selected===1) difficulty=(difficulty+1)%3;
      if(selected===2) sound=!sound;
      if(selected===3) {music=!music;musicUpdate();}
      if(selected===4) {screen='help';play('select');return;}
    } else if(screen==='pause'){
      if(selected===0){screen='play';}
      else if(selected===1){start();return;}
      else if(selected===2){screen='title';selected=0;}
      else if(selected===3) sound=!sound;
      else if(selected===4) {music=!music;musicUpdate();}
    } else if(screen==='end'){
      if(selected===0){start();return;} screen='title';selected=0;
    }
    save();play('select');
  }
  const map={ArrowUp:'up',KeyW:'up',ArrowDown:'down',KeyS:'down',Enter:'ok',Space:'ok',Escape:'back',KeyP:'back'};
  addEventListener('keydown',e=>{
    if(['ArrowLeft','ArrowRight','KeyA','KeyD'].includes(e.code)||map[e.code]) {
      e.preventDefault(); keys.add(e.code);
      if(!e.repeat && map[e.code]) action(map[e.code]);
    }
  });
  addEventListener('keyup',e=>keys.delete(e.code));
  addEventListener('blur',()=>{keys.clear();touch.clear();if(screen==='play'){screen='pause';selected=0;}});
  for(const b of document.querySelectorAll('[data-key]')){
    const k=b.dataset.key;
    b.addEventListener('pointerdown',e=>{e.preventDefault();b.setPointerCapture(e.pointerId);touch.add(k);if(k!=='left'&&k!=='right')action(k);});
    for(const ev of ['pointerup','pointercancel','lostpointercapture']) b.addEventListener(ev,()=>touch.delete(k));
  }
  function input(){
    return Number(keys.has('ArrowRight')||keys.has('KeyD')||touch.has('right'))-
      Number(keys.has('ArrowLeft')||keys.has('KeyA')||touch.has('left'));
  }
  function burst(kind){
    if(kind===2) flash=.38;
    const n=kind===2?65:kind===1?24:10;
    for(let i=0;i<n;i++) particles.push({x:game.x+9,y:32+game.y-game.scroll-12,
      vx:(Math.random()-.5)*(kind===2?280:140),vy:(Math.random()-.7)*220,
      life:.3+Math.random()*(kind===2?.65:.25),kind});
  }
  function update(){
    const dir=input(); if(dir) facing=dir;
    const e=game.step(dir,1/120,difficulty);
    if(e&E.LAND){play('land');burst(0);}
    if(e&E.CRUMBLE) play('break');
    if(e&E.SPRING){play('spring');burst(1);}
    if(e&E.HURT){play('hurt');burst(2);}
    if(game.best>bests[difficulty]){bests[difficulty]=game.best;save();}
    if(e&E.DEAD){screen='dying';selected=0;deathWait=.98;burst(2);play('crash');}
  }
  const miner=['....HHHHH...','..HHLLLLHH..','.HLLHHHHHHH.','HHHHHHHHHHHH',
    '..HSSSFFH...','..HSEEFFH...','...SFFFFH...','...RRRRR....',
    '..RCCCRR....','.RRCCCRCC...','..RCCCRCC...','...CCCCT....','...DDDD.....','..DDD.DDD...'];
  const pal={H:'#be7036',L:'#ffda71',S:'#3a273a',F:'#f2aa71',E:'#282337',R:'#eb536e',C:'#4ccabe',T:'#73f0d4',D:'#684658'};
  function box(x,y,w,h,col){c.fillStyle=col;c.fillRect(Math.floor(x),Math.floor(y),Math.ceil(w),Math.ceil(h));}
  function label(s,x,y,size,col){c.fillStyle=col;c.font='bold '+size+'px monospace';c.textBaseline='top';c.fillText(s,x,y);}
  function hash(a,b){let x=(Math.imul(a,374761393)+Math.imul(b,668265263))|0;return (Math.imul(x^(x>>>13),1274126177)^(x>>>16))>>>0;}
  function gem(x,y,s){
    for(let j=0;j<s;j++){
      const half=Math.max(1,Math.floor((j<s/2?j:s-j)/2));
      box(x-half,y+j,half*2+1,1,'#46c1c2');box(x-half,y+j,half,1,'#91efdf');
    }
  }
  function scene(){
    box(0,32,640,448,'#12172d');
    c.save();c.beginPath();c.rect(0,32,640,448);c.clip();
    const travel=Math.floor(game.scroll*.42),off=travel%64,row=Math.floor(travel/64);
    for(let j=0;j<9;j++) for(let i=0;i<10;i++){
      const x=i*64-8,y=32+j*64-off,h=hash(i,row+j);
      box(x,y,63,63,'rgb('+(24+h%4)+','+(29+h%4)+','+(54+h%5)+')');
      box(x+2,y+2,57,2,'#1f2441');box(x+3,y+5,2,49,'#1f2441');
      if(h%5===0) box(x+43,y+40,3,3,'#473e6c');
      if(h%11===0) gem(x+31,y+25,15);
    }
    for(let side=0;side<2;side++) for(let j=0;j<16;j++){
      const x=side?620:0,y=32+j*32-Math.floor(game.scroll)%32;
      box(x,y,20,31,'#2a2645');box(x+2,y+2,15,3,'#45375b');
      if(hash(j+Math.floor(game.scroll/32),91)%4===0) gem(x+10,y+7,17);
    }
    for(const p of game.platforms){
      const x=p.x,y=32+p.y-game.scroll,w=p.w;
      if(p.type===T.SPIKES){
        box(x,y,w,12,'#702c4b');
        for(let a=2;a<w-5;a+=10) for(let k=0;k<9;k++) box(x+a+4-Math.floor(k/2),y-9+k,k+1,1,'#ff6c71');
      } else {
        const color=['#469aa4','#c44159','#b17641','#7e5cb8','#3db789'][p.type];
        box(x-2,y+2,w+4,14,'#0d1425');box(x,y,w,13,color);
        box(x+2,y+1,w-4,3,'#9bc7b9');box(x+2,y+9,w-4,3,'#354e67');
        for(let i=9;i<w-4;i+=18) box(x+i,y+5,2,4,'#354e67');
        if(p.type===T.CRUMBLE) for(let i=22;i<w-8;i+=34) box(x+i,y+3,3,8,'#673f38');
        if(p.type===T.BELT) for(let i=12;i<w-8;i+=18) label(p.dir>0?'›':'‹',x+i,y-2,15,'#dfbfff');
        if(p.type===T.SPRING) for(let i=9;i<w-4;i+=15) box(x+i,y+4,8,3,'#9fffc4');
        if(p.route) {
          const cx=x+w/2;
          if(!p.guide) for(let j=0;j<4;j++) box(cx-(3-j),y+4+j,2*(3-j)+1,1,'#ffe297');
          else for(let j=0;j<5;j++) {
            const d=2-Math.abs(j-2);
            box(cx+p.guide*d-2,y+4+j,3,1,'#ffe297');
          }
        }
      }
    }
    box(20,32,600,4,'#4b365b');
    for(let x=24;x<616;x+=16) box(x,37,3,5,'#e37a97');
    if(!(game.invuln>0 && (Math.floor(clock*12)&1))) {
      const x=game.x-3,y=32+game.y-game.scroll-26;
      miner.forEach((r,j)=>[...r].forEach((v,i)=>{if(pal[v]) box(x+(facing<0?11-i:i)*2,y+j*2,2,2,pal[v]);}));
    }
    for(const p of particles) box(p.x,p.y,3,3,['#6cddc8','#ffcd6b','#ff707d'][p.kind]);
    if(game.fallDistance>=200 || game.fallHits>0) {
      const next=320+game.fallHits*160,start=game.fallHits?next-160:200;
      const progress=Math.max(0,Math.min(1,(game.fallDistance-start)/(next-start)));
      box(20,474,600,6,'#342238');box(20,474,600*progress,6,game.fallHits?'#ff5e71':'#ffbf5d');
    }
    if(flash>0){box(0,32,640,3,'#f1546f');box(0,477,640,3,'#f1546f');}
    c.restore();
    box(0,0,640,32,'#111627');box(0,30,640,2,'#44385e');
    label('DEPTH '+game.depth,12,8,18,'#aaefde');label('LIFE',196,8,18,'#8a92b5');
    for(let i=0;i<6;i++) box(250+i*18,9,14,13,i<game.life?'#49d3ad':'#2a2942');
    label('BEST '+game.best,386,8,18,'#ffd77e');
  }
  function draw(){
    scene();
    if(screen==='play'||screen==='dying') return;
    box(0,0,640,480,'rgba(10,12,27,.78)');
    box(98,53,444,374,'#4f4172');box(101,56,438,368,'#181930');box(106,61,428,2,'#5c4c86');
    const title=screen==='title'?'CRYSTAL DESCENT':screen==='pause'?'PAUSED':screen==='help'?'HOW TO PLAY':'GAME OVER';
    const sub=screen==='title'?'ARCADE SHAFT':screen==='pause'?'GAME MENU':screen==='help'?'FIELD GUIDE':'LIFE DEPLETED';
    label(title,122,76,27,'#8fead5');label(sub,122,111,17,'#9994ba');gem(505,72,30);
    const rows=screen==='help'?['MOVE LEFT OR RIGHT','DOWN TO DROP THROUGH','FOLLOW THE ARROWS','LONG FALLS HURT','B TO RETURN']:menu();
    rows.forEach((s,i)=>{
      const y=147+i*42;
      if(screen!=='help' && i===selected){box(116,y,408,35,'#314257');box(116,y,4,35,'#64ddc1');}
      label(s,140,y+8,19,i===selected?'#f5e6bb':'#99a6be');
    });
    box(116,369,408,2,'#40395d');label('A SELECT  B BACK',122,388,17,'#9994ba');
  }
  function frame(now){
    const dt=last?Math.min(.1,(now-last)/1000):0;last=now;clock+=dt;
    flash=Math.max(0,flash-dt);
    particles=particles.filter(p=>p.life>0);
    for(const p of particles){p.life-=dt;p.x+=p.vx*dt;p.y+=p.vy*dt;p.vy+=220*dt;}
    if(screen==='dying'){deathWait-=dt;if(deathWait<=0) screen='end';}
    if(screen==='play'){
      acc+=dt;while(acc>=1/120&&screen==='play'){update();acc-=1/120;}
    }else acc=0;
    draw();requestAnimationFrame(frame);
  }
  requestAnimationFrame(frame);
})();

