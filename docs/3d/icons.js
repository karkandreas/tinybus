// Search among the drawings in docs/icons. Everything is on this page's own server, and the words you search for stay in the browser.
// Drawings: Fluent Emoji by Microsoft, MIT. Words: Emojibase, MIT. Made by tools/make_icons.mjs
const at=new URL('../icons/',import.meta.url),files=new Map();
const get=f=>{if(!files.has(f))files.set(f,fetch(new URL(f+'?v=1',at)).then(r=>{if(!r.ok)throw Error(f);return r.json()}).catch(e=>{files.delete(f);throw e}));return files.get(f)};
export const plain=t=>t.toLowerCase().replace(/ø/g,'o').replace(/æ/g,'ae').replace(/ß/g,'ss').normalize('NFD').replace(/[\u0300-\u036f]/g,'').replace(/[^a-z0-9]+/g,' ').trim();
const FIRST='santa-claus cinema lion bus soccer-ball beach-with-umbrella rocket hot-beverage cat-face birthday-cake school sauropod'.split(' ');
let list,top;
// Whole words first, then the start of a word, then a part of one
function score(q,x){let best=0;for(const[words,w]of[[x.names,3],[x.tags,2]])for(const t of words){const s=t==q?9:(' '+t+' ').includes(' '+q+' ')?6:(' '+t).includes(' '+q)?4:q.length>3&&t.includes(q)?1:t.length>3&&q.startsWith(t)&&!t.includes(' ')?1.5:0;if(s)best=Math.max(best,s*10+w)}return best}
export async function search(text,most=24){
  if(!list){const d=await get('index.json');top=d.top;list=d.list.map(([id,group,names,tags])=>({id,group,names:names.split('|'),tags:tags.split('|')}))}
  const q=plain(text);if(!q)return FIRST.map(id=>list.find(x=>x.id==id)).filter(Boolean);
  const words=q.split(' '),hits=[],own=top[q]||(q.length>2&&Object.entries(top).find(([w])=>w.startsWith(q))?.[1])||[];
  for(const x of list){let s=score(q,x);if(!s&&words.length>1){const p=words.map(w=>score(w,x));if(p.every(Boolean))s=Math.min(...p)/2}if(/^(wo)?man-/.test(x.id))s-=5;const o=own.indexOf(x.id);if(o>=0)s=200-o;if(s>0)hits.push([s,x])}
  return hits.sort((a,b)=>b[0]-a[0]).slice(0,most).map(h=>h[1])
}
export const svg=async(x,one)=>`<svg xmlns="http://www.w3.org/2000/svg" width="900" height="900" viewBox="0 0 32 32">${(await get(x.group+(one?'-one':'')+'.json'))[x.id]}</svg>`;
export const file=async(x,one)=>new Blob([await svg(x,one)],{type:'image/svg+xml'});
