// The README / ficsit.app banner, the 1024px logo and the line-ups (docs/media), from make-models.py's "renders" and the tanks' icons.
// Run: node scripts/make-banner.mjs   (see brand.mjs for what it needs)
import {banner, draw, lineup, logo} from './brand.mjs';
const render = n => n.startsWith('Tank') ? `assets/icons/T_Hyperstorage${n}_512.png` : `docs/media/render-${n}.png`;
const ink = '#07494F';
// All to one scale: seen from a corner, a container is as wide as its width and length together, in metres.
const SPAN = {half: 10, standard: 15, tall: 15, double: 20, vault: 20, splitter: 20, collector: 20, silo: 20,
  TankSmall: 10, TankLarge: 20, TankSilo: 32, TankMulti: 24, TankOil: 32, TankFuel: 25.5, TankWater: 24, TankGas: 24};
const toScale = (cards, scale, columns = 5) => lineup(ink, cards.map(([n, name, ...notes]) => [render(n), name, notes, {width: SPAN[n] * scale, cell: Math.max(110, SPAN[n] * scale + 8)}]), {columns, picture: 400});
const only = process.argv[2]; // one picture by name, or all
const pages = {
  'banner.png': banner({name: 'Hyperstorage', tagline: 'Additional storage options with advanced rules', floor: '#9ADBD5', ink,
    models: [[render('silo'), 72, 16, 74], [render('splitter'), 0, 10, 88], [render('vault'), 132, 8, 88], [render('half'), 74, -4, 46]]}),
  'logo.png': logo([[render('silo'), 58, 12, 62], [render('vault'), 0, 0, 82]]),
  'lineup-standard.png': toScale([['half', 'Half', '24 stacks', '1 in, 1 out'], ['standard', 'Standard', '48 stacks', '1 in, 1 out'], ['tall', 'Tall', '96 stacks', '2 in, 2 out'],
    ['double', 'Double', '96 stacks', '2 in, 2 out'], ['vault', 'Vault', '200 stacks', '4 in, 4 out']], 8.5),
  'lineup-specialty.png': toScale([['splitter', 'Splitter Vault', '200 stacks', '1 in, 4 out'], ['collector', 'Collector Vault', '200 stacks', '4 in, 1 out'],
    ['silo', 'Item Silo', '1,000,000 of one item', '2 in, 2 out']], 11),
  'lineup-tanks.png': toScale([['TankSmall', 'Small Tank', '400 m³', '1 in, 1 out'], ['TankLarge', 'Large Tank', '5,000 m³', '2 in, 2 out'], ['TankSilo', 'Fluid Silo', '50,000 m³', '2 in, 3 out'],
    ['TankMulti', 'Multi Tank', '4 x 1,250 m³', '4 in, 4 out'], ['TankOil', 'Oil Silo', '25,000 m³', '2 in, 3 out'], ['TankFuel', 'Fuel Silo', '12,000 m³', '2 in, 2 out'],
    ['TankWater', 'Water Tower', '10,000 m³', '1 in, 3 out'], ['TankGas', 'Gas Tank', '10,000 m³', '1 in, 3 out']], 6.7, 4),
  // The support frame a Silo shows under what is stacked on it. The widths make the lower Silos equal.
  'stacking.png': lineup(ink, [['silo', 'On its own', 'No frame needed', 190], ['onvault', 'Under a Vault', 'Support frame appears', 207.5], ['onsilo', 'Under a Silo', 'Support frame appears', 200]]
    .map(([n, name, note, width]) => [render(n), name, note, {width}]), {columns: 3, picture: 520}),
  // Not to one scale, or the Small Tank could not be seen: tanks.py's "stacked".
  'stacking-tanks.png': lineup(ink, [['small', 'Small Tank', 130], ['large', 'Large Tank', 170], ['silo', 'Fluid Silo', 215], ['multi', 'Multi Tank', 190]]
    .map(([n, name, width]) => [render('stacked' + n), name, [], {width, cell: Math.max(150, width - 4)}]), {columns: 4, picture: 600}),
};
await draw(only ? {[only]: pages[only]} : pages);
