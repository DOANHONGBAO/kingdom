#pragma once
#include "Fx.hpp"
#include "Run.hpp"
#include <raylib.h>
#include <unordered_map>
#include <unordered_set>

namespace arena {
inline Color rgb(unsigned v) { return GetColor((v << 8) | 255); }
inline Color elementColor(Element e) {
    return rgb(std::array{0xc4c2d8u, 0xff8a3cu, 0x8fe4ffu, 0xffe45cu}[std::size_t(e)]);
}
enum class ChestLook { Room, Wood, Gold };
class Art {
    struct Sprite {
        Texture2D tex{};
        int frames = 1;
    };
    std::unordered_map<std::string, Sprite> images;
    std::unordered_set<std::string> cast; // Keys of assets_custom/cast.
    std::unordered_map<std::string, int> crowns; // First row of the head in a hero sheet.
    std::unordered_map<std::string, std::vector<Texture2D>> lords; // Sheets of the bosses on the field, one for each state of wounds.
    std::filesystem::path lordDir;
    Texture2D ground{}, veil{};
    std::vector<bool> pools; // One flag per ground pixel.
    int terrainId = -1;
    void load(const std::filesystem::path &file, int frames);
    void paintOriginals(); // Sprites.cpp
    void loadSet(const std::filesystem::path &dir); // Sprites listed in its frames.json.

  public:
    Font font{}, title{}, pixel{}; // pixel is empty when its file is missing.
    Fx fx;
    Art(const std::filesystem::path &dir, const std::filesystem::path &maps);
    Art(const Art &) = delete;
    Art &operator=(const Art &) = delete;
    ~Art();
    bool has(const std::string &key) const { return images.contains(key); }
    Vector2 size(const std::string &key) const; // One frame in source pixels.
    void draw(const std::string &key, Vector2 at, float height, int frame = 0, bool flip = false,
              Color tint = WHITE) const;
    void sunSky(const Run &,float,bool) const;
    void slimeSky(const Run &,float,bool) const;
    void dragonSky(const Run &,float) const;
    void scorpionSky(const Run &,float) const;
    void reaperEyes(const Run &, const Enemy &) const;
    void reaperSky(const Run &, float) const;
    void seaArm(const Enemy &, float) const;
    void seaFloor(const Run &, float) const;
    void seaSpray(const Run &, float) const;
    void weaponIcon(Weapon type, Vector2 at, float size) const;
    void weaponEffects(const Run &r) const;
    static void adorn(int style, Vector2 at, float scale, float time, float lift);
    [[nodiscard]] float headroom(int id, int look, bool evolved) const; // From the hero's position up to a crown.
    void landmarks(const Run &r) const;
    void minimap(const Run &r, Rectangle area) const;
    void field(const Run &r, float t);
    void prepare(const Run &r);
    void champion(Vector2 at, float size, int row, int frame, bool flip, int cloak = 0,
                  Color tint = WHITE) const; // Cloak: 0 red, 1 blue, 2 gold.
    void hero(int id, bool evolved, Vector2 at, float size, int row, int frame, bool flip,
              Color tint = WHITE) const;
    // The standing hero cut to a box, so that wide wings and weapons never spill over a frame.
    void heroIn(int id, bool evolved, Rectangle box, float size, int frame) const;
    // Sheets of tools/draw_heroes.py: 8 columns, 3 rows, body at midX and feet at foot.
    static constexpr float cellW = 72, cellH = 60, midX = 34.5f, foot = 53;
    // Heights in a fight, measured on the visible body. The margins of the sheets differ, so cells say nothing.
    // Ordinary monsters are 24 to 46 sprite pixels tall, 35 on average, and drawn twice as large.
    // A hero, about 47 pixels from crown to sole, matches the average. The sheets of the soldiers have no
    // margin above or below, so all of them are drawn at 80% of a hero.
    static constexpr float foeTall = 70, heroZoom = foeTall / 47, troopTall = .8f * foeTall;
    // Everything in assets_custom/cast shares one pixel size, with the feet on the lower edge.
    bool drawn(const std::string &key) const { return cast.contains(key); }
    // LordArt.cpp. Sheets of tools/lordkit.py: 8 columns, 5 rows, the ground lordSole pixels above the lower edge of a cell.
    static constexpr int lordCols = 8, lordRows = 5, lordSole = 14;
    void summon(const Run &r); // Loads the sheets of the bosses on the field and drops the others.
    bool staged(const std::string &key) const { return lords.contains(key); }
    void lord(const std::string &key, const Run &r, const Enemy &e, Vector2 feet, float zoom, float squash, Color tint) const;
    void bossGround(const Run &run, float time) const; // BossArt.cpp, with the next three.
    void bossSky(const Run &run, float time) const;
    bool helper(const Run &run, const Enemy &enemy, float time) const;
    void mood(const Enemy &enemy, float y, float height, float time) const;
    void escortGround(const Run &run, float time) const; // EscortArt.cpp, with the next one.
    void escortMarks(const Run &run, const Enemy &enemy, float time) const;
    void fallen(const Run &r) const;  // Beaten foes on the ground.
    void numbers() const;             // Damage over their heads.
    bool sheeted(int id) const { return size("hero" + std::to_string(id)).x == cellW; }
    // FormArt.cpp. A look is 0 for the base sprite, a form from 1 on, or the special shape.
    static constexpr int shapeLook = 99;
    [[nodiscard]] int look(const Run &r) const;
    [[nodiscard]] std::string sheet(int id, int look) const;
    void figure(int id, int look, bool evolved, Vector2 at, float size, int row, int frame, bool flip,
                Color tint = WHITE) const;
    void figureIn(int id, int look, bool evolved, Rectangle box, float size, int frame) const;
    void aura(const Run &r, float t) const;
    void eclipseSeal(const Run &r, float t) const;
    void evolution(const Run &r, float t) const;
    bool shapeShot(const Run &r, const Shot &s, float t) const;
    void guardian(int id, Vector2 at, float turn, float t) const;
    bool runeShot(const Run &r, const Shot &s, float t) const;
    void formSky(const Run &r) const;
    void shot(const Shot &s, float t) const;
    void actors(const Run &r, float t) const;
    std::string foeKey(const Run &r, const Enemy &e) const;
    float foeHeight(const Run &r, const Enemy &e) const; // Screen pixels, bosses included.
    // OmenArt.cpp
    static void stamp(const std::vector<const char *> &rows, Vector2 at, float size, Color tint = WHITE);
    void chest(Vector2 at, float size, ChestLook look) const;
    void shard(Vector2 at, float size) const; // Gold, spent during a campaign.
    void coin(Vector2 at, float size) const;  // Xu, spent on lasting upgrades.
    void boon(int id, Vector2 at, float size) const;
    void emblem(Element element, Vector2 at, float size) const; // Nothing for Element::None.
    void omens(const Run &r, float t) const;
    void gems(const Run &r, float t) const; // LevelArt.cpp, as is levelUp.
    void levelUp(const Run &r) const;
    void eclipse(const Run &r, float t);
    void pit(Rectangle box, float t) const; // The purple pit up close.
};
} // namespace arena
