// node tests/scores_test.mjs runs functions/api/scores.js in the local Cloudflare runtime with an empty database.
// WRANGLER names another way to start wrangler than npx.
import assert from "node:assert/strict";
import { spawn } from "node:child_process";
import fs from "node:fs";
import net from "node:net";
import os from "node:os";
import path from "node:path";
import { cleanName } from "../functions/api/scores.js";

for (const [raw, kept] of [["Trang", "Trang"], ["  Nguyễn   Hương ", "Nguyễn Hương"], ["Trăng".normalize("NFD"), "Trăng"], ["Long 99", "Long 99"], ["Các Bưởi", "Các Bưởi"], ["Đức Mẹo", "Đức Mẹo"],
  ["Lợn Con", "Lợn Con"], ["a", null], ["  ", null], ["...", null], ["x".repeat(17), null], ["<b>hi</b>", null], ["王小明", null], ["Hi😀", null], ["Địt mẹ", null], ["d i t m e", null],
  ["đ.ụ", null], ["Fuuck", "Fuuck"], ["sh1t head", null], ["Con Cặc", null], ["đm game", null], ["An Đức Mến", "An Đức Mến"], ["Dụ Mèo", "Dụ Mèo"], ["Du Me", null], [undefined, null], [{}, null]])
  assert.equal(cleanName(raw), kept, `Name ${JSON.stringify(raw)}`);

const root = path.resolve(import.meta.dirname, "..");
const folder = fs.mkdtempSync(path.join(os.tmpdir(), "kingdom-scores-"));
fs.mkdirSync(path.join(folder, "site"));
fs.writeFileSync(path.join(folder, "site/index.html"), "game");
const freePort = () => new Promise(done => {
  const s = net.createServer().listen(0, "127.0.0.1", () => { const { port } = s.address(); s.close(() => done(port)); });
});
const running = [];
async function serve(...extra) {
  const port = await freePort(), [command, ...first] = (process.env.WRANGLER ?? "npx --yes wrangler@4").split(" ");
  const child = spawn(command, [...first, "pages", "dev", path.join(folder, "site"), "--port", port, "--ip", "127.0.0.1", "--compatibility-date", "2026-01-01",
    "--persist-to", path.join(folder, "state"), "--show-interactive-dev-session=false", ...extra],
    { cwd: root, detached: process.platform !== "win32", shell: process.platform === "win32", env: { ...process.env, WRANGLER_SEND_METRICS: "false", CI: "1" } });
  running.push(child);
  let log = "";
  child.stdout.on("data", d => log += d);
  child.stderr.on("data", d => log += d);
  const url = `http://127.0.0.1:${port}`;
  for (let i = 0; i < 180 && child.exitCode === null; ++i) {
    if (await fetch(url).then(r => r.ok, () => false)) return url;
    await new Promise(r => setTimeout(r, 500));
  }
  throw new Error("wrangler did not start\n" + log);
}
try {
  const bare = await serve(), url = await serve("--d1", "DB=kingdom");
  assert.equal((await fetch(bare + "/api/scores")).status, 503, "Without a database");
  assert.equal(await (await fetch(url)).text(), "game", "The game itself is still served");

  const id = n => n.toString(16).padStart(32, "0");
  const post = (body, headers) => fetch(url + "/api/scores", { method: "POST", body: typeof body === "string" ? body : JSON.stringify(body), headers }).then(r => r.status);
  const board = async who => (await fetch(url + "/api/scores", { headers: who ? { "x-kingdom-player": id(who) } : {} })).json();
  const score = (cleared, time, more) => ({ cleared, time, hero: 1, level: 9, eclipse: 0, ...more });
  assert.deepEqual(await board(), { rows: [], total: 0, mine: null });
  assert.equal(await post({ id: id(1), name: "An" }), 200);
  assert.equal((await board(1)).total, 0, "A name alone is no place");
  assert.equal(await post({ id: id(1), name: "An", score: score(4, 900) }), 200);
  assert.equal(await post({ id: id(2), name: "Bình", score: score(4, 800.26) }), 200);
  assert.equal(await post({ id: id(3), name: "Chi", score: score(6, 5000) }), 200);
  let now = await board(1);
  assert.deepEqual(now.rows.map(r => r.name), ["Chi", "Bình", "An"], "Further first, then faster");
  assert.deepEqual(now.rows.map(r => r.mine), [false, false, true]);
  assert.equal(now.rows[1].time, 800.3);
  assert.equal(now.mine.rank, 3);
  assert.equal(now.total, 3);
  assert(!JSON.stringify(now).includes("who") && !JSON.stringify(now).includes(id(1)), "The key of a player leaked");
  await post({ id: id(1), name: "An Mới", score: score(3, 700) });
  now = await board(1);
  assert.deepEqual([now.mine.name, now.mine.cleared, now.mine.time], ["An Mới", 4, 900], "A worse run only renames");
  await post({ id: id(1), name: "An Mới", score: score(4, 700, { hero: 5 }) });
  now = await board(1);
  assert.deepEqual([now.mine.rank, now.mine.time, now.mine.hero], [2, 700, 5], "A better run counts");

  assert.equal(await post({ id: id(4), name: "Địt mẹ", score: score(1, 300) }), 422);
  for (const bad of [score(0, 300), score(19, 9e3), score(18, 600), score(1, 100), score(1.5, 400), score(1, "400"), score(1, 400, { hero: 7 }), score(1, 400, { level: 121 }), score(1, 1e9), null, 5])
    assert.equal(await post({ id: id(4), name: "Dũng", score: bad }), 400, JSON.stringify(bad));
  for (const bad of ["", "{", "[]", "null", JSON.stringify({ id: "x' OR 1=1", name: "Dũng" }), "x".repeat(3000)]) assert.equal(await post(bad), 400, bad.slice(0, 30));
  assert.equal(await post({ id: id(4), name: "Dũng", score: score(1, 400) }, { origin: "https://example.com" }), 403);
  assert.equal((await fetch(url + "/api/scores", { method: "DELETE" })).status, 405);
  assert.equal((await board()).total, 3, "A refused score got in");
  const codes = [];
  for (let i = 0; i < 40; ++i) codes.push(await post({ id: id(100 + i), name: "Bot " + i, score: score(1, 300 + i) }));
  assert.equal(codes.filter(c => c === 200).length, 27, "Thirty new players a day from one network");
  assert(codes.slice(27).every(c => c === 429));
  assert.equal(await post({ id: id(1), name: "An Mới", score: score(5, 1000) }), 200, "Known players go on");
  console.log("Passed: names, ranking, refusals and limits.");
} finally {
  for (const child of running)
    try { process.platform === "win32" ? spawn("taskkill", ["/pid", child.pid, "/t", "/f"]) : process.kill(-child.pid); } catch {}
  await new Promise(r => setTimeout(r, 500));
  fs.rmSync(folder, { recursive: true, force: true, maxRetries: 5 });
}
