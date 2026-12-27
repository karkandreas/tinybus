// Makes docs/icons: drawings from Fluent Emoji (MIT) and search words from Emojibase (MIT).
// npm i @iconify-json/fluent-emoji-flat @iconify-json/fluent-emoji-high-contrast emojibase-data svgo
// node make_icons.mjs OUTDIR [skip.json]   (icon_words.json, next to it, holds our own words: the first drawings to show for zoo, cinema and so on)
import fs from'fs';import{optimize}from'svgo';
const out=process.argv[2],skip=new Set(process.argv[3]?JSON.parse(fs.readFileSync(process.argv[3])):[]),J=p=>JSON.parse(fs.readFileSync('node_modules/'+p));
const flat=J('@iconify-json/fluent-emoji-flat/icons.json'),mono=J('@iconify-json/fluent-emoji-high-contrast/icons.json'),chars=J('@iconify-json/fluent-emoji-flat/chars.json');
const L=['en','nb','es','de'].map(l=>new Map(J(`emojibase-data/${l}/data.json`).map(e=>[e.hexcode.toLowerCase().replace(/-?fe0f/g,''),e])));
const NO=/pistol|gun|bomb|knife|dagger|sword|cigarette|syringe|coffin|drop-of-blood|middle-finger|headstone|funeral|skin|^(one|two|three|four|five|six|seven|eight|nine|ten|eleven|twelve)-(o-clock|thirty)|japanese|squared|button|input-|-oclock$|-thirty$|keycap/;
const EXTRA=JSON.parse(fs.readFileSync(new URL('icon_words.json',import.meta.url)));
const plain=t=>t.toLowerCase().replace(/ø/g,'o').replace(/æ/g,'ae').replace(/ß/g,'ss').normalize('NFD').replace(/[\u0300-\u036f]/g,'').replace(/[^a-z0-9]+/g,' ').trim();
const min=b=>optimize(`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 32">${b}</svg>`,{floatPrecision:1,multipass:true,plugins:[{name:'preset-default',params:{overrides:{cleanupIds:false}}}]}).data.replace(/^<svg[^>]*>|<\/svg>$/g,'');
const by={};for(const[h,n]of Object.entries(chars)){(by[n]??=[]).push(h.replace(/-?fe0f/g,''))}
const list=[],packs={},ones={},miss=[];
for(const n of Object.keys(flat.icons)){
  if(/-(dark|light|medium|medium-dark|medium-light)$/.test(n)&&flat.icons[n.replace(/-(medium-)?(dark|light|medium)$/,'')])continue;
  if(NO.test(n)||skip.has(n)||!mono.icons[n])continue;
  const e=(by[n]||[]).map(h=>L.map(m=>m.get(h))).find(x=>x[0]);if(!e){miss.push(n);continue}
  if(/^(1f91e|1f595)/.test(e[0].hexcode.toLowerCase()))continue;
  const g=e[0].group??9,names=[...new Set([n.replace(/-/g,' '),...e.filter(Boolean).map(x=>plain(x.label))])],tags=[...new Set([...e.filter(Boolean).flatMap(x=>(x.tags||[]).map(plain))])].filter(t=>t&&!names.includes(t));
  const b=min(flat.icons[n].body);if(/url\(/.test(b))continue;
  list.push([n,g,names.join('|'),tags.join('|'),e[0].order]);(packs[g]??={})[n]=b;(ones[g]??={})[n]=min(mono.icons[n].body);
}
for(const v of Object.values(EXTRA))for(const n of v.split(' '))if(!list.some(x=>x[0]==n))console.log('extra not found:',n);
list.sort((a,b)=>(a[4]??1e9)-(b[4]??1e9));fs.rmSync(out,{recursive:true,force:true});fs.mkdirSync(out,{recursive:true});
fs.writeFileSync(out+'/index.json',JSON.stringify({top:Object.fromEntries(Object.entries(EXTRA).flatMap(([k,v])=>k.split(',').map(w=>[plain(w),v.split(' ').filter(n=>list.some(x=>x[0]==n))]))),list:list.map(x=>x.slice(0,4))}));
for(const g in packs){fs.writeFileSync(`${out}/${g}.json`,JSON.stringify(packs[g]));fs.writeFileSync(`${out}/${g}-one.json`,JSON.stringify(ones[g]))}
console.log(list.length,'icons, no words for',miss.length,miss.slice(0,20).join(' '));
