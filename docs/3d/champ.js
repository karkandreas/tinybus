// The sign editor for TinyChampions: one set is a sign for each side and one for the front.
// Every sign is drawn as a map with one colour per 0.1 mm, by the same code as the pictures on the ordinary signs.
// Millimetres. x goes right and y up, as you read the sign.
import{INK,rounded,solid,packed,paint,pen,trace,filaments,letters,unknown,drawMap,write}from'./signs.js?v=10';
import{GLYPHS}from'./signparts.js?v=2';
import{SIDE,FRONT}from'./champparts.js?v=1';

export const KIND={side:{W:64.4,H:33,back:packed(SIDE)},front:{W:50,H:11.4,back:packed(FRONT)}};
for(const k of Object.values(KIND)){k.edge=rounded(k.W,k.H,1.6);k.out=rounded(k.W-1.7,k.H-1.7,1.5);k.in=rounded(k.W-3.7,k.H-3.7,.7)}

// ---- Block letters ----
// Drawn as strokes, so that they are as thick in a tall, narrow letter as in a wide one. A letter fills a cell from 0 to 1.
// Points are the middle of the stroke. ~ is a corner that is cut off. The number is how wide the letter is
const O='0,.5 ~0,1 ~1,1 ~1,0 ~0,0 0,.5',B={
A:'1|0,0 ~0,1 ~1,1 1,0;0,.42 1,.42',B:'1|0,0 0,1 ~1,1 ~1,.52 .3,.52;0,0 ~1,0 ~1,.52 0,.52',C:'1|1,.72 ~1,1 ~0,1 ~0,0 ~1,0 1,.28',D:'1|0,0 0,1 ~1,1 ~1,0 0,0 0,1',E:'.9|1,1 0,1 0,0 1,0;0,.52 .85,.52',F:'.9|1,1 0,1 0,0;0,.5 .85,.5',G:'1|1,.77 ~1,1 ~0,1 ~0,0 ~1,0 1,.45 .5,.45',H:'1|0,0 0,1;1,0 1,1;0,.5 1,.5',I:'0|0,0 0,1',J:'.9|1,1 ~1,0 ~0,0 0,.3',K:'1.05|0,0 0,1;1,1 1,.7 .4,.52 1,.32 1,0;0,.52 .4,.52',L:'.85|0,1 0,0 1,0',M:'1.9|0,0 0,1;1,0 1,1;0,1 .5,.42 1,1',N:'1.3|0,0 0,1;1,0 1,1;0,1 1,0',O:'1|'+O,P:'1|0,0 0,1 ~1,1 ~1,.46 0,.46',Q:'1.05|'+O+';.62,.3 1,.12 1,0',R:'1.05|0,0 0,1 ~1,1 ~1,.48 0,.48;.55,.48 1,.3 1,0',S:'1|1,.74 ~1,1 ~0,1 ~0,.5 ~1,.5 ~1,0 ~0,0 0,.26',T:'1.1|0,1 1,1;.5,0 .5,1',U:'1|0,1 ~0,0 ~1,0 1,1',V:'1.15|0,1 0,.42 .42,0 .58,0 1,.42 1,1',W:'1.9|0,1 0,0;1,1 1,0;0,0 .5,.58 1,0',X:'1.15|0,1 0,.74 1,.26 1,0;1,1 1,.74 0,.26 0,0',Y:'1.15|0,1 0,.66 .5,.42 1,.66 1,1;.5,0 .5,.42',Z:'1|0,1 1,1 1,.74 0,.26 0,0 1,0',
0:'1|'+O,1:'.5|.1,.8 1,1 1,0',2:'1|0,.74 ~0,1 ~1,1 1,.62 0,.18 0,0 1,0',3:'1|0,.76 ~0,1 ~1,1 ~1,.52 .3,.52;.3,.52 ~1,.52 ~1,0 ~0,0 0,.24',4:'1.05|0,1 0,.42 1,.42;.92,0 .92,1',5:'1|1,1 0,1 0,.56 ~1,.56 ~1,0 ~0,0 0,.24',6:'1|1,.76 ~1,1 ~0,1 ~0,0 ~1,0 ~1,.54 0,.54',7:'1|0,1 1,1 1,.72 .35,.3 .35,0',8:'1|0,.75 ~0,1 ~1,1 ~1,.52 ~0,.52 0,.75;0,.26 ~0,.52 ~1,.52 ~1,0 ~0,0 0,.26',9:'1|0,.24 ~0,0 ~1,0 ~1,1 ~0,1 ~0,.46 1,.46',
'Æ':'1.75|0,0 ~0,1 1,1;.52,0 .52,1;.52,0 1,0;0,.42 .52,.42;.52,.52 .94,.52','Ø':'1.05|'+O+';0,.36 1,.64','&':'1.15|1,0 .1,.66 ~.1,1 ~.72,1 .72,.72 0,.36 ~0,0 .55,0 1,.4','-':'.6|0,.5 1,.5','–':'.9|0,.5 1,.5','/':'.8|0,0 1,1','.':'0|0,0 0,.02',"'":'0|0,.8 0,1','’':'0|0,.8 0,1','!':'0|0,.34 0,1;0,0 0,.02','+':'.9|0,.5 1,.5;.5,.3 .5,.7',':':'0|0,.24 0,.26;0,.72 0,.74','(':'.35|1,1 0,.8 0,.2 1,0',')':'.35|0,1 1,.8 1,.2 0,0'};
// Letters with something on top borrow the plain letter and get a smaller cell
const MARK={'\u030a':'ring','\u0308':'dots','\u0301':'up','\u0300':'down','\u0302':'hat','\u030c':'vee','\u0303':'bar','\u0304':'bar','\u0306':'vee','\u0307':'dot'},SAME={'Ł':'L','Đ':'D','Ð':'D','İ':'I','ẞ':'S'};
const split=c=>{if(B[c])return{c};const d=c.normalize('NFD');if(B[d[0]])return{c:d[0],mark:MARK[d[1]]};return SAME[c]?{c:SAME[c]}:null};
const cell=c=>{const[k,...r]=B[c].split('|');return[+k,r.join('|')]};
const known=(t,road)=>letters(t).filter(c=>c==' '||(road?GLYPHS[c]:split(c)));
export const missing=(t,road)=>road?unknown(t):[...new Set(letters(t).filter(c=>c!=' '&&!split(c)))];

// One line of text in a box. Returns {draw,thin,box}: thin is the narrowest stroke
function blocks(text,x0,y0,w,h,align=.5){
  const list=known(text);let units=0,gaps=0;for(const c of list){if(c==' '){units+=.55;continue}units+=cell(split(c).c)[0]+.655;gaps++}
  if(!gaps)return{draw(){},thin:9,box:[x0,x0,y0,y0]};
  // cw: the distance between the two stems of an O. The proportions are those of the letters on the first bus
  const marks=list.some(c=>split(c)?.mark),n=units+.26*(list.length-1),cw=Math.min(w/n,h*.42),tall=Math.min(h,cw*11),st=Math.min(cw*.655,tall*(marks?.13:.165)),gap=cw*.26;
  let total=-gap;for(const c of list)total+=(c==' '?.55*cw:cell(split(c).c)[0]*cw+st)+gap;
  const left=x0+(w-total)*align,base=y0+(h-tall)/2;
  const draw=x=>{let at=left;x.lineWidth=st;x.lineCap='butt';x.lineJoin='miter';x.miterLimit=3;
    for(const ch of list){if(ch==' '){at+=.55*cw+gap;continue}
      const{c,mark}=split(ch),[k,path]=cell(c),W=k*cw,top=marks?tall*.8:tall,H=top-st,X=u=>at+st/2+u*W,Y=v=>base+st/2+v*H;
      x.save();x.beginPath();x.rect(at+.04,base+.04,W+st-.08,top-.08);x.clip();
      for(let line of path.split(';')){if(line[0]=='=')line=line.slice(1);const p=line.split(' ').map(q=>{const cut=q[0]=='~',[u,v]=(cut?q.slice(1):q).split(',').map(Number);return[X(u),Y(v),cut]}),o=[];
        // A cut corner: 0.22 of a letter's width along both sides
        p.forEach(([a,b,cut],i)=>{if(!cut)return o.push([a,b]);const s=Math.min(.3*cw,H*.2);for(const q of[p[i-1],p[i+1]]){const l=Math.hypot(q[0]-a,q[1]-b)||1,m=Math.min(s,l/2);o.push([a+(q[0]-a)*m/l,b+(q[1]-b)*m/l])}});
        x.beginPath();o.forEach((q,i)=>i?x.lineTo(...q):x.moveTo(...q));
        if(o.length>2&&Math.hypot(o[0][0]-o.at(-1)[0],o[0][1]-o.at(-1)[1])<1e-6)x.closePath();
        // Strokes that end at the edge of the cell reach it, and slanted ones run past it and are cut off
        x.lineCap='square';x.stroke()}
      x.restore();
      if(mark){const m=at+(W+st)/2,q=Math.min(st*.8,tall*.085),y=base+tall-q/2,l=Math.min((W+st)/2-.1,tall*.16);x.save();x.lineWidth=q;x.lineCap='butt';x.beginPath();const d=tall*.045;
        if(mark=='ring'){const r=tall*.092,w=Math.max(.7,Math.min(st*.6,r*.6));x.beginPath();x.arc(m,base+tall-r,r,0,7);x.fill();if(r-w>.35){x.save();x.globalCompositeOperation='destination-out';x.beginPath();x.arc(m,base+tall-r,r-w,0,7);x.fill();x.restore()}}
        else if(mark=='dots'){for(const s of[-1,1])x.fillRect(m+s*Math.max(q*.95,l*.45)-q*.6,base+tall-q*1.2,q*1.2,q*1.2)}else if(mark=='dot')x.fillRect(m-q*.6,base+tall-q*1.2,q*1.2,q*1.2);
        else{const v={up:[[-.6,-d],[.6,d]],down:[[-.6,d],[.6,-d]],hat:[[-1,-d],[0,d],[1,-d]],vee:[[-1,d],[0,-d],[1,d]],bar:[[-.7,0],[.7,0]]}[mark];v.forEach(([a,b],i)=>i?x.lineTo(m+a*l,y-d+b):x.moveTo(m+a*l,y-d+b));x.stroke()}x.restore()}
      at+=W+st+gap}};
  return{draw,thin:st,box:[left,left+total,base,base+tall]}
}
// The letters of the ordinary signs, a little taller when there is room
function road(text,x0,y0,w,h,align=.5){
  let at=0,l=1e9,r=-1e9,top=0;const raw=[];for(const c of known(text,true)){const g=GLYPHS[c];if(!g)continue;for(const p of g[1])raw.push(p.map(q=>{const o=[];for(let i=0;i<q.length;i+=2){const a=q[i]+at;l=Math.min(l,a);r=Math.max(r,a);top=Math.max(top,q[i+1]);o.push([a,q[i+1]])}return o}));at+=g[0]}
  if(!raw.length)return{draw(){},thin:9,box:[x0,x0,y0,y0]};
  let kx=w/(r-l),ky=h/top;kx=Math.min(kx,ky*1.05);ky=Math.min(ky,kx*1.7);const wide=(r-l)*kx,tall=top*ky,left=x0+(w-wide)*align,base=y0+(h-tall)/2,shapes=raw.map(p=>p.map(q=>q.map(([a,b])=>[(a-l)*kx+left,b*ky+base])));
  return{draw:x=>pen(x)(shapes),thin:1450*kx,box:[left,left+wide,base,base+tall]}
}
// "25/26" and "2027" become two rows
export const rows=t=>{const p=t.trim().split(/\s*[\/\s–-]\s*/).filter(Boolean);return p.length==2?p:/^\d{4}$/.test(t.trim())?[t.trim().slice(0,2),t.trim().slice(2)]:t.trim()?[t.trim()]:[]};

// s: {word,line2,season,picture,parts,to,zoom,dx,dy,bg,c1,c2,border,font,have}. kind: 'side'|'front'.
// ahead: which end of the sign is at the front of the bus, -1 left or 1 right. The badge and the season are there
const cache=new WeakMap();
export function sign(s,kind,ahead=-1){
  const K=KIND[kind],{W,H}=K,front=kind=='front',set=cache.get(s)??cache.set(s,{}).get(s),key=JSON.stringify([s.word,s.line2,s.season,s.border,s.font,s.bg,s.c1,s.c2,s.have,s.picture?[s.zoom,s.dx,s.dy,s.to,s.parts]:0]),id=kind+ahead,old=set[id];
  if(old?.key==key&&old.picture==s.picture)return old;
  const text=s.font=='road'?road:blocks,rim=s.border?(front?1.95:3.1):(front?1.2:2.4),w=[s.word,front?'':s.line2].filter(t=>known(t,s.font=='road').some(c=>c!=' ')),season=front?[]:rows(s.season),only=!w.length&&!season.length,gap=front?1.4:2.2;
  let l=-W/2+rim+(front?.6:1),r=W/2-rim-(front?.6:1);const y0=-H/2+rim+(front?.35:s.border?1.1:2.1),h=-2*y0,over=[],thin=[],take=n=>{const o=ahead<0?[l,l+n]:[r-n,r];ahead<0?l+=n+gap:r-=n+gap;return o};
  let room=[0,0,0,0],clip=[s.border?K.in:K.edge];
  if(s.picture){const m=s.picture,most=front?16:27,q=only?[l,r]:take(Math.min(most,Math.max(h*.6,h*m.width/m.height)));room=[...q,y0,y0+h];if(!only)clip.push([[ahead<0?-W/2:q[0]-gap/2,-H/2],[ahead<0?q[1]+gap/2:W/2,-H/2],[ahead<0?q[1]+gap/2:W/2,H/2],[ahead<0?-W/2:q[0]-gap/2,H/2]])}
  if(season.length){const n=w.length?Math.min(season.length>1?9.2:14,(r-l)*.34):r-l,q=w.length?take(n):[l,r],g=season.length>1?h*.083:0,k=(h-g*(season.length-1))/season.length;season.forEach((t,i)=>{const o=text(t,q[0],y0+(season.length-1-i)*(k+g),q[1]-q[0],k);over.push([s.c2,o.draw]);thin.push(o.thin)})}
  if(w.length){const g=h*.09,share=w.length>1?[.6,.4]:[1];let y=y0+h;w.forEach((t,i)=>{const k=(h-g*(w.length-1))*share[i];y-=k;const o=text(t,l,y,r-l,k);y-=g;over.push([s.c1,o.draw]);thin.push(o.thin)})}
  if(s.border)over.unshift([s.c1,x=>pen(x)([[K.out,K.in]])]);
  const colors=[...new Set([s.bg,...s.picture?filaments(s):[],...over.map(o=>o[0])])],p=paint(s,{W,H,edge:K.edge,clip,room,colors,over});
  return set[id]={key,picture:s.picture,colors,...p,lost:p.thin,letter:Math.min(9,...thin)}
}
export const draw=(canvas,s,kind,ahead)=>drawMap(canvas,sign(s,kind,ahead));
// The solids as they lie on the print bed, face down
export function solids(s,kind,ahead,rest=s.bg){
  const{map,colors,NX,NY}=sign(s,kind,ahead),list=[{...KIND[kind].back,name:'Back',color:rest}];
  colors.forEach((color,i)=>{const t=trace(map,i,NX,NY);if(t.length)list.push({...solid(t,0,INK),name:'Colour '+(i+1),color})});return list
}
// set: {left,right,front}. The left side is the one you see with the front of the bus to the left
export const PLACES=[['left','side',-1],['right','side',1],['front','front',-1]];
export function plan(set,have){const n={};for(const[k,kind,a]of PLACES)sign(set[k],kind,a).colors.forEach((c,i)=>n[c]=(n[c]||0)+(kind=='side'?4:1)*(i?1:1.5));const colors=have.filter(c=>n[c]);return{colors,back:[...colors].sort((a,b)=>n[b]-n[a])[0]}}
// The print settings that gave dense faces and signs that sit tight, December 2026
const SETTINGS={wall_loops:2,wall_generator:'arachne',infill_wall_overlap:'30%',initial_layer_line_width:.42,print_flow_ratio:1.03,sparse_infill_density:'100%',sparse_infill_pattern:'zig-zag',enable_support:0};
export async function project(set,have,copies=1){
  const{back}=plan(set,have),list=[],cols=copies>1?2:1,lines=Math.ceil(copies/cols),names={left:'Left side',right:'Right side',front:'Front'};
  for(let i=0;i<copies;i++){const x=128+(i%cols-(cols-1)/2)*68,y=128-((i/cols|0)-(lines-1)/2)*88;for(const[k,kind,a]of PLACES)list.push({name:names[k]+(copies>1?' '+(i+1):''),solids:solids(set[k],kind,a,back),x,y:y+{left:25.7,right:-10.8,front:-36.5}[k]})}
  return write(list,have,back,'TinyChampions signs',SETTINGS)
}
