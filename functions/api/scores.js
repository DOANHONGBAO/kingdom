// The shared leaderboard, a Cloudflare Pages Function at /api/scores. See docs/WEB.md for the one-time setup.
// Needs a D1 database bound as DB. Without it every answer is 503, and the game keeps the score for later.
const rooms = 18; // Six stages of three rooms.
const shortest = 240; // Seconds. Every first room lasts 300, and a page that closes may lose up to ten seconds of the clock.
const shown = 50;
const daily = { write: 300, fresh: 30 }; // Per network and day. Phones of one provider share a network.

const tables = [
  `CREATE TABLE IF NOT EXISTS players (who TEXT PRIMARY KEY, name TEXT NOT NULL, cleared INTEGER NOT NULL, time REAL NOT NULL,
    hero INTEGER NOT NULL, level INTEGER NOT NULL, eclipse INTEGER NOT NULL, at INTEGER NOT NULL, hidden INTEGER NOT NULL DEFAULT 0)`,
  "CREATE INDEX IF NOT EXISTS ranking ON players (hidden, cleared DESC, time, at)",
  "CREATE TABLE IF NOT EXISTS visits (day INTEGER NOT NULL, who TEXT NOT NULL, n INTEGER NOT NULL, PRIMARY KEY (day, who))",
];
let ready;
const prepare = db => (ready ??= db.batch(tables.map(t => db.prepare(t))).catch(e => { ready = undefined; throw e; }));

const answer = (status, body) => Response.json(body, { status, headers: { "cache-control": "no-store" } });
async function hash(text) {
  const bytes = new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode(text)));
  return [...bytes.slice(0, 16)].map(b => b.toString(16).padStart(2, "0")).join("");
}
const secret = id => (typeof id === "string" && /^[0-9a-f]{32}$/.test(id) ? hash("player " + id) : null);

// Whole words with their marks, because "lon" and "buoi" are harmless in other spellings.
const words = new Set(["cặc", "cặk", "lồn", "buồi", "địt", "đụ", "đĩ", "đéo", "cứt", "dit", "cac", "dm", "đm", "dcm", "đcm", "vl", "vcl", "vkl", "cc", "clm", "cmm", "sex", "cum", "ass", "tits"]);
// Made of whole words, with marks, spaces and digits standing for letters gone: "Địt Mẹ" and "d1t m e", but not "Đức Mến".
const phrases = new Set(["ditme", "ditmemay", "ditcon", "dume", "dumemay", "dumay", "ducme", "deome", "concac", "concak", "cailon", "conlon", "lonme", "matlon", "buoicho", "clgt", "cmnr", "dcmm", "dmmm", "ocho", "chodien"]);
// Anywhere in the name.
const pieces = ["fuck", "fuk", "shit", "bitch", "cunt", "nigger", "nigga", "faggot", "pussy", "penis", "vagina", "porn", "whore", "slut", "rapist", "hitler", "nazi", "asshole"];
const digits = { 0: "o", 1: "i", 3: "e", 4: "a", 5: "s", 7: "t", 8: "b" };

// The name as it is kept, or null when it cannot be shown. The game's font has Latin letters only.
export function cleanName(raw) {
  if (typeof raw !== "string" || raw.length > 64) return null;
  const name = raw.normalize("NFC").replace(/\s+/g, " ").trim();
  if (!/^[A-Za-z0-9 _.\-\u00C0-\u00D6\u00D8-\u00F6\u00F8-\u01B0\u1EA0-\u1EF9]{2,16}$/.test(name) || !/\p{L}|\d/u.test(name)) return null;
  const lower = name.toLowerCase();
  const parts = lower.split(/[ _.\-]+/).filter(Boolean);
  if (parts.some(w => words.has(w)) || words.has(parts.join(""))) return null;
  const plain = parts.map(w => w.normalize("NFD").replace(/\p{M}/gu, "").replace(/đ/g, "d").replace(/\d/g, d => digits[d] ?? "").replace(/[^a-z]/g, ""));
  for (let from = 0; from < plain.length; ++from)
    for (let to = from + 1; to <= plain.length; ++to)
      if (phrases.has(plain.slice(from, to).join(""))) return null;
  return pieces.some(p => plain.join("").includes(p)) ? null : name;
}

function readScore(s) {
  const whole = (n, low, high) => Number.isInteger(n) && n >= low && n <= high;
  if (!s || !whole(s.cleared, 1, rooms) || !whole(s.hero, 0, 6) || !whole(s.level, 1, 120) || !whole(s.eclipse, 0, 8)) return null;
  if (typeof s.time !== "number" || !(s.time >= shortest * Math.ceil(s.cleared / 3) && s.time < 1e7)) return null;
  return { ...s, time: Math.round(s.time * 10) / 10 };
}

// Counts the writes of a network. Only a hash of the address is kept, and only until the next day.
async function tooMany(db, request, kind) {
  const day = Math.floor(Date.now() / 864e5);
  const who = kind + (await hash(`${day} ${request.headers.get("cf-connecting-ip") ?? ""}`));
  const [, row] = await db.batch([
    db.prepare("DELETE FROM visits WHERE day < ?").bind(day),
    db.prepare("INSERT INTO visits VALUES (?, ?, 1) ON CONFLICT DO UPDATE SET n = n + 1 RETURNING n").bind(day, who),
  ]);
  return row.results[0].n > daily[kind];
}

async function list(db, who) {
  const [top, all, mine] = await db.batch([
    db.prepare("SELECT who, name, cleared, time, hero, level, eclipse FROM players WHERE hidden = 0 ORDER BY cleared DESC, time, at LIMIT ?").bind(shown),
    db.prepare("SELECT COUNT(*) AS n FROM players WHERE hidden = 0"),
    db.prepare(`SELECT name, cleared, time, hero, level, eclipse, (SELECT COUNT(*) FROM players o WHERE o.hidden = 0 AND (o.cleared > p.cleared
      OR (o.cleared = p.cleared AND (o.time < p.time OR (o.time = p.time AND o.at < p.at))))) + 1 AS rank FROM players p WHERE who = ? AND hidden = 0`).bind(who ?? ""),
  ]);
  return {
    rows: top.results.map(({ who: owner, ...row }) => ({ ...row, mine: owner === who })),
    total: all.results[0].n,
    mine: mine.results[0] ?? null,
  };
}

async function save(db, request) {
  const from = request.headers.get("origin");
  if (from && from !== new URL(request.url).origin) return answer(403, { error: "origin" });
  const text = await request.text();
  let body = null;
  if (text.length <= 2000) try { body = JSON.parse(text); } catch {}
  const who = await secret(body?.id);
  if (!who) return answer(400, { error: "request" });
  const name = cleanName(body.name);
  if (!name) return answer(422, { error: "name" });
  const score = body.score === undefined ? undefined : readScore(body.score);
  if (score === null) return answer(400, { error: "score" });
  await prepare(db);
  if (await tooMany(db, request, "write")) return answer(429, { error: "busy" });
  const rename = db.prepare("UPDATE players SET name = ? WHERE who = ?").bind(name, who);
  if (!score) {
    await rename.run();
    return answer(200, { name });
  }
  const known = await db.prepare("SELECT 1 FROM players WHERE who = ?").bind(who).first();
  if (!known && (await tooMany(db, request, "fresh"))) return answer(429, { error: "busy" });
  await db.batch([
    db.prepare(`INSERT INTO players (who, name, cleared, time, hero, level, eclipse, at) VALUES (?, ?, ?, ?, ?, ?, ?, ?)
      ON CONFLICT (who) DO UPDATE SET cleared = excluded.cleared, time = excluded.time, hero = excluded.hero, level = excluded.level,
        eclipse = excluded.eclipse, at = excluded.at
      WHERE excluded.cleared > cleared OR (excluded.cleared = cleared AND excluded.time < time)`)
      .bind(who, name, score.cleared, score.time, score.hero, score.level, score.eclipse, Date.now()),
    rename,
  ]);
  return answer(200, { name });
}

export async function onRequest({ request, env }) {
  if (!env.DB) return answer(503, { error: "off" });
  try {
    if (request.method === "POST") return await save(env.DB, request);
    if (request.method !== "GET") return answer(405, { error: "method" });
    await prepare(env.DB);
    return answer(200, await list(env.DB, await secret(request.headers.get("x-kingdom-player"))));
  } catch (e) {
    console.error(e);
    return answer(500, { error: "server" });
  }
}
