#pragma once
#include "Art.hpp"
#include <optional>
#include <string>
#include <vector>
namespace arena {
// What the bag shows for the element of a hero, soldier, skill or spell.
struct ElementTag {
    std::string name;
    std::string effect;              // One short sentence for the detail panel.
    Color color{};
    std::vector<const char *> icon;  // Rows for Art::stamp. A coloured jewel when empty.
};
// The only link between the bag and the element rules. Cards without an element return nothing,
// and then the bag draws no tag for them.
[[nodiscard]] std::optional<ElementTag> elementOf(const Run &r, int card);
} // namespace arena
