// Capturi la dimensiunea iPhone 15 Pro (393x852) din previzualizarea web.
const { chromium } = require(process.env.PW || 'playwright');
const path = require('path');
const out = process.argv[2] || 'build/shots';
const want = process.argv.slice(3);
require('fs').mkdirSync(out, { recursive: true });
const scenes = {
  menu: z => { z.run(7); },
  menu2: z => { z.X.zg_debug(8, 0, 18450); z.run(12); },
  first: z => { z.X.zg_debug(1, 0, 0); z.run(1.2); },
  play: z => { z.X.zg_debug(9, 6, 0); z.X.zg_debug(4, 511, 0); z.X.zg_debug(8, 0, 25300); z.X.zg_debug(1, 0, 0);
    for (const [t, x] of [[8, -70], [7, 60], [6, -40], [5, 90], [4, -100], [3, 20], [2, 60], [1, -20], [0, 100], [3, -90], [1, 40]]) { z.X.zg_debug(2, t, x); z.run(.7); }
    z.X.zg_debug(3, 12840, 0); z.X.zg_debug(5, .62, 0); z.X.zg_debug(10, 3, 1); z.X.zg_debug(11, 30, 0); z.run(1.5); },
  merge: z => { scenes.play(z); z.X.zg_debug(2, 4, -70); z.X.zg_debug(2, 4, -60); z.run(.58); },
  top: z => { z.X.zg_debug(9, 6, 0); z.X.zg_debug(4, 4095, 0); z.X.zg_debug(1, 1, 0);
    for (const [t, x] of [[11, -40], [9, 60], [10, 20]]) { z.X.zg_debug(2, t, x); z.run(1.2); } z.X.zg_debug(5, 1, 0); z.run(.5); },
  target: z => { scenes.play(z); z.X.zg_debug(6, 21, 0); z.run(.4); },
  pause: z => { scenes.play(z); z.X.zg_debug(6, 8, 0); z.run(1); },
  settings: z => { z.run(6); z.X.zg_debug(6, 6, 0); z.run(1); },
  help: z => { z.run(6); z.X.zg_debug(6, 7, 0); z.run(1); },
  over: z => { scenes.play(z); z.X.zg_debug(7, 0, 0); z.run(5); },
  night: z => { z.X.zg_debug(6, 16, 0); scenes.play(z); },
  nightmenu: z => { z.X.zg_debug(6, 16, 0); z.run(9); },
};
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  for (const n of want.length ? want : Object.keys(scenes)) {
    const p = await b.newPage({ viewport: { width: +(process.env.VW || 393), height: +(process.env.VH || 852) }, deviceScaleFactor: 2 });
    p.on('console', m => m.type() === 'error' && console.log(n, m.text()));
    p.on('pageerror', e => console.log(n, e.message));
    await p.addInitScript(l => { window.zgTest = { seed: 77, lang: l, top: innerHeight > 800 ? 59 : 20, bottom: innerHeight > 800 ? 34 : 0 }; }, process.env.LANG2 || 'ro');
    await p.goto('file://' + path.resolve('Web/zglobi.html'));
    await p.waitForFunction('window.zg', { timeout: 20000 });
    await p.evaluate(`(()=>{const scenes={${Object.entries(scenes).map(([k, f]) => k + ':' + f).join(',')}};scenes['${n}'](window.zg);window.zg.draw()})()`);
    await p.screenshot({ path: `${out}/${n}.png` });
    await p.close();
  }
  await b.close();
})();
