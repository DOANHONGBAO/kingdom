#include "Run.hpp"
#include <algorithm>
#include <nlohmann/json.hpp>
#include <stdexcept>

namespace arena {
namespace {
// The six skills of a hero, for the nodes -1..-6 of the layout.
struct Art {
    const char *name;
    Upgrade stat;
};
const std::array<std::array<Art, 6>, arenaHeroCount> arts{{
    {{{"Dây cung", Tempo}, {"Mũi thép", Power},
     {"Bước nhẹ", Agility}, {"Mưa tên", Tempo},
     {"Thoát hiểm", Gale}, {"Mắt chim ưng", Tempo}}},
    {{{"Giáp thép", Vitality}, {"Thế thủ", Plating},
     {"Kiếm bén", Power}, {"Bền sức", Mending},
     {"Nhịp kiếm", Tempo}, {"Giáp bình minh", Vitality}}},
    {{{"Tàn lửa", Power}, {"Hỏa cầu", Power},
     {"Bước tro", Gale}, {"Thiêu đốt", Tempo},
     {"Hơi ấm", Mending}, {"Lò luyện", Power}}},
    {{{"Chân mèo", Agility}, {"Phi thân", Gale},
     {"Dao đôi", Power}, {"Ẩn thân", Plating},
     {"Đoạt mệnh", Tempo}, {"Lướt bóng", Gale}}},
    {{{"Cán búa", Power}, {"Búa nặng", Power},
     {"Trụ vững", Vitality}, {"Dồn nhịp", Tempo},
     {"Chống chấn", Plating}, {"Uy sấm", Power}}},
    {{{"Huyết mạch", Mending}, {"Huyết giáp", Plating},
     {"Lưỡi hái", Power}, {"Huyết trì", Vitality},
     {"Vũ khúc", Tempo}, {"Huyết ấn cổ", Mending}}},
    {{{"Bánh răng", Tempo}, {"Nòng súng", Power},
     {"Lò xo", Gale}, {"Áo thợ", Vitality},
     {"Chuyển số", Agility}, {"Động cơ kép", Tempo}}}
}};

} // namespace

void Run::readTree(const nlohmann::json &cfg) {
    const std::string pay = cfg.at("pay_with");
    if (pay != "boss" && pay != "coins") throw std::runtime_error("The tree is paid with boss or coins");
    bossTree = pay == "boss";
    auto count = [&](const char *key, int low, int high) {
        const int n = cfg.at(key);
        if (n < low || n > high) throw std::runtime_error(std::string("Invalid tree: ") + key);
        return n;
    };
    bossSteps = count("boss_steps", 0, 20);
    subSteps = count("sub_boss_steps", 0, 20);
    roomCoins = count("room_coins", 1, 20);
    layout = count("layout", 1, 1000);
    for (int i = 0; i < stageCount; ++i) {
        bossCoins[i] = cfg.at("boss_coins").at(i);
        if (bossCoins[i] < 1 || bossCoins[i] > 20) throw std::runtime_error("Invalid boss coins");
    }
    for (const auto &row : cfg.at("stats")) {
        TreeStat stat{row.at("name"), row.at("text"), row.at("gain"), row.at("worth")};
        if (stat.name.empty() || stat.text.find("{}") == std::string::npos || stat.worth <= 0 ||
            *std::min_element(stat.gain.begin(), stat.gain.end()) <= 0)
            throw std::runtime_error("Invalid stat of the tree");
        stats.push_back(std::move(stat));
    }
    if (stats.size() != upgradeCount) throw std::runtime_error("The tree requires 12 stats");
    for (const auto &row : cfg.at("nodes")) {
        const Node node{row.at(0), row.at(1), row.at(2), row.at(3)};
        if (node.what < -6 || node.what >= upgradeCount || node.size < 0 || node.size > 2)
            throw std::runtime_error("Invalid node of the tree");
        tree.push_back(node);
    }
    beside_.resize(tree.size());
    for (const auto &row : cfg.at("links")) {
        const TreeLink link{row.at(0), row.at(1), row.at(2)};
        if (link.a < -1 || link.a >= int(tree.size()) || link.b < 0 || link.b >= int(tree.size()) || link.a == link.b)
            throw std::runtime_error("Invalid link of the tree");
        links.push_back(link);
        if (link.a < 0) {
            roots_.push_back(link.b);
        } else {
            beside_[link.a].push_back(link.b);
            beside_[link.b].push_back(link.a);
        }
    }
    // Even a hero who owns everything must stay mortal and must not dash without a pause.
    const int chosen = hero;
    for (hero = 0; hero < heroCount; ++hero) {
        std::array<float, upgradeCount> all{};
        for (int i = 0; i < int(tree.size()); ++i) {
            if (wayTo(i).empty()) throw std::runtime_error("A node of the tree is out of reach");
            all[statOf(i)] += gain(i) * stats[statOf(i)].worth;
        }
        if (all[Plating] >= .9f || all[Gale] >= .9f || all[Refining] >= .8f) throw std::runtime_error("The tree is too strong");
    }
    hero = chosen;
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

int Run::statOf(int node) const {
    const int what = tree.at(node).what;
    return what >= 0 ? what : arts.at(hero).at(-1 - what).stat;
}

std::string Run::nodeName(int node) const {
    const int what = tree.at(node).what;
    return what >= 0 ? stats[what].name : arts.at(hero).at(-1 - what).name;
}

bool Run::owned(int node) const {
    const auto &mine = progress.trees[hero];
    return std::find(mine.begin(), mine.end(), node) != mine.end();
}

bool Run::unlocked(int node) const {
    auto open = [&](int n) { return owned(n); };
    return owned(node) || std::find(roots_.begin(), roots_.end(), node) != roots_.end() ||
           std::any_of(beside_.at(node).begin(), beside_.at(node).end(), open);
}

float Run::points(int stat) const {
    float total = 0;
    for (int node : progress.trees[hero])
        if (statOf(node) == stat) total += gain(node);
    return total;
}

std::vector<int> Run::wayTo(int node) const {
    if (owned(node)) return {};
    std::vector<int> from(tree.size(), -2), queue;
    for (int i = 0; i < int(tree.size()); ++i)
        if (!owned(i) && unlocked(i)) {
            from[i] = -1;
            queue.push_back(i);
        }
    for (std::size_t at = 0; at < queue.size() && from[node] == -2; ++at)
        for (int next : beside_[queue[at]])
            if (from[next] == -2 && !owned(next)) {
                from[next] = queue[at];
                queue.push_back(next);
            }
    std::vector<int> way;
    for (int n = node; n >= 0 && from[n] != -2; n = from[n]) way.insert(way.begin(), n);
    return way;
}

bool Run::upgrade(int node) {
    if (trial() || node < 0 || node >= int(tree.size()) || phase == Phase::Playing || phase == Phase::Victory ||
        owned(node) || !unlocked(node) || budget() < stepCost(node))
        return false;
    progress.trees[hero].push_back(node);
    (bossTree ? progress.merits : progress.points) -= stepCost(node);
    return true;
}

// Every node must have been open when it was taken.
bool Run::validHeroTrees(const Progress &saved) const {
    for (const auto &mine : saved.trees)
        for (std::size_t i = 0; i < mine.size(); ++i) {
            const int node = mine[i];
            const auto begin = mine.begin(), here = begin + std::ptrdiff_t(i);
            if (node < 0 || node >= int(tree.size()) || std::find(begin, here, node) != here) return false;
            if (std::find(roots_.begin(), roots_.end(), node) == roots_.end() &&
                std::none_of(begin, here, [&](int n) { return std::count(beside_[node].begin(), beside_[node].end(), n) > 0; }))
                return false;
        }
    return true;
}
} // namespace arena
