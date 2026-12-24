// Deseneaza iconita aplicatiei cu motorul jocului.  Necesita playwright si Web/zglobi.html.
const { chromium } = require(process.env.PW || 'playwright');
const path = require('path');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage({ viewport: { width: 512, height: 512 }, deviceScaleFactor: 2 });
  await p.addInitScript(() => { window.zgTest = { seed: 5, wide: 1, top: 0, bottom: 0 }; });
  await p.goto('file://' + path.resolve('Web/zglobi.html'));
  await p.waitForFunction('window.zg');
  await p.evaluate(() => {
    const { X, run, draw } = window.zg;
    X.zg_debug(12, 0, 0); X.zg_resize(512, 512, 0, 0);
    for (const [t, x] of [[7, -50], [6, 70], [5, 10], [3, 95]]) { X.zg_debug(2, t, x); run(1.6); }
    run(3); draw();
  });
  await p.screenshot({ path: 'App/Assets.xcassets/AppIcon.appiconset/icon.png' });
  await b.close();
})();
