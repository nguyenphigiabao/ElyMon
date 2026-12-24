#include "render/VfxAtlas.h"

#include <algorithm>
#include <cmath>
#include <future>
#include <vector>

#include "core/AssetManager.h"
#include "gfx/SvgLite.h"

namespace elymon {

namespace {

constexpr int kCell = 128;  // pixels of the largest sprite side
constexpr int kPad = 4;     // transparent border so mipmaps do not bleed
constexpr int kBigCell = 256;  // sprites drawn very large (the fire tiger spirit, the flame claw rake)

Image SoftGlow(int size) {
    Image img = GenImageColor(size, size, BLANK);
    auto* px = static_cast<Color*>(img.data);
    const float c = (static_cast<float>(size) - 1.0f) * 0.5f;
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const float d = std::sqrt((x - c) * (x - c) + (y - c) * (y - c)) / c;
            const float a = std::clamp(1.0f - d, 0.0f, 1.0f);
            // Smooth falloff with a brighter centre.
            const float alpha = a * a * (3.0f - 2.0f * a);
            px[y * size + x] = Color{255, 255, 255, static_cast<unsigned char>(alpha * 255.0f)};
        }
    }
    return img;
}

Image SoftRing(int size) {
    Image img = GenImageColor(size, size, BLANK);
    auto* px = static_cast<Color*>(img.data);
    const float c = (static_cast<float>(size) - 1.0f) * 0.5f;
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const float d = std::sqrt((x - c) * (x - c) + (y - c) * (y - c)) / c;  // 0 centre .. 1 edge
            // Ring centred at 0.88 of the radius, sharp outside edge, soft inside fade.
            float a = 0.0f;
            if (d <= 0.96f) a = d >= 0.82f ? 1.0f : std::clamp((d - 0.55f) / 0.27f, 0.0f, 1.0f) * 0.6f;
            if (d > 0.96f) a = std::clamp((1.0f - d) / 0.04f, 0.0f, 1.0f);
            px[y * size + x] = Color{255, 255, 255, static_cast<unsigned char>(a * 255.0f)};
        }
    }
    return img;
}

std::future<Image> Now(Image image) {
    std::promise<Image> done;
    done.set_value(image);
    return done.get_future();
}

// The GPU part here, the pixel work on a worker thread.
std::future<Image> FromSvg(const std::string& path, int cell = kCell) {
    svg::Document doc = svg::Load(path);
    if (!doc.ok) {
        TraceLog(LOG_WARNING, "VFX: %s - using soft glow instead", doc.error.c_str());
        return Now(SoftGlow(kCell / 2));
    }
    const float aspect = doc.viewBox.width / std::max(1.0f, doc.viewBox.height);
    const int w = aspect >= 1.0f ? cell : static_cast<int>(cell * aspect);
    const int h = aspect >= 1.0f ? static_cast<int>(cell / aspect) : cell;
    return std::async(std::launch::async, [layers = svg::RasterizeLayers(doc, w * 2, h * 2), w, h]() {
        Image img = svg::MergeLayers(layers);
        ImageResize(&img, w, h);  // filtered downscale = anti-aliased edges
        return img;
    });
}

}  // namespace

VfxAtlas::~VfxAtlas() {
    if (texture_.id != 0 && IsWindowReady()) UnloadTexture(texture_);
}

float VfxAtlas::Aspect(VfxSprite sprite) const {
    const Rectangle r = Source(sprite);
    return r.height > 0.0f ? r.width / r.height : 1.0f;
}

void VfxAtlas::Build(const std::string& assetRoot) {
    std::string root = assetRoot;
    if (!root.empty() && root.back() != '/') root += '/';
    std::vector<std::future<Image>> making(static_cast<std::size_t>(VfxSprite::Count));
    for (std::size_t i = 1; i < making.size(); ++i) {
        const VfxSprite s = static_cast<VfxSprite>(i);
        if (s == VfxSprite::SoftGlow) {
            making[i] = Now(SoftGlow(kCell));
        } else if (s == VfxSprite::Ring) {
            making[i] = Now(SoftRing(kCell));
        } else {
            const bool big = s == VfxSprite::TigerSpirit || s == VfxSprite::FlameClaw || s == VfxSprite::KomodoJaw ||
                             s == VfxSprite::StormEagle || s == VfxSprite::JaguarSpirit || s == VfxSprite::SalamanderSpirit ||
                             (s >= VfxSprite::FrostSpike && s <= VfxSprite::Tentacle) ||
                             s == VfxSprite::LavaPillar || s == VfxSprite::VolcanoCone || s == VfxSprite::MagmaCrack ||
                             s == VfxSprite::LavaPool || s == VfxSprite::PhoenixSpirit || s == VfxSprite::HellMaw ||
                             s == VfxSprite::MoltenClaw || s == VfxSprite::MagmaSerpent ||
                             (s >= VfxSprite::GlacialPillar && s <= VfxSprite::FrostBeam) ||
                             (s >= VfxSprite::TidalWave && s <= VfxSprite::HippocampusSpirit) ||
                             (s >= VfxSprite::StormCloud && s <= VfxSprite::PegasusSpirit) ||
                             (s >= VfxSprite::QuakeBoulder && s <= VfxSprite::QuakeCrystal && s != VfxSprite::RockShard) ||
                             (s >= VfxSprite::ToxicCloud && s <= VfxSprite::GazeEye && s != VfxSprite::VenomDrop) ||
                             (s >= VfxSprite::CelestialSpireVerdant && s <= VfxSprite::CelestialSpireMagma);
            // The Thunder spirits are drawn the largest of all (wings spread over a whole storm): 512 px so they stay sharp.
            const bool huge = s == VfxSprite::ThunderbirdSpirit || s == VfxSprite::RaijuSpirit || s == VfxSprite::PegasusSpirit ||
                              s == VfxSprite::KrakenMaelstrom ||  // drawn across the whole Kraken's Wrath zone
                              s == VfxSprite::BehemothSpirit || s == VfxSprite::TurtleSpirit || s == VfxSprite::GargoyleSpirit ||
                              s == VfxSprite::HydraSpirit || s == VfxSprite::BasiliskSpirit || s == VfxSprite::ManticoreSpirit;
            making[i] = FromSvg(root + "svg/vfx/" + VfxSpriteName(s) + ".svg", huge ? kBigCell * 2 : big ? kBigCell : kCell);
        }
    }
    making[0] = Now(SoftGlow(16));  // None: never drawn from the atlas, kept for valid indices
    std::vector<Image> images;
    for (std::future<Image>& image : making) images.push_back(image.get());

    // Shelf packing in rows of up to 1024 px.
    const int maxWidth = 1024;
    int x = 0, y = 0, rowH = 0, width = 0;
    std::vector<Vector2> at(images.size());
    for (std::size_t i = 0; i < images.size(); ++i) {
        const int w = images[i].width + kPad * 2;
        const int h = images[i].height + kPad * 2;
        if (x + w > maxWidth) {
            x = 0;
            y += rowH;
            rowH = 0;
        }
        at[i] = {static_cast<float>(x), static_cast<float>(y)};
        x += w;
        rowH = std::max(rowH, h);
        width = std::max(width, x);
    }
    const int height = y + rowH;
    Image atlas = GenImageColor(width, height, BLANK);
    for (std::size_t i = 0; i < images.size(); ++i) {
        const Rectangle dst{at[i].x + kPad, at[i].y + kPad, static_cast<float>(images[i].width),
                            static_cast<float>(images[i].height)};
        ImageDrawImage(&atlas, images[i], static_cast<int>(dst.x), static_cast<int>(dst.y), WHITE);
        rects_[i] = dst;
        UnloadImage(images[i]);
    }
    if (texture_.id != 0) UnloadTexture(texture_);
    BleedTransparentTexels(atlas);
    texture_ = LoadTextureFromImage(atlas);
    UnloadImage(atlas);
    GenTextureMipmaps(&texture_);
    SetTextureFilter(texture_, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(texture_, TEXTURE_WRAP_CLAMP);
    TraceLog(LOG_INFO, "VFX: atlas %dx%d with %d sprites", width, height, static_cast<int>(images.size()) - 1);
}

}  // namespace elymon
