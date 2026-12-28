// The README / ficsit.app banner, the 1024px logo and the two line-ups (docs/media), from make-models.py's "renders".
// Run: node scripts/make-banner.mjs   (see brand.mjs for what it needs)
import {banner, draw, lineup, logo} from './brand.mjs';
const render = n => `docs/media/render-${n}.png`;
const ink = '#07494F';
// All to one scale: seen from a corner, a container is as wide as its width and length together, in metres.
const SPAN = {half: 10, standard: 15, tall: 15, double: 20, vault: 20, splitter: 20, collector: 20, silo: 20};
const toScale = (cards, scale) => lineup(ink, cards.map(([n, name, ...notes]) => [render(n), name, notes, {width: SPAN[n] * scale, cell: SPAN[n] * scale + 8}]), {columns: 5, picture: 400});
await draw({
  'banner.png': banner({name: 'Hyperstorage', tagline: 'Additional storage options with advanced rules', floor: '#9ADBD5', ink,
    models: [[render('silo'), 72, 16, 74], [render('splitter'), 0, 10, 88], [render('vault'), 132, 8, 88], [render('half'), 74, -4, 46]]}),
  'logo.png': logo([[render('silo'), 58, 12, 62], [render('vault'), 0, 0, 82]]),
  'lineup-standard.png': toScale([['half', 'Half', '24 stacks', '1 in, 1 out'], ['standard', 'Standard', '48 stacks', '1 in, 1 out'], ['tall', 'Tall', '96 stacks', '2 in, 2 out'],
    ['double', 'Double', '96 stacks', '2 in, 2 out'], ['vault', 'Vault', '200 stacks', '4 in, 4 out']], 8.5),
  'lineup-specialty.png': toScale([['splitter', 'Splitter Vault', '200 stacks', '1 in, 4 out'], ['collector', 'Collector Vault', '200 stacks', '4 in, 1 out'],
    ['silo', 'Silo', '1,000,000 of one item', '2 in, 2 out']], 11),
});
