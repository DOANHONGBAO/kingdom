// The player's name and the shared leaderboard. The game asks through Web.cpp, the server is functions/api/scores.js.
// Everything here may fail without harm: the game never waits for it.
window.kingdomBoard = (() => {
  const key = "kingdom-player"; // Outside "kingdom2/", so the name outlives a reset of the progress.
  let me = {};
  try { me = JSON.parse(localStorage.getItem(key)) ?? {}; } catch {}
  if (typeof me !== "object") me = {};
  // The id is this browser's only key to its place. It is sent to the server and shown to nobody.
  if (!/^[0-9a-f]{32}$/.test(me.id)) me.id = [...crypto.getRandomValues(new Uint8Array(16))].map(b => b.toString(16).padStart(2, "0")).join("");
  const keep = () => { try { localStorage.setItem(key, JSON.stringify(me)); } catch {} };

  let version = 1, state = "idle", board = { rows: [], total: 0, mine: null }, loaded = 0, sending = false;
  const changed = () => { ++version; };
  const send = (body, headers) => fetch("api/scores", {
    method: body ? "POST" : "GET", body: body && JSON.stringify(body), headers, cache: "no-store", signal: AbortSignal.timeout?.(8000),
  });

  // A score stays in the browser until the server has it.
  async function flush() {
    if (sending || !me.name || !me.score) return;
    sending = true;
    const sent = me.score;
    let again = false;
    try {
      const r = await send({ id: me.id, name: me.name, score: sent });
      if (r.ok || r.status === 400) { // Refused for good, or in.
        if (me.score === sent) delete me.score;
        else again = true; // A better one came meanwhile.
        loaded = 0;
      } else if (r.status === 422) { delete me.name; me.refused = true; }
      keep();
      changed();
    } catch {} // Tried again with the next score, visit or look at the board.
    sending = false;
    if (again) await flush();
  }
  function report(score) {
    const old = me.score;
    if (old && (old.cleared > score.cleared || (old.cleared === score.cleared && old.time <= score.time))) return;
    me.score = score;
    keep();
    changed();
    flush();
  }
  async function load() {
    if (state === "loading") return;
    const before = state;
    state = "loading";
    changed();
    await flush(); // Makes the board outdated when it brings a score in.
    if (before === "ready" && Date.now() - loaded < 10000) {
      state = before;
      return changed();
    }
    try {
      const r = await send(null, { "x-kingdom-player": me.id });
      if (r.ok) board = await r.json();
      state = r.ok ? "ready" : r.status === 503 ? "off" : "error";
      if (r.ok) loaded = Date.now();
    } catch { state = "error"; }
    changed();
  }

  // A real field of the page: a phone opens its keyboard for it, and Vietnamese input methods work.
  document.head.insertAdjacentHTML("beforeend", `<style>
#naming { position: fixed; inset: 0; display: grid; place-items: start center; padding: 6vh 16px 0; background: #100f1fcc; }
#naming[hidden] { display: none; }
#naming form { display: grid; gap: 12px; width: min(420px, 100%); box-sizing: border-box; padding: 20px 24px; background: #181827; border: 3px solid #ffcc67; }
#naming label { color: #ffc861; font-size: 22px; text-align: center; }
#naming input { font: inherit; font-size: 20px; padding: 10px 12px; border: 2px solid #676079; background: #100f1f; color: #fff3d8; text-align: center; min-width: 0; }
#naming input:focus { outline: none; border-color: #ffcc67; }
#naming p { font-size: 15px; text-align: center; color: #c4c2d8; }
#naming p.bad { color: #ff9a8a; }
#naming div { display: flex; gap: 12px; }
#naming button { flex: 1; padding: 10px; }
#naming button[type=button] { background: #46435a; color: #fff3d8; }
</style>`);
  document.body.insertAdjacentHTML("beforeend", `<div id="naming" hidden><form autocomplete="off">
<label for="naming-name">Tên của bạn</label>
<input id="naming-name" maxlength="16" spellcheck="false" autocapitalize="words" enterkeyhint="done" aria-describedby="naming-note">
<p id="naming-note" role="status"></p>
<div><button type="button">Để sau</button><button>Lưu tên</button></div></form></div>`);
  const layer = document.getElementById("naming"), form = layer.firstElementChild, field = form.querySelector("input"),
    note = form.querySelector("p"), later = form.querySelector("button[type=button]"), ok = form.querySelector("button:not([type])");
  const say = (text, bad) => { note.textContent = text; note.className = bad ? "bad" : ""; };
  let asked = 0; // Which opening of the dialog an answer belongs to.
  function close() {
    layer.hidden = true;
    ++asked;
    me.asked = true;
    keep();
    changed();
    Module.canvas.focus();
  }
  function ask(first) {
    if (!layer.hidden || (first && (me.asked || me.name))) return;
    field.value = me.name ?? "";
    ok.disabled = false;
    if (me.refused) say("Tên cũ không dùng được trên bảng xếp hạng. Hãy chọn tên khác.", true);
    else say("Tên hiện trên bảng xếp hạng cho mọi người xem. Đừng dùng thông tin riêng tư.");
    layer.hidden = false;
    changed();
    field.focus();
    field.select();
  }
  later.addEventListener("click", close);
  form.addEventListener("submit", async e => {
    e.preventDefault();
    const name = field.value.normalize("NFC").replace(/\s+/g, " ").trim(), turn = asked;
    if (name.length < 2) return say("Tên cần từ 2 đến 16 ký tự.", true);
    if (!/^[A-Za-z0-9 _.\-\u00C0-\u00D6\u00D8-\u00F6\u00F8-\u01B0\u1EA0-\u1EF9]+$/.test(name)) return say("Tên chỉ gồm chữ, số, dấu cách, chấm và gạch.", true);
    ok.disabled = true;
    say("Đang lưu…");
    let status = 0;
    try { status = (await send({ id: me.id, name })).status; } catch {}
    if (turn !== asked) return; // Closed meanwhile.
    ok.disabled = false;
    if (status === 422) return say("Tên này không dùng được trên bảng xếp hạng. Hãy chọn tên khác.", true);
    me.name = name; // Also without a connection. The next score takes it along.
    delete me.refused;
    loaded = 0;
    close();
    if (state !== "idle") load();
    else flush();
  });
  // The game listens on the window, and would play along with the letters and swallow Backspace. This listener was
  // added first. A key let go still gets through, or the game would think it is held down.
  for (const type of ["keydown", "keypress"])
    window.addEventListener(type, e => {
      if (layer.hidden) return;
      e.stopImmediatePropagation();
      if (type === "keydown" && e.key === "Escape") close();
    }, true);
  flush();
  return {
    ask, load, report,
    version: () => version,
    state: () => JSON.stringify({ name: me.name ?? "", state, waiting: Boolean(me.score), asking: !layer.hidden, ...board }),
  };
})();
