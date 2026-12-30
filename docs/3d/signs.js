// The sign editor: lays out the text, builds the solids and writes a Bambu Studio project.
// A sign is printed face down. The colours are in the first 0.6 mm, the rest is one colour, so there are few filament changes.
// Millimetres. In the layout x goes right and y up, as you read the sign.
import{ShapeUtils,Vector2}from'../lib/three.module.min.js';
import{BACK,GLYPHS}from'./signparts.js?v=2';

export const W=30.7,H=23.4,INK=.6,DEEP=3.8;
const bytes=s=>Uint8Array.from(atob(s),c=>c.charCodeAt(0)).buffer;
export const packed=([v,f])=>({v:Float32Array.from(new Int16Array(bytes(v)),x=>x/1000),f:new Uint16Array(bytes(f))});
const back=packed(BACK);

export function rounded(w,h,r){const p=[];for(const[x,y,a]of[[1,1,0],[-1,1,90],[-1,-1,180],[1,-1,270]])for(let i=0;i<=8;i++){const t=(a+i*11.25)*Math.PI/180;p.push([x*(w/2-r)+r*Math.cos(t),y*(h/2-r)+r*Math.sin(t)])}return p}
const EDGE=rounded(W,H,1.6),OUT=rounded(29,21.7,2.05),IN=rounded(27.2,19.9,1.15);
const pairs=a=>{const p=[];for(let i=0;i<a.length;i+=2)p.push([a[i],a[i+1]]);return p};

export const letters=t=>[...t.toUpperCase().trim().replace(/\s+/g,' ')];
export const unknown=t=>[...new Set(letters(t).filter(c=>!GLYPHS[c]))];
// One line of text, centred, no wider than wide and with accents no taller than tall. Returns shapes: [outline,hole,hole...]
function line(text,size,base,wide,tall){
  const cs=letters(text).filter(c=>GLYPHS[c]);let x=0,l=1e9,r=-1e9,top=0,low=0;const raw=[];
  for(const c of cs){const[adv,polys]=GLYPHS[c];for(const p of polys)raw.push(p.map(q=>pairs(q).map(([a,b])=>{a+=x;l=Math.min(l,a);r=Math.max(r,a);top=Math.max(top,b);if(b<-700)low=Math.min(low,b);return[a,b]})));x+=adv}
  if(!raw.length)return{shapes:[],size:99};
  const k=Math.min(size,wide*1e4/(r-l),tall*1e4/(top-low))/1e4,mid=(l+r)/2;
  return{size:k*1e4,shapes:raw.map(p=>p.map(q=>q.map(([a,b])=>[(a-mid)*k,(b-low)*k+base])))}
}
// s: {top,name,style:'line'|'name'}. Line: a large number over a name. Name: a small line over a large name
export function layout(s){
  if(s.style=='picture')s={top:'',name:s.caption||''};
  const a=letters(s.top).length,b=letters(s.name).length;let l;
  if(a&&b)l=s.style=='name'?[line(s.top,5.6,2.6,23.5,6.4),line(s.name,9.6,-6.2,25,7.8)]:[line(s.top,13,-1.9,25,11),line(s.name,5.4,-8,25,5.4)];
  else{const one=line(s.top||s.name,14,0,25,15);let h=0;for(const p of one.shapes)for(const q of p[0])h=Math.max(h,q[1]);for(const p of one.shapes)for(const q of p)for(const c of q)c[1]-=h/2;l=[one]}
  return{shapes:l.flatMap(x=>x.shapes),small:Math.min(...l.map(x=>x.size))}
}

// A solid from flat shapes. Every edge is shared by exactly two triangles, so slicers accept it
export function solid(shapes,z0,z1){
  const v=[],f=[];
  for(const shape of shapes){
    const rings=shape.map((r,i)=>{let p=r.map(([x,y])=>new Vector2(-x,y));if(ShapeUtils.isClockWise(p)==(i==0))p=p.reverse();return p}); // mirrored: the face lies on the bed
    const n=v.length/3,all=rings.flat(),m=all.length;
    for(const z of[z0,z1])for(const p of all)v.push(p.x,p.y,z);
    // Letters stand on one line. A nudge too small to matter keeps the triangulation from skipping points that lie in a row
    let q=1,flat=[];const nudge=r=>r.map(p=>{const a=q=q*48271%2147483647,b=q=q*48271%2147483647;return new Vector2(p.x+a/2147483647*4e-5,p.y+b/2147483647*4e-5)});
    for(let i=0;i<40&&flat.length!=m+2*rings.length-4;i++)flat=ShapeUtils.triangulateShape(nudge(rings[0]),rings.slice(1).map(nudge));
    for(const[a,b,c]of flat)f.push(n+a,n+c,n+b,n+m+a,n+m+b,n+m+c);
    let o=0;for(const r of rings){r.forEach((_,i)=>{const a=n+o+i,b=n+o+(i+1)%r.length;f.push(a,b,b+m,a,b+m,a+m)});o+=r.length}
  }
  return{v:Float32Array.from(v),f:Uint32Array.from(f)}
}
// ---- Pictures ----
// A picture becomes a map with one colour per 0.1 mm, and each colour becomes a solid. Nothing leaves the browser
const PX=10;
export const lab=(r,g,b)=>{const f=v=>(v/=255)>.04045?((v+.055)/1.055)**2.4:v/12.92;r=f(r);g=f(g);b=f(b);const l=Math.cbrt(.4122*r+.5363*g+.0515*b),m=Math.cbrt(.2119*r+.6807*g+.1074*b),n=Math.cbrt(.0883*r+.2817*g+.63*b);return[.2105*l+.7936*m-.0041*n,1.978*l-2.4286*m+.4506*n,.0259*l+.7828*m-.8087*n]};
export const labOf=c=>{const v=parseInt(c.slice(1),16);return lab(v>>16,v>>8&255,v&255)};
const far=(a,b)=>(a[0]-b[0])**2+(a[1]-b[1])**2+(a[2]-b[2])**2;
// From a colour in the picture to a filament. A pale grey with a hint of blue should become white, not blue
const miss=(q,l)=>{const c=Math.hypot(q[1],q[2]);return far(q,l)+(c<.06?9*Math.max(0,Math.hypot(l[1],l[2])-c-.01)**2:0)};
// Reads a file into a canvas, takes away a plain background and the empty edge
export async function readPicture(file){
  const im=new Image(),url=URL.createObjectURL(file);im.src=url;await im.decode();
  const w0=im.naturalWidth||800,h0=im.naturalHeight||800,k=900/Math.max(w0,h0),w=Math.max(1,Math.round(w0*k)),h=Math.max(1,Math.round(h0*k));
  const c=document.createElement('canvas');c.width=w;c.height=h;const x=c.getContext('2d',{willReadFrequently:true});x.imageSmoothingQuality='high';x.drawImage(im,0,0,w,h);URL.revokeObjectURL(url);
  const d=x.getImageData(0,0,w,h),p=d.data,at=i=>[p[i*4],p[i*4+1],p[i*4+2],p[i*4+3]],near=(i,q)=>{const o=at(i);return Math.abs(o[0]-q[0])+Math.abs(o[1]-q[1])+Math.abs(o[2]-q[2])<48};
  const corners=[0,w-1,w*(h-1),w*h-1],q=at(0);let plain;
  if(q[3]>200&&corners.every(i=>near(i,q))){plain=q;const todo=[...corners],seen=new Uint8Array(w*h);while(todo.length){const i=todo.pop();if(seen[i]||!near(i,q))continue;seen[i]=1;p[i*4+3]=0;const a=i%w;if(a)todo.push(i-1);if(a<w-1)todo.push(i+1);if(i>=w)todo.push(i-w);if(i<w*(h-1))todo.push(i+w)}x.putImageData(d,0,0)}
  let l=w,r=-1,t=h,b=-1;for(let i=0;i<w*h;i++)if(p[i*4+3]>60){const a=i%w,e=i/w|0;l=Math.min(l,a);r=Math.max(r,a);t=Math.min(t,e);b=Math.max(b,e)}
  if(r<0)throw Error('empty');
  const o=document.createElement('canvas');o.width=r-l+1;o.height=b-t+1;o.getContext('2d').drawImage(c,-l,-t);o.plain=plain;return o
}
// What a picture needs. palette: every colour there is, have: the ones you own.
// main: colours that fill a visible part of it. bg: the background it stands out most from, or the one you chose if that works
export function studyPicture(m,palette,have,bg){
  const z=400/Math.max(m.width,m.height),w=Math.max(1,Math.round(m.width*z)),h=Math.max(1,Math.round(m.height*z)),c=document.createElement('canvas');c.width=w;c.height=h;const x=c.getContext('2d',{willReadFrequently:true});x.imageSmoothingQuality='high';x.drawImage(m,0,0,w,h);const p=x.getImageData(0,0,w,h).data;
  const labs=palette.map(labOf),n=palette.map(()=>0),blur=palette.map(()=>0),edge=[],on=(a,y)=>a>=0&&y>=0&&a<w&&y<h&&p[(y*w+a)*4+3]>150;let all=0,flat=0;
  // Along an edge two colours blend into a third that is not in the picture, so only even spots count
  const same=(i,j)=>Math.abs(p[i]-p[j])+Math.abs(p[i+1]-p[j+1])+Math.abs(p[i+2]-p[j+2])<30;
  for(let y=0;y<h;y++)for(let a=0;a<w;a++){if(!on(a,y))continue;const i=(y*w+a)*4,q=lab(p[i],p[i+1],p[i+2]);let b=0;labs.forEach((l,j)=>{if(miss(q,l)<miss(q,labs[b]))b=j});blur[b]++;all++;if(on(a-1,y)&&on(a+1,y)&&on(a,y-1)&&on(a,y+1)&&same(i,i-4)&&same(i,i+4)&&same(i,i-w*4)&&same(i,i+w*4)){n[b]++;flat++}
    if(!on(a-3,y)||!on(a+3,y)||!on(a,y-3)||!on(a,y+3))edge.push(q)}
  const use=flat>all*.1?n:blur,sum=use==n?flat:all,main=palette.filter((_,j)=>use[j]>sum*.05).sort((a,b)=>use[palette.indexOf(b)]-use[palette.indexOf(a)]);
  // How well the outline shows: the part of it that differs clearly from the background
  const shows=c=>{const l=labOf(c);return edge.reduce((t,q)=>t+Math.min(far(q,l),.09),0)/edge.length/.09};
  // A plain background was taken away: the sign should have that colour, so it looks like the picture
  if(m.plain){const q=lab(m.plain[0],m.plain[1],m.plain[2]),own=palette.reduce((a,b)=>far(labOf(b),q)<far(labOf(a),q)?b:a);if(!main.includes(own))main.push(own);return{main,own,bg:have.includes(own)?own:[...have].sort((a,b)=>shows(b)-shows(a))[0]}}
  return{main,bg:shows(bg)>.6?bg:[...have].sort((a,b)=>shows(b)-shows(a))[0]}
}
// The picture's own colours, the largest first, at most six: [{c:'#rrggbb',n}]. Shades of the same colour count as one
export function partsOf(m){
  const z=300/Math.max(m.width,m.height),w=Math.max(1,Math.round(m.width*z)),h=Math.max(1,Math.round(m.height*z)),c=document.createElement('canvas');c.width=w;c.height=h;const x=c.getContext('2d',{willReadFrequently:true});x.imageSmoothingQuality='high';x.drawImage(m,0,0,w,h);const p=x.getImageData(0,0,w,h).data;
  const count=even=>{const bins=new Map();let all=0;for(let y=1;y<h-1;y++)for(let a=1;a<w-1;a++){const i=(y*w+a)*4;if(p[i+3]<200)continue;if(even&&[i-4,i+4,i-w*4,i+w*4].some(j=>p[j+3]<200||Math.abs(p[i]-p[j])+Math.abs(p[i+1]-p[j+1])+Math.abs(p[i+2]-p[j+2])>24))continue;const g=p[i]>>3<<10|p[i+1]>>3<<5|p[i+2]>>3,b=bins.get(g)||[0,0,0,0];b[0]++;b[1]+=p[i];b[2]+=p[i+1];b[3]+=p[i+2];bins.set(g,b);all++}return[bins,all]};
  let[bins,all]=count(true);const[every,sum]=count(false);if(all<sum*.1)[bins,all]=[every,sum];
  const list=[...bins.values()].map(([n,r,g,b])=>({n,rgb:[r/n,g/n,b/n].map(Math.round)})).sort((a,b)=>b.n-a.n).map(o=>({...o,q:lab(...o.rgb)}));
  for(let near=.008;;near*=1.5){const out=[];for(const o of list){const t=out.find(t=>far(t.q,o.q)<near);t?t.n+=o.n:out.push({...o})}const big=out.filter(o=>o.n>all*.02).sort((a,b)=>b.n-a.n);if(big.length<=6||near>1)return big.slice(0,6).map(o=>({n:o.n,c:'#'+o.rgb.map(v=>v.toString(16).padStart(2,'0')).join('')}))}
}
// Which filament each of those colours gets: what you chose in s.to, otherwise the closest. No more than four on one sign if it can choose
export function filaments(s){
  const labs=s.have.map(labOf),q=s.parts.map(p=>labOf(p.c)),own=s.parts.map((p,i)=>s.to?.[i]?s.have.indexOf(s.to[i]):-1),bg=s.have.indexOf(s.bg),pick=[...new Set([bg,...own.filter(j=>j>=0)])],
    cost=(i,j)=>miss(q[i],labs[j])+(j==bg&&far(q[i],labs[j])>.006?.1:0); // what gets the colour of the background disappears
  while(pick.length<Math.min(4,s.have.length)){let best=-1,low=1e9;s.have.forEach((_,j)=>{if(pick.includes(j))return;let e=0;s.parts.forEach((p,i)=>{if(own[i]<0)e+=p.n*Math.min(cost(i,j),...pick.map(k=>cost(i,k)))});if(e<low-1e-9){low=e;best=j}});pick.push(best)}
  // One at a time can end up with the wrong four, so try to swap each of them
  const all=l=>s.parts.reduce((e,p,i)=>own[i]<0?e+p.n*Math.min(...l.map(k=>cost(i,k))):e,0),fixed=new Set([bg,...own]);
  for(let more=true;more;){more=false;for(let a=0;a<pick.length;a++)if(!fixed.has(pick[a]))for(let j=0;j<labs.length;j++){if(pick.includes(j))continue;const l=pick.map((k,i)=>i==a?j:k);if(all(l)<all(pick)-1e-9){pick.splice(0,pick.length,...l);more=true}}}
  return s.parts.map((p,i)=>s.have[own[i]>=0?own[i]:pick.reduce((a,b)=>cost(i,b)<cost(i,a)?b:a)])
}
// Paints a sign of any size as a map with one colour per 0.1 mm. edge: its outline. clip: what the picture stays inside.
// room: where the picture goes [x0,x1,y0,y1]. colors: the background first. over: [[colour,draw]], drawn on top in order.
// Returns {map,thin}: map holds the number of a colour, 255 outside the sign. thin: how much of the picture is too thin to print
export const pen=x=>shapes=>{x.beginPath();for(const p of shapes)for(const r of p){r.forEach((q,i)=>i?x.lineTo(...q):x.moveTo(...q));x.closePath()}x.fill('evenodd')};
export function paint(s,{W,H,edge,clip,room,colors,over}){
  const NX=W*PX|0,NY=H*PX|0,N=NX*NY,c=document.createElement('canvas');c.width=NX;c.height=NY;const x=c.getContext('2d',{willReadFrequently:true}),flip=()=>x.setTransform(PX,0,0,-PX,NX/2,NY/2);
  const map=new Uint8Array(N);let gone=0,edges=0;
  if(s.picture){
    // 1: the picture, to find its colours. Enlarged, it is cut off by the border and by the text
    const m=s.picture,[x0,x1,y0,y1]=room,k=Math.min((x1-x0)/m.width,(y1-y0)/m.height)*(s.zoom||1);flip();x.imageSmoothingQuality='high';x.save();
    for(const r of clip){x.beginPath();r.forEach((q,i)=>i?x.lineTo(...q):x.moveTo(...q));x.clip()}
    x.translate((x0+x1)/2+(s.dx||0),(y0+y1)/2+(s.dy||0));x.scale(1,-1);x.drawImage(m,-m.width*k/2,-m.height*k/2,m.width*k,m.height*k);x.restore();
    const p=x.getImageData(0,0,NX,NY).data,part=s.parts.map(q=>labOf(q.c)),to=filaments(s).map(c=>colors.indexOf(c)),memo=new Map();
    for(let i=0;i<N;i++){if(p[i*4+3]<=127){map[i]=0;continue}const g=p[i*4]<<16|p[i*4+1]<<8|p[i*4+2];let v=memo.get(g);if(v===undefined){const q=lab(p[i*4],p[i*4+1],p[i*4+2]);v=0;let e=1e9;part.forEach((l,t)=>{const z=far(q,l);if(z<e){e=z;v=to[t]}});memo.set(g,v)}map[i]=v}
    // 2: dots and lines thinner than the nozzle go to the colour around them
    const R=2,sharp=map.slice();for(let turn=0;turn<3;turn++){const was=map.slice();for(let y=R;y<NY-R;y++)for(let a=R;a<NX-R;a++){const i=y*NX+a,n=new Uint8Array(8);for(let q=-R;q<=R;q++)for(let e=-R;e<=R;e++)n[was[i+q*NX+e]]++;let b=was[i];for(let q=0;q<8;q++)if(n[q]>n[b])b=q;map[i]=b}}
    // How much of the picture got lost that way, as a part of its outlines
    for(let y=R;y<NY-R;y++)for(let a=R;a<NX-R;a++){const i=y*NX+a;if(sharp[i]!=map[i])gone++;if(sharp[i]!=sharp[i+1]||sharp[i]!=sharp[i+NX])edges++}
  }
  // 3: border, text and the edge of the plate on top
  const cover=(draw,hit)=>{x.setTransform(1,0,0,1,0,0);x.clearRect(0,0,NX,NY);flip();x.fillStyle=x.strokeStyle='#000';draw(x);const q=x.getImageData(0,0,NX,NY).data;for(let i=0;i<N;i++)if(q[i*4+3]>127==hit[0])map[i]=hit[1]};
  for(const[color,draw]of over)cover(draw,[true,colors.indexOf(color)]);
  cover(x=>pen(x)([[edge]]),[false,255]);
  // 4: two squares may not meet in just a corner, slicers dislike that
  for(let again=true,t=0;again&&t<50;t++){again=false;for(let y=0;y<NY-1;y++)for(let a=0;a<NX-1;a++){const i=y*NX+a,A=map[i],B=map[i+1],C=map[i+NX],D=map[i+NX+1];if(A==D&&A!=B&&A!=C){if(B!=255)map[i+1]=A;else map[i+NX]=A;again=true}else if(B==C&&B!=A&&B!=D){if(A!=255)map[i]=B;else map[i+NX+1]=B;again=true}}}
  return{map,NX,NY,thin:edges?gone/edges:0}
}
// s: {style:'picture',picture,parts,to,name,bg,fg,have}
const maps=new WeakMap();
function pictureMap(s){
  const key=[s.caption,s.border,s.bg,s.fg,s.parts.map(p=>p.c),JSON.stringify(s.to||{}),s.have,s.zoom,s.dx,s.dy].join();const old=maps.get(s);if(old?.key==key&&old.picture==s.picture)return old;
  const text=letters(s.caption||'').length?line(s.caption,5.4,-8,25,5.4).shapes:[],full=s.border===false,y1=full?10.9:9.1,y0=text.length?-2.1:-y1,wide=full?29:25.4;
  const colors=[...new Set([s.bg,...filaments(s),...full&&!text.length?[]:[s.fg]])],top=[...frame(s),...text];
  const out={key,picture:s.picture,colors,...paint(s,{W,H,edge:EDGE,colors,room:[-wide/2,wide/2,y0,y1],clip:[full?EDGE:IN,...text.length?[[[-W/2,y0],[W/2,y0],[W/2,y0+H],[-W/2,y0+H]]]:[]],over:top.length?[[s.fg,x=>pen(x)(top)]]:[]})};maps.set(s,out);return out
}
// The outlines of one colour in the map
export function trace(map,v,NX=W*PX|0,NY=H*PX|0){
  const region=new Int32Array(NX*NY),shapes=[];
  const at=(a,y)=>a>=0&&y>=0&&a<NX&&y<NY&&map[y*NX+a]==v;
  for(let s=0;s<NX*NY;s++)if(map[s]==v&&!region[s]){
    const id=shapes.length+1,todo=[s],next=new Map(),put=(x0,y0,x1,y1)=>next.set(y0*(NX+1)+x0,y1*(NX+1)+x1);region[s]=id;
    while(todo.length){const i=todo.pop(),a=i%NX,y=i/NX|0;
      for(const[e,q,j]of[[a-1,y,i-1],[a+1,y,i+1],[a,y-1,i-NX],[a,y+1,i+NX]])if(at(e,q)&&!region[j]){region[j]=id;todo.push(j)}
      if(!at(a,y-1))put(a,y,a+1,y);if(!at(a+1,y))put(a+1,y,a+1,y+1);if(!at(a,y+1))put(a+1,y+1,a,y+1);if(!at(a-1,y))put(a,y+1,a,y)}
    const rings=[];while(next.size){const first=next.keys().next().value;let k=first,r=[];do{const n=next.get(k);next.delete(k);r.push([k%(NX+1),k/(NX+1)|0]);k=n}while(k!=first);
      r=r.filter((q,i)=>{const a=r[(i||r.length)-1],b=r[(i+1)%r.length];return(q[0]-a[0])*(b[1]-q[1])!=(q[1]-a[1])*(b[0]-q[0])});
      let area=0;r.forEach((q,i)=>{const b=r[(i+1)%r.length];area+=q[0]*b[1]-b[0]*q[1]});rings.push([area,r.map(([a,y])=>[a/PX-NX/PX/2,NY/PX/2-y/PX])])}
    rings.sort((a,b)=>Math.abs(b[0])-Math.abs(a[0]));shapes.push(rings.map(r=>r[1]))}
  return shapes
}
const frame=s=>s.border===false?[]:[[OUT,IN]];
const isPicture=s=>s.style=='picture'&&s.picture;
export const thin=s=>isPicture(s)?pictureMap(s).thin:0;
export const colorsOf=s=>isPicture(s)?pictureMap(s).colors:[s.bg,s.fg];

// The solids of a sign: the back, then one for each colour of the face
export function solids(s,rest=s.bg){
  const list=[{...back,name:'Back',color:rest}];
  if(isPicture(s)){const{map,colors}=pictureMap(s);colors.forEach((color,i)=>{const t=trace(map,i);if(t.length)list.push({...solid(t,0,INK),name:'Colour '+(i+1),color})});return list}
  const{shapes}=layout(s),holes=shapes.map(p=>p[0]),islands=shapes.flatMap(p=>p.slice(1).map(h=>[h]));
  const ink=[...frame(s),...shapes],face=s.border===false?[[EDGE,...holes],...islands]:[[EDGE,OUT],[IN,...holes],...islands];
  list.push({...solid(face,0,INK),name:'Face',color:s.bg});if(ink.length)list.push({...solid(ink,0,INK),name:'Text',color:s.fg});return list
}
export function drawMap(canvas,{map,colors,NX,NY}){
  const x=canvas.getContext('2d'),c=document.createElement('canvas');c.width=NX;c.height=NY;const y=c.getContext('2d'),d=y.createImageData(NX,NY),v=colors.map(h=>parseInt(h.slice(1),16));
  for(let i=0;i<map.length;i++){const q=v[map[i]==255?0:map[i]];d.data.set([q>>16,q>>8&255,q&255,255],i*4)}y.putImageData(d,0,0);x.setTransform(1,0,0,1,0,0);x.drawImage(c,0,0,canvas.width,canvas.height)
}
// Flat drawing for the list
export function draw(canvas,s){
  const x=canvas.getContext('2d');
  if(isPicture(s))return drawMap(canvas,pictureMap(s));
  const k=canvas.width/W;x.setTransform(k,0,0,-k,canvas.width/2,canvas.height/2);x.fillStyle=s.bg;x.fillRect(-W/2,-H/2,W,H);x.fillStyle=s.fg;x.beginPath();
  for(const p of[...frame(s),...layout(s).shapes])for(const r of p){r.forEach((q,i)=>i?x.lineTo(...q):x.moveTo(...q));x.closePath()}x.fill('evenodd')
}

// ---- The project file ----
const CRC=Uint32Array.from({length:256},(_,n)=>{for(let k=0;k<8;k++)n=n&1?0xedb88320^n>>>1:n>>>1;return n});
const crc=b=>{let c=-1;for(const x of b)c=CRC[(c^x)&255]^c>>>8;return~c>>>0};
async function zip(files){
  const out=[],dir=[];let at=0;
  const head=(sig,list)=>{const b=new DataView(new ArrayBuffer(list.reduce((a,[n])=>a+n,4)));b.setUint32(0,sig,true);let o=4;for(const[n,x]of list){n==2?b.setUint16(o,x,true):b.setUint32(o,x,true);o+=n}return new Uint8Array(b.buffer)};
  for(const[name,text]of Object.entries(files)){
    const n=new TextEncoder().encode(name),raw=new TextEncoder().encode(text);let data=raw,how=0;
    try{data=new Uint8Array(await new Response(new Blob([raw]).stream().pipeThrough(new CompressionStream('deflate-raw'))).arrayBuffer());how=8}catch{}
    const same=[[2,20],[2,2048],[2,how],[2,0],[2,0x5b9b],[4,crc(raw)],[4,data.length],[4,raw.length],[2,n.length],[2,0]];
    const h=head(0x04034b50,same);out.push(h,n,data);
    dir.push(head(0x02014b50,[[2,20],...same,[2,0],[2,0],[2,0],[4,0],[4,at]]),n);at+=h.length+n.length+data.length}
  const size=dir.reduce((a,b)=>a+b.length,0),count=Object.keys(files).length;
  return new Blob([...out,...dir,head(0x06054b50,[[2,0],[2,0],[2,count],[2,count],[4,size],[4,at],[2,0]])],{type:'model/3mf'})
}
const esc=t=>t.replace(/[&<>"]/g,c=>`&#${c.charCodeAt(0)};`);
export const label=s=>letters(s.style=='picture'?s.caption||'':`${s.top} ${s.name}`).join('')||(s.style=='picture'?'Picture':'Sign');
// Which colours the plate uses, in the order you have them. The one used most is also used for the backs
export function plan(signs,have){
  const n={};for(const s of signs)colorsOf(s).forEach((c,i)=>n[c]=(n[c]||0)+(i?1:1.01));
  const colors=have.filter(c=>n[c]);return{colors,back:[...colors].sort((a,b)=>n[b]-n[a])[0]}
}
export async function project(signs,have){
  const{back:rest}=plan(signs,have),cols=Math.min(5,Math.ceil(Math.sqrt(signs.length))),rows=Math.ceil(signs.length/cols);
  return write(signs.map((s,i)=>({name:label(s),solids:solids(s,rest),x:128+(i%cols-(cols-1)/2)*34,y:128-((i/cols|0)-(rows-1)/2)*27})),have,rest,'TinyBus signs',{wall_loops:3,sparse_infill_density:'100%',sparse_infill_pattern:'zig-zag',enable_support:0})
}
// list: [{name,solids,x,y}]. have: colours in the order of the filaments in Bambu Studio. set: print settings for every sign.
// The file only names filament numbers, so it keeps the printer you have chosen
export async function write(list,have,rest,title,set){
  let id=1,res='',items='',conf='',inst='';
  for(const{name:label,solids:o,x,y}of list){
    let comp='',parts='';
    for(const{v,f,name,color:c}of o){
      let a='',b='';for(let j=0;j<v.length;j+=3)a+=`<vertex x="${+v[j].toFixed(4)}" y="${+v[j+1].toFixed(4)}" z="${+v[j+2].toFixed(4)}"/>`;for(let j=0;j<f.length;j+=3)b+=`<triangle v1="${f[j]}" v2="${f[j+1]}" v3="${f[j+2]}"/>`;
      res+=`<object id="${id}" type="model"><mesh><vertices>${a}</vertices><triangles>${b}</triangles></mesh></object>\n`;comp+=`<component objectid="${id}"/>`;
      parts+=`<part id="${id}" subtype="normal_part"><metadata key="name" value="${name}"/><metadata key="extruder" value="${have.indexOf(c)+1}"/></part>\n`;id++}
    res+=`<object id="${id}" type="model"><components>${comp}</components></object>\n`;items+=`<item objectid="${id}" transform="1 0 0 0 1 0 0 0 1 ${x} ${y} 0" printable="1"/>\n`;
    conf+=`<object id="${id}"><metadata key="name" value="${esc(label)}"/><metadata key="extruder" value="${have.indexOf(rest)+1}"/>${Object.entries(set).map(([k,v])=>`<metadata key="${k}" value="${v}"/>`).join('')}\n${parts}</object>\n`;
    inst+=`<model_instance><metadata key="object_id" value="${id}"/><metadata key="instance_id" value="0"/></model_instance>\n`;id++}
  const xml='<?xml version="1.0" encoding="UTF-8"?>\n';
  return zip({'[Content_Types].xml':xml+'<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/></Types>',
    '_rels/.rels':xml+'<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Target="/3D/3dmodel.model" Id="rel-1" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>',
    '3D/3dmodel.model':xml+`<model unit="millimeter" xml:lang="en-US" xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02" xmlns:BambuStudio="http://schemas.bambulab.com/package/2021">\n<metadata name="Application">BambuStudio-02.00.00.00</metadata>\n<metadata name="BambuStudio:3mfVersion">1</metadata>\n<metadata name="Title">${esc(title)}</metadata>\n<resources>\n${res}</resources>\n<build>\n${items}</build>\n</model>`,
    'Metadata/model_settings.config':xml+`<config>\n${conf}<plate><metadata key="plater_id" value="1"/><metadata key="plater_name" value="${esc(title)}"/>\n${inst}</plate>\n</config>`})
}
