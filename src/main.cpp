#include "render/Preview.hpp"
#include <iostream>

int main(int argc, char **argv) try {
    const std::string_view mode = argc > 1 ? argv[1] : "";
    const bool capture = mode == "--capture";
    const bool smoke = capture || mode == "--smoke";
    if (smoke) SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1280, 720, "Kingdom  |  M0");
    if (!IsWindowReady()) return 1;
    struct WindowGuard {
        ~WindowGuard() { CloseWindow(); }
    } window;
    SetTargetFPS(60);
    namespace fs = std::filesystem;
    auto root = fs::path(GetApplicationDirectory());
    if (!fs::exists(root / "data")) root = fs::path(KINGDOM_ROOT);
    kingdom::AssetManager assets(root / "data" / "asset_manifest.json");
    return kingdom::preview(assets, smoke, capture);
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
