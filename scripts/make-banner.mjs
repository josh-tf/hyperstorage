// The README / ficsit.app banner, the two lineups and the 1024px logo (docs/media), in the sister mods' style, from make-models.py's "renders".
// Run: node scripts/make-banner.mjs   (needs Playwright's Chromium; OpenSans Bold from FONT)
import {readFile} from 'node:fs/promises';
const env = process.env;
const {chromium} = await import(env.PLAYWRIGHT ?? 'playwright');
const FONT = env.FONT ?? new URL('../../teleportlogistics/assets/vendor/OpenSans/OpenSans-Bold.ttf', import.meta.url).pathname;
const media = new URL('../docs/media/', import.meta.url).pathname;
const b64 = async p => (await readFile(p)).toString('base64');
const img = Object.fromEntries(await Promise.all(['half', 'standard', 'tall', 'double', 'vault', 'splitter', 'collector', 'silo'].map(async n => [n, `data:image/png;base64,${await b64(media + `render-${n}.png`)}`])));
// All to one scale: seen from a corner, a container is as wide as its width and length together, in metres.
const SPAN = {half: 10, standard: 15, tall: 15, double: 20, vault: 20, splitter: 20, collector: 20, silo: 20};
const at = (n, scale, right, bottom) => `<img src="${img[n]}" style="position:absolute;right:${right}px;bottom:${bottom}px;width:${SPAN[n] * scale}px">`;
const lineup = (cards, scale) => `<div style="height:100%;display:flex;flex-wrap:wrap;align-items:flex-end;align-content:space-evenly;justify-content:center;gap:0 14px;padding:10px 10px 14px">${cards.map(([n, name, holds, belts]) =>
  `<div style="width:270px;text-align:center;white-space:nowrap"><img src="${img[n]}" style="width:${SPAN[n] * scale}px">
  <div style="font:700 16px Plate;color:#ebf0ff;margin-top:10px">${name}</div><div style="font:700 12px Plate;color:#9fb3c3;margin-top:3px">${holds}</div>
  <div style="font:700 12px Plate;color:#28d7ff;margin-top:3px">${belts}</div></div>`).join('')}</div>`;
const css = `@font-face{font-family:Plate;src:url(data:font/ttf;base64,${await b64(FONT)});font-weight:700}
*{box-sizing:border-box}body{margin:0;overflow:hidden;font-family:Arial,sans-serif;
background:#1a2733;background-image:linear-gradient(rgba(255,255,255,.06) 1px,transparent 1px),linear-gradient(90deg,rgba(255,255,255,.06) 1px,transparent 1px),linear-gradient(rgba(255,255,255,.025) 1px,transparent 1px),linear-gradient(90deg,rgba(255,255,255,.025) 1px,transparent 1px);background-size:100px 100px,100px 100px,20px 20px,20px 20px}
img{filter:drop-shadow(0 14px 18px rgba(0,0,0,.45))}.t{font:700 57px/1 Plate;color:#f2f4f6;text-shadow:0 4px 10px #0009;position:absolute;width:100%}`;
// The bar under the title: the port lights, white for anything, cyan for chosen items, amber for Leftovers.
const pages = {
  'banner.png': [1600, 400, `<div style="position:relative;height:100%;padding:0 90px;display:flex;align-items:center">
    <div><div style="font:700 14px Plate;letter-spacing:.3em;color:#7f97aa;margin-bottom:18px">SCHEMATIC // STORAGE</div>
      <div style="font:700 82px/1 Plate;letter-spacing:.045em;color:#f2f4f6">HYPERSTORAGE</div>
      <div style="white-space:nowrap;font-size:26px;color:#c9d6e0;margin-top:20px">Storage in eight sizes, with rules for every port.</div>
      <div style="height:6px;width:340px;margin-top:22px;border-radius:3px;background:linear-gradient(90deg,#f2f4f6,#28d7ff,#ffaa1e)"></div></div>
    ${at('collector', 9.6, 570, 158)}${at('splitter', 9.6, 392, 158)}${at('vault', 9.6, 214, 158)}${at('silo', 9.6, 26, 70)}
    ${at('double', 9.6, 640, 22)}${at('tall', 9.6, 490, 22)}${at('standard', 9.6, 330, 22)}${at('half', 9.6, 222, 22)}</div>`],
  'lineup-standard.png': [860, 580, lineup([['half', 'Half', '24 stacks', '1 in, 1 out'], ['standard', 'Standard', '48 stacks', '1 in, 1 out'], ['tall', 'Tall', '96 stacks', '2 in, 2 out'],
    ['double', 'Double', '96 stacks', '2 in, 2 out'], ['vault', 'Vault', '200 stacks', '4 in, 4 out']], 11)],
  'lineup-specialty.png': [860, 430, lineup([['splitter', 'Splitter Vault', '200 stacks', '1 in, 4 out'], ['collector', 'Collector Vault', '200 stacks', '4 in, 1 out'],
    ['silo', 'Silo', '1,000,000 of one item', '2 in, 2 out']], 11)],
  'logo.png': [512, 512, `<div style="position:relative;height:100%;text-align:center"><div class=t style="top:26px">HYPERSTORAGE</div>
    <img src="${img.silo}" style="position:absolute;right:14px;top:98px;height:330px"><img src="${img.vault}" style="position:absolute;left:14px;bottom:78px;width:300px">
    <div class=t style="bottom:24px;font-size:34px;white-space:nowrap">RULES FOR EVERY PORT</div></div>`],
};
const browser = await chromium.launch(env.CHROME ? {executablePath: env.CHROME} : {});
await Promise.all(Object.entries(pages).map(async ([name, [width, height, body]]) => {
  const page = await browser.newPage({viewport: {width, height}, deviceScaleFactor: 2});
  await page.setContent(`<style>${css}body{width:${width}px;height:${height}px}</style>${body}`);
  await page.evaluate(() => document.fonts.ready);
  await page.screenshot({path: media + name});
}));
await browser.close();
console.log(Object.keys(pages).join(', '), 'written');
