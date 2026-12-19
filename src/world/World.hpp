#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace kingdom {

struct Cell {
    int x{}, y{};
    bool operator==(const Cell &) const = default;
};

enum class Terrain { Plains, Forest, Lake, Mountain };

enum class Ore { Gold, Iron, Diamond };

struct Mine {
    Cell cell;
    Ore ore;
};

struct Ray {
    bool blocked{};
    int forest{};
};

class World {
  public:
    explicit World(const std::filesystem::path &dataDir);

    int width{}, height{};
    Cell keep, portal, spawn;
    std::vector<Cell> starts;
    std::vector<Mine> mines;
    [[nodiscard]] const Mine *mineAt(Cell c) const;
    struct Cover {
        Cell cell;
        std::string kind;
        float miss;
    };
    std::vector<Cover> covers;
    [[nodiscard]] float coverAt(Cell cell) const;
    int waves{};
    float revealDuration{}, ambushBonus{}, forestMiss{}, coverMiss{};

    [[nodiscard]] Terrain terrain(Cell c) const;
    [[nodiscard]] bool inside(Cell c) const;
    [[nodiscard]] bool forbidden(Cell c) const;
    // The siege target is the north-east corner of the five by four courtyard.
    [[nodiscard]] bool inKeep(Cell c) const {
        return c.x >= keep.x - 4 && c.x <= keep.x && c.y >= keep.y && c.y <= keep.y + 3;
    }
    [[nodiscard]] bool passable(Cell c, bool enemy = false) const;
    [[nodiscard]] float speed(Cell c) const;

    // Geometry only. The origin is excluded, the destination is included.
    [[nodiscard]] Ray ray(Cell from, Cell to) const;
    [[nodiscard]] bool visible(Cell from, Cell to, float range, bool revealed = false) const;

    // Four-way route, excluding the origin and including the goal.
    [[nodiscard]] std::vector<Cell> path(Cell from, Cell to, bool enemy = false,
                                         std::optional<Cell> anchor = std::nullopt,
                                         float leash = 0) const;

  private:
    [[nodiscard]] int index(Cell c) const { return c.y * width + c.x; }
    [[nodiscard]] Ray trace(Cell from, Cell to) const;
    std::vector<Terrain> tiles_;
    std::array<float, 4> speeds_{};
    std::array<bool, 4> opaque_{};
    float forestPenalty_{};
    int forestDepth_{}, exclusionRadius_{};
    mutable std::vector<std::vector<std::int16_t>> rays_;
};

} // namespace kingdom
