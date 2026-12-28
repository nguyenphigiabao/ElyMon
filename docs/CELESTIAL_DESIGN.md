# Celestial Crystal System (2026-12-13)

Trạng thái: đã triển khai, **chờ chủ dự án xem, nghe và chơi thử, chưa commit**. Mọi số liệu là số thử.

Theo brief "Celestial Crystal System" và ảnh mẫu (bảng 6 pha lê + 6 Celestial; ảnh cụm băng nhỏ ở Tundra chủ dự án thấy "khá oke" làm mẫu cho bậc Small). Kèm theo: bản đồ mở rộng ×1,5 mỗi chiều.

## 1. Bản đồ ×1,5 mỗi chiều

- `data/balance.json`: `world.width/height` 40 800 → **61 200**; Verdant `verdantRadius` 10 460 → 15 690. Lưới địa hình 1914².
- Mọi khoảng cách vùng ngoài, số hồ/đảo/chỗ lội, số prop vẫn co giãn theo `Terrain::MapScale()` / `AreaScale()` như các lần mở rộng trước (diện tích ×2,25, `AreaScale` ≈ 18,06).
- Thú hoang: giới hạn hệ số tổ mỗi vùng 12 → 30 (`WildlifeSystem.cpp`) để giữ mật độ.
- Minimap / World Map: độ phân giải ảnh tối đa 2550², số đơn vị/pixel tự tăng theo kích thước bản đồ.
- Save cũ (bản đồ 20 400 hoặc 40 800) mở được: toạ độ dời theo trại mới như lần 4H (`SessionSave.cpp`).

## 2. Pha lê

Sáu loại theo biome × ba bậc = 18 loại (`tools/gen_celestial_svg.py` → `assets/svg/celestial/crystals/<biome>_<small|large|ancient>.svg`):

| Biome | Pha lê | Nền |
|---|---|---|
| Verdant Forest | xanh lục, lá non mọc quanh | rêu, lá |
| Frozen Tundra (Glacial) | xanh băng | tuyết đọng |
| Shadow Woods | tím sẫm | đá vỏ chai, sừng tối (Ancient) |
| Golden Dunes (Solar) | vàng cam | cát, tia nắng (Ancient) |
| Azure Coast (Tidal) | xanh biển | vũng nước, vòng sóng |
| Inferno Highlands (Magma) | đỏ cam | đá bazan nứt dung nham |

- **Small**: cụm 4–6 mảnh thấp (theo ảnh cụm băng chủ dự án thích).
- **Large**: một mũi cao nghiêng, nhiều mảnh phụ, nền đá rộng, đốm sáng giữa.
- **Ancient**: "thánh đường" pha lê: mũi trung tâm rất cao, hai mũi phụ, nhiều tầng mảnh, bệ đá bậc, viên ngọc tim sáng mạnh, trang trí theo biome.
- Nền dưới pha lê là vệt loang không đều (không phải đĩa tròn phẳng).
- Trạng thái vẽ: ngủ (thở sáng nhẹ, thỉnh thoảng có ánh lấp lánh chạy lên mũi), đang roll (rung mạnh dần, sáng dần), vỡ (chỉ còn nền đá và gốc mảnh, mảnh vụn nằm quanh: Celestial đã thức), tắt (xám, không sáng: roll thất bại).

### Phân bố (`CelestialSystem::Generate`, mỗi chu kỳ biome)

Số liệu trong `data/celestials.json` → `crystals`. Đếm **theo vùng và chu kỳ, không co giãn theo diện tích** (brief: không tăng mật độ theo bản đồ).

- Mỗi vùng: 16 Small lẻ, 5 Large, 3 cụm; 35 % có thêm một Ancient lẻ; 6 % một cụm Ancient (1 Ancient + 3 Large, cực hiếm). Hệ số biome: Verdant 1, Glacial 0,9, Shadow 1, Solar 0,85, Tidal 0,7, Magma 0,9.
- Cụm thường 3–4 pha lê trong bán kính 300, phần lớn Small (30 % pha lê giữa là Large).
- Pha lê lẻ / cụm cách nhau ≥ 1500 (Ancient lẻ 2250), chỉ ở đất trống, đủ chỗ đánh (300 quanh), không ở nước, không sát vật cản; cách trại ≥ 2600; tránh bãi cỏ phía đông trại, landmark, bãi boss, hang boss biển.
- Một trường nhiễu tần số thấp làm có vùng thưa, vùng dày.
- Mỗi chu kỳ một seed mới (seed thế giới trộn số chu kỳ).

## 3. Kích hoạt

1. Người chơi vào tầm (Small 150, Large 210, Ancient 280) → pha lê sáng và rung, âm `celestial/charge`.
2. **Roll một lần duy nhất** cho pha lê đó trong chu kỳ: 70 % thức, 30 % tắt.
3. Sau 0,7 s: thắng → pha lê vỡ, Celestial trồi lên trước pha lê, hướng về người chơi (không trên người chơi, pet, nước), hiệu ứng thức tỉnh + âm `celestial/awaken`, thông báo "<tên> (Lv N) awakens from the crystal!"; thua → pha lê tắt, "The crystal's light fades. Nothing stirs."
4. Pha lê đã roll không roll lại cho tới lần xoay biome sau (lại gần nhiều lần cũng vậy).
- Giới hạn: tối đa 2 Celestial thức cùng lúc trong một cụm, 6 trong cả thế giới (pha lê chưa roll đứng chờ cho tới khi có chỗ).

## 4. Celestial

18 boss bậc `Celestial` trong `data/celestials.json` (sinh bởi `tools/gen_celestials_data.py`), nạp thêm vào bảng boss (`BossDatabase::Append`). Một bộ não chung `src/systems/CelestialBosses.cpp` theo `BossMove::kind`. Hình người cao ghép từ khối pha lê, lõi ngực phát sáng (`tools/gen_celestial_svg.py` → `assets/svg/celestial/<biome>_<s|h>/`).

| Bậc | Thân | Cấp | HP (Lv thấp nhất) | EXP |
|---|---|---|---|---|
| Small | mảnh, nhanh | 15–20 | 1066–1690 | 300–500 |
| Large | to, nặng | 25–30 | 3526–5590 | 800–1200 |
| Ancient (Elite) | to, nặng, có quầng nguyên tố, thanh máu HUD | 35–40 | 13 120–20 800 | 2000–3000 |

Cấp roll ngẫu nhiên trong dải; mỗi cấp trên mức thấp nhất: +4 % sát thương, +5 % HP, +1 giáp. EXP nội suy theo cấp.

Phong cách theo biome (theo bảng mẫu): Verdant chiến binh nhanh (lưỡi lá trên tay, nhảy, chuỗi chém); Glacial tank băng (khiên băng trên tay, Ice Ward che chắn); Shadow sát thủ (vuốt dài, dịch chuyển ra sau lưng, lao); Solar hỗ trợ (vầng tia nắng sau đầu, hồi máu và che khiên cho Celestial gần, choáng); Tidal pháp sư (giữ khoảng cách, cầu nước làm chậm, xoáy nước kéo vào); Magma đấu sĩ (nắm đấm lớn, lao, phun trào, để lại dung nham, bỏng).

Mỗi chiêu có cảnh báo đỏ trên đất trước khi trúng (chuẩn bị 0,36–0,48 s cho chuỗi đòn gần và cầu bắn nhanh của bậc Small, các chiêu khác ≥ 0,5 s), đánh trúng cả người chơi lẫn pet. Ancient có chiêu Elite riêng, ép cả người chơi và pet: Overgrowth, Absolute Zero, Twin Shadows, Solar Crown, Maelstrom, Cataclysm. Celestial nổi giận (gầm, nhanh hơn) khi còn dưới 35 % máu (Small, Large) hoặc 50 % (Ancient). Ra ngoài vùng giữ (leash) quanh pha lê hoặc cách người chơi trên 1450 quá 3 s thì quay về pha lê, hồi 10 %/s. Animation: trồi lên, đứng, đi, ra đòn từng loại, trúng đòn, chết (nứt sáng, sụp, vỡ tung thành mảnh pha lê).

VFX `src/systems/CelestialVfx.cpp` (từ 2026-12-14 chỉ còn sức mạnh nguyên tố theo biome, đất đá bắn lên, vết nứt; không cọc pha lê, không vòng, không đĩa; xem §11), 12 sprite (`vfx/celestial/shard_*` còn dùng cho đạn và khi thân Celestial vỡ; `spire_*` không còn dùng). 22 âm tổng hợp `celestial/*` (`src/systems/CelestialAudio.cpp`: chuông pha lê, tiếng nứt, tiếng vỡ, tiếng nổ trầm). **Bên triển khai không nghe được âm.**

## 5. Thưởng (`GameSession::RewardCelestial`)

- EXP theo cấp trong dải, qua đường thưởng sẵn có: người chơi nhận EXP; pet hạ đòn cuối / hỗ trợ nhận như boss (`GrantPetKillExp`, hỗ trợ 60 %).
- Gold theo def (+10 % mỗi cấp trên mức thấp nhất).
- Rơi đồ: Small 2–3 **Celestial Shard**, 25 % một **Elemental Core**; Large 4–6 Shard, 50 % 1–2 Core; Ancient 10–14 Shard, 50 % 3–4 Core, 30 % 1–2 **Crystal Essence**.
- Không nhận hai lần: cái chết của một Celestial chỉ được thưởng một lần (đòn đánh vào xác không tính); pha lê đã vỡ không roll lại trong chu kỳ, nên không thể đứng chờ "nuôi" Celestial.

## 6. Biome Shift, Save/Load

- Khi xoay biome xong: mọi Celestial còn sống (trừ con đang chết) tan biến không thưởng, hiệu ứng tan gần người chơi; toàn bộ pha lê chu kỳ cũ bị xoá; pha lê mới rải theo bố cục mới với seed mới.
- Celestial thường không giữ đồng hồ xoay biome; Ancient đang đánh thì giữ như boss.
- Save (khoá tuỳ chọn `celestials`, vẫn save v5): chu kỳ + từng pha lê (vị trí, biome, bậc, cụm, vùng, trạng thái, kết quả roll, cấp). Load cùng chu kỳ: pha lê giữ trạng thái; pha lê đang sáng được chốt theo roll đã có; Celestial đang thức đứng lại cạnh pha lê với đúng cấp. Save khác chu kỳ hoặc không có khoá: rải mới.

## 7. Cờ dev

- `--spawn-crystal biome:tier[,...]` (biome: verdant glacial shadow solar tidal magma; tier 0/1/2) đặt pha lê phía trên người chơi, vừa trong tầm kích hoạt (sáng ngay); `--spawn-crystal all` đặt đủ 18 loại thành lưới quanh người chơi (ngoài tầm kích hoạt).
- `--crystal-roll win|lose` ép kết quả roll.
- **Celestial Test** (2026-12-13, lượt 2): `--celestial-test <hệ>:<small|large|ancient>[:<cấp>]` (có thể thêm `--quickstart <pet>`, không có thì mở màn chọn pet như Boss Test), hoặc nhấp đúp `Test Celestials.cmd <hệ> <bậc> [cấp] [pet]`. Người chơi Lv 50, từ 2026-12-26 mặc sẵn bộ giáp Celestial và cầm sẵn ElemenStaff (phím 6), có Starfall Glaive (phím 9), pet Lv 40 đủ chiêu, một pha lê ngay trong tầm kích hoạt luôn thức Celestial ở đúng cấp chọn (bỏ trống = roll trong dải của bậc; cấp dưới dải thì chỉ số giữ mức sàn của dải). Phím **N**: gọi thêm một pha lê cùng loại (vẫn theo giới hạn 2/cụm, 6 cả thế giới). Sở hữu sẵn đủ 30 Base Pet (Lv 40, mọi điểm đã cộng) và cả 18 dạng Mythical: **P** mở Pet Collection (tab Base / Mythical), Equip đổi ngay giữa trận, không chờ 15 s, pet mới đầy máu, Celestial vẫn ở nguyên; pet không tự tiến hoá. Chết thì hồi sinh vẫn Lv 50 với bộ đồ này. Cờ `--swap-pet <id> N` chạy được trong Celestial Test (chụp ảnh). Không ghi save thật.
- Gallery trang 10 (`--gallery-page 9`): 18 pha lê; trang 11 (`--gallery-page 10`): bốn trạng thái pha lê + 12 thân Celestial.

## 8. Mã nguồn

`include/systems/CelestialSystem.h`, `src/systems/CelestialSystem.cpp` (pha lê), `src/systems/CelestialBosses.cpp` (AI), `CelestialVfx.*`, `CelestialAudio.cpp`, `src/render/CelestialRenderer.cpp` (vẽ), `src/core/BossActions.cpp` (`RewardCelestial`, thông báo), `src/core/SessionSave.cpp`, `src/gfx/BossArt.cpp` (đăng ký sprite), `data/celestials.json`, `tools/gen_celestials_data.py`, `tools/gen_celestial_svg.py`. Test `TestCelestialCrystals` trong `tests/test_main.cpp`.

## 9. Kiểm chứng (2026-12-13)

- Release/Debug **2095 checks/bản, 0 failures** (trước đợt này 1866; phần lớn số tăng là check cũ chạy trong vòng lặp theo đảo, hồ của bản đồ lớn hơn). `TestCelestialCrystals` (21 check): dữ liệu 18 Celestial (cấp, EXP, Elite), phân bố (đủ 6 biome, đúng biome vùng, cách trại, trên đất, cụm 3–4, phần lớn Small, Ancient hiếm, khoảng cách), roll một lần (thua thì không roll lại dù ép thắng), thắng thì đúng Celestial và cấp trong dải, không trồi lên người chơi, Save/Load giữ trạng thái và Celestial đang thức, thưởng một lần, tỉ lệ thức ~70 % (18/24 trong lượt chạy), Biome Shift dọn Celestial và rải pha lê mới theo bố cục mới.
- Test tìm ra lỗi âm: bộ lọc LowPass 9000 Hz trong âm Celestial ra NaN (bộ lọc trạng thái biến thiên không ổn định ở tần số cao), đã hạ 5200 Hz; tia lách tách truyền độ lệch sai đơn vị (Hz thay vì tỉ lệ), đã sửa.
- Đo Release 10 s, không giới hạn khung: đi bộ 696 FPS (bản đồ 40 800 cùng build: 857), 6 Celestial Large cùng đánh 514 FPS, khung lâu nhất 2,9 ms; khởi động 11,3 s (40 800: 10,0 s); RAM private ~1,87 GB (40 800: ~1,68 GB).
- Ảnh trên màn hình laptop: `outputs/celestial/` (gallery_9b: 18 pha lê; gallery_10: trạng thái + 12 thân; ingame_18; awaken_glacial_25/80/360; six_small; six_large; ancient_magma_170).
- Chưa làm / chưa kiểm: âm chưa nghe; chưa chơi một trận dài với từng Celestial; số liệu là số thử.

## 10. Cân bằng theo chủ dự án

- 2026-12-14: Ancient Magma Celestial đánh quá đau → mọi sát thương của nó giảm 20 % (`DAMAGE_TUNE` trong `tools/gen_celestials_data.py`). Ở Lv 35: Magma Smash 93 → 75, Magma Charge 103 → 83, Eruption 90 → 72, Molten Quake 97 → 77, Meteor Fall 117 → 93, vũng dung nham 20 → 16, Cataclysm (Elite) 133 → 107; mỗi cấp trên 35 vẫn +4 % (Lv 40: ×1,2). Máu, tốc độ, bỏng và 17 Celestial khác không đổi.

## 11. VFX nguyên tố và cảnh trồi lên (2026-12-14, theo review chủ dự án)

Chủ dự án: chiêu của Celestial không nên trồi tinh thể lên, chỉ dùng hiệu ứng sức mạnh nguyên tố; cảnh trồi lên qua loa, "trẻ con", "giả", muốn trồi lên + đất rung + đất bắn lên, không để lại mảnh tinh thể to, để lại một khoảng đất bị hư hại.

- **Chiêu:** bỏ mọi cọc pha lê (`Spire`) và mảnh pha lê văng khỏi chiêu. Mỗi đòn giờ là sức mạnh nguyên tố của biome (`Power`, `Eruption` trong `CelestialVfx.cpp`): Verdant lá, dây leo quấn, dăm gỗ, đốm sáng xanh; Glacial tuyết, mảnh băng, sương giá trên đất; Shadow khói bóng tối, bào tử phát sáng; Solar cột nắng đâm xuống, đốm sáng, cát, hơi nóng; Tidal cột nước, nước bắn, bọt; Magma lửa, dung nham phun, đá cháy, tro, đất cháy xém. Đòn nặng ném đất đá lên và để vết nứt. Chiêu Ward là nguyên tố cuộn quanh thân. Đạn (cầu pha lê bay) giữ hình, khi vỡ thành nguyên tố. Chỉ khi Celestial chết thân nó vỡ ra mảnh pha lê (rồi tan). Không đổi sát thương, cảnh báo, hitbox.
- **Pha lê vỡ:** ánh sáng và nguyên tố trào ra, đất đá văng; không còn gốc pha lê và mảnh to nằm lại.
- **Trồi lên** (`celestialvfx::Rising`, gọi mỗi khung trong `BossState::Emerge`): thời gian 1,8 / 2,3 / 2,8 s (Small / Large / Ancient; trước 1,0 / 1,0 / 1,5 s, `celestialvfx::kRiseSeconds`). 35 % đầu (dưới đất): đất rung mạnh dần, 4 vết nứt lần lượt chạy ra từ tâm, ánh nguyên tố rỉ ra từ khe, sỏi nảy, bụi, âm `quake/rumble` + `quake/crack`. Lúc phá mặt đất: đất và đá bắn tung lên rồi rơi xuống, đám bụi lớn, nguyên tố bùng ra, rung mạnh, âm `quake/boulder`. Lúc leo ra: thân nhô lên theo ba nhịp đẩy và rung người, phần dưới mặt đất bị cắt (không còn kiểu bóp dẹt rồi trượt lên), đất rơi khỏi thân, bụi cuộn quanh chân, đất tiếp tục rung. 15 % cuối: thân đứng thẳng, đất rơi nốt, bụi lắng. Trong lúc trồi lên Celestial vẫn không nhận sát thương như trước (nên thời gian không đánh được dài hơn).
- **Đất bị hư hại:** ở chỗ pha lê đứng và chỗ Celestial chui lên (`Crystal::rise`, không lưu vào save) vẽ hố đất tối không đều, đất đá chất quanh miệng hố, vết nứt gấp khúc toả ra (lan dần khi còn dưới đất), sỏi và cục đất rải quanh, ánh nguyên tố mờ dần trong hố (`WorldRenderer::DrawTornGround`). Ở lại tới hết chu kỳ biome.
- Kiểm chứng: Release/Debug 2095 checks/bản, 0 failures (hai chỗ chờ trong `TestCelestialCrystals` chỉnh theo thời gian trồi lên mới). Đo Release 10 s không giới hạn khung (Ancient Magma từ lúc thức tới khi đánh): 693 FPS, lâu nhất 12,4 ms, không khung nào quá 16,7 ms, tối đa 762 hạt. Ảnh `outputs/celestial/rise/`. **Âm chưa nghe.**


## 12. Nhiều tinh thể hơn (2026-12-21, theo chủ dự án)
Chủ dự án chơi thử thấy rất hiếm khi gặp Celestial. Mỗi vùng mỗi chu kỳ (trước nhân hệ số biome): Small lẻ 16 → **56**, Large lẻ 5 → **9**, cụm 3 → **8**; khoảng cách tối thiểu giữa các tinh thể 1500 → **1200**. Giữ nguyên: roll thức 70 %, Ancient lẻ 35 % mỗi vùng, cụm Ancient 6 %, tâm cụm thường 30 % là Large, giới hạn 2 Celestial thức mỗi cụm và 6 cả thế giới. Đo trên bản đồ thử của test (một seed): **475 tinh thể** (trước ~180): Small 409, Large 63 (13 %, trước khoảng 19 %), Ancient 3 (0,6 %, số tuyệt đối gần như cũ), 37 cụm. Số liệu ở `data/celestials.json` (`tools/gen_celestials_data.py`), mặc định trong `CrystalRules` cũng đổi theo. Đã xem ảnh ở Frozen Tundra (`outputs/crystals2/tundra.png`).

## 13. Nhiều tinh thể hơn nữa (2026-12-22, theo chủ dự án)
Chủ dự án vẫn thấy phải chơi lâu mới gặp một Celestial. Mỗi vùng mỗi chu kỳ (trước nhân hệ số biome): Small lẻ 56 → **140**, Large lẻ 9 → **22**, cụm 8 → **16**; khoảng cách tối thiểu 1200 → **900**. Giữ nguyên: roll thức 70 %, tầm kích hoạt 150 / 210 / 280, Ancient lẻ 35 % mỗi vùng, cụm Ancient 6 %, tối đa 2 Celestial thức mỗi cụm và 6 cả thế giới. Sửa kèm hai chỗ rải cụm (trước đây đông hơn thì lộ ra): tâm cụm giờ cách các tinh thể khác ít nhất khoảng cách + độ toả cụm (900 + 300), nên tinh thể ở mép cụm cũng giữ khoảng cách 900; chỗ chật (nước, mép vùng) không đặt đủ 3 tinh thể thì bỏ cả cụm thay vì để cụm 1–2 tinh thể. Đếm trên bản đồ thử của test (một seed): **1099 tinh thể** (trước 475): Small 964, Large 134 (12 %), Ancient 1 (số Ancient dao động theo seed: tỉ lệ không đổi), 74 cụm. Số liệu ở `data/celestials.json` (`tools/gen_celestials_data.py`), mặc định trong `CrystalRules` đổi theo.

## 14. Hiệu ứng làm lại (2026-12-25, VFX Overhaul giai đoạn 6)
Mọi chiêu của 18 Celestial, cảnh thức tỉnh, khiên, hồi máu, dịch chuyển và vỡ được vẽ lại; mỗi hệ một ngôn ngữ hình và một bảng 4 màu. Chỉ hình: số liệu, chiêu, cảnh báo, hitbox, AI, âm, rung không đổi (18 trận đối chiếu từng khung giống hệt). Các hàm `Power`, `Eruption` nói ở §11 không còn; code giờ ở `src/systems/bosses/CelestialArt.cpp`. Quy tắc §11 (chỉ nguyên tố, không cọc hay mảnh pha lê trong chiêu, cảnh trồi lên, đất bị hư hại) giữ nguyên. Bảng mô tả và kiểm chứng: `docs/VFX_OVERHAUL.md` §2g.

## 15. Trồi lên qua đất vỡ thật và âm nguyên tố (2026-12-27, theo chủ dự án)
Chủ dự án muốn mặt đất vỡ ra khi Celestial trồi lên, kèm tiếng nguyên tố của nó, và chiêu không còn tiếng tinh thể vỡ (như ElemenStaff).
- **Đất:** nền thật của biome (cỏ, tuyết, cát, bazan...) vỡ thành mảng bằng kỹ thuật của Starfall Nova (`render/NovaScar`). Các mảng phồng lên cùng tiếng rung, bị hất tung lúc thân phá đất, rơi thành vành quanh hố. Hố, vành và khe nứt ở lại tới hết chu kỳ biome (`WorldRenderer::DrawCrystalScars`, `src/render/ScarRenderer.cpp`). Bán kính theo bậc: `celestialvfx::kRiseRadius`.
- **Thân:** nhô lên qua đống đất không đều, đất rơi khỏi thân. Nguyên tố rỉ qua khe trước (`CelestialSeep`), rồi bùng ra lúc phá đất (`CelestialBirth`). Thời gian trồi lên (1,8 / 2,3 / 2,8 s) và bất tử trong lúc đó không đổi.
- **Âm:** mỗi hệ một bảng 17 âm `celestialvfx::Sfx(Biome)`: rung, phá đất, bốn kiểu đòn nhẹ và nặng, đạn, tụ lực, khiên, hồi máu, dịch chuyển, chiêu Elite, tiếng gầm (`roarSound` trong `data/celestials.json`). Âm mới của Shadow và Solar: `celestial/shadow_*`, `celestial/solar_*`; các hệ khác dùng lại âm có sẵn của đúng nguyên tố đó.
- **Không còn tiếng pha lê** (chủ dự án yêu cầu đổi nốt cùng ngày): Celestial chết = tiếng gầm tụt dần `celestial/die_*` rồi nguyên tố trào ra (thân to thêm tiếng thân đổ); pha lê không thức hoặc tan khi đổi biome = nguyên tố thở ra rồi tắt, `celestial/fade_*`; khiên bộ giáp Celestial người chơi = âm khiên băng.
- **Test** `TestCelestialSounds`: mọi âm tồn tại, không âm nào của Celestial và pha lê (trồi lên, chiêu, chết, tắt, tan) ngân quá 60 ms, sáu tiếng phá đất khác nhau, đất phồng rồi vỡ, hố không bị lấp. Âm chưa nghe.
