#include "assets/AssetManager.hpp"

#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;
using kingdom::AssetManifest;

namespace {

void check(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}

struct Fixture {
    fs::path dir = fs::temp_directory_path() /
                   ("kingdom-assets-" +
                    std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));

    Fixture() { check(fs::create_directory(dir), "Cannot create test fixture"); }
    ~Fixture() {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
};

} // namespace

int main(int argc, char **argv) try {
    Fixture fixture;
    const auto root = fixture.dir / "project";
    const auto local = root / "data" / "asset_manifest.json";
    const auto sample = root / "data" / "asset_manifest.example.json";
    const auto image = root / "assets_custom" / "tree.png";
    fs::create_directories(local.parent_path());
    fs::create_directories(image.parent_path());
    if (argc == 2 && std::string_view(argv[1]) == "--gpu") {
        SetConfigFlags(FLAG_WINDOW_HIDDEN);
        InitWindow(128, 128, "Kingdom texture test");
        check(IsWindowReady(), "Cannot initialize test window");
        struct WindowGuard {
            ~WindowGuard() { CloseWindow(); }
        } window;
        std::ofstream(local) << R"({"version":1,"textures":{
            "tile.forest":"assets_custom/tree.png", "building.keep":"bad.png"
        }})";
        std::ofstream(root / "bad.png") << "invalid PNG";
        Image source = GenImageColor(16, 24, GREEN);
        int size = 0;
        auto *bytes = ExportImageToMemory(source, ".png", &size);
        UnloadImage(source);
        check(bytes && size > 0, "PNG encode failed");
        std::ofstream(image, std::ios::binary).write(reinterpret_cast<const char *>(bytes), size);
        MemFree(bytes);
        for (int cycle = 0; cycle < 3; ++cycle) {
            kingdom::AssetManager manager(local);
            const auto tree = manager.get("tile.forest");
            check(tree.id && tree.width == 16 && tree.height == 24 && !manager.isFallback("tile.forest"),
                  "PNG not loaded");
            check(manager.get("tile.forest").id == tree.id, "Cache miss");
            check(manager.get("building.keep").width == 96 && manager.isFallback("building.keep"),
                  "Damaged PNG fallback");
            check(!manager.optional("missing").id && !manager.optional("building.keep").id,
                  "Optional texture returned placeholder");
            check(manager.get("tile.plains").width == 32 && manager.isFallback("tile.plains"),
                  "Missing key fallback");
        }
        return 0;
    }
    for (std::string_view key :
         {"tile.plains", "tile.forest", "tile.mountain", "tile.lake", "building.keep", "building.portal",
          "tile.forest.canopy", "tile.mountain.cliff", "unit.sword", "unit.archer", "unit.miner",
          "monster.grunt", "monster.shaman", "node.mine", "cover.bush", "cover.rock", "cover.ruin"}) {
        Image sprite = kingdom::makePlaceholder(key);
        const bool building = key.starts_with("building.");
        const int side = building ? 96 : 32;
        check(sprite.data && sprite.width == side && sprite.height == side, "Sprite size");
        int opaque = 0;
        for (int y = 0; y < side; ++y)
            for (int x = 0; x < side; ++x)
                opaque += GetImageColor(sprite, x, y).a == 255;
        UnloadImage(sprite);
        bool flat =
            key == "tile.plains" || key == "tile.forest" || key == "tile.mountain" || key == "tile.lake";
        check(opaque > 0 && (opaque == side * side) == flat, "Sprite alpha");
    }
    std::ofstream(image) << "path resolution only";
    std::ofstream(fixture.dir / "outside.png") << "outside";

    check(!AssetManifest(local).resolve("tile.forest"), "No manifest must allow fallback");
    std::ofstream(sample)
        << R"({"version":1,"textures":{"tile.forest":"assets_custom/tree.png","node.mine":"assets_custom/tree.png"}})";
    check(AssetManifest(local).resolve("tile.forest") == fs::canonical(image), "Missing local manifest");
    std::ofstream(local) << "{";
    check(AssetManifest(local).resolve("tile.forest") == fs::canonical(image), "Malformed manifest");
    std::ofstream(local) << R"({"version":1,"textures":{
        "tile.forest":null, "tile.plains":"assets_custom/tree.png",
        "missing":"assets_custom/no.png", "wrong_type":4,
        "directory":"assets_custom", "escape":"../outside.png"
    }})";
    const AssetManifest manifest(local);
    check(manifest.resolve("node.mine") == fs::canonical(image), "Partial manifest lost defaults");
    check(manifest.resolve("tile.plains") == fs::canonical(image), "Project-relative path");
    for (const auto *key : {"tile.forest", "unknown", "missing", "wrong_type", "directory", "escape"}) {
        check(!manifest.resolve(key), key);
    }
    fs::remove(image);
    check(!manifest.resolve("tile.plains"), "Removed file must allow fallback");
    std::cout << "Asset manifest checks passed\n";
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
