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
  assert.match(name, /^\/(data\/(arena|music)\.json$|assets_custom\/(maps|bosses|cast|foes|fonts|heroes|fx|items|sfx|spells)\/)/);

const types = { ".html": "text/html", ".js": "text/javascript", ".wasm": "application/wasm" };
const posted = []; // What the page tells the leaderboard. The real one is tried by scores_test.mjs.
const server = http.createServer(async (request, response) => {
  if (request.url === "/api/scores") {
    let body = "";
    for await (const part of request) body += part;
    if (request.method === "POST") posted.push(JSON.parse(body));
    const rude = request.method === "POST" && posted.at(-1).name === "Tên Xấu";
    response.writeHead(rude ? 422 : 200, { "content-type": "application/json" });
    return response.end(JSON.stringify({ rows: [{ name: "Trăng", cleared: 4, time: 1234.5, hero: 2, level: 31, eclipse: 0, mine: false }], total: 1, mine: null }));
  }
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
  const saved = () => page.evaluate(() => JSON.parse(localStorage.getItem("kingdom2/arena.json")));
  await page.goto(`http://127.0.0.1:${server.address().port}/`);
  await open();
  // A new visitor is asked for a name. The letters N, R and K also open screens of the game, and must not from here.
  const naming = page.locator("#naming");
  await naming.waitFor({ state: "visible" });
  await page.keyboard.type("Tên Xấuk", { delay: 40 });
  await page.keyboard.press("Backspace");
  assert.equal(await page.inputValue("#naming-name"), "Tên Xấu", "The game took keys from the name field");
  await page.keyboard.press("Enter");
  await page.waitForFunction(() => document.querySelector("#naming p").className === "bad");
  await page.fill("#naming-name", "Kn Rồng");
  await page.keyboard.press("Enter");
  await naming.waitFor({ state: "hidden" });
  assert.equal(posted.at(-1).name, "Kn Rồng");
  assert.match(posted.at(-1).id, /^[0-9a-f]{32}$/);
  await page.waitForTimeout(500);
  if (process.env.SHOT) await page.screenshot({ path: process.env.SHOT + "-title.png" });
  await page.keyboard.press("r", { delay: 300 });
  await page.waitForTimeout(700);
  if (process.env.SHOT) await page.screenshot({ path: process.env.SHOT + "-ranks.png" });
  // Renaming from the board: N must work a second time, after the field has swallowed keys.
  await page.keyboard.press("n", { delay: 300 });
  await naming.waitFor({ state: "visible" });
  if (process.env.SHOT) await page.screenshot({ path: process.env.SHOT + "-name.png" });
  await page.keyboard.press("Escape");
  await naming.waitFor({ state: "hidden" });
  await page.keyboard.press("n", { delay: 300 });
  await naming.waitFor({ state: "visible" });
  await page.keyboard.press("Escape");
  await page.waitForTimeout(300);
  await page.keyboard.press("Escape", { delay: 300 });
  // A score waits in the browser while the server is away, and only the best one is kept.
  const scores = () => posted.filter(p => p.score).map(p => p.score.cleared);
  await page.route("**/api/scores", r => r.abort());
  await page.evaluate(() => [[2, 900], [3, 1500], [1, 400]].forEach(([cleared, time]) => kingdomBoard.report({ cleared, time, hero: 1, level: 5, eclipse: 0 })));
  await page.waitForTimeout(500);
  assert.deepEqual(scores(), []);
  await page.unroute("**/api/scores");
  await page.evaluate(() => kingdomBoard.load());
  await page.waitForFunction(() => !JSON.parse(kingdomBoard.state()).waiting);
  assert.deepEqual(scores(), [3]);
  await page.waitForTimeout(1000);
  await page.mouse.click(330, 333); // New campaign, then hero, weapon and fight.
  for (let i = 0; i < 2; ++i) {
    await page.waitForTimeout(1500);
    await page.keyboard.press("Enter", { delay: 300 });
  }
  await page.waitForFunction(() => localStorage.getItem("kingdom2/arena.json"), null, { timeout: 15000 });
  await page.waitForTimeout(3000);
  const before = await saved();
  // The history is written every ten seconds of a fight, which is slow on a runner.
  const runs = () => page.evaluate(() => JSON.parse(localStorage.getItem("kingdom2/arena-history.json"))?.runs);
  assert.equal((await runs())?.length, 1, "The run is not in the history");
  assert.equal(before.version, 4);
  assert(before.weapon > 0, "The fight did not start");
  // Writing stops with the page, so what is there now is what the next visit finds.
  await page.waitForFunction(() => JSON.parse(localStorage.getItem("kingdom2/arena.json")).field?.ticks > 0, null, { timeout: 60000 });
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

  // A player from before the reset of 2026-12-31: the progress is in "kingdom/" and must not come back.
  const old = await page.evaluate(() => {
    const keys = Object.keys(localStorage).filter(k => k.startsWith("kingdom2/"));
    return Object.fromEntries(keys.map(k => [k.replace("kingdom2/", "kingdom/"), localStorage.getItem(k)]));
  });
  assert(old["kingdom/arena.json"] && old["kingdom/arena-history.json"], "No old saves to try");
  old["kingdom/arena.json"] = JSON.stringify({ ...JSON.parse(old["kingdom/arena.json"]), points: 77 });
  old["kingdom/arena-settings.json"] = JSON.stringify({ music: 3 });
  const veteran = await (await browser.newContext({ viewport: { width: 1280, height: 720 } })).newPage();
  veteran.on("dialog", d => d.accept());
  veteran.on("pageerror", e => errors.push(e.message));
  // An empty page of the same site, so the saves are there before the game starts.
  await veteran.route("**/seed", r => r.fulfill({ contentType: "text/html", body: "" }));
  await veteran.goto(`http://127.0.0.1:${server.address().port}/seed`);
  await veteran.evaluate(o => Object.entries(o).forEach(([k, v]) => localStorage.setItem(k, v)), old);
  const read = key => veteran.evaluate(k => JSON.parse(localStorage.getItem(k)), key);
  await veteran.goto(`http://127.0.0.1:${server.address().port}/`);
  await veteran.waitForFunction(() => document.getElementById("cover").hidden, null, { timeout: 60000 });
  await veteran.click("#naming button[type=button]"); // "Để sau". The later visit must not ask again.
  await veteran.waitForTimeout(1000);
  await veteran.mouse.click(330, 333); // The same place as for a new player, because nothing is there to continue.
  for (let i = 0; i < 2; ++i) {
    await veteran.waitForTimeout(1500);
    await veteran.keyboard.press("Enter", { delay: 300 });
  }
  await veteran.waitForFunction(() => localStorage.getItem("kingdom2/arena-history.json"), null, { timeout: 60000 });
  assert.equal((await read("kingdom2/arena.json")).points, 0, "Old coins came back");
  assert.equal((await read("kingdom2/arena-history.json")).runs.length, 1, "The old history came back");
  assert.equal((await read("kingdom/arena.json")).points, 77, "The old progress was changed");
  // The new progress stays on the next visit: the reset happens once.
  const mark = (await read("kingdom2/arena-history.json")).runs[0].begun;
  await veteran.reload();
  await veteran.waitForFunction(() => document.getElementById("cover").hidden, null, { timeout: 60000 });
  await veteran.waitForTimeout(1000);
  assert(await veteran.isHidden("#naming"), "The name was asked for twice");
  await veteran.keyboard.press("Enter", { delay: 300 });
  await veteran.waitForTimeout(3000);
  const again = (await read("kingdom2/arena-history.json")).runs;
  assert.equal(again.length, 1, "The reset ran twice");
  assert.equal(again[0].begun, mark);

  // A player whose first room was just cleared: the game itself tells the leaderboard.
  const winner = await (await browser.newContext({ viewport: { width: 1280, height: 720 } })).newPage();
  winner.on("pageerror", e => errors.push(e.message));
  await winner.route("**/seed", r => r.fulfill({ contentType: "text/html", body: "" }));
  await winner.goto(`http://127.0.0.1:${server.address().port}/seed`);
  const run = JSON.parse(old["kingdom/arena-history.json"]).runs[0];
  const cleared = { ...back, phase: 2, bestRoom: 1 }; // Phase::Chest
  delete cleared.field;
  await winner.evaluate(o => Object.entries(o).forEach(([k, v]) => localStorage.setItem(k, JSON.stringify(v))), {
    "kingdom2/arena.json": cleared, "kingdom2/arena-history.json": { runs: [{ ...run, clock: 345.5 }] },
    "kingdom-player": { id: "ab".repeat(16), name: "Người Thắng", asked: true } });
  await winner.goto(`http://127.0.0.1:${server.address().port}/`);
  await winner.waitForFunction(() => document.getElementById("cover").hidden, null, { timeout: 60000 });
  await winner.waitForTimeout(1000);
  const told = winner.waitForResponse(r => r.url().endsWith("/api/scores") && r.request().method() === "POST");
  await winner.keyboard.press("Enter", { delay: 300 });
  await told;
  const { score, name } = posted.at(-1);
  assert.deepEqual([name, score.cleared, score.time, score.hero], ["Người Thắng", 1, 345.5, run.hero]);
  assert.deepEqual(errors, []);
  // ?boss=2 puts the progress at the boss of stage 2. Coins stay, and the run is kept off the leaderboard.
  const guest = await (await browser.newContext({ viewport: { width: 1280, height: 720 } })).newPage();
  guest.on("dialog", d => d.accept());
  guest.on("pageerror", e => errors.push(e.message));
  await guest.route("**/seed", r => r.fulfill({ contentType: "text/html", body: "" }));
  await guest.goto(`http://127.0.0.1:${server.address().port}/seed`);
  await guest.evaluate(o => Object.entries(o).forEach(([k, v]) => localStorage.setItem(k, v)), {
    "kingdom2/arena.json": JSON.stringify({ ...back, points: 55 }), "kingdom2/arena-history.json": old["kingdom/arena-history.json"],
    "kingdom-player": JSON.stringify({ id: "cd".repeat(16), name: "Khách", asked: true }) });
  for (const hero of [0, 1, 2]) {
    await guest.goto(`http://127.0.0.1:${server.address().port}/?boss=2`);
    await guest.click(`#boss button[value="${hero}"]`);
    await guest.waitForFunction(() => document.getElementById("cover").hidden, null, { timeout: 60000 });
    assert.equal(new URL(guest.url()).search, "");
    await guest.waitForTimeout(1000);
    await guest.keyboard.press("Enter", { delay: 300 }); // "Tiếp tục"
    await guest.waitForFunction(() => Module.kingdomBusy, null, { timeout: 30000 }); // Set only in a boss room.
    if (process.env.SHOT) await guest.waitForTimeout(5000), await guest.screenshot({ path: `${process.env.SHOT}-boss${hero}.png` });
    const now = await guest.evaluate(() => ["arena", "arena-records", "arena-history"].map(n => JSON.parse(localStorage.getItem(`kingdom2/${n}.json`))));
    assert.deepEqual([now[0].stage, now[0].room, now[0].hero, now[0].points, now[0].picks.length, now[1].run.level], [2, 3, hero, 55, 16, 61]);
    assert.deepEqual([now[2].runs.length, now[2].runs.filter(r => r.outcome === 0).length], [hero + 2, 1]); // One more run each time, the others closed.
  }
  assert.deepEqual(errors, []);
  assert(music.length && music.every(s => s === 200), "No music");
  console.log(`Passed: ${files.length} files, ${packed.length} packed, a fight, a reload and the reset.`);
} finally {
  await browser.close();
  server.close();
}
