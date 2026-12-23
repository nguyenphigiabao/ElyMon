# Ánh sáng, ngày đêm và thời tiết (2026-12-22)

Theo brief "ADVANCED GRAPHICS, SHADERS, DAY & NIGHT & DYNAMIC WEATHER SYSTEM". Toàn bộ chỉ để nhìn và nghe: không hệ gameplay nào đọc các giá trị này, không ghi vào save.

## 1. Thứ tự vẽ
1. Thế giới vẽ như trước (`WorldRenderer::Render`), có MSAA/FXAA theo Settings. Thời tiết thêm hai lớp: vệt nước văng trên đất (`DrawWeatherGround`, dưới nhân vật) và mưa, tuyết, tro trong không khí (`DrawWeatherAir`).
2. `WorldPost::Apply` chép khung hình một lần (`glCopyTexSubImage2D`), vẽ bản đồ ánh sáng nhỏ, bloom, rồi một shader ghép: méo nhiệt / sóng chấn → ánh sáng → bloom → sương → màu → chớp → tối góc.
3. Thanh máu trên đầu, tên, chữ nổi, HUD, minimap, menu vẽ sau cùng, không bị shader nào đụng tới.

Shader và texture tạo một lần; RenderTexture chỉ tạo lại khi đổi cỡ cửa sổ hoặc Graphics Quality. Shader lỗi: ghi log, tắt phần này, game vẫn chạy và vẫn tối/sáng theo giờ bằng một lớp nhân màu.

## 2. Ánh sáng (`render/WorldLights.cpp`)
- Nguồn: người chơi và pet (chỉ khi trời tối), trượng / súng pha lê, pet Mythical, đạn và vùng chiêu, vũ khí, boss, Celestial, đạn và vũng của boss, đèn của NPC, tinh thể Celestial, cây và đá phát sáng, dung nham, đom đóm, tàn lửa, mọi hạt sáng của chiêu.
- Giới hạn đèn 24 / 48 / 96 / 160 và hạt sáng 120 / 350 / 800 / 1400 theo Low / Medium / High / Ultra; đèn ngoài màn hình bị bỏ, đèn xa giữa màn hình bị cắt trước. Đèn của người, pet, trận đánh luôn giữ.
- Chống cháy sáng: tổng đèn bị nén, đất trắng (tuyết, cát) nhận ít hơn, bloom trộn kiểu "screen". Bloom chỉ lấy điểm vừa sáng vừa nằm trong đèn, ưu tiên màu đậm.

## 3. Ngày và đêm (`systems/EnvironmentSystem`)
Bình minh 120 s, ngày 360 s, hoàng hôn 120 s, đêm 300 s. Mỗi run và mỗi lần Continue bắt đầu lúc trời vừa sáng hẳn. Chạy theo thời gian thế giới: Pause thì dừng, chết hoặc đổi biome thì không đặt lại. Không bao giờ tối dưới 42 % độ sáng, kể cả đêm bão. Bóng đổ nghiêng theo mặt trời (High trở lên).

## 4. Thời tiết
- Mỗi biome có thời tiết riêng, chạy độc lập; cái nhìn thấy là phần trộn tại camera. Vì vậy đi qua ranh giới và Biome Shift đều tự chuyển dần, không có hạt sót lại.
- Đi từng bậc: Clear → Rain → Heavy Rain → Thunderstorm; Snow → Blizzard. Mỗi đợt 2–4 phút, bậc chuyển 35–50 s, nghỉ quang 1–2 phút.
- Hạt mưa/tuyết/tro không được sinh ra hay lưu: vị trí cố định trong một ô lặp lại, trôi theo gió; số lượng = độ mạnh × chất lượng.
- Sương luôn mỏng quanh người chơi. Sấm đến sau chớp 0,5–3 s, hai chớp cách nhau ít nhất 9 s, mỗi chớp một nhịp mềm.

Mọi thời lượng, xác suất theo biome, màu và độ dày sương, bloom, vignette nằm trong `data/environment.json` (sửa rồi mở lại game, không cần build).

## 5. Âm thanh
Năm âm tổng hợp nguyên bản: `weather/rain`, `weather/heavy_rain`, `weather/blizzard`, `weather/thunder` (3 biến thể), `ambient/night`. Theo Master và SFX Volume; thay bằng file ở `assets/audio/sfx/<tên>.wav`. Chim và mòng biển im khi đêm hoặc mưa lớn.

## 6. Settings > Lighting & Weather
Graphics Quality (Low / Medium / High / Ultra, mặc định High), Dynamic Lighting, Bloom, Shadows, Fog Effects, Weather Effects, Environmental Particles, Post-processing, Day & Night Cycle. Lưu trong `saves/settings.json`. VFX Quality cũ vẫn chỉ dành cho hiệu ứng chiêu.

## 7. Cờ dev
`--time sunrise|day|sunset|night|<giây>`, `--weather clear|light_rain|rain|heavy_rain|thunderstorm|snow|blizzard|fog|ashfall|heat_haze`, `--gfx 0..3`, `--gfx-off lighting,bloom,shadows,fog,weather,particles,post,day` (hoặc `all`), `--open-settings graphics`. Test riêng: `ELYMON_TEST_ONLY=environment`.

## 8. Số đo (Release, không giới hạn FPS, laptop, có một bản game khác đang mở)
| Cảnh | Tắt hết | High | Ultra | Low |
|---|---|---|---|---|
| Đi bộ, đêm, mưa to | 557 | 291 | 286 | 329 |
| Infernal Dragon + Cerberus, đêm, tro | 359 | 244 | – | – |

Không khung nào quá 16,7 ms. Chạy 25 s với chất lượng, công tắc, giờ và thời tiết đổi mỗi 20 khung: không lỗi, RAM không tăng đáng kể (2094 → 2112 MB). Đổi Graphics Quality tốn một khung khoảng 17 ms.

## 9. Không làm
- **Normal mapping:** asset không có normal map; tự sinh từ màu làm nét viền cartoon bị nổi xấu.
- **Parallax:** góc nhìn thẳng từ trên xuống, không có lớp nền xa để trượt.
- **Phản chiếu vật thể thật trên nước:** dùng ánh sáng lấp lánh theo giờ và màu trời trong vũng nước.
- **Bóng động theo từng đèn:** brief yêu cầu tránh; bóng mềm dưới chân đổi theo mặt trời.
- **Lửa trại:** game chưa có vật thể này.
