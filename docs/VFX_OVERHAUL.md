# Nâng cấp toàn bộ VFX (từ 2026-12-22)

Theo brief "ELYMON – COMPLETE VFX OVERHAUL". Chuẩn chất lượng là Starfall Glaive (không sửa vũ khí này). Chỉ hình: không đổi
tên chiêu, cơ chế, sát thương, hồi chiêu, hitbox, quỹ đạo, AI, lúc sát thương rơi vào, và không đổi âm.

| Giai đoạn | Nội dung | Trạng thái |
|---|---|---|
| 1 | Nền tảng dùng chung | xong, chủ dự án duyệt, commit `2e5bc33` |
| 2 | 30 Base Pet, mọi chiêu | xong, chủ dự án duyệt, commit `2e5bc33` |
| 3 | 18 Mythical Pet, mọi chiêu | xong 2026-12-23 (§2d), sửa theo góp ý chủ dự án cùng ngày (§2e); chủ dự án duyệt, commit `df60989` |
| 4 | Vũ khí (trừ Starfall Glaive) | mới làm ElemenStaff và Warhammer theo yêu cầu chủ dự án (2026-12-23), các món khác chưa làm |
| 5 | Sub-Boss, Main Boss | xong 2026-12-24 (§2f), chủ dự án duyệt, commit `d20a5ed` |
| 6 | Celestial | xong 2026-12-25 (§2g), chờ chủ dự án xem, chưa commit |
| 7 | Tích hợp, chỉnh cuối | chưa làm |

## 1. Nền tảng (Phase 1)

**Khối năng lượng** (`systems/VfxField.h`, `render/FieldRenderer.cpp`). Một shader vẽ 13 hình từ nhiễu luôn chuyển động và mòn dần theo
tuổi, cắt thành 4 tông phẳng: Blast, Front (sóng rách, không bao giờ khép thành vòng tròn), Breath, Claw, Streak, Plume, Rays, Swirl,
Cloud, Stain (vết trên đất: một tông mềm, đứng yên), Comet, Dome, Lava (3 pet Mythical hệ Magma §2e, dung nham của boss và Celestial §2f). Riêng Stain, Cloud, Swirl và sóng Front của chiêu là hình mềm, không cắt tông (xem §2c). Phần sáng được cộng vào nền, phần viền che nền, nên đọc được cả trên tuyết lẫn ban đêm. Texture nhiễu, bảng màu
và shader tạo một lần lúc khởi động; mỗi lớp vẽ là một lượt.

**Bảng màu** `VfxRamp`: mỗi Base Pet một bộ 4 tông riêng (`RampTone`), hai pet cùng hệ không dùng chung màu.

**Đất vỡ thật** (`VfxBreak`, `render/NovaScar.cpp`, `render/ScarRenderer.cpp`): kỹ thuật của Starfall Nova. **Chỉ dùng cho 5 pet hệ Earth
và Polar Bear, 3 pet Quake và Yeti, Sun Hammer của Thorn Colossus** (chủ dự án chốt cho Base Pet 2026-12-23; `TestPetEffects` kiểm), đòn tụ lực của ElemenStaff Earth và của Warhammer, Starfall Nova. Vỡ tròn, vỡ hình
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
- Boss đổi ở §2f, pet Mythical ở §2d, Celestial ở §2g.

## 2d. 18 Mythical Pet (Phase 3, 2026-12-23)

Cùng cách làm với §2: mỗi pet một hàm giữ toàn bộ ngôn ngữ hình, từ hào quang tới R, và một bảng 4 màu riêng. Lời gọi từ gameplay gom về vài
cửa chung trong `systems/MythicVfx.cpp` (`MythicFieldTick`, `MythicStrikeFall`, `MythicZoneBurst`, `MythicAuraTick`...); vùng, đạn, hào quang vẽ ở
`render/MythicRenderer.cpp`. Các file `*Vfx.cpp`, `*Renderer.cpp` riêng của năm hệ kia đã xoá.

| Hệ | Pet | Ngôn ngữ hình | R |
|---|---|---|---|
| Magma | Phoenix | cánh lửa vàng mở ra từ mỗi đòn, lông vũ rơi | cháy bùng lên một lần lớn, chim lửa trồi lên, mưa lông vũ |
| | Magma Chimera | sức nặng: vỏ đen trên lửa, đá cháy văng rồi rơi, khói đọng | núi nổ bốn lần, đá cháy rơi khắp vùng |
| | Cerberus | đói: lửa đỏ thẫm sát đất, mọi thứ theo bộ ba | hàm lớn khép xuống bãi, sáu ngọn lửa phá ra rồi địa ngục mở |
| Glacial | Yeti | khối tuyết nén, mảng sông băng, đất vỡ phủ sương | sông băng vỡ từ giữa ra ngoài rồi cả núi tuyết đổ |
| | Glacial Qilin | chính xác: nét cắt mảnh thẳng, mảnh pha lê trong, sao nhỏ ở chỗ trúng | trời hoá pha lê, 14 ngọn giáo rơi và vỡ |
| | Frost Wyrm | thời tiết: hơi thở xanh đậm, gió mang băng | tia băng bắn xuống từ mây bão, mọi thứ quanh đó đứng lại |
| Tidal | Leviathan | áp lực: nước xanh đậm, hàm, tường sóng chậm mà nặng | biển dựng lên sau lưng rồi đổ qua ba lần, mỗi ngọn sóng một hướng |
| | Kraken | mực tím và xúc tu, mỗi cái cử động riêng | hố xoáy khổng lồ, xúc tu quật lần lượt |
| | Hippocampus | sóng vỗ bờ: sáng, nhanh, bọt và tia nước | tường sóng đuổi theo cú nhảy, tia nước toả, mưa rơi lại |
| Thunder | Thunderbird | cơn giông trên đầu, sét hổ phách từ mây | sét đánh khắp vùng, tiếng sấm cuối gom một chỗ |
| | Raiju | chính là tia sét: nét cắt gãy khúc | lao qua từng con mồi, cú cuối nổ sét lớn |
| | Storm Pegasus | gió trước cơn bão: bạc và vàng, lông vũ | cột sét khi đáp, ba đợt nổ, tia khổng lồ thứ hai |
| Quake | Behemoth | sức nặng: cục đất nâu lớn, bụi dày | đá phá đất lên từng chỗ rồi cả bãi sụp |
| | World Turtle | mặt đất còn cỏ trên mảng, ánh ngọc bên dưới | đất vỡ thành từng vùng, nâng lên rồi rơi xuống |
| | Gargoyle | đá đẽo rơi từ trời: khối granit xám, khe cam | bổ nhào vỡ nền đá, khối tường cũ trồi vỡ |
| Venom | Hydra | nhiều miệng: đầu rắn phóng ra, axit xanh | năm đầu rắn dựng lên, mưa axit |
| | Basilisk | ánh nhìn: tia sáng độc, đôi mắt lớn | khuôn mặt mở mắt trên bãi, ánh nhìn quét quanh |
| | Manticore | ngòi: gai tím, vết đâm nhanh | mưa gai rồi cú đâm lớn, độc tím bùng ra |

**Luật của chủ dự án áp dụng:** không vũng lỏng trên đất (§2c), không cọc trồi, không vòng đồng tâm, không xoáy lửa (ngoại lệ theo góp ý sau đó: §2e). Đất vỡ chỉ ở 3 pet Quake và Yeti.
**Giữ theo yêu cầu cũ:** Maelstrom và hố xoáy của Kraken; đất vỡ, đá tảng nằm lại sau R Quake 10 / 10 / 7 s (từ §2e: cả ba ~7 s); Thunder vàng kim; hai tia lớn của Storm
Pegasus; khối băng đóng băng của Glacial; đầu rắn magma của Chimera.

**FPS** không khoá, Ultra, cắm sạc, tung R mỗi 2 s trong 6 s (đứng yên 691): Manticore 627, Phoenix 614, Kraken 593, Hydra 592, Leviathan 603, Storm
Pegasus 478, Behemoth 477, Yeti 454, World Turtle 443. Khung chậm nhất 4,7 ms.

## 2e. Review 18 pet Mythical (2026-12-23)
**Dung nham, bản cuối (lượt 7, theo ảnh chủ dự án gửi; thay bản cartoon của lượt 6):** vỏ đá đen nứt thành mảng, lửa sáng trong khe. Shader `FieldShape::Lava` dựng hai lưới
mảng Voronoi (mảng lớn và vết nứt nhỏ bên trong), góc mảng bo tròn nên lửa đọng ở chỗ các khe gặp nhau. Nhiễu chậm quyết định vùng nóng (khe rộng, vàng) và vùng nguội (khe mảnh, đỏ);
giữa vũng nóng hơn để pet thân đen không chìm vào nền. Đá ba tông phẳng, cạnh trên bên trái sáng. Màu vàng gần như không có xanh lam để ban đêm không ngả hồng. Điểm ảnh ngoài vũng bị bỏ
trước khi tính mảng. Dung nham của địa hình, boss, Celestial không dùng hình này.


Chủ dự án muốn lại một số hình của bản cũ. Đây là **ngoại lệ có tên**: luật "không vũng lỏng, không cọc trồi" vẫn giữ cho mọi pet khác.
Tất cả chỉ để nhìn: không thêm sát thương, không chặn đường. **Trừ dung nham:** từ lượt 8 (chủ dự án yêu cầu) nó đốt quái đứng trên, xem `docs/MYTHICAL_PETS_DESIGN.md` §3.

| Pet | Thay đổi |
|---|---|
| Phoenix | mọi chiêu chạm đất để lại vũng dung nham |
| Magma Chimera | Q F R để lại dung nham (R: hồ ở giữa, vết cháy quanh) |
| Cerberus | E có vũng dưới chân khi dừng, R là một vũng lớn phủ cả vùng |
| Yeti | mọi chiêu mọc khối băng, R mọc theo xoắn ốc |
| Glacial Qilin | R thêm sương, hai đợt khí lạnh, pha lê; giáo rơi trên đất trống thì cắm lại |
| Frost Wyrm | E thêm hàng cột băng trồi; R tia băng dựng đứng và cột băng như bản cũ |
| Kraken | F: chín xúc tu mọc ở vành, gập vào giữa và siết |
| Thunderbird | R: mây đen dày, phần lớn nằm dưới nhân vật để vẫn đọc được trận đánh, chớp và mưa trong mây |
| Raiju | R: mỗi chặng có bóng hồn, nổ sét, vết vuốt phát nổ sau 0,6 s; cú kết hút sét vào, ba vết vuốt khổng lồ, tia cuối + chín tia vây quanh |
| Storm Pegasus | F: vòi rồng 2D dựng đứng, sét vàng chạy dọc thân (2026-12-26 làm lại: bỏ xoáy dẹt trên đất, phễu đứng trước mặt người bị cuốn, `WorldRenderer::DrawCyclones`) |
| World Turtle | R: ba đợt khối địa tầng trồi lên; khối và tường nhỏ hơn đứng lại tới khi đất liền |
| Gargoyle | R: mỗi chỗ đánh là một cọc đá nhọn lớn và ba cọc nhỏ; cọc nhỏ đứng lại tới khi đất liền |
| Manticore | R: kim độc rơi xuống cắm lại ~3 s, rỉ độc, một hàng rào kim quanh cú kết |

**Đất vỡ sau R của ba pet Quake** ở lại khoảng 7 s (Behemoth: 7 s sau cú nổ cuối). `CombatSystem::AddQuakeRuins` là vùng chỉ để nhìn; khối và cọc đứng lại vẽ ở
`MythicRenderer.cpp` (`quake_zone::kRuins`), dưới thân mọi nhân vật.

**Công cụ mới trong `vfx::kit`:** `LavaPool`; `Stand / StandAll` (vật cứng trồi lên, neo ở chân); `Plant` (giáo, kim cắm mũi xuống đất).
**Dung nham** có tiếng sôi (`mythic/boil`, `lava_boil`, `lava_glug`, âm sẵn có); R Raiju lặp lại vài âm sấm sẵn có cho các nhịp mới. Không có file âm mới. Bên triển khai không nghe được âm.

**FPS** không khoá, Ultra, cắm sạc, tung R mỗi 2 s trong 6 s: đứng yên 677, Cerberus 590, Manticore 599, Raiju 562, Qilin 600, Thunderbird 533, Frost Wyrm 606, Gargoyle 413, World Turtle 442, Yeti 456; khung chậm nhất 6,4 ms.

## 2f. 12 boss của sáu biome (Phase 5, 2026-12-24)

Mỗi biome một file `src/systems/bosses/*Art.cpp` (Verdant, Tundra, Shadow, Dunes, Coast, Inferno), mỗi boss một bảng 4 màu riêng (`VfxRamp::Boss*`). Cửa chung
là `systems/BossArt.h`: `StrikeArt` (đòn rơi xuống), `ShotTick` (vệt đạn), `PatchTick` (vết để lại), `WarnTick` (sóng cát của Sandscar đang chạy tới), `Roar`.
Vùng cảnh báo đỏ, khoảng an toàn, lối thoát giữ nguyên hình và cỡ.

| Boss | Ngôn ngữ |
|---|---|
| Brambleback | đất cỏ bị xới, lá, dây gai quật vòng quanh |
| Ancient Treant | gỗ, rêu, ánh xanh lá với lõi nhựa vàng, rễ sống |
| Rimefang | tuyết bột trắng, bóng tím; chỉ cú cắn là sắc |
| Frostwing Dragon | xanh băng, luồng gió thẳng, băng vỡ như kính |
| Duskweaver | lưỡi bóng tối gần đen viền tím, nhanh và im |
| Mycelium King | mũ nấm tím nổ thành bào tử, ánh vàng bệnh bên trong |
| Sandscar Scorpion | cát bị cày, hất, thổi; ánh hổ phách lấp lánh |
| Thorn Colossus | mặt trời nhốt trong đá: ánh vàng trước, sức nặng theo sau |
| Reefbreaker | sóng vỗ sáng, nhanh, toàn bọt và tia nước |
| Abyssal Kraken | nước sâu xanh đậm, chậm, nặng, có ánh lạnh và mực |
| Cindermaw | than, khói đen, lửa cam từng cục |
| Infernal Dragon | lửa đỏ thẫm và vàng, lưỡi dài, chỗ trúng cháy tiếp |

- **Dung nham** của Cindermaw và Infernal Dragon giờ là loại vỏ đá đen nứt, lửa trong khe, như 3 pet Magma. Các vết khác trên đất là một tông, đứng yên.
- **Đất vỡ thật** chỉ ở Sun Hammer của Thorn Colossus. **Băng đứng** chỉ ở Pillars của Frostwing (dùng sprite cột băng đã duyệt cho Frost Wyrm) và, từ 2026-12-25, ở Glacial Dominion của nó (chủ dự án yêu cầu).
- **Glacial Dominion (2026-12-25):** một mảng băng nguyên khối thay cho vết một tông: `FieldShape::Ice` trong `FieldRenderer.cpp` (tảng băng ba tông phẳng, cạnh sáng / tối, vết nứt trắng, viền gãy thẳng, tuyết ở rìa, vỡ dần theo từng tảng), dựng bằng `kit::IceSheet`, vẽ ở `WorldRenderer::DrawIceSheets` trước lớp `Under` để tinh thể và bàn thờ đứng trên băng. Chỉ Frostwing dùng.
- **Đòn vòng tròn:** sóng rách nằm trong dải bị trúng, giữa vòng để trống nên vẫn thấy chỗ an toàn (có test).
- **Ảnh hưởng tới Celestial** (chiêu của chúng làm lại ở §2g): các vết để lại trên đất dùng chung với boss nên cũng đổi sang loại mới; bào tử của Celestial Shadow từ xám xanh thành tím.
- File SVG cũ của boss không còn dùng vẫn để lại trong `assets/`.

**Kiểm chứng.** Cho bản cũ và bản mới đánh cùng một trận từng khung 1/60 s (12 boss × 170 s, thêm 6 boss lúc nổi giận × 100 s): vị trí, máu, trạng thái, số đòn, đạn, vũng
giống hệt; mọi âm giống tên, độ to và khung phát; mọi lần rung giống lực và khung. `quills` và `circle` (chỉ có khi boss nổi giận) có thêm
hai trận riêng, cũng giống hệt. `TestBossEffects` (8 bài) kiểm hình của mọi đòn ở Low và Ultra.

## 2g. 18 Celestial (Phase 6, 2026-12-25)

Hình của mọi đòn ở `src/systems/bosses/CelestialArt.cpp` (mỗi hệ một hàm, một bảng 4 màu `VfxRamp::Cel*`); thức tỉnh, trồi lên, khiên, hồi máu, dịch chuyển, vỡ
ở `src/systems/CelestialVfx.cpp`. Small, Large và Ancient cùng hệ dùng chung một ngôn ngữ, bậc càng cao đòn càng to và thêm nhịp.

| Hệ | Ngôn ngữ |
|---|---|
| Verdant (chiến binh) | lưỡi lá ngọc bích mảnh và nhanh, dây leo quật, bụi lá bung từ đất |
| Glacial (tank) | nắm đấm nặng, tuyết và sương, tia lạnh làm tuyết rơi dọc đường, bông tuyết khổng lồ ở Absolute Zero và khi dựng khiên |
| Shadow (sát thủ) | vết cắt mảnh gần đen viền tím, khói tối, khoảng tối khép lại lúc dịch chuyển |
| Solar (hỗ trợ) | cánh hoa bằng ánh nắng, cột nắng mềm từ trời, sao lấp lánh |
| Tidal (pháp sư) | sóng xanh thẫm có bọt, dải nước dọc làn, bong bóng, xoáy nước |
| Magma (đấu sĩ) | cầu lửa nặng, đá cháy, khói, than; thiên thạch chỉ ở Meteor Fall và Cataclysm; dung nham vỏ đen nứt như boss Inferno |

- **Quy tắc của chủ dự án (2026-12-14, 12-23) giữ nguyên:** không cọc hay mảnh pha lê trong chiêu, không đất vỡ, không mảng lỏng dưới đất, không vòng tròn. Mảnh pha lê chỉ bay khi thân Celestial vỡ; đạn vẫn là mảnh pha lê, có đuôi sáng.
- **Tidal không để lại vết trên đất:** vết ẩm trên cát sáng trông như muội than.
- **Trồi lên** giữ nguyên nhịp, vết nứt, đất bắn, hố đất, âm, thời gian; chỉ phần nguyên tố bùng ra là mới. **Vỡ:** nổ từ giữa thân, đúng cỡ thân (trước ở ngang chân).
- **Khiên và hồi máu** của Celestial ôm trọn thân theo màu của hệ (trước chỉ ở ngang chân).
- **Ảnh hưởng kèm:** khiên của bộ giáp Celestial của người chơi dùng chung hình khiên nên cũng đổi.
- Xoá các hàm cũ không còn ai gọi: `bossvfx::Roar(màu)`, `bossvfx::Spout`.

**Kiểm chứng.** Bản cũ và bản mới đánh cùng 18 trận từng khung: vị trí, máu, trạng thái, chiêu, mọi âm, mọi lần rung giống hệt. `TestCelestialEffects` (6 bài): mọi đòn
của 6 hệ ở Low và Ultra có hình, hết sạch, không số hỏng, không pha lê, không đất vỡ, không mảng lỏng, giữa vòng để trống. FPS: không khoá, Ultra, cắm sạc, đo xen kẽ bản cũ và mới, mỗi lượt 9 s: Ancient Magma ~545 → ~540, Large Tidal ~659 → ~631; khung chậm nhất của bản mới 4,4 ms, không khung nào quá 16,7 ms.

## 3. Gameplay

Dữ liệu (`skills.json`, `pets.json`, `balance.json`) không đổi; `SkillSystem.cpp` chỉ đổi thời gian vùng đổ nát để nhìn của Quake (§2e); `PetController.cpp`, `UnitSystem.cpp` chỉ đổi tham số lời gọi hiệu ứng. `CombatSystem` chỉ
thêm: ghi tên pet vào vùng (`GroundZone::signature`, chỉ để vẽ) và gọi vệt bay riêng của pet.

## 4. Kiểm chứng và công cụ

- Test: `TestVfxFoundation`, `TestPetEffects` (mọi chiêu của 30 Base Pet và 18 Mythical ở Low và Ultra: có hình, không số hỏng, hết sạch trong 9 s, Mythical 14 s);
  chạy riêng `ELYMON_TEST_ONLY=vfx`.
- `--lab-sheet <pet,pet|Fire|all> <thư mục>`: một ảnh cho mỗi pet, 5 hàng B Q E F R × 4 thời điểm. Kèm được `--lab-quality 0..3`, `--time night`.
- `--boss-sheet <boss> <chiêu,chiêu|all> <thư mục>` (nhận cả Celestial, ví dụ `celestial_magma_large`): một ảnh mỗi boss, mỗi hàng một chiêu × 4 thời điểm (lúc cảnh báo, rồi +4, +16, +40 khung; `--shot-frame a,b,c` đổi ba mốc sau). Ô đen ở cột cảnh báo là lỗi của công cụ chụp, không phải của game.
- `--shot-frame 205,225,300`: nhiều ảnh trong một lần chạy, mỗi ảnh lưu `<tên>_<khung>.png`.
- VFX Lab phím V: 12 hình đầu (chưa có Lava), đất vỡ, vật ném cạnh nhau.
- Đo và ảnh: xem mục đầu của `docs/PROGRESS.md`.
