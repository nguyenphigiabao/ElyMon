#include "core/AssetManager.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <deque>
#include <thread>
#include <utility>
#include <vector>

#include "core/GameFiles.h"
#include "rlgl.h"

namespace elymon {

void BleedTransparentTexels(Image& image) {
    if (image.data == nullptr || image.width <= 0 || image.height <= 0) return;
    ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    auto* px = static_cast<unsigned char*>(image.data);
    const int w = image.width;
    const int h = image.height;
    const std::size_t n = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
    enum : unsigned char { kOpen = 0, kSolid = 1, kQueued = 2 };
    std::vector<unsigned char> state(n, kOpen);
    double sum[3] = {0.0, 0.0, 0.0};
    std::size_t visible = 0;
    for (std::size_t i = 0; i < n; ++i) {
        if (px[i * 4 + 3] == 0) continue;
        state[i] = kSolid;
        for (int c = 0; c < 3; ++c) sum[c] += px[i * 4 + c];
        ++visible;
    }
    if (visible == 0 || visible == n) return;

    std::vector<int> frontier;
    auto queueNeighbours = [&](int x, int y) {
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                const int nx = x + dx;
                const int ny = y + dy;
                if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
                const int j = ny * w + nx;
                if (state[static_cast<std::size_t>(j)] != kOpen) continue;
                state[static_cast<std::size_t>(j)] = kQueued;
                frontier.push_back(j);
            }
        }
    };
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            if (state[static_cast<std::size_t>(y * w + x)] == kSolid) queueNeighbours(x, y);
        }
    }
    // 16 rings cover every mip level a sprite is drawn at; texels further out take the mean colour.
    std::vector<int> ring;
    std::vector<unsigned char> colour;
    for (int pass = 0; pass < 16 && !frontier.empty(); ++pass) {
        ring.swap(frontier);
        frontier.clear();
        colour.assign(ring.size() * 3, 0);
        for (std::size_t k = 0; k < ring.size(); ++k) {
            const int x = ring[k] % w;
            const int y = ring[k] / w;
            int acc[3] = {0, 0, 0};
            int count = 0;
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    const int nx = x + dx;
                    const int ny = y + dy;
                    if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
                    const std::size_t j = static_cast<std::size_t>(ny * w + nx);
                    if (state[j] != kSolid) continue;
                    for (int c = 0; c < 3; ++c) acc[c] += px[j * 4 + c];
                    ++count;
                }
            }
            for (int c = 0; c < 3; ++c) colour[k * 3 + c] = static_cast<unsigned char>(count > 0 ? acc[c] / count : 0);
        }
        for (std::size_t k = 0; k < ring.size(); ++k) {
            const std::size_t i = static_cast<std::size_t>(ring[k]);
            for (int c = 0; c < 3; ++c) px[i * 4 + c] = colour[k * 3 + c];
            state[i] = kSolid;
        }
        for (const int i : ring) queueNeighbours(i % w, i / w);
    }
    unsigned char mean[3];
    for (int c = 0; c < 3; ++c) mean[c] = static_cast<unsigned char>(sum[c] / static_cast<double>(visible));
    for (std::size_t i = 0; i < n; ++i) {
        if (state[i] == kSolid) continue;
        for (int c = 0; c < 3; ++c) px[i * 4 + c] = mean[c];
    }
}

AssetManager::AssetManager(std::string assetRoot) : assetRoot_(std::move(assetRoot)) {
    if (!assetRoot_.empty() && assetRoot_.back() != '/') assetRoot_ += '/';
}

AssetManager::~AssetManager() { UnloadAll(); }

void AssetManager::Register(SpriteDefinition definition) {
    if (definition.id.empty()) {
        TraceLog(LOG_WARNING, "ASSETS: Ignoring sprite definition without an id");
        return;
    }
    if (lookup_.count(definition.id) != 0) {
        TraceLog(LOG_WARNING, "ASSETS: Sprite '%s' registered twice, keeping the first one", definition.id.c_str());
        return;
    }
    lookup_[definition.id] = static_cast<int>(definitions_.size());
    definitions_.push_back(std::move(definition));
}

void AssetManager::LoadAllSprites(const std::function<void(float)>& progress) {
    if (missing_.texture.id == 0) {
        Image checker = GenImageChecked(32, 32, 8, 8, Color{255, 0, 255, 255}, Color{30, 0, 30, 255});
        missing_.texture = LoadTextureFromImage(checker);
        UnloadImage(checker);
        missing_.worldWidth = 64.0f;
        missing_.worldHeight = 64.0f;
        missing_.baseRadius = 32.0f;
    }

    // The GPU work stays on this thread; the pixel work after it runs on workers, a few sprites ahead. Uploads keep
    // the order of the definitions, so handles are the same as ever.
    const std::size_t ahead = std::clamp<std::size_t>(std::thread::hardware_concurrency(), 2, 16);
    std::deque<Baking> baking;
    auto finishOne = [&]() {
        sprites_.push_back(FinishSprite(definitions_[sprites_.size()], std::move(baking.front())));
        baking.pop_front();
        if (progress) progress(static_cast<float>(sprites_.size()) / static_cast<float>(definitions_.size()));
    };
    sprites_.reserve(definitions_.size());
    for (std::size_t i = sprites_.size(); i < definitions_.size(); ++i) {
        if (baking.size() >= ahead) finishOne();
        baking.push_back(StartSprite(definitions_[i]));
    }
    while (!baking.empty()) finishOne();
    TraceLog(LOG_INFO, "ASSETS: %d sprites ready (%d from PNG files, %d procedural)", SpriteCount(),
             FileSpriteCount(), SpriteCount() - FileSpriteCount());
}

AssetManager::Baking AssetManager::StartSprite(const SpriteDefinition& def) const {
    Baking baking;
    Sprite& sprite = baking.sprite;
    sprite.worldWidth = def.worldWidth;
    sprite.worldHeight = def.worldHeight;
    sprite.baseRadius = def.baseRadius;
    sprite.pivot = def.pivot;

    std::function<Image()> pixels;
    const std::string pngPath = assetRoot_ + def.id + ".png";
    if (const files::Bytes png = files::View(pngPath)) {
        const Image image = LoadImageFromMemory(".png", png.data, static_cast<int>(png.size));
        sprite.fromFile = image.data != nullptr;
        if (sprite.fromFile) pixels = [image]() { return image; };
        else TraceLog(LOG_WARNING, "ASSETS: Failed to load '%s', using procedural art", pngPath.c_str());
    }
    if (!pixels && def.imageGenerator) {
        pixels = def.imageGenerator();
    } else if (!pixels && def.painter) {
        const float ss = std::max(1.0f, def.supersample);
        const int width = std::max(1, static_cast<int>(std::ceil(def.worldWidth * ss)));
        const int height = std::max(1, static_cast<int>(std::ceil(def.worldHeight * ss)));

        RenderTexture2D target = LoadRenderTexture(width, height);
        if (target.id == 0) {
            TraceLog(LOG_WARNING, "ASSETS: Could not create render target for '%s'", def.id.c_str());
            return baking;
        }
        BeginTextureMode(target);
        ClearBackground(BLANK);
        BakeCanvas canvas;
        canvas.center = {static_cast<float>(width) * 0.5f, static_cast<float>(height) * 0.5f};
        canvas.scale = ss;
        def.painter(canvas);
        EndTextureMode();

        // Render textures are stored upside down; copy into a regular texture.
        const Image image = LoadImageFromTexture(target.texture);
        UnloadRenderTexture(target);
        pixels = [image]() {
            Image upright = image;
            ImageFlipVertical(&upright);
            return upright;
        };
    }
    if (pixels) {
        baking.pixels = std::async(std::launch::async, [pixels = std::move(pixels)]() {
            Image image = pixels();
            BleedTransparentTexels(image);
            return image;
        });
    }
    return baking;
}

Sprite AssetManager::FinishSprite(const SpriteDefinition& def, Baking baking) const {
    Sprite sprite = baking.sprite;
    if (baking.pixels.valid()) {
        Image image = baking.pixels.get();
        if (image.data != nullptr) sprite.texture = LoadTextureFromImage(image);
        UnloadImage(image);
    }
    if (sprite.texture.id == 0) {
        TraceLog(LOG_WARNING, "ASSETS: Sprite '%s' has no art, using the missing-texture marker", def.id.c_str());
        return missing_;
    }
    FinalizeTexture(sprite.texture);
    return sprite;
}

void AssetManager::FinalizeTexture(Texture2D& texture) {
    GenTextureMipmaps(&texture);
    SetTextureFilter(texture, TEXTURE_FILTER_TRILINEAR);
    // Mipmaps are box-filtered from 4-9x supersampled bakes: a small negative bias keeps sprites
    // crisp at normal zoom; kept mild because creatures move and rotate (stronger = shimmer).
    rlTextureParameters(texture.id, RL_TEXTURE_MIPMAP_BIAS_RATIO, -33);
    SetTextureWrap(texture, TEXTURE_WRAP_CLAMP);
}

SpriteHandle AssetManager::Find(const std::string& id) const {
    const auto it = lookup_.find(id);
    if (it == lookup_.end()) {
        TraceLog(LOG_WARNING, "ASSETS: Unknown sprite id '%s'", id.c_str());
        return kInvalidSprite;
    }
    return it->second;
}

const Sprite& AssetManager::Get(SpriteHandle handle) const {
    if (handle < 0 || handle >= static_cast<int>(sprites_.size())) return missing_;
    return sprites_[static_cast<std::size_t>(handle)];
}

int AssetManager::TextureCount() const {
    int count = 0;
    for (const Sprite& s : sprites_) count += s.texture.id != 0 && s.texture.id != missing_.texture.id ? 1 : 0;
    for (int i = 0; i < 2; ++i) count += ownsFont_[i] ? 1 : 0;
    return count;
}

double AssetManager::TextureBytes() const {
    // Estimated GPU memory: RGBA8 texels, +1/3 for the mipmap chain.
    auto bytes = [](const Texture2D& t) {
        const double base = static_cast<double>(t.width) * static_cast<double>(t.height) * 4.0;
        return t.mipmaps > 1 ? base * 4.0 / 3.0 : base;
    };
    double total = 0.0;
    for (const Sprite& s : sprites_) {
        if (s.texture.id != 0 && s.texture.id != missing_.texture.id) total += bytes(s.texture);
    }
    for (int i = 0; i < 2; ++i) {
        if (ownsFont_[i]) total += bytes(fonts_[i].texture);
    }
    return total;
}

int AssetManager::FileSpriteCount() const {
    int count = 0;
    for (const Sprite& s : sprites_) count += s.fromFile ? 1 : 0;
    return count;
}

void AssetManager::LoadFonts() {
    std::vector<std::string> ui = {assetRoot_ + "fonts/ui.ttf", assetRoot_ + "fonts/ui.otf"};
    std::vector<std::string> title = {assetRoot_ + "fonts/title.ttf", assetRoot_ + "fonts/title.otf"};

    // Fall back to fonts that ship with Windows (located through %WINDIR%, not a fixed path).
    if (const char* windows = std::getenv("WINDIR"); windows != nullptr) {
        const std::string dir = std::string(windows) + "/Fonts/";
        ui.push_back(dir + "segoeuib.ttf");   // Segoe UI Bold
        ui.push_back(dir + "arialbd.ttf");
        title.push_back(dir + "seguibl.ttf"); // Segoe UI Black
        title.push_back(dir + "ariblk.ttf");
        title.push_back(dir + "segoeuib.ttf");
    }

    LoadFont(FontRole::UI, ui, 96);
    LoadFont(FontRole::Title, title, 160);
}

void AssetManager::LoadFont(FontRole role, const std::vector<std::string>& candidates, int size) {
    const int index = static_cast<int>(role);
    for (const std::string& path : candidates) {
        Font font{};
        if (path.compare(0, assetRoot_.size(), assetRoot_) == 0) {
            const files::Bytes own = files::View(path);
            if (own) font = LoadFontFromMemory(GetFileExtension(path.c_str()), own.data, static_cast<int>(own.size), size, nullptr, 0);
        } else if (FileExists(path.c_str())) {
            font = LoadFontEx(path.c_str(), size, nullptr, 0);  // the player's Windows
        }
        if (font.texture.id == 0 || font.glyphCount <= 0 || font.texture.id == GetFontDefault().texture.id) continue;
        GenTextureMipmaps(&font.texture);
        SetTextureFilter(font.texture, TEXTURE_FILTER_TRILINEAR);
        // Glyphs are baked at 96/160 px and drawn at 12-60 px: without a bias trilinear leans on the
        // next smaller mip and small text turns soft. Text is pixel-snapped, so -0.5 does not shimmer.
        rlTextureParameters(font.texture.id, RL_TEXTURE_MIPMAP_BIAS_RATIO, -50);
        fonts_[index] = font;
        ownsFont_[index] = true;
        TraceLog(LOG_INFO, "ASSETS: Font '%s' loaded", path.c_str());
        return;
    }
    fonts_[index] = GetFontDefault();
    ownsFont_[index] = false;
    TraceLog(LOG_WARNING, "ASSETS: No TTF font found, using raylib's default font");
}

const Font& AssetManager::GetFont(FontRole role) const { return fonts_[static_cast<int>(role)]; }

void AssetManager::UnloadAll() {
    for (Sprite& sprite : sprites_) {
        if (sprite.texture.id != 0 && sprite.texture.id != missing_.texture.id) UnloadTexture(sprite.texture);
    }
    sprites_.clear();
    if (missing_.texture.id != 0) UnloadTexture(missing_.texture);
    missing_ = Sprite{};

    for (int i = 0; i < 2; ++i) {
        if (ownsFont_[i]) UnloadFont(fonts_[i]);
        ownsFont_[i] = false;
        fonts_[i] = Font{};
    }
}

}  // namespace elymon
