const fs=require('fs'),path=require('path');
const root=path.resolve(__dirname,'..');
const out=process.argv[2]||path.join(root,'build','CrystalDescent-preview.html');
let html=fs.readFileSync(path.join(root,'preview/index.html'),'utf8');
const audio={};
for(const n of ['select','land','hurt','spring','break','crash','start','music'])
  audio[n]='data:audio/wav;base64,'+fs.readFileSync(path.join(root,'assets/sounds',n+'.wav')).toString('base64');
const game=fs.readFileSync(path.join(root,'preview/game.js'),'utf8');
const view=fs.readFileSync(path.join(root,'preview/view.js'),'utf8');
html=html.replace('<script src="game.js"></script>',()=>'<script>const CRYSTAL_AUDIO='+JSON.stringify(audio)+';\n'+game+'</script>');
html=html.replace('<script src="view.js"></script>',()=>'<script>\n'+view+'</script>');
fs.mkdirSync(path.dirname(path.resolve(out)),{recursive:true});
fs.writeFileSync(out,html);
console.log('Built '+out);
