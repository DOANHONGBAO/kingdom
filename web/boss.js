// index.html?boss=2 puts the progress of this browser at the door of the main boss of stage 2, for a friend who is to
// test that fight. It asks for a hero first, because the campaign under way is replaced. From then on it is an ordinary
// save: the address loses "?boss=2", so a reload goes on from there.
(() => {
  // What the hero carries to that door: 16 archers, one of each spell, level 61. All three heroes have the same.
  const bosses = {
    2: { title: "Nữ vương vực sâu", level: 61, shards: 244, artifacts: [9], tree: [74, 75, 76],
      troop: 3, stars: [1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3], spells: [1, 1, 1, 1], boons: [1, 3, 1, 1, 3] },
  };
  const heroes = [{ name: "Nữ xạ thủ", weapon: 2 }, { name: "Kỵ sĩ bình minh", weapon: 3 }, { name: "Pháp sư lửa", weapon: 3 }];
  const stage = Number(new URLSearchParams(location.search).get("boss")), boss = bosses[stage];
  if (!boss) return;
  const none = n => Array(n).fill(0);
  const read = name => { try { return JSON.parse(localStorage.getItem("kingdom2/" + name)) ?? {}; } catch { return {}; } };
  const write = (name, state) => localStorage.setItem("kingdom2/" + name, JSON.stringify(state));

  function place(hero) {
    const old = read("arena.json"), best = read("arena-records.json"), past = read("arena-history.json").runs;
    const own = {}; // Coins, unlocked heroes and goals are not part of a campaign.
    for (const key of ["points", "heroes", "goals", "claimed", "style", "eclipseOpen"]) if (key in old) own[key] = old[key];
    // Written first: a run that counts as having cleared everything never tells the leaderboard, as it skipped rooms.
    const runs = (Array.isArray(past) ? past : []).map(r => r.mode === 0 && r.outcome === 0 ? { ...r, outcome: 3 } : r);
    write("arena-history.json", { runs: [{ begun: Math.floor(Date.now() / 1000), mode: 0, outcome: 0, hero, eclipse: 0, stage, room: 3,
      boss: true, level: boss.level, kills: 0, elites: 0, falls: 0, score: 0, time: 0, clock: 0, mark: 0, damage: 0, cleared: 18 }, ...runs] });
    write("arena-records.json", {
      kills: 0, elites: 0, damage: 0, bossTime: none(6), ...best,
      run: { stage, deck: boss.stars.length, phase: 0, level: boss.level, xp: 0, rolls: 0, shards: boss.shards,
        kills: 0, elites: 0, secrets: 0, boons: boss.boons, bossTime: none(6), dealt: none(48) },
    });
    write("arena.json", {
      points: 0, heroes: [], eclipseOpen: 0, ...own,
      version: 4, hero, weapon: heroes[hero].weapon, stage, room: 3, rooms: 3, bestRoom: 2, phase: 0, merits: 0,
      picks: boss.stars.map(() => boss.troop), stars: boss.stars, spells: boss.spells, artifacts: boss.artifacts,
      tree: { layout: 1, nodes: Array.from({ length: 7 }, (_, i) => i === hero ? boss.tree : []) }, stones: none(7), eclipse: 0,
      offers: [3, 4, 5], offerStars: [1, 1, 1], dice: none(3), reroll: false, rolled: false, locked: -1, lockedStar: 1,
    });
  }

  // The game downloads meanwhile, and reads the saves once a hero is chosen.
  let ready = false, chosen = false;
  const begin = () => { if (ready && chosen) Module.removeRunDependency("hero"); };
  Module.preRun = [() => { Module.addRunDependency("hero"); ready = true; begin(); }];
  document.head.insertAdjacentHTML("beforeend", `<style>
#boss { display: grid; gap: 14px; justify-items: center; }
#boss div { display: flex; flex-wrap: wrap; gap: 12px; justify-content: center; }
</style>`);
  document.querySelector("#cover h1").insertAdjacentHTML("afterend", `<section id="boss">
<p>Vào thẳng boss chính ải ${stage}: <b>${boss.title}</b>. Chọn tướng:</p>
<div>${heroes.map((h, i) => `<button type="button" value="${i}">${h.name}</button>`).join("")}</div>
<small>Lượt đang chơi trên trình duyệt này sẽ bị thay. Vào game bấm “Tiếp tục” để gặp boss.</small>
</section>`);
  const choice = document.getElementById("boss");
  choice.addEventListener("click", e => {
    const button = e.target.closest("button");
    if (!button || chosen) return;
    try { place(Number(button.value)); } catch { return fail("Trình duyệt không cho lưu tiến trình."); }
    chosen = true;
    history.replaceState(null, "", location.pathname);
    choice.remove();
    Module.canvas.focus();
    begin();
  });
})();
