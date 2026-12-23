# GRAPHICS_QUALITY.md — Chất lượng hiển thị (đợt 2026-12-22, trước v1.0.0)

Đợt này chỉ đổi cách vẽ ra màn hình. Không đổi asset, màu, hình, gameplay, chỉ số, AI, hitbox.

## 1. Hiện trạng trước đợt (khảo sát)

| Thành phần | Trước đợt | Đánh giá |
|---|---|---|
| Cửa sổ | `FLAG_MSAA_4X_HINT` từ `balance.json` (`window.msaa`) | Đo bằng `glGetIntegerv(GL_SAMPLES)`: **4 mẫu**, MSAA thật sự chạy |
| Sprite SVG (pet, boss, NPC, vũ khí, giáp) | Rasterize trong RenderTexture ở **6× (pet) / 8–9× (boss) / 4×** cỡ thế giới, rồi mipmap + trilinear | Siêu mẫu đủ tới 4K (pet Mythical lớn nhất ở 1440p ≈ 3,9 px/đơn vị < 6) |
| Icon kỹ năng, VFX atlas, NPC | Rasterize 2× rồi thu nhỏ có lọc | Tốt |
| Nền (terrain shader) | Mép nước, nứt, sóng đã khử răng cưa bằng `fwidth` | Tốt |
| Font | Segoe UI Bold 96 px / Black 160 px, mipmap + trilinear, vị trí làm tròn pixel | Chữ nhỏ (12–16 px) hơi mềm: trilinear nghiêng về mip nhỏ hơn |
| Minimap / World Map | Ảnh 2550² chỉ bilinear, không mipmap | World Map thu nhỏ ~2,5× → lấp lánh / răng cưa |
| Mép trong suốt của sprite | RGB = 0 (đen) ở texel trong suốt | Khi thu nhỏ, mipmap trộn đen vào mép: viền sẫm ở hình sáng không có nét mực (VFX băng, sương, tuyết) |
| FXAA / tuỳ chọn AA | Không có | — |

Đo trên cảnh boss: tắt hẳn MSAA chỉ đổi **0,27 %** điểm ảnh, vì gần như mọi thứ trong thế giới là sprite đã khử răng cưa từ lúc bake. MSAA chủ yếu làm mịn hình vẽ trực tiếp (vòng, tia, đường, panel UI).

## 2. Đã làm

1. **Anti-Aliasing cho lớp thế giới** (`render/WorldAntiAliasing`):
   - **MSAA 4x** (mặc định): như trước, vẽ thẳng lên framebuffer 4 mẫu.
   - **FXAA**: thế giới vẽ vào một RenderTexture đúng cỡ màn hình (chỉ tạo lại khi đổi cỡ cửa sổ), rồi qua shader FXAA 3.11 (bản quality, subpixel 0,5 thay vì 0,75 để giữ chi tiết VFX). Shader nhúng trong code, biên dịch một lần lúc khởi động.
   - **Off**: tắt `GL_MULTISAMPLE` khi vẽ thế giới (UI vẫn MSAA).
   - Không gộp MSAA + FXAA: RenderTexture của raylib không đa mẫu, và FXAA chồng lên MSAA chỉ làm mềm thêm sprite vốn đã mịn.
   - Máy không có MSAA (GL_SAMPLES ≤ 1): Settings không cho chọn MSAA, giá trị MSAA đã lưu chạy như FXAA.
2. **UI và chữ không bao giờ qua FXAA.** `WorldRenderer::Render` tách đôi: phần thế giới, rồi `RenderOverlays` (thanh máu trên đầu, nhãn NPC, chữ nổi sát thương / "+3 Wood", vẽ debug F3, lớp không khí màn hình) vẽ **sau** FXAA, đúng thứ tự cũ. HUD, menu, tooltip vẽ sau cùng như trước.
3. **Mipmap sắc hơn**: font LOD bias −0,5, sprite −0,33 (`RL_TEXTURE_MIPMAP_BIAS_RATIO`). Sprite nhẹ hơn vì sinh vật di chuyển, xoay (bias mạnh hơn sẽ lấp lánh). VFX atlas giữ mặc định (hạt mềm, không cần sắc).
4. **Chống viền sẫm** (`BleedTransparentTexels`, `core/AssetManager`): trước khi tạo mipmap, texel trong suốt nhận màu của texel nhìn thấy gần nhất (16 vòng, xa hơn lấy màu trung bình). Alpha và mọi texel nhìn thấy giữ nguyên từng byte, nên ở cỡ gốc không đổi gì. Áp cho mọi sprite bake, PNG ghi đè và VFX atlas. Thời gian khởi động không đổi thấy được (9–12 s cả hai cách, trong độ nhiễu).
5. **Minimap / World Map có mipmap + trilinear**, tạo lại một lần mỗi khi ảnh bản đồ tải xong (`RefreshMinimapMips`).
6. **Settings > Graphics > Anti-Aliasing**: Off / FXAA / MSAA 4x, đổi ngay không cần khởi động lại, lưu `antiAliasing` trong `saves/settings.json`. Cờ dev `--aa off|fxaa|msaa` (không ghi Settings).

## 3. Không làm (và lý do)

- **Tăng độ phân giải bake SVG**: đã đủ tới 4K (xem §1); tăng thêm chỉ tốn VRAM (~680 MB texture hiện nay).
- **SDF/MSDF font**: chữ đã bake 96/160 px và làm tròn pixel; bias −0,5 đủ cho chữ nhỏ. SDF làm chữ 12–14 px kém hơn bitmap.
- **Ký tự tiếng Việt / ký tự đặc biệt trong font**: toàn bộ chữ trong game và `data/*.json` là ASCII, không có ký tự nào ngoài bảng đã nạp.
- **Tuỳ chọn Texture Filtering (Bilinear/Trilinear)** và **Graphics Quality Low/Medium/High**: trilinear luôn tốt hơn với kiểu art này và gần như miễn phí; VFX Quality đã có. Thêm tuỳ chọn sẽ không có tác dụng thấy được. (2026-12-22, lượt 4: Graphics Quality đã có, cho ánh sáng và thời tiết; xem `docs/ENVIRONMENT_DESIGN.md`.)
- **Sửa cách hoà alpha khi bake trong RenderTexture** (nét bán trong suốt bake ra hơi trong và sẫm hơn SVG gốc): sửa sẽ đổi màu những hình chủ dự án đã duyệt, nên để lại, chỉ ghi ở đây.

## 4. Kết quả

- MSAA khác FXAA ~1,5 % điểm ảnh, chỉ ở mép hình trong thế giới (ảnh `outputs/gfx/after_fxaa/diff_*.png`); UI và chữ nổi không đổi. Chữ "Training Ground" sơn trên mặt đất là một phần của nền nên vẫn qua FXAA.
- FPS không khoá khung, 8 s mỗi lượt, Release, laptop (`tools/bench_aa.sh`):

| Cảnh | MSAA 4x | FXAA | Off | 1% low (MSAA) | Khung > 16,7 ms |
|---|---|---|---|---|---|
| Khám phá (đi bộ, Verdant) | 682 | 678 | 688 | 315 | 0 |
| Infernal Dragon + Cerberus | 498 | 499 | 503 | 265 | 0 |
| Storm Pegasus Q/E/F/R liên tục (~1200 hạt) | 535 | 515 | 532 | 249 | 0 |
| Ancient Magma Celestial + Hydra | 538 | 533 | 536 | 264 | 0 |

  Chênh lệch nằm trong độ nhiễu: game bị giới hạn bởi CPU, FXAA trên GPU gần như không tốn.
- Độ phân giải: đã chụp 1280×720 và 1600×900 (FXAA, cảnh boss): UI, chữ, minimap đúng tỉ lệ. 1920×1080 và 2560×1440 **chưa kiểm được** vì màn hình laptop 1920×1200 tự thu cửa sổ về 1766×993; cách tính (RenderTexture theo `GetScreenWidth/Height`, camera theo chiều cao màn hình) giống nhau ở mọi cỡ.
- Ảnh: `outputs/gfx/before/`, `after/` (MSAA), `after_fxaa/`, `bias/`, `aa/`, `res/`. Chụp lại: `bash tools/gfx_shots.sh "<thư mục>" [--aa fxaa]`.
