// Optional browser integration test. Uses an installed playwright-core module.
const assert = require('node:assert/strict');
const http = require('node:http');
const fs = require('node:fs');
const { chromium } = require(process.env.PLAYWRIGHT_MODULE || 'playwright-core');

(async () => {
  const fixture = Buffer.alloc(2 * 1024 * 1024, 0x5a);
  const source = http.createServer((req, res) => {
    const match = /^bytes=(\d+)-(\d*)$/.exec(req.headers.range || '');
    const start = match ? Number(match[1]) : 0;
    const end = match && match[2] ? Number(match[2]) : fixture.length - 1;
    const headers = { 'Content-Type': 'application/octet-stream', 'Content-Length': end - start + 1, ETag: '"ui-test"' };
    if (match) headers['Content-Range'] = `bytes ${start}-${end}/${fixture.length}`;
    res.writeHead(match ? 206 : 200, headers);
    res.end(fixture.subarray(start, end + 1));
  });
  await new Promise(resolve => source.listen(0, '127.0.0.1', resolve));
  const browser = await chromium.launch({ executablePath: process.env.CHROMIUM_PATH || '/usr/bin/chromium', headless: true, args: ['--no-sandbox'] });
  try {
    const page = await browser.newPage({ viewport: { width: 1280, height: 900 } });
    const errors = [];
    page.on('pageerror', e => errors.push(e.message));
    await page.goto('http://127.0.0.1:8130');
    await page.waitForLoadState('networkidle');
    await page.locator('#folder option').first().waitFor({ state: 'attached' });
    assert.match(await page.locator('#connection').textContent(), /Modo de desenvolvimento/);
    fs.mkdirSync('build/screenshots', { recursive: true });
    await page.screenshot({ path: 'build/screenshots/downloads-desktop.png', fullPage: true });
    await page.getByRole('button', { name: 'Downloads', exact: true }).click();
    await page.locator('#url').fill(`http://127.0.0.1:${source.address().port}/browser-test.bin`);
    await page.getByRole('button', { name: 'Iniciar download', exact: true }).click();
    await page.getByText('Concluído', { exact: true }).waitFor({ timeout: 15000 });
    await page.getByRole('button', { name: 'PKGs Baixados', exact: true }).click();
    await page.locator('#entries').getByText('browser-test.bin', { exact: true }).waitFor();
    page.once('dialog', d => d.accept('pasta-do-teste'));
    await page.getByRole('button', { name: 'Nova pasta', exact: true }).click();
    await page.getByRole('button', { name: 'pasta-do-teste /', exact: true }).waitFor();
    await page.getByRole('button', { name: 'pasta-do-teste /', exact: true }).click();
    await page.getByText('Esta pasta está vazia.', { exact: true }).waitFor();
    await page.getByRole('button', { name: 'Salvar downloads aqui', exact: true }).click();
    assert.match(await page.locator('#folder').inputValue(), /pasta-do-teste$/);
    await page.setViewportSize({ width: 390, height: 844 });
    await page.screenshot({ path: 'build/screenshots/downloads-mobile.png', fullPage: true });
    assert.equal(await page.evaluate(() => document.documentElement.scrollWidth <= window.innerWidth), true);
    await page.getByRole('button', { name: 'PKGs Baixados', exact: true }).click();
    await page.getByRole('button', { name: 'Pasta anterior', exact: true }).click();
    await page.locator('#entries').getByText('browser-test.bin', { exact: true }).waitFor();
    const file = page.locator('.file').filter({ hasText: 'browser-test.bin' });
    page.once('dialog', d => d.accept());
    await file.getByRole('button', { name: 'Excluir', exact: true }).click();
    await page.locator('#entries').getByText('browser-test.bin', { exact: true }).waitFor({ state: 'detached' });
    assert.deepEqual(errors, []);
    // Isolate the UI response to a storage query refused by the console.
    const spacePage = await browser.newPage({ viewport: { width: 390, height: 844 } });
    await spacePage.route('**/api/fs/roots', route => route.fulfill({
      contentType: 'application/json',
      body: JSON.stringify({ roots: [{ path: '/data/ps4dm/downloads', free: -1, total: -1, space_error: 'permission_denied' }] }),
    }));
    await spacePage.goto('http://127.0.0.1:8130');
    await spacePage.getByRole('button', { name: 'Downloads', exact: true }).click();
    await spacePage.getByText('O console não permitiu consultar o espaço.', { exact: false }).waitFor();
    assert.match(await spacePage.locator('#folder option').first().textContent(), /espaço indisponível/);
    assert.equal(await spacePage.evaluate(() => document.documentElement.scrollWidth <= window.innerWidth), true);
    await spacePage.close();
    console.log('test_ui: real download, folder creation, destination selection, deletion, mobile layout and JavaScript passed');
  } finally {
    await browser.close();
    source.close();
  }
})().catch(e => { console.error(e); process.exitCode = 1; });
