// The bus in 3D. The shapes come from the print files (bus.js), the screen is drawn by screen.js
import*as THREE from'../lib/three.module.min.js';
import parts from'./bus.js';
import{drawScreen,fonts}from'./screen.js?v=2';

const bytes=s=>Uint8Array.from(atob(s),c=>c.charCodeAt(0)).buffer;
// How far each part moves when the bus is taken apart, in mm: right, back, up
const AWAY={chassis:[0,0,0],esp:[0,44,0],shell:[0,34,62],front:[0,-58,0],windscreen:[0,-82,0],ring:[0,-98,0],lamps_r:[9,-34,-2],lamps_l:[-9,-34,-2],screen:[0,-15,10],
  street1:[26,34,62],street2:[26,34,62],street3:[26,34,62],street4:[26,34,62],ahead:[-26,34,62],behind:[-26,34,62],rear:[-26,34,62],door1:[-26,34,62],door2:[-26,34,62],door3:[-26,34,62],door4:[-26,34,62]};
const PAINT={chassis:'dark',windscreen:'dark',shell:'body',front:'body',esp:'board'};
// Name, part, and the point the label belongs to
const LABELS=[['Shell','shell',[0,60,70]],['Front','front',[10,8,72]],['Windscreen','windscreen',[0,0,66]],['Screen ring','ring',[0,0,24]],['Round screen','screen',[0,4,68]],['ESP32-C3','esp',[0,72,20]],['Chassis','chassis',[26,30,20]]];

// home: the angle it rests at, and how far it sways
export async function createBus(box,labels,home=[0,.5]){
  const canvas=box.querySelector('canvas'),R=new THREE.WebGLRenderer({canvas,antialias:true,alpha:true});
  R.setPixelRatio(Math.min(devicePixelRatio,2));R.shadowMap.enabled=true;R.shadowMap.type=THREE.PCFSoftShadowMap;R.toneMapping=THREE.NeutralToneMapping;
  const scene=new THREE.Scene(),cam=new THREE.PerspectiveCamera(26,1,50,2500),turn=new THREE.Group(),bus=new THREE.Group();
  bus.rotation.x=-Math.PI/2;bus.position.z=42;turn.add(bus);scene.add(turn);
  scene.add(new THREE.HemisphereLight('#ffffff','#a99a78',2.1));
  const sun=new THREE.DirectionalLight('#fff4e0',2.5);sun.position.set(-75,270,130);sun.castShadow=true;sun.shadow.mapSize.set(2048,2048);sun.shadow.radius=6;sun.shadow.bias=-.0006;sun.shadow.normalBias=.5;
  Object.assign(sun.shadow.camera,{left:-150,right:150,top:150,bottom:-150,near:50,far:600});scene.add(sun);
  const rim=new THREE.DirectionalLight('#cfe0ff',.9);rim.position.set(180,90,-120);scene.add(rim);
  const floor=new THREE.Mesh(new THREE.PlaneGeometry(900,900),new THREE.ShadowMaterial({opacity:.28}));floor.rotation.x=-Math.PI/2;floor.receiveShadow=true;scene.add(floor);

  const pla=c=>new THREE.MeshStandardMaterial({color:c,roughness:.5});
  const paint={body:pla('#3b78cf'),dark:pla('#3a3c42'),trim:pla('#f7c600'),board:pla('#22402f')},mesh={};
  for(const[name,[v,n,i]]of Object.entries(parts)){
    const g=new THREE.BufferGeometry(),p=Float32Array.from(new Int16Array(bytes(v)),x=>x/100);
    g.setAttribute('position',new THREE.BufferAttribute(p,3));g.setAttribute('normal',new THREE.BufferAttribute(new Int8Array(bytes(n)),3,true));g.setIndex(new THREE.BufferAttribute(new Uint16Array(bytes(i)),1));
    const m=mesh[name]=new THREE.Mesh(g,paint[PAINT[name]||'trim']);m.castShadow=m.receiveShadow=true;bus.add(m)}
  const hung=new THREE.Group();hung.matrixAutoUpdate=false;hung.matrix.set(0,0,-1,29.6, -1,0,0,63.05, 0,1,0,47, 0,0,0,1);bus.add(hung);
  // The screen: a blue board with a round glass
  const s=mesh.screen=new THREE.Group(),blue=pla('#1d4fa3'),disc=(r,d,mat,y)=>{const m=new THREE.Mesh(new THREE.CylinderGeometry(r,r,d,64),mat);m.position.set(0,y,43);m.castShadow=true;s.add(m)};
  disc(19,1.6,blue,5);disc(17.8,1.5,new THREE.MeshStandardMaterial({color:'#050507',roughness:.25}),3.5);
  const tab=new THREE.Mesh(new THREE.BoxGeometry(26,1.6,16),blue);tab.position.set(0,5,24.5);s.add(tab);
  const pic=document.createElement('canvas');pic.width=pic.height=720;const tex=new THREE.CanvasTexture(pic);tex.colorSpace=THREE.SRGBColorSpace;tex.anisotropy=8;
  const face=new THREE.Mesh(new THREE.CircleGeometry(16.2,72),new THREE.MeshBasicMaterial({map:tex,toneMapped:false}));face.rotation.x=Math.PI/2;face.position.set(0,2.7,43);s.add(face);bus.add(s);

  const tags=LABELS.map(([t])=>{const e=document.createElement('span');e.textContent=t;labels.append(e);return e});
  const calm=matchMedia('(prefers-reduced-motion:reduce)').matches;
  const now={apart:0,yaw:home[0]+home[1],pitch:.3},want={...now};
  let w=0,h=0,seen=true,dirty=true,still=false,last=0,idle=0;
  const ease=t=>t*t*(3-2*t),v=new THREE.Vector3();
  function render(){
    const t=ease(now.apart);
    for(const k in mesh){const[a,b,c]=AWAY[k];mesh[k].position.set(a*t,b*t,c*t)}
    turn.rotation.y=now.yaw;bus.position.z=42-26*t;
    const aspect=w/h,size=118+t*100,dist=size/2/Math.tan(cam.fov*Math.PI/360)/Math.min(1,aspect*(1.05-.2*t)),y=35+t*20;
    cam.position.set(0,y+Math.sin(now.pitch)*dist,Math.cos(now.pitch)*dist);cam.lookAt(0,y,0);cam.updateMatrixWorld();
    R.render(scene,cam);
    labels.style.opacity=Math.max(0,t*3-2);
    if(t>.6)LABELS.forEach(([,k,p],i)=>{v.set(...p);mesh[k].localToWorld(v).project(cam);tags[i].style.transform=`translate(${((v.x+1)*w/2).toFixed(1)}px,${((1-v.y)*h/2).toFixed(1)}px) translate(-50%,-50%)`});
  }
  function frame(ms){
    requestAnimationFrame(frame);const dt=Math.min(.05,(ms-last)/1000);last=ms;if(!seen||still||!w)return;
    if(!calm&&ms-idle>2500&&want.apart==0)want.yaw+=(home[0]+home[1]*Math.sin(ms/3800)-want.yaw)*dt*.8;
    for(const k in want){const d=want[k]-now[k];if(Math.abs(d)>.0004){now[k]+=calm?d:k=='apart'?Math.sign(d)*Math.min(Math.abs(d),dt/1.5):d*Math.min(1,dt*7);dirty=true}}
    if(dirty){dirty=false;render()}
  }
  const size=new ResizeObserver(()=>{w=box.clientWidth;h=box.clientHeight;if(!w||!h)return;R.setSize(w,h,false);cam.aspect=w/h;cam.updateProjectionMatrix();render()});size.observe(box);
  new IntersectionObserver(e=>{seen=e[0].isIntersecting;dirty=true}).observe(box);
  let grab=null;
  box.addEventListener('pointerdown',e=>{grab=[e.clientX,e.clientY];box.setPointerCapture(e.pointerId);idle=1e12});
  box.addEventListener('pointermove',e=>{if(!grab)return;want.yaw+=(e.clientX-grab[0])*.009;want.pitch=Math.min(1.2,Math.max(-.02,want.pitch+(e.clientY-grab[1])*.006));grab=[e.clientX,e.clientY]});
  for(const n of['pointerup','pointercancel'])box.addEventListener(n,()=>{grab=null;idle=performance.now()+9000});
  box.addEventListener('keydown',e=>{const d={ArrowLeft:-.25,ArrowRight:.25}[e.key];if(d){want.yaw+=d;idle=performance.now()+9000;e.preventDefault()}});
  await fonts;requestAnimationFrame(frame);
  return{show(x){drawScreen(pic,x);tex.needsUpdate=true;dirty=true},color(part,c){paint[part].color.set(c);dirty=true},
    apart(on){want.apart=on?1:0;if(on){want.yaw=-.72;want.pitch=.3}idle=performance.now()+4000},
    // A sign from signs.js in place of the two rear windows on the street side: solids with a colour each, or nothing
    sign(list){hung.clear();for(const k of['street3','street4'])mesh[k].visible=!list;
      for(const{v,f,color}of list||[]){let g=new THREE.BufferGeometry();g.setAttribute('position',new THREE.BufferAttribute(v,3));g.setIndex(new THREE.BufferAttribute(f,1));g=g.toNonIndexed();g.computeVertexNormals();const m=new THREE.Mesh(g,pla(color));m.castShadow=m.receiveShadow=true;hung.add(m)}dirty=true},
    // For making pictures: one exact position, nothing moves by itself
    pose(p){still=true;Object.assign(now,p);render()}}
}
