#pragma once

#include <vector>

#include "raylib.h"
#include "systems/VfxField.h"

namespace elymon {

// Draws every VfxField of one layer in one batch with one shader (VFX Overhaul, 2026-12-22). The noise texture, the
// ramp texture and the shader are made once in Init; each shape carries its age, seed and numbers in its vertices.
class FieldRenderer {
public:
    FieldRenderer() = default;
    ~FieldRenderer();
    FieldRenderer(const FieldRenderer&) = delete;
    FieldRenderer& operator=(const FieldRenderer&) = delete;

    void Init();  // needs the window; Ready() stays false if the shader does not compile
    void Unload();
    bool Ready() const { return shader_.id != 0; }

    void Draw(const std::vector<VfxField>& fields, int layer, Rectangle view, float time) const;
    // Shapes made by a renderer itself for one frame (projectile bodies, auras): Begin, any number of Put, End.
    void Begin(float time) const;
    void Put(const VfxField& field) const;  // uses field.age / field.life and field.seed as they are
    void End() const;

private:
    Shader shader_{};
    Texture2D noise_{}, ramps_{};
    int timeLoc_ = -1, rampLoc_ = -1;
};

}  // namespace elymon
