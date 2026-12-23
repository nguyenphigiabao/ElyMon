# Nâng cấp toàn bộ VFX (từ 2026-12-22)

Theo brief "ELYMON – COMPLETE VFX OVERHAUL". Chuẩn chất lượng là Starfall Glaive (không sửa vũ khí này). Chỉ hình: không đổi
tên chiêu, cơ chế, sát thương, hồi chiêu, hitbox, quỹ đạo, AI, lúc sát thương rơi vào, và không đổi âm.

| Giai đoạn | Nội dung | Trạng thái |
|---|---|---|
| 1 | Nền tảng dùng chung | xong, chờ chủ dự án xem |
| 2 | 30 Base Pet, mọi chiêu | xong, chờ chủ dự án xem |
| 3 | 18 Mythical Pet | chưa làm |
| 4 | Vũ khí (trừ Starfall Glaive) | mới làm ElemenStaff và Warhammer theo yêu cầu chủ dự án (2026-12-23), các món khác chưa làm |
| 5 | Sub-Boss, Main Boss | chưa làm |
| 6 | Celestial | chưa làm |
| 7 | Tích hợp, chỉnh cuối | chưa làm |

## 1. Nền tảng (Phase 1)

**Khối năng lượng** (`systems/VfxField.h`, `render/FieldRenderer.cpp`). Một shader vẽ 12 hình từ nhiễu luôn chuyển động và mòn dần theo
tuổi, cắt thành 4 tông phẳng: Blast, Front (sóng rách, không bao giờ khép thành vòng tròn), Breath, Claw, Streak, Plume, Rays, Swirl,
Cloud, Stain (vết trên đất: một tông mềm, đứng yên), Comet, Dome. Riêng Stain, Cloud, Swirl và sóng Front của chiêu là hình mềm, không cắt tông (xem §2c). Phần sáng được cộng vào nền, phần viền che nền, nên đọc được cả trên tuyết lẫn ban đêm. Texture nhiễu, bảng màu
và shader tạo một lần lúc khởi động; mỗi lớp vẽ là một lượt.

**Bảng màu** `VfxRamp`: mỗi Base Pet một bộ 4 tông riêng (`RampTone`), hai pet cùng hệ không dùng chung màu.

**Đất vỡ thật** (`VfxBreak`, `render/NovaScar.cpp`, `render/ScarRenderer.cpp`): kỹ thuật của Starfall Nova. **Chỉ dùng cho 5 pet hệ Earth
và Polar Bear** (chủ dự án chốt 2026-12-23; `TestPetEffects` kiểm), đòn tụ lực của ElemenStaff Earth và của Warhammer, Starfall Nova. Vỡ tròn, vỡ hình
quạt, hoặc rãnh dài theo đường húc; mảng nền thật bị hất lên, rơi xuống, có thành đất, bóng, ánh sáng dưới khe; phủ được sương giá, muội,
nhầy độc. Không vỡ trên nước.

**Vật bị ném** (`kit::Throw`): đá, đất, băng, tuyết, nước, nhầy, than có độ cao, bóng, trọng lực, nảy, nằm lại rồi mới mờ.

**Bộ từ vựng** `systems/VfxKit.h` (`vfx::kit`): một lời gọi là một ý (Flash, Blast, Front, Claws, Jet, Geyser, Shatter, Furrow, Throw, Arc,
Forks, SkyBolt, Jaws, Gather...), `kit::Beat` để diễn theo nhịp. Sét là một đường có lõi trắng, khớp nhảy ~25 lần/giây, có nhánh.

**Giới hạn theo VFX Quality** (Low / Medium / High / Ultra): 56 / 90 / 150 / 220 khối năng lượng, 1 / 3 / 6 / 9 chỗ đất vỡ. Low và Medium bớt
các nhịp sau của chiêu; nhịp chính luôn vẽ đủ.

## 2. 30 Base Pet (Phase 2)

Mỗi pet một hàm giữ toàn bộ ngôn ngữ hình của nó, từ đòn thường tới R: `src/systems/pets/{Fire,Ice,Water,Earth,Lightning,Poison}Pets.cpp`,
giao diện `systems/BeastArt.h` (`Act` = khoảnh khắc, `Cue` = số liệu của chiêu). `BeastVfx.cpp`, `VfxLibrary.cpp`, `IceVfx.cpp`,
`ElementVfx.cpp` giữ nguyên tên hàm mà gameplay gọi, chỉ còn chia việc và phát âm.

| Pet | Ngôn ngữ |
|---|---|
| Red Fox | lưỡi lửa mảnh, nhọn, tắt nhanh; R một vụ nổ lớn nhiều lớp rồi cả vùng đất cháy |
| African Wild Dog | than đỏ, chó lửa chạy từ mọi phía, dấu chân cháy; R cả bầy khép vào |
| Bengal Tiger | vuốt xé rồi vết xé bốc cháy, sọc hổ cháy trên đất; R cả vùng quạt bốc cháy + cột lửa |
| Lion | nắng vàng, sóng dày, bờm sáng; R 12 tia nắng rơi, đất cháy vàng |
| Fire Salamander | phun, nhầy lửa bắn tròn, khói; R cột lửa theo xoắn ốc, đất cháy đỏ |
| Snowy Owl | sương mảnh, lông vũ, mảnh băng sắc; R bông hoa ánh sáng rồi vỡ tung |
| Arctic Fox | tuyết bột; R tuyết nổ tung, rơi lại thành băng |
| Polar Bear | tảng băng, mặt băng vỡ nền xanh sâu; R vỡ hai lần |
| Snow Leopard | vết cắt bạc mảnh; R vệt bạc rồi tuyết lở |
| Reindeer | màn cực quang, sương giá dưới móng; R vệt sương giá trên đường chạy + mảnh băng hai bên |
| Otter | bong bóng, tia nước nhỏ, nhanh; R ngọn sóng có bọt |
| Sea Turtle | sóng dày chậm, khiên nước, mai lục giác; R ba đợt sóng cỡ khác nhau |
| Crocodile | nước đục, hai hàm khép; R hàm đớp lên, nước đục, bọt |
| Octopus | mực, xúc tu thật nằm trên đất; R tám tay lần lượt rồi cùng quật |
| Blue Crab | sóng ngắn, cứng; hình càng vẽ lại; R hai càng va nhau, nước bắn tung |
| Pangolin | sỏi lăn, ánh đồng trong khe; R ba đường đất toác |
| Wild Boar | bùn, cục đất hất ngược; R ba đợt giẫm, đất rung |
| Rhinoceros | đá xám, rãnh thẳng; R rãnh lớn + hố, dư chấn |
| Elephant | sức nặng, bụi cát, dấu chân tròn; R bốn cú giẫm rồi cả vùng sụp |
| Armadillo | đất sét, đá quay quanh thân; R đất phun lên, đá tảng |
| Cheetah | vệt dài còn lại phía sau, dòng điện ba sợi; R mây giông |
| Jaguar | hoa thị sáng, vuốt bốn đường; R ba tia sét, tám tia quanh |
| Golden Eagle | sét vàng, lông vũ; R đại bàng bão, bảy tia, tia cuối |
| Electric Eel | dòng điện giữ liên tục, cầu plasma; R mạch qua mọi mục tiêu |
| Peregrine Falcon | đường thẳng mảnh, một tiếng nổ gọn; R vệt cắt, vòng nổ, dư chấn |
| Cobra | nọc tím viền xanh chanh, mắt; R quạt nọc, vết nọc + khói |
| Scorpion | đuôi quật qua đầu (hình ngòi vẽ lại), nọc nổ chậm một nhịp; R nọc phun từng mạch, vết nọc + khói |
| Tarantula | tơ, lông gai, giọt nọc; R ba đợt tơ |
| Poison Dart Frog | xanh lam và vàng, nổ da; R mưa độc, vết độc + khói |
| Komodo Dragon | nước dãi, khí thối chậm; R chín cú đớp rồi bốn hàm khép |

Vẽ lại bằng cùng shader: thân đạn (lửa, nọc, nước, băng, lông vũ sét theo màu pet), mặt các vùng kéo dài (không còn đĩa phẳng hay vòng
tròn), khiên (vòm năng lượng thay vòng tròn).

**Bỏ:** mọi cọc băng, cọc đá trồi lên của 30 pet (kể cả 24 cọc pha lê quanh Glacial Bloom), vòng tròn đồng tâm, vết nứt phẳng.

## 2b. Review của chủ dự án (2026-12-23)

- **Đất vỡ bị dùng quá nhiều.** Bỏ ở 24 pet không thuộc hệ Earth (trừ Polar Bear), cả đá và đất văng. Thay bằng nguyên tố của chính pet:
  vết cháy, sương giá, vết ướt, nọc (dạng vẽ của các vết này đổi lần nữa ở §2c).
- **R Red Fox:** bỏ xoáy lửa và đất vỡ. Một vụ nổ lớn, rồi vùng cháy rộng suốt thời gian vùng tồn tại. Fire Salamander cũng bỏ xoáy lửa, vùng R
  giờ là đất cháy. Lúc tụ lực, pet hệ Fire hút tia lửa vào người thay vì xoáy.
- **ElemenStaff** (`systems/ElemenStaffVfx.cpp`): 7 nguyên tố, mỗi nguyên tố một kiểu nổ và một bảng 4 màu, xem `docs/WEAPONS_DESIGN.md`.
- **Warhammer:** đòn thường và Earthshatter làm lại, xem `docs/WEAPONS_DESIGN.md`.

## 2c. Review của chủ dự án, lượt 3 (2026-12-23): bỏ mảng lỏng dưới đất

Chủ dự án thích lửa, quả cầu và chuyển động phía trên, nhưng các mảng nhiều tông trên mặt đất (vùng cháy, tuyết, mực, bùn, sét, độc) trông như
chất lỏng, không thật và rối. Đã bỏ hết ở 30 Base Pet, ElemenStaff và Warhammer.

- **Thay bằng `kit::Trace`** (`kit::TraceLine` cho đường chạy): một vết mềm, một tông, đứng yên (`FieldShape::Stain`), cộng vài chi tiết sống của nguyên
  tố, số lượng ít: ngọn lửa đứng, lấp lánh tuyết, bọt nước, cục đất, tia điện ngắn, lá. Độ đậm và màu từng nguyên tố ở bảng `kMarks` trong `systems/VfxKit.cpp`.
- **Vùng kéo dài** vẽ đúng một vết `kit::Stain` cỡ vùng gây sát thương (`WorldRenderer::DrawStain`), không vẽ chồng; lửa, khói, bọt, giọt do nhịp của vùng phát ra.
  Vùng lửa của Red Fox và Fire Salamander có nhiều ngọn lửa nhỏ hơn trước.
- **Bỏ:** hình `Burn`, `Pool`, `kit::Burn / BurnLine / Pool`, các hình nước, băng, axit, mạng sét dán trên đất, xoáy trên mặt đất.
- **Sóng, khói, xoáy** của chiêu giờ mép mềm, không còn các dải màu; khói Haze là sương thật thay vì hình tròn phẳng. Đạn sóng của Otter giữ nét.
- Mây giông R Cheetah bỏ hai lớp xoáy, còn chín cụm mây chồng nhau.
- Giữ nguyên: vết vuốt, dấu chân, sọc cháy, mạng nhện, đất vỡ của pet hệ Earth và Polar Bear.
- `TestPetEffects` chặn việc thêm lại: trên mặt đất, 30 pet chỉ được để vết `Stain`.
- Chưa đụng: pet Mythical, boss, Celestial còn các vũng dung nham, axit, nước cũ (giai đoạn 3, 5, 6).

## 3. Gameplay

Dữ liệu (`skills.json`, `pets.json`, `balance.json`), `SkillSystem.cpp`, `PetController.cpp`, `UnitSystem.cpp` không đổi. `CombatSystem` chỉ
thêm: ghi tên pet vào vùng (`GroundZone::signature`, chỉ để vẽ) và gọi vệt bay riêng của pet.

## 4. Kiểm chứng và công cụ

- Test: `TestVfxFoundation`, `TestPetEffects` (mọi chiêu của 30 pet ở Low và Ultra: có hình, không số hỏng, hết sạch trong 9 s);
  chạy riêng `ELYMON_TEST_ONLY=vfx`.
- `--lab-sheet <pet,pet|Fire|all> <thư mục>`: một ảnh cho mỗi pet, 5 hàng B Q E F R × 4 thời điểm. Kèm được `--lab-quality 0..3`, `--time night`.
- `--shot-frame 205,225,300`: nhiều ảnh trong một lần chạy, mỗi ảnh lưu `<tên>_<khung>.png`.
- VFX Lab phím V: 12 hình đầu, đất vỡ, vật ném cạnh nhau.
- Đo và ảnh: xem mục đầu của `docs/PROGRESS.md`.
