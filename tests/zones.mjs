// Checks the time zone rules from web/page.html against the real clock for every time zone. Run: node tests/zones.mjs
import fs from 'node:fs';
const src = fs.readFileSync(new URL('../web/page.html', import.meta.url), 'utf8').split('//zone')[1].split('//end')[0];
const zoneRules = new Function(src + ';return zoneRules')();
const D = 864e5;
const when = (y, [m, w, wd, s]) => { // local clock time of the change
  let d;
  if (w == 5) { d = new Date(Date.UTC(y, m, 0)); while (d.getUTCDay() != wd) d = new Date(+d - D); }
  else { d = new Date(Date.UTC(y, m - 1, 1)); while (d.getUTCDay() != wd) d = new Date(+d + D); d = new Date(+d + (w - 1) * 7 * D); }
  return +d + s * 1e3;
};
const offset = (z, ms) => {
  if (z.std == z.dst) return z.std;
  const y = new Date(ms + z.std * 6e4).getUTCFullYear();
  const a = when(y, z.start) - z.std * 6e4, b = when(y, z.end) - z.dst * 6e4;
  return (a < b ? ms >= a && ms < b : ms >= a || ms < b) ? z.dst : z.std;
};
const wrong = [];
let n = 0;
for (const tz of Intl.supportedValuesOf('timeZone')) {
  n++;
  const z = zoneRules(tz), f = new Intl.DateTimeFormat('en-US', { timeZone: tz, hourCycle: 'h23', year: 'numeric', month: 'numeric', day: 'numeric', hour: 'numeric', minute: 'numeric' });
  let bad = 0;
  for (let ms = Date.now(); ms < Date.now() + 4 * 365 * D; ms += 3 * 36e5) {
    const p = {}; for (const x of f.formatToParts(ms)) p[x.type] = +x.value;
    if (Math.round((Date.UTC(p.year, p.month - 1, p.day, p.hour, p.minute) - Math.floor(ms / 6e4) * 6e4) / 6e4) != offset(z, ms)) bad++;
  }
  if (bad) wrong.push(tz + ' ' + JSON.stringify(z));
}
console.log(n, 'zones,', wrong.length, 'not exact'); wrong.forEach(x => console.log(' ', x));
for (const tz of ['Europe/Oslo', 'America/New_York', 'Australia/Sydney', 'America/Nuuk', 'Asia/Tokyo']) console.log(tz, JSON.stringify(zoneRules(tz)));
