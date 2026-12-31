// node tests/web_smoke.mjs <site> starts the browser build, enters a fight and reloads the page.
// Needs playwright-core and Chrome. BROWSER_CHANNEL=msedge uses Edge instead.
import { chromium } from "playwright-core";
import assert from "node:assert/strict";
import fs from "node:fs";
import http from "node:http";
import path from "node:path";

const site = path.resolve(process.argv[2] ?? "site");
const files = fs.readdirSync(site, { recursive: true, withFileTypes: true }).filter(f => f.isFile());
for (const f of files) // The limit of Cloudflare Pages.
  assert(fs.statSync(path.join(f.parentPath, f.name)).size < 25 * 1024 * 1024, `${f.name} is too large`);
// index.js lists every packed file. Only files of the repository may be there.
const packed = [...fs.readFileSync(path.join(site, "index.js"), "utf8").matchAll(/["']?filename["']?:\s*["']([^"']+)/g)].map(m => m[1]);
assert(packed.length > 50, "No list of packed files");
for (const name of packed)
  assert.match(name, /^\/(data\/(arena|music)\.json$|assets_custom\/(maps|cast|foes|fonts|heroes|fx|items)\/)/);

const types = { ".html": "text/html", ".js": "text/javascript", ".wasm": "application/wasm" };
const server = http.createServer((request, response) => {
  const name = path.join(site, new URL(request.url, "http://x").pathname.replace(/\/$/, "/index.html"));
  if (!name.startsWith(site) || !fs.existsSync(name)) return response.writeHead(404).end();
  response.writeHead(200, { "content-type": types[path.extname(name)] ?? "application/octet-stream" });
  fs.createReadStream(name).pipe(response);
}).listen(0, "127.0.0.1");
await new Promise(ready => server.once("listening", ready));

const browser = await chromium.launch({
  channel: process.env.BROWSER_CHANNEL ?? "chrome",
  args: ["--enable-unsafe-swiftshader"], // A runner draws without a graphics card.
});
try {
  const page = await browser.newPage({ viewport: { width: 1280, height: 720 } });
  const errors = [], music = [];
  page.on("dialog", d => d.accept()); // The page asks before it closes on a fight.
  page.on("pageerror", e => errors.push(e.message));
  page.on("response", r => r.url().endsWith(".ogg") && music.push(r.status()));
  const open = () => page.waitForFunction(() => document.getElementById("cover").hidden, null, { timeout: 60000 });
  const saved = () => page.evaluate(() => JSON.parse(localStorage.getItem("kingdom/arena.json")));
  await page.goto(`http://127.0.0.1:${server.address().port}/`);
  await open();
  await page.waitForTimeout(1000);
  await page.mouse.click(330, 333); // New campaign, then hero, weapon and fight.
  for (let i = 0; i < 2; ++i) {
    await page.waitForTimeout(1500);
    await page.keyboard.press("Enter", { delay: 300 });
  }
  await page.waitForFunction(() => localStorage.getItem("kingdom/arena.json"), null, { timeout: 15000 });
  await page.waitForTimeout(3000);
  const before = await saved();
  // The history is written every ten seconds of a fight, which is slow on a runner.
  const runs = () => page.evaluate(() => JSON.parse(localStorage.getItem("kingdom/arena-history.json"))?.runs);
  assert.equal((await runs())?.length, 1, "The run is not in the history");
  assert.equal(before.version, 4);
  assert(before.weapon > 0, "The fight did not start");
  // Writing stops with the page, so what is there now is what the next visit finds.
  await page.waitForFunction(() => JSON.parse(localStorage.getItem("kingdom/arena.json")).field?.ticks > 0, null, { timeout: 60000 });
  await page.reload();
  await open();
  await page.waitForTimeout(1000);
  const left = await saved();
  assert(left.field.ticks > 0, "The fight was not kept");
  assert.deepEqual({ ...left, field: 0 }, { ...before, field: 0 });
  assert.equal((await runs())[0].outcome, 0);
  await page.keyboard.press("Enter", { delay: 300 }); // "Tiếp tục" is the first choice after leaving room 1.
  await page.waitForTimeout(3000);
  assert.equal((await runs()).length, 1, "Continuing began a second run");
  // Hiding the page writes the fight at once.
  await page.evaluate(() => window.dispatchEvent(new Event("pagehide")));
  const back = await saved();
  assert(back.field.ticks >= left.field.ticks, `The fight started over: ${left.field.ticks}, then ${back.field.ticks}`);
  assert.deepEqual(errors, []);
  assert(music.length && music.every(s => s === 200), "No music");
  console.log(`Passed: ${files.length} files, ${packed.length} packed, a fight and a reload.`);
} finally {
  await browser.close();
  server.close();
}
