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
    float time{}, accumulator{}, rolling{}, intro{};
    void text(const std::string &, float x, float y, float size, Color, int align = 1,
              bool heading = false);
    bool button(Rectangle, const std::string &, bool primary = false, bool enabled = true);
    void panel(Rectangle, Color rim, Color bg);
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
