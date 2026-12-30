#pragma once
#include "Art.hpp"
#include "Save.hpp"
namespace arena {
class Views {
    Run &r;
    Art &art;
    Save &save;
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
    void portrait(int card, Vector2 at, float box, bool moving);
    void slots(const std::vector<int> &owned, float x, float y, float size, bool next);
    void describe(const std::string &, float x, float y, float width, float size);
    void cardBack(Rectangle);
    void cardFace(int slot, Rectangle, bool over);
    void menu();
    void abilities();
    void reward();
    void choices();
    void hud();
    void saveNow();

  public:
    Views(Run &run, Art &a, Save &s, bool badSave) : r(run), art(a), save(s), saveError(badSave) {}
    void frame(float dt, float scale, Vector2 offset, bool interactive);
};
} // namespace arena
