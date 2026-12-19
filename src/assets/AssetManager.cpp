#include "AssetManager.hpp"

#include <fstream>
#include <cstdlib>
#include <limits>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

namespace kingdom {
namespace fs = std::filesystem;
namespace {

nlohmann::json readTextures(const fs::path &file) {
    std::ifstream stream(file, std::ios::binary);
    if (!stream) return {};
    auto doc = nlohmann::json::parse(stream, nullptr, false);
    if (!doc.contains("version") || doc["version"] != 1 || !doc.contains("textures") ||
        !doc["textures"].is_object()) {
        return {};
    }
    return std::move(doc["textures"]);
}

// Read with filesystem::path so non-ASCII Windows paths work with raylib.
Texture2D loadPng(const fs::path &file) {
    std::error_code ec;
    const auto size = fs::file_size(file, ec);
    if (ec || size == 0 || size > std::numeric_limits<int>::max()) return {};
    std::ifstream stream(file, std::ios::binary);
    if (!stream) return {};
    std::vector<unsigned char> bytes(static_cast<std::size_t>(size));
    if (!stream.read(reinterpret_cast<char *>(bytes.data()), static_cast<int>(size))) return {};
    Image image = LoadImageFromMemory(".png", bytes.data(), static_cast<int>(size));
    if (!image.data) return {};
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    return texture;
}

} // namespace

AssetManifest::AssetManifest(const fs::path &manifest) {
    std::error_code ec;
    const auto absolute = fs::absolute(manifest, ec);
    if (ec) return;
    const auto dataDir = fs::canonical(absolute.parent_path(), ec);
    if (ec) return;
    root_ = dataDir.parent_path();
    auto textures = readTextures(dataDir / "asset_manifest.example.json");
    if (auto overrides = readTextures(manifest); overrides.is_object()) {
        if (!textures.is_object()) textures = nlohmann::json::object();
        textures.update(overrides);
    }
    for (const auto &[key, value] : textures.items()) {
        if (!value.is_string()) continue;
        const auto &file = value.get_ref<const std::string &>();
        if (file.empty() || file.find('\0') != std::string::npos) continue;
        const fs::path relative{std::u8string(file.begin(), file.end())};
        if (relative.has_root_path()) continue;
        textures_.emplace(key, relative);
    }
}

std::optional<fs::path> AssetManifest::resolve(std::string_view key) const {
    const auto it = textures_.find(std::string(key));
    if (it == textures_.end()) return std::nullopt;
    std::error_code ec;
    const auto file = fs::canonical(root_ / it->second, ec);
    if (ec || !fs::is_regular_file(file, ec)) return std::nullopt;
    const auto relative = file.lexically_relative(root_);
    if (relative.empty() || *relative.begin() == "..") return std::nullopt;
    return file;
}

AssetManager::AssetManager(const fs::path &manifest) : manifest_(manifest) {}

AssetManager::~AssetManager() {
    if (font_.texture.id && font_.texture.id != GetFontDefault().texture.id) UnloadFont(font_);
    for (const auto &[key, entry] : cache_) {
        if (entry.texture.id) UnloadTexture(entry.texture);
    }
}

Font AssetManager::uiFont() {
    if (font_.texture.id) return font_;
    const auto win = std::getenv("WINDIR");
    auto path = manifest_.resolve("ui.font").value_or(fs::path(win ? win : "C:/Windows") / "Fonts" /
                                                      "seguisb.ttf");
    std::vector<int> codes;
    for (auto [first, last] : {std::pair{32, 255}, {256, 417}, {431, 432}, {7680, 7935}})
        for (int c = first; c <= last; ++c)
            codes.push_back(c);
    font_ = LoadFontEx(path.string().c_str(), 40, codes.data(), int(codes.size()));
    if (!font_.texture.id) return GetFontDefault();
    SetTextureFilter(font_.texture, TEXTURE_FILTER_BILINEAR);
    return font_;
}

Texture2D AssetManager::optional(std::string_view key) {
    auto [it, fresh] = cache_.try_emplace(std::string(key));
    auto &entry = it->second;
    if (fresh) {
        if (const auto file = manifest_.resolve(key)) entry.texture = loadPng(*file);
        if (entry.texture.id) SetTextureFilter(entry.texture, TEXTURE_FILTER_POINT);
    }
    return entry.fallback ? Texture2D{} : entry.texture;
}

Texture2D AssetManager::get(std::string_view key) {
    if (auto loaded = optional(key); loaded.id) return loaded;
    auto &entry = cache_[std::string(key)];
    if (entry.texture.id) return entry.texture;
    entry.fallback = !entry.texture.id;
    if (entry.fallback) {
        Image image = makePlaceholder(key);
        if (image.data) {
            entry.texture = LoadTextureFromImage(image);
            UnloadImage(image);
        }
    }
    if (entry.texture.id) SetTextureFilter(entry.texture, TEXTURE_FILTER_POINT);
    return entry.texture;
}

bool AssetManager::isFallback(std::string_view key) const {
    const auto it = cache_.find(std::string(key));
    return it != cache_.end() && it->second.fallback;
}

} // namespace kingdom
