#pragma once
#include "core/Session.hpp"

namespace kingdom::art {
void draw(Texture2D texture, Rectangle source, Vector2 center, float width, float height,
          Color tint = WHITE, float angle = 0);
void icon(Texture2D texture, Vector2 center, float size, float angle = 0);
void actor(AssetManager &assets, const Unit &unit, const Game &game, float t);
void portrait(AssetManager &assets, std::string_view kind, Vector2 center, float size, bool enemy);
void scenery(AssetManager &assets, const Game &game, float time, Rectangle visible, bool stationary);
void wildlife(AssetManager &assets, const World &world, float time);
} // namespace kingdom::art
