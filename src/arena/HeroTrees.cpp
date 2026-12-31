#include "Run.hpp"

namespace arena {
namespace {
enum class EffectKind { Damage, Grit, Speed, FireRate, DashRate, Armor, Regen };
struct ArtNode {
    Node node;
    EffectKind effect;
};
ArtNode art(const char *name, const char *text, EffectKind effect, float value, int slot) {
    constexpr std::array parents{-1, 12, 12, 13, 14, 12};
    return {{name, text, value, slot == 5 ? 1 : 2, slot == 5 ? 5 : slot == 0 ? 1 : 2, parents.at(slot)}, effect};
}

using enum EffectKind;
const std::array<std::array<ArtNode, 6>, arenaHeroCount> arts{{
    {art("Dây cung", "+{}% tốc đánh", FireRate, .025f, 0), art("Mũi thép", "+{}% sát thương", Damage, .04f, 1),
     art("Bước nhẹ", "+{}% tốc chạy", Speed, .025f, 2), art("Mưa tên", "+{}% tốc đánh", FireRate, .04f, 3),
     art("Thoát hiểm", "+{}% tốc hồi lướt", DashRate, .045f, 4), art("Mắt chim ưng", "+{}% tốc đánh", FireRate, .12f, 5)},
    {art("Giáp thép", "+{}% bất tử sau khi trúng đòn", Grit, .06f, 0), art("Thế thủ", "-{}% sát thương nhận", Armor, .025f, 1),
     art("Kiếm bén", "+{}% sát thương", Damage, .035f, 2), art("Bền sức", "+{} máu mỗi phút", Regen, 0, 3),
     art("Nhịp kiếm", "+{}% tốc đánh", FireRate, .035f, 4), art("Giáp bình minh", "+{}% bất tử sau khi trúng đòn", Grit, .2f, 5)},
    {art("Tàn lửa", "+{}% sát thương", Damage, .03f, 0), art("Hỏa cầu", "+{}% sát thương", Damage, .04f, 1),
     art("Bước tro", "+{}% tốc hồi lướt", DashRate, .035f, 2), art("Thiêu đốt", "+{}% tốc đánh", FireRate, .04f, 3),
     art("Hơi ấm", "+{} máu mỗi phút", Regen, 0, 4), art("Lò luyện", "+{}% sát thương", Damage, .12f, 5)},
    {art("Chân mèo", "+{}% tốc chạy", Speed, .02f, 0), art("Phi thân", "+{}% tốc hồi lướt", DashRate, .04f, 1),
     art("Dao đôi", "+{}% sát thương", Damage, .04f, 2), art("Ẩn thân", "-{}% sát thương nhận", Armor, .02f, 3),
     art("Đoạt mệnh", "+{}% tốc đánh", FireRate, .03f, 4), art("Lướt bóng", "+{}% tốc hồi lướt", DashRate, .16f, 5)},
    {art("Cán búa", "+{}% sát thương", Damage, .025f, 0), art("Búa nặng", "+{}% sát thương", Damage, .05f, 1),
     art("Trụ vững", "+{}% bất tử sau khi trúng đòn", Grit, .06f, 2), art("Dồn nhịp", "+{}% tốc đánh", FireRate, .05f, 3),
     art("Chống chấn", "-{}% sát thương nhận", Armor, .025f, 4), art("Uy sấm", "+{}% sát thương", Damage, .14f, 5)},
    {art("Huyết mạch", "+{} máu mỗi phút", Regen, 0, 0), art("Huyết giáp", "-{}% sát thương nhận", Armor, .02f, 1),
     art("Lưỡi hái", "+{}% sát thương", Damage, .035f, 2), art("Huyết trì", "+{}% bất tử sau khi trúng đòn", Grit, .06f, 3),
     art("Vũ khúc", "+{}% tốc đánh", FireRate, .045f, 4), art("Huyết ấn cổ", "+{} máu mỗi phút", Regen, 0, 5)},
    {art("Bánh răng", "+{}% tốc đánh", FireRate, .03f, 0), art("Nòng súng", "+{}% sát thương", Damage, .035f, 1),
     art("Lò xo", "+{}% tốc hồi lướt", DashRate, .04f, 2), art("Áo thợ", "+{}% bất tử sau khi trúng đòn", Grit, .06f, 3),
     art("Chuyển số", "+{}% tốc chạy", Speed, .03f, 4), art("Động cơ kép", "+{}% tốc đánh", FireRate, .15f, 5)}
}};

int legacyRank(const Progress &p, int node) {
    if (node >= upgradeCount) return 0;
    return node < 3 ? p.skills.at(node) : p.perks.at(node - 3);
}
} // namespace

void Run::initHeroTrees() {
    for (int h = 0; h < heroCount; ++h)
        for (std::size_t i = 0; i < arts[h].size(); ++i) {
            const auto &art = arts[h][i];
            auto &node = heroNodes_[h][i];
            node = art.node;
            if (art.effect == Regen) node.value = float(healthTuning_.healPerRank);
        }
}

void Run::tickTreeRecovery(float pace) {
    if (treeRecovery_ <= 0 || player.hp >= player.maxHp) {
        treeRecoveryClock_ = 0;
        return;
    }
    treeRecoveryClock_ += pace / 60.f;
    if (treeRecoveryClock_ >= healthTuning_.healInterval - .0001f) {
        treeRecoveryClock_ = std::max(0.f, treeRecoveryClock_ - healthTuning_.healInterval);
        heal(treeRecovery_);
    }
}

const Node &Run::upgradeNode(int node) const {
    return node < upgradeCount ? tree.at(node) : heroNodes_.at(hero).at(node - upgradeCount);
}

int Run::level(int node) const {
    return progress.trees ? progress.trees->at(hero).at(node) : legacyRank(progress, node);
}

bool Run::unlocked(int node) const {
    const int parent = upgradeNode(node).parent;
    return parent < 0 || level(parent) >= (node < upgradeCount ? unlockLevel : 2);
}

bool Run::upgrade(int node) {
    if (trial() || node < 0 || node >= heroUpgradeCount || phase == Phase::Playing || phase == Phase::Victory ||
        !unlocked(node)) return false;
    const Node &up = upgradeNode(node);
    if (level(node) >= up.levels || budget() < stepCost(node)) return false;
    if (!progress.trees) {
        HeroTrees seeded{};
        for (auto &ranks : seeded)
            for (int i = 0; i < upgradeCount; ++i) ranks[i] = legacyRank(progress, i);
        progress.trees = seeded;
    }
    ++progress.trees->at(hero).at(node);
    (bossTree ? progress.merits : progress.points) -= stepCost(node);
    return true;
}

bool Run::validHeroTrees(const Progress &saved) const {
    if (!saved.trees) return true;
    for (int h = 0; h < heroCount; ++h)
        for (int i = 0; i < heroUpgradeCount; ++i) {
            const Node &up = i < upgradeCount ? tree[i] : heroNodes_[h][i - upgradeCount];
            const int rank = (*saved.trees)[h][i];
            if (rank < 0 || rank > up.levels) return false;
        }
    return true;
}

void Run::applyHeroTree() {
    for (int i = upgradeCount; i < heroUpgradeCount; ++i) {
        const auto &art = arts[hero][i - upgradeCount];
        const float value = upgradeNode(i).value * level(i);
        switch (art.effect) {
        case Damage: player.damage *= 1 + value; break;
        case Grit: immune_ *= 1 + value; break;
        case Speed: player.speed *= 1 + value; break;
        case FireRate: player.firePeriod /= 1 + value; break;
        case DashRate: dashPeriod /= 1 + value; break;
        case Armor: armor_ *= 1 - value; break;
        case Regen: treeRecovery_ += value; break;
        }
    }
}
} // namespace arena
