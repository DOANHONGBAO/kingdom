#pragma once
// The lessons before the first campaign, played in a room of their own. Tutorial.cpp shows them.
#include "arena/Run.hpp"

namespace arena {
enum class Lesson { Walk, Fight, Dash, Roll, Merge, Evolve, Done };
constexpr int lessonCount = int(Lesson::Done);

class Coach {
  public:
    Lesson lesson{};
    int done{}, goal{};  // Progress within the lesson, for lessons that count.
    bool beacon{};       // A spot to walk to.
    Vec spot{};
    bool missed{};       // The last red circle struck, or it was left without a dash.
    int favourite{-1};   // The soldier to merge.
    bool forged{};       // It has been merged, or the hero has evolved: time to try it out.
    float praise{};      // Seconds of rest after a lesson was learned.

    static bool begin(Run &r, Coach &coach); // Run in the menu, its campaign kept elsewhere.
    void after(Run &r);                      // Right after every Run::tick().

  private:
    float wait_{};
    bool dashed_{}, marked_{};
    std::size_t held_{};
    void open(Run &r, Lesson next);
    void gem(Run &r, int level, float side);
    void pack(Run &r, int count, float far);
    void rig(Run &r);
};
} // namespace arena
