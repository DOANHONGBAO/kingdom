#pragma once
#include "Art.hpp"
#include "History.hpp"
#include "Records.hpp"
#include "Save.hpp"
#include "Settings.hpp"
namespace arena {
class Sounds;
// Bronze, silver, gold and platinum, for stars 1..4.
inline const std::array<Color, 4> starColors{rgb(0xd08a56), rgb(0xc9d5ea), rgb(0xffcc67), rgb(0x9df3ea)};
inline const std::array<const char *, 4> starNames{"Đồng", "Bạc", "Vàng", "Bạch kim"};
class Views {
    Run &r;
    Art &art;
    Save &save;
    Sounds *sounds{};
    bool audibleToss{};
    Vector2 mouse{};
    bool click{}, skills{}, paused{}, dash{}, debug{}, saveError{};
    float time{}, delta{}, accumulator{}, rolling{}, intro{};
    float dealt{9}, hpTrail{1}, bossTrail{1}; // Seconds since the die settled, then lagging bar fills.
    struct Type {
        Font face;
        float px, spacing;
    };
    Type type(float size, bool heading = false) const;
    float measure(const std::string &, float size) const;
    void text(const std::string &, float x, float y, float size, Color, int align = 1,
              bool heading = false);
    bool button(Rectangle, const std::string &, bool primary = false, bool enabled = true);
    void panel(Rectangle, Color rim, Color bg);
    float keycap(const std::string &key, float x, float y, bool active = true);
    void portrait(int card, Vector2 at, float box, bool moving, int star = 0);
    void slots(const std::vector<int> &owned, float x, float y, float size, bool next);
    void describe(const std::string &, float x, float y, float width, float size);
    void cardBack(Rectangle);
    void cardFace(int slot, Rectangle, bool over);
    // Squad.cpp
    bool choosing{}, launching{};
    float toast{};
    std::string hint;
    std::vector<std::string> toasts;
    int eyed{-1}; // A locked hero under inspection, or -1.
    void heroes();
    void squad(float x, float y, float size, int focus = -1);
    [[nodiscard]] float squadTop() const; // Leaves room for the row of blessings.
    void synergies(float x, float y);
    [[nodiscard]] unsigned activePairs() const; // One bit per synergy.
    void announce(int card, int forged, unsigned before); // forged: star made by merging, or 0.
    void medals(int star, float x, float y, int size = 2) const; // One pip per star, centred.
    void ribbon(const std::string &, float x, float y, Color);
    void cardTools(int slot, Rectangle);
    bool useTools(int slot, Rectangle);
    void cardExtras(Pick pick, Rectangle scene);
    void elementTag(int card, float x, float y); // Icon and name, from the left edge x.
    [[nodiscard]] std::string elementHint(int card) const; // Empty for cards without an element.
    void enterRun();
    bool quitting{}; // The question before a lost run is given up.
    void giveUp();   // Ends the run as a defeat and goes back to the hall.
    void menu();
    // Title.cpp
    bool front{true}, options{}, renewing{}, confirming{}, leaving{}; // front: title before the hall.
    int cursor{}, priorHero{};
    Settings settings;
    void backdrop();
    void title();
    void beginAnew(int eclipse = 0); // Hero choice first. The old campaign is dropped only when the fight starts.
    void settingsScreen();
    // ModeViews.cpp
    bool trialsOpen{};
    int trialTab{}, trialHero{}, trialWeapon{1}, eclipseLevel{}, newEclipse{}; // newEclipse: for the campaign about to begin.
    Board board;
    static int today(); // 20261230 for 30/12/2026, by the clock of this computer.
    void trials();
    void startTrial(Mode);
    void endTrial(); // Enters the result into the board.
    void leaveTrial();
    void trialRecap();
    void laws(unsigned on, float x, float y, float width);
    void lawBanner();
    [[nodiscard]] std::string roomTitle() const;
    // HistoryViews.cpp
    History history;
    bool historyOpen{};
    int historyPage{};
    void follow(double played); // Real seconds of fighting since the last frame.
    void historyScreen();
    // RankViews.cpp
    struct Rank {
        std::string name;
        int place{}, cleared{}, hero{}, level{1}, eclipse{};
        double time{};
        bool mine{};
    };
    struct {
        std::string name, state{"idle"};
        std::vector<Rank> rows;
        Rank mine; // place 0 without a place.
        int total{}, version{};
        bool waiting{}, asking{}; // A score that is not sent yet, and the name field of the page is open.
    } ranks;
    bool ranksOpen{};
    int ranksPage{};
    void readRanks(const std::string &state);
    void rankButtons(); // Name and leaderboard, on the title.
    void rankScreen();
    // Bag.cpp
    bool bagOpen{}, bagBoon{};
    int bagCard{}; // The entry in view, a blessing when bagBoon is set.
    void bag();
    void bagButton(Rectangle);
    [[nodiscard]] bool bagAllowed() const;
    // Tree.cpp
    int node{};
    void abilities();
    void reward();
    void choices();
    bool showMap{true};
    bool armoryOpen{}, fromHeroes{};
    int weaponChoice{1};
    void armory();
    void toss(); // Throws the dice of a new draft, if it has any.
    unsigned throws{};
    void hud();
    // Morph.cpp
    float outro{};   // Seconds left of the last moments of a boss. The reward waits for it.
    Enemy lord;      // That boss, as it was when it died.
    float morph{}; // Seconds left of the evolution scene. The fight and the dice wait for it.
    int morphForm{};
    void morphScene();
    void growth(); // The next form and the special item, in the HUD.
    void speedButtons();
    void setSpeed(int times); // 1..3, kept in the settings.
    Records records;
    bool recapped{}; // The boss summary was seen, so show the artifacts.
    void pointer(Vec at, Color, bool strong); // Edge arrow for something out of view.
    void omenHud();
    void pitScreen();
    void spellBar(); // Held spells, keys 1 to 4.
    void cast(Spell spell);
    void recap();
    bool pactOpen{};
    bool goalsOpen{};
    int goalCursor{};
    void goalBoard();
    void goalButton(Rectangle box);
    [[nodiscard]] std::string treeLabel() const; // Upgrades still to choose, or the coins that buy them.
    [[nodiscard]] bool underway() const; // Starting anew would give up a campaign, even one lost in its first room.
    [[nodiscard]] bool trialsShut() const; // Every mode but the plain campaign is locked for now.
    [[nodiscard]] std::string shutStages() const;
    [[nodiscard]] std::string forfeits() const;  // What the player loses with the campaign under way.
    void pact();
    void curseList();
    void saveNow();
    float unsaved{}; // Seconds of fighting since the last save.

  public:
    Views(Run &run, Art &a, Save &s, bool badSave) : r(run), art(a), save(s), saveError(badSave) {
        records.file = s.file;
        records.file.replace_filename(s.file.stem().string() + "-records.json");
        settings.file = s.file;
        settings.file.replace_filename(s.file.stem().string() + "-settings.json");
        settings.read();
        saveError |= !records.read(r, s.written, s.waiting);
        board.file = s.file;
        board.file.replace_filename(s.file.stem().string() + "-trials.json");
        saveError |= !board.read();
        history.file = s.file;
        history.file.replace_filename(s.file.stem().string() + "-history.json");
        saveError |= !history.read();
        for (Session &s : history.runs) // From before the clock. The usual speed is the best guess.
            if (s.clock < 0) s.clock = s.time * settings.speed;
    }
    [[nodiscard]] const std::filesystem::path &recordsFile() const { return records.file; }
    void showPact(bool on) { pactOpen = on; }
    void showTrials(bool on, int tab = 0);
    void submitTrial() { endTrial(); } // For the capture test.
    [[nodiscard]] const std::filesystem::path &boardFile() const { return board.file; }
    void showHistory(bool on);
    void showRanks(bool on, const std::string &state = "{}"); // state is for the capture test.
    void fillHistory(std::vector<Session> runs) { history.runs = std::move(runs); } // For the capture test.
    void showGiveUp(bool on) { quitting = on; } // For the capture test, as is the next one.
    void quitRun() { giveUp(); }
    void skipRecap() { recapped = true; }
    [[nodiscard]] bool onTitle() const { return front; }
    [[nodiscard]] float loudness() const; // Music volume 0..1, lower while the fight waits.
    void leave(); // The game may close right after: writes the fight under way.
    void bidFarewell(const Enemy &boss); // Starts its last moments.
    void attachSounds(Sounds &audio) { sounds = &audio; }
    [[nodiscard]] bool closing() const { return leaving; }
    void applySettings(); // Window, frame limit, and the file.
    void showTitle(bool on) {
        front = on;
        cursor = 0;
    }
    void showBag(bool on, int card = 0) {
        bagOpen = on;
        bagCard = card;
        bagBoon = false;
    }
    [[nodiscard]] int bagEntry() const { return bagOpen ? bagCard : -1; }
    void showArmory(bool on, bool forLaunch = false, bool heroStep = false) {
        armoryOpen = on;
        launching = forLaunch;
        fromHeroes = heroStep;
        weaponChoice = r.weapon == Weapon::None ? 1 : int(r.weapon);
    }
    void showTree(bool on, int look = 0) {
        skills = on;
        node = look;
    }
    void showSettings(bool on) { options = on; }
    void showConfirm(bool on) { confirming = on; }
    void showHeroes(bool on, int look = -1) { // For the capture test, as is showPause.
        choosing = on;
        eyed = look;
    }
    [[nodiscard]] int speed() const { return settings.speed; }
    void showPause(bool on) { paused = on; }
    void showMorph(int form, float age); // For the capture test.
    void showToss(float age); // Freezes nothing: the next frame goes on from there.
    void frame(float dt, float scale, Vector2 offset, bool interactive);
};
} // namespace arena
