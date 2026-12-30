#pragma once
// Eclipse levels and the three trials beside the campaign: boss rush, endless nights, daily challenge.
#include <array>
#include <filesystem>
#include <vector>

namespace arena {
class Run;
enum class Mode { Campaign, Rush, Endless, Daily };
// Eclipse level n turns on the first n laws, so new ones go at the end.
enum class Law { LongNight, Swarm, Twins, Fury, Wounds, Corpses, Meteors, SecondLife };
constexpr int lawCount = 8;
struct LawInfo {
    const char *name, *text;
};
inline constexpr std::array<LawInfo, lawCount> lawInfo{{
    {"Đêm dài", "Nhật thực phủ xuống ngay từ đầu phòng."},
    {"Bão quái", "Mỗi đợt ập tới đông thêm 60% và có cả quái bắn xa."},
    {"Song sát", "Quái tinh anh luôn xuất hiện theo cặp."},
    {"Boss cuồng nộ", "Boss ra đòn nhanh hơn 40% và gọi tinh anh khi còn nửa máu."},
    {"Vết thương sâu", "Trong trận, mọi nguồn hồi máu chỉ còn một nửa."},
    {"Xác nổ", "Một phần ba số quái để lại vụ nổ chậm khi chết."},
    {"Mưa thiên thạch", "Cứ 5 giây thiên thạch rơi xuống chỗ bạn đang chạy tới."},
    {"Hai mạng", "Boss hồi sinh một lần với 40% máu."},
}};

// The same for everybody on one date.
struct DailyPlan {
    int date{}, hero{}; // 20261230 for 30/12/2026.
    std::array<int, 2> cards{};
    int artifact{};
    unsigned laws{}; // One bit per Law.
    int weapon{};    // A Weapon other than None.
};

// Best results of the trials on this computer, in their own file beside the save.
struct Result {
    int hero{}, date{}, kills{}, waves{}, score{}, tries{};
    float time{};
};
struct Board {
    static constexpr std::size_t kept = 5, days = 60;
    std::filesystem::path file;
    std::vector<Result> rush, endless; // Best first.
    std::vector<Result> daily;         // The best of each day, newest first.
    int rank{-1};                      // Place of the latest submit, 0 for a new record, or -1.
    bool read(); // False for an unusable file, which is then copied to .bak.
    bool write() const;
    void submit(const Run &run, int date);
    [[nodiscard]] const Result *day(int date) const;

  private:
    bool parse();
};
} // namespace arena
