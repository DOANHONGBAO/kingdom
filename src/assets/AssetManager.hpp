#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

#include <raylib.h>

namespace kingdom {

// CPU-only. Only paths to existing files under the project root are returned.
class AssetManifest {
  public:
    explicit AssetManifest(const std::filesystem::path &manifest);
    [[nodiscard]] std::optional<std::filesystem::path> resolve(std::string_view key) const;

  private:
    std::filesystem::path root_;
    std::unordered_map<std::string, std::filesystem::path> textures_;
};

[[nodiscard]] Image makePlaceholder(std::string_view key);

// Owns all texture handles. Call get() on the render thread and destroy the
// manager before closing the window. Callers only borrow the returned handles.
class AssetManager {
  public:
    explicit AssetManager(const std::filesystem::path &manifest);
    ~AssetManager();
    AssetManager(const AssetManager &) = delete;
    AssetManager &operator=(const AssetManager &) = delete;

    [[nodiscard]] Texture2D get(std::string_view key);
    // Optional sprite sheets have no single-image procedural replacement.
    [[nodiscard]] Texture2D optional(std::string_view key);
    [[nodiscard]] bool isFallback(std::string_view key) const;
    [[nodiscard]] Font uiFont();

  private:
    struct Entry {
        Texture2D texture{};
        bool fallback{};
    };
    AssetManifest manifest_;
    Font font_{};
    std::unordered_map<std::string, Entry> cache_;
};

} // namespace kingdom
