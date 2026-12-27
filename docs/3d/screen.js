// Draws the round 240 x 240 screen the same way as the firmware does (tinybus/tinybus_screens.h)
const WHITE='#fff',GREY='#969696',GREEN='#28d25a',YELLOW='#ffc800',RED='#ff2828',FONT={huge:'700 84px TinyRoboto',large:'700 52px TinyRoboto',small:'500 20px TinyRoboto',tiny:'500 16px TinyRoboto'};
export const TEXTS={en:{left:'min to leave',go:'GO NOW',then:'then '},no:{left:'min til du må gå',go:'GÅ NÅ',then:'så '},de:{left:'Min. bis du losmusst',go:'LOS!',then:'dann '},es:{left:'min para irte',go:'¡SAL YA!',then:'luego '}};
export function drawScreen(canvas,s){
  const c=canvas.getContext('2d'),k=canvas.width/240,T=TEXTS[s.lang||'en'];
  c.setTransform(k,0,0,k,0,0);c.fillStyle='#000';c.fillRect(0,0,240,240);c.textAlign='center';c.textBaseline='middle';
  const put=(x,y,f,col,t)=>{c.font=FONT[f];c.fillStyle=col;c.fillText(t,x,y+1)},dot=(x,y,r,col)=>{c.fillStyle=col;c.beginPath();c.arc(x,y,r+.4,0,7);c.fill()};
  const line=(y,col,t,first='small',radius=106)=>{for(const f of first=='small'?['small','tiny']:['tiny']){c.font=FONT[f];const d=Math.abs(y-120)+(f=='small'?8.5:5),room=d>=radius?0:2*Math.sqrt(radius*radius-d*d);
    if(c.measureText(t).width<=room||f=='tiny'){while(t.length>1&&c.measureText(t).width>room)t=t.slice(0,-2)+'…';return put(120,y,f,col,t)}}};
  if(s.list){line(46,GREY,s.stop,'tiny',114);let y=126-(s.list.length-1)*15;
    for(const[time,route,min]of s.list){c.font=FONT.small;const w=c.measureText(time).width;put(17+w/2,y,'small',WHITE,time);c.font=FONT.tiny;const m=c.measureText(min).width;put(223-m/2,y,'tiny',GREY,min);
      let r=route;const from=24+w,max=219-m-from;while(c.measureText(r).width>max)r=r.slice(0,-1);put(from+c.measureText(r).width/2,y,'tiny',WHITE,r);y+=30}return}
  const ring=s.leave>=10?GREEN:s.leave>=4?YELLOW:RED,part=Math.min(1,s.leave/30);
  for(let a=0;a<360;a+=3){const r=(a-90)*Math.PI/180,x=120+112*Math.cos(r),y=120+112*Math.sin(r);s.leave>0&&a<=part*360?dot(x,y,5,ring):dot(x,y,1,'#3c3c3c')}
  line(42,WHITE,s.stop);
  if(s.leave<=0)put(120,98,'large',RED,T.go);else{put(120,92,'huge',ring,String(s.leave));line(138,GREY,T.left)}
  line(163,WHITE,s.route);line(187,GREEN,s.time);line(205,GREY,T.then+s.next,'tiny')}
export const fonts=Promise.all(['500 20px TinyRoboto','700 20px TinyRoboto'].map(f=>document.fonts.load(f,'Å1'))).catch(()=>{});
