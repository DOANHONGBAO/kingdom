#include "Web.hpp"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <cstdlib>
#include <string>
// localStorage keeps a save the moment it is written, also when the tab closes right after.
// Progress of every player was reset on 2026-12-31 by moving it from "kingdom/" to "kingdom2/". What was there is
// neither read nor deleted, and a tab that still runs the older game cannot write into the new progress.
// Only the settings stayed in "kingdom/". The next reset takes a new number in both functions.
// clang-format off
EM_JS(void, kingdomRestore, (const char *path), {
    const folder = UTF8ToString(path);
    FS.mkdirTree(folder);
    try {
        for (let i = 0; i < localStorage.length; ++i) {
            const key = localStorage.key(i), name = key.slice(key.indexOf("/") + 1);
            if (key === "kingdom/arena-settings.json" || key.startsWith("kingdom2/")) FS.writeFile(folder + "/" + name, localStorage.getItem(key));
        }
    } catch (e) { console.warn("Saves cannot be read", e); }
});
EM_JS(int, kingdomKeep, (const char *path), {
    try {
        const file = UTF8ToString(path), name = file.split("/").pop();
        localStorage.setItem((name === "arena-settings.json" ? "kingdom/" : "kingdom2/") + name, FS.readFile(file, { encoding: "utf8" }));
        return 1;
    } catch (e) { console.warn("Save cannot be kept", e); return 0; }
});
EM_JS(int, kingdomFetch, (const char *path), {
    const file = UTF8ToString(path);
    const files = Module.kingdomFiles ||= {};
    // A lost connection must not silence a track for good, so it tries again after 2, 4, 8 and then every 30 seconds.
    const load = wait => fetch(file.slice(1), { signal: AbortSignal.timeout?.(60000) }).then(r => {
        if (!r.ok) throw new Error(r.status);
        return r.arrayBuffer();
    }).then(bytes => {
        FS.mkdirTree(file.slice(0, file.lastIndexOf("/")));
        FS.writeFile(file, new Uint8Array(bytes));
        files[file] = 1;
    }).catch(e => {
        console.warn("Cannot load " + file, e);
        setTimeout(load, wait, Math.min(30000, wait * 2));
    });
    if (files[file] === undefined) {
        files[file] = 0;
        load(2000);
    }
    return files[file];
});
EM_JS(int, kingdomView, (int high), {
    const ratio = window.devicePixelRatio || 1, w = window.innerWidth * ratio, h = window.innerHeight * ratio;
    const fit = Math.min(1, 2560 / w, 1440 / h);
    return Math.max(1, Math.round((high ? h : w) * fit));
});
EM_JS(int, kingdomFocused, (), { return document.hasFocus() && !document.hidden ? 1 : 0; });
EM_JS(void, kingdomBusy, (int fighting, int loses), {
    if (fighting && Module.kingdomBusy === undefined) {
        window.addEventListener("beforeunload", e => { if (Module.kingdomBusy) e.preventDefault(); });
        // The last moment to write: a hidden page may be closed without another word. See Main.cpp.
        window.addEventListener("pagehide", () => Module._kingdomLeave());
        document.addEventListener("visibilitychange", () => { if (document.hidden) Module._kingdomLeave(); });
        // Without this a browser short of space may drop the saves. Firefox would show a question instead.
        if (!navigator.userAgent.includes("Firefox")) navigator.storage?.persist?.().catch(() => {});
    }
    if (fighting || Module.kingdomBusy !== undefined) Module.kingdomBusy = fighting && loses;
});
EM_JS(int, kingdomTapped, (), {
    if (Module.kingdomTap === undefined) {
        Module.kingdomTap = 0;
        Module.canvas.addEventListener("mousedown", e => { if (e.button === 0) Module.kingdomTap = 1; });
    }
    const tap = Module.kingdomTap;
    Module.kingdomTap = 0;
    return tap;
});
EM_JS(int, kingdomFull, (), { return document.fullscreenElement ? 1 : 0; });
EM_JS(void, kingdomToggleFull, (), {
    const change = document.fullscreenElement ? document.exitFullscreen() : document.documentElement.requestFullscreen?.();
    change?.catch(() => {});
});
// The name and the leaderboard live in web/board.js. The page works without that file.
EM_JS_DEPS(kingdomBoard, "$stringToNewUTF8");
EM_JS(int, kingdomRanksVersion, (), { return window.kingdomBoard?.version() ?? 0; });
EM_JS(char *, kingdomRanks, (), { return stringToNewUTF8(window.kingdomBoard?.state() ?? "{}"); });
EM_JS(void, kingdomRanksLoad, (), { window.kingdomBoard?.load(); });
EM_JS(void, kingdomAskName, (int first), { window.kingdomBoard?.ask(Boolean(first)); });
EM_JS(void, kingdomReport, (int cleared, double time, int hero, int level, int eclipse), {
    window.kingdomBoard?.report({ cleared, time, hero, level, eclipse });
});
// clang-format on
namespace arena::web {
void restore(const std::filesystem::path &folder) { kingdomRestore(folder.string().c_str()); }
bool keep(const std::filesystem::path &file) { return kingdomKeep(file.string().c_str()); }
Fetch fetch(const std::filesystem::path &file) { return Fetch(kingdomFetch(file.string().c_str())); }
std::pair<int, int> view() { return {kingdomView(0), kingdomView(1)}; }
bool focused() { return kingdomFocused(); }
void busy(bool fighting, bool loses) { kingdomBusy(fighting, loses); }
bool tapped() { return kingdomTapped(); }
bool fullscreen() { return kingdomFull(); }
void toggleFullscreen() { kingdomToggleFull(); }
int ranksVersion() { return kingdomRanksVersion(); }
std::string ranks() {
    char *text = kingdomRanks();
    std::string state = text;
    std::free(text);
    return state;
}
void loadRanks() { kingdomRanksLoad(); }
void askName(bool first) { kingdomAskName(first); }
void report(int cleared, double time, int hero, int level, int eclipse) { kingdomReport(cleared, time, hero, level, eclipse); }
} // namespace arena::web
#endif
