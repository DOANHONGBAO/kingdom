#pragma once
// Eclipse, elites, loot, secret rooms and the running totals behind the summary.
#include <array>
#include <vector>

namespace arena {
enum class Affix { None, Fury, Ember, Caller };
enum class Secret { Merchant, Altar, Vault, Spring };
constexpr int boonCount = 5, secretCount = 4;
constexpr int stageCount = 6;

struct Drop {
    float x{}, y{}, age{};
    bool chest{};
};
struct Gem {
    float x{}, y{};
    int value{};
};
struct Portal {
    float x{}, y{}, remaining{};
    bool open{};
};
struct Boon {
    const char *name, *effect;
};
inline constexpr std::array<Boon, boonCount> boonInfo{{{"Lưỡi trăng", "+12% sát thương"},
                                                       {"Nhịp trống trận", "+10% tốc đánh"},
                                                       {"Bùa sinh lực", "-6% sát thương nhận vào"},
                                                       {"Giày gió", "+6% tốc chạy"},
                                                       {"Huyết ấn", "+1 máu mỗi phút"}}};
inline constexpr std::array<const char *, 4> affixNames{"", "Cuồng Nộ", "Hỏa Ấn", "Chiêu Hồn"};

// Totals of the current run. A failed room is rolled back when it is retried.
struct Journal {
    int shards{}, kills{}, elites{}, secrets{};
    int level{1}, xp{}; // Experience counts toward the next level only.
    int rolls{};          // Level-ups whose dice are still waiting.
    std::array<int, boonCount> boons{};
    std::array<float, stageCount> bossTime{}; // Seconds to beat each boss, 0 if not beaten.
    std::vector<double> damage;      // [0] the player's own attack, [c + 1] catalog card c.
};
} // namespace arena
