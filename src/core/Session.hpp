#pragma once
#include "assets/AssetManager.hpp"
#include "gameplay/Game.hpp"

namespace kingdom {
constexpr Rectangle field{12, 68, 1024, 640};
constexpr Rectangle minimap{1061, 116, 106, 106};
constexpr float tile = 32;
constexpr float step = 1.f / 60.f;
inline Color rgb(unsigned c) { return GetColor((c << 8) | 255u); }
inline Vector2 center(Cell c) { return {(c.x + .5f) * tile, (c.y + .5f) * tile}; }
inline Vector2 pos(const Unit &u) { return {u.x * tile, u.y * tile}; }
struct Session {
    explicit Session(const std::filesystem::path &data);
    Game game;
    std::vector<int> selected;
    Camera2D camera{};
    Vector2 mouse{}, cursor{}, drag{}, marker{};
    bool dragging{}, paused{}, debug{}, rays{}, paths{}, occlusion{}, help{};
    int speed = 1;
    float accumulator{}, elapsed{}, markTime{}, messageTime{};
    std::string message;
    bool selectedId(int id) const;
    bool finished() const { return game.victory || game.defeat; }
    void select(Vector2 from, Vector2 to, bool append);
    Cell pointedCell() const;
    bool issue(Cell c);
    void order(Order next);
    void input(float dt);
    void advance(float dt);
    void notify(const char *text);
    void fit();
    Rectangle viewport() const;
};

struct Battlefield {
    explicit Battlefield(const World &world, AssetManager &assets);
    ~Battlefield();
    Battlefield(const Battlefield &) = delete;
    Battlefield &operator=(const Battlefield &) = delete;
    void draw(const Session &s, float scale, Vector2 offset);
    AssetManager &assets;
    Texture2D ground{}, fog{};
    RenderTexture2D terrainLayer{};
    void drawGround(const Game &game);
    std::vector<Color> shade;
    std::vector<Cell> road;
};
struct Hud {
    Hud(AssetManager &assets, const World &world);
    ~Hud();
    Hud(const Hud &) = delete;
    Hud &operator=(const Hud &) = delete;
    void draw(Session &s, bool interactive);
    void text(const char *value, float x, float y, float size, Color color, int align = 0) const;
    Texture2D mapTexture{};
    Font font{};
    AssetManager &assets;
};
int play(AssetManager &assets, const std::filesystem::path &data, std::string_view mode);
} // namespace kingdom
