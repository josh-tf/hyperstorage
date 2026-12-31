// The diagrams on the wiki's Examples page (docs/wiki/images/example-*.png), from the models' renders and the game's item icons.
// Run: ICONS=<folder of IconDesc_*_256.png> node scripts/wiki-diagrams.mjs   (see brand.mjs for what else it needs)
import {readFileSync} from 'node:fs';
import {draw, load, page} from './brand.mjs';
const ink = '#07494F', W = 804, LIGHT = {white: '#fff', cyan: '#28D7FF', amber: '#FFAA1E', belt: '#8A979C'};
const icon = n => `<img src="data:image/png;base64,${readFileSync(`${process.env.ICONS}/IconDesc_${n}_256.png`).toString('base64')}" style="width:38px;height:38px;vertical-align:middle">`;
const render = n => n.startsWith('Tank') ? `assets/icons/T_Hyperstorage${n}_512.png` : `docs/media/render-${n}.png`;
// A line: its icons, words, and for an output the port's light. In: the arrow points at the model; out: away from it.
const line = ({icons = [], text, note = '', light = 'belt'}, y, out) => {
  const x = out ? 512 : 0, c = LIGHT[light], tip = out ? x + 62 : 288;
  return `<svg class=p style="left:0;top:0;overflow:visible" width=${W} height=1><g stroke="${ink}" stroke-width=10 stroke-linecap=round><path d="M${tip - 58} ${y}H${tip - 9}"/></g><path d="M${tip - 58} ${y}H${tip - 9}" stroke="${c}" stroke-width=6 stroke-linecap=round /><path d="M${tip - 11} ${y - 11}L${tip + 5} ${y}L${tip - 11} ${y + 11}Z" fill="${c}" stroke="${ink}" stroke-width=2 stroke-linejoin=round /></svg>
  <div class=p style="top:${y}px;transform:translateY(-50%);${out ? `left:${x + 78}px;width:${W - x - 78}px` : `left:0;width:218px;text-align:right`};color:${ink};font:750 19px/1.15 Brand"><div style="white-space:nowrap">${icons.map(icon).join('')}</div>${text}${note ? `<div style="font:600 16px/1.2 Brand">${note}</div>` : ''}</div>`;
};
const diagram = (model, name, width, ins, outs, height = 300) => {
  const m = load(render(model)), high = width * m.shape, at = (n, i) => height * (i + .5) / n;
  return page(`<div style="position:relative;height:${height}px;width:${W}px">
    <img class=p src="${m.url}" style="left:${400 - width / 2}px;top:${(height - 40 - high) / 2}px;width:${width}px">
    <div class=p style="left:300px;width:200px;top:${(height - 40 + high) / 2 + 12}px;text-align:center;font:850 24px/1.1 Brand;color:${ink}">${name}</div>
    ${ins.map((l, i) => line(l, at(ins.length, i), false)).join('')}${outs.map((l, i) => line(l, at(outs.length, i), true)).join('')}</div>`);
};
const f = n => `../wiki/images/example-${n}.png`;
await draw({
  [f('sorter')]: diagram('splitter', 'Splitter Vault', 190, [{icons: ['IronPlates', 'IronRods', 'IronScrews', 'Wire', 'Concrete'], text: 'Mixed belt'}],
    [{icons: ['IronPlates'], text: '', light: 'cyan'}, {icons: ['IronRods'], text: '', light: 'cyan'}, {icons: ['IronScrews'], text: '', light: 'cyan'}, {icons: ['Wire'], text: '', light: 'cyan'},
      {icons: ['Concrete'], text: 'Side port: everything else', light: 'amber'}], 330),
  [f('stock')]: diagram('double', 'Double', 190, [{icons: ['IronPlates', 'Concrete', 'Cables'], text: 'Mixed belt'}],
    [{icons: ['IronPlates', 'Concrete', 'Cables'], text: 'Side port: all over 500', note: 'to an AWESOME Sink', light: 'amber'}], 170),
  [f('clean')]: diagram('standard', 'Standard', 170, [{icons: ['IronScrews', 'IronScrews', 'IronPlates', 'IronScrews'], text: 'Screws with stray plates'}],
    [{icons: ['IronScrews'], text: 'To your machines', light: 'white'}, {icons: ['IronPlates'], text: 'Side port: to a sink', light: 'amber'}], 170),
  [f('overflow')]: diagram('tall', 'Tall', 160, [{icons: ['CopperIngot'], text: 'Belt line in'}],
    [{icons: ['CopperIngot'], text: 'Carries on when it is full', light: 'amber'}], 210),
  [f('residue')]: diagram('TankLarge', 'Large Tank', 200, [{icons: ['LiquidHeavyOilResidue_Pipe'], text: 'Heavy Oil Residue', note: 'from your refineries'}],
    [{text: 'Output 1: Always', note: 'to the main use', light: 'white'}, {text: 'Output 2: Above 95%', note: 'to a use that never fills up', light: 'amber'}], 290),
  [f('water')]: diagram('TankLarge', 'Large Tank', 200, [{text: 'Input 1: Always', note: 'byproduct water', light: 'white'}, {text: 'Input 2: Up to 30%', note: 'fresh water', light: 'cyan'}],
    [{text: 'Outputs: Always', note: 'to the refineries', light: 'white'}], 290),
});
