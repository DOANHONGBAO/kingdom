#include "render/Preview.hpp"
#include "core/Session.hpp"
#include <iostream>

int main(int argc, char **argv) try {
    const std::string_view mode = argc > 1 ? argv[1] : "";
    const bool capture = mode == "--capture";
    const bool smoke = capture || mode == "--smoke";
    const bool large = mode == "--bench1080";
    const bool batch = smoke || mode == "--battle-test" || mode == "--battle-capture" ||
                       mode == "--overview-capture" || mode == "--squad-capture" ||
                       mode == "--combat-capture" || mode == "--bench720" || large;
    SetConfigFlags(batch ? FLAG_WINDOW_HIDDEN : FLAG_WINDOW_RESIZABLE);
    InitWindow(large ? 1920 : 1280, large ? 1080 : 720, "Kingdom  |  M1");
    if (!IsWindowReady()) return 1;
    struct WindowGuard {
        ~WindowGuard() { CloseWindow(); }
    } window;
    if (!batch) {
        SetWindowMinSize(960, 540);
        SetTargetFPS(60);
    }
    namespace fs = std::filesystem;
    auto root = fs::path(GetApplicationDirectory());
    if (!fs::exists(root / "data")) root = fs::path(KINGDOM_ROOT);
    kingdom::AssetManager assets(root / "data" / "asset_manifest.json");
    if (smoke || mode == "--preview") return kingdom::preview(assets, smoke, capture);
    return kingdom::play(assets, root / "data", mode);
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
