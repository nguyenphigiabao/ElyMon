# ELYMON – Mythical Pets (thiết kế và triển khai)

Trạng thái 2026-12-10: **đợt MAGMA** (Phoenix, Magma Chimera, Cerberus) + tab Base / Mythical đã commit `698df8a`. **Đợt GLACIAL** (Yeti, Glacial Qilin, Frost Wyrm, §12) đã làm, chưa commit, chờ chủ dự án xem.
Các đợt sau (TIDAL, QUAKE, THUNDER, VENOM) chỉ làm khi chủ dự án xác nhận.

## 1. Quyết định của chủ dự án

| Câu hỏi | Chọn |
|---|---|
| Pet Magma thứ ba | **Cerberus** (boss Infernal Dragon giữ nguyên, không đụng) |
| Cách có Mythical | **Tiến hoá ở pet Lv 40**: Red Fox → Phoenix, Lion → Magma Chimera, African Wild Dog → Cerberus. Giữ cấp, EXP, rank chiêu |
| Âm thanh | **Tổng hợp nhiều lớp** (như các đợt trước); file trong `assets/audio/sfx/mythic/` sẽ thay bản tổng hợp |

Thứ tự các đợt theo brief: MAGMA → GLACIAL (Yeti, Glacial Qilin, Frost Wyrm) → TIDAL (Leviathan, Kraken, Hippocampus) → QUAKE (Behemoth, World Turtle, Erymanthian Boar) → THUNDER (Thunderbird, Raiju, Storm Pegasus) → VENOM (Hydra, Basilisk, Manticore).

## 2. Tiến hoá (Evolution)

- Dạng Mythical là một mục riêng trong `data/pets.json` có `evolvesFrom` (pet gốc) và `artScale` (cỡ vẽ). Pet gốc ghi ngược lại trong khối `"mythical"`. Dữ liệu sinh bằng `tools/gen_mythic_pets_data.py`.
- Dạng Mythical dùng chung `tag` với pet gốc (cùng một loài trong combat và EXP), không xuất hiện trong shop, không có ô riêng trong lưới Pet Collection: bản ghi bộ sưu tập vẫn theo pet gốc (`PetDatabase::SpeciesKey`), có `evolution = Mythical`.
- `GameSession::UpdateEvolution` (mỗi khung): pet đang đi theo đạt `pets.rules.mythicalLevel` (40) và có dạng Mythical → `Pet::ChangeForm`: giữ cấp, EXP, rank (áp lại theo slot), hồi đầy máu, xoá hồi chiêu, tụ lực, lướt, cú cắn phụ. Chờ khi pet đang gục, tụ lực, lướt hoặc đang tung chiêu.
- Hiệu ứng tiến hoá `vfx::MythicEvolution` (cột lửa, nổ dung nham, rung) + chữ "MYTHICAL EVOLUTION!" + thông báo "Red Fox evolved into Phoenix!".
- Đổi pet trong bộ sưu tập: bản ghi đã tiến hoá dựng lại dạng Mythical (`GameSession::RecordForm`). Equip pet gốc khi dạng Mythical của nó đang đi theo bị từ chối "already by your side".
- Save vẫn v5: trường `evolution` nhận thêm giá trị `"mythical"`; save cũ không đổi.
- VFX Lab / Pet Test và Boss Test không tiến hoá (`SetEvolutionEnabled(false)`, cả trong `DevPrepareLab`): pet được thử đúng như đã chọn. Trong lab có thể chọn thẳng `phoenix`, `magma_chimera`, `cerberus`.
- `--open-collection` gọi tiến hoá trước khi mở, để ảnh chụp pet Lv 40 hiện đúng dạng.

### Tab Base / Mythical trong Pet Collection (2026-12-09, lượt 5)

Pet Collection có hai tab dưới lưới thẻ (theo hình chủ dự án khoanh): **Base Pets** (mở mặc định khi bấm P) và **Mythical Pets**. Tab Mythical liệt kê 3 pet Mythical hiện có (Phoenix, Magma Chimera, Cerberus) bằng thẻ lớn: chưa tiến hoá thì thấy bóng đen, "Evolves from Red Fox at Lv 40" và thanh tiến độ cấp của pet gốc (hoặc "Bond with a ... first" khi chưa có pet gốc); bảng bên phải hiện chỉ số ở Lv 40 và 6 chiêu (chưa có rank), nút "Not Awakened" bị khoá, lý do "Phoenix awakens when Red Fox reaches Lv 40.". Đã tiến hoá thì thẻ sáng, chọn và Equip như pet thường. Đổi tab: bấm vào tab, Tab, hoặc 1 / 2; mỗi tab nhớ pet đang chọn. Trong Pet Test (VFX Lab) tab Base giữ dạng Base của 30 pet, tab Mythical cho chọn cả 3 pet Mythical (đổi ngay). Code: `ui/PetCollectionScreen` (`DrawTabs`, `DrawMythicCard`, `DrawLockedMythic`), `PetSwapBlock::NotEvolved` (equip dạng Mythical khi pet gốc chưa tiến hoá bị từ chối), `GameSession::BuildPet(record, form)`. Cờ chụp ảnh: `--open-collection --swap-pet phoenix` mở thẳng tab Mythical với pet đó.

## 3. Ba pet MAGMA

Số liệu là số thử. Bán kính va chạm 40–48 (Base Pet 36–47), cỡ vẽ ×1,5–1,62 nên trông cỡ Sub-Boss. Pet to đi theo lùi xa người chơi hơn (`PetController` cộng thêm phần thân vẽ vượt hitbox) để không đứng đè lên người chơi.

### 3.1 Phoenix (từ Red Fox) – Mythical Mage / Sustain
HP 1500, ATK 235, DEF 70, tốc độ 300, đánh 1,35/s, tầm 320. Hitbox 40, vẽ ×1,62.
Hình: chim lửa sải cánh rộng, mỗi lông cánh có ngọn lửa ở chóp, gai ở mép cánh, mào lửa, đuôi lông dài, mỏ vàng, mắt dữ.

| Slot | Chiêu | Mô tả ngắn |
|---|---|---|
| Basic | Magma Feather | Bắn lông vũ dung nham (đạn `magmaFeather`) |
| Passive | Eternal Flame | Đòn thường đốt (8/s + 18 % ATK, 3,5 s, 2 stack) |
| Q | Magma Orb | Cầu dung nham bay thẳng, nổ 120, để lại vũng dung nham |
| E | Eruption | Đất nứt, phun trào tại điểm chọn (choáng 0,4 s), miệng phun tiếp tục tràn dung nham 3,5 s |
| F | Flame Wings | Lao (bay vọt) 340–420, đáp xuống nổ lửa, hất lùi |
| R | Phoenix Rebirth | Tụ lực 0,6 s; cột lửa nuốt Phoenix, hồn phượng hoàng sải cánh, 3 sóng lửa lan ra, mưa dung nham rơi lại; vùng cháy 5 s |

### 3.2 Magma Chimera (từ Lion) – Mythical Tank / Bruiser
HP 2900, ATK 240, DEF 175, tốc độ 245, đánh 0,95/s, tầm 125. Hitbox 48, vẽ ×1,5.
Hình: thân sư tử núi lửa bọc giáp obsidian, đường nứt dung nham; bờm là các phiến obsidian quét ra sau trên nền dung nham; đầu dê mọc lên từ hông trái với sừng cừu xoắn có gờ, mắt cháy; đuôi là rắn obsidian có đầu ở chóp; gai lưng.

| Slot | Chiêu | Mô tả ngắn |
|---|---|---|
| Basic | Molten Maul | Vả vuốt nung đỏ, trúng lan 80 (45 %) |
| Passive | Volcanic Hide | Giảm 25 % sát thương nhận |
| Q | Goat's Hellfire | Đầu dê kêu, phun 3 tia dung nham toả quạt 26°, nổ 70 khi trúng |
| E | Serpent Lash | Đuôi rắn quật vòng cung dung nham 150° phía trước: đốt + chậm 40 % |
| F | Molten Pounce | Vồ tới 300–380, đập xuống: choáng 0,6–1 s, giáp cứng lại thành khiên |
| R | Volcanic Eruption | Tụ lực 0,6 s; đất phồng và nứt, núi lửa trồi lên giữa vùng và phun, đá cháy rơi khắp vùng 4 s (8/10/12 lượt) |

### 3.3 Cerberus (từ African Wild Dog) – Mythical Bruiser / Melee DPS
HP 2300, ATK 255, DEF 110, tốc độ 310, đánh 1,55/s, tầm 105. Hitbox 46, vẽ ×1,55.
Hình: chó săn địa ngục ba đầu, thân ngực sâu eo thắt mông dày, giáp obsidian ba phiến mỗi bên, vòng gai quanh cổ, gai hông, sừng lớn cong móc, mắt rực, lửa ở miệng. Đầu giữa và hai đầu bên mỗi đầu có lò xo riêng; đòn thường luân phiên đầu cắn (`Pet::headTurn`).

| Slot | Chiêu | Mô tả ngắn |
|---|---|---|
| Basic | Hellfang | Cắn, ba đầu thay phiên |
| Passive | Three Hungers | Mỗi đòn thứ 3: thêm 70 % ATK, đốt, hút máu 12 % |
| Q | Triple Bite | Nhảy lên con mồi (tầm 320), ba đầu cắn liên tiếp cách 0,17 s, cú cuối gây choáng 0,5–0,9 s |
| E | Infernal Charge | Húc lao 320–400, để lại vệt cháy, nổ cuối đường, hất lùi |
| F | Hellfire Roar | Ba đầu gầm: sát thương, chậm 35 %, giảm giáp 20–40 % trong 4 s |
| R | Gates of Hell | Tụ lực 0,6 s; mặt ba đầu địa ngục hiện lên, đất nứt toả ra, 11/16 cột dung nham phun theo xoắn ốc từ Cerberus ra ngoài, nổ lớn cuối; choáng 0,8–1,2 s, vùng cháy 5 s, hút máu 15 % |

## 4. Hình và animation

- Rig SVG (`assets/svg/pets/<pet>/a/`, sinh bằng `tools/gen_mythic_pets_svg.py`): solid = cel shading + viền mực `#2B1D1A`; dung nham/lửa = màu phẳng, không viền. Thêm hai phần rig tuỳ chọn: `head2` (đầu bên trái, đầu phải lật gương) và `back` (đầu dê, gai lưng, vòng gai cổ).
- `RigMotion` thêm `gaitRate` (bước nặng, chậm hơn), `sideHeadDeg`, `mythic`. `PetAnimState` thêm lò xo cho hai đầu bên và `windupStrike`.
- Animation (`render/PetRenderer.cpp`): đứng thở nặng; đi bước chậm có sức nặng (mỗi bước phát `mythic/step` + vết nứt nhỏ, Phoenix vỗ cánh); **chuẩn bị đòn**: lùi người và hạ thấp trước khi tới lượt đánh; vươn đòn xa hơn ×1,35; cánh Phoenix dang ra khi tụ lực; đầu dê hất lên khi tung chiêu, mắt rực; đầu bên Cerberus lao ra khi tới lượt cắn; trúng đòn, gục dùng khung chung của pet.
- Mắt phát sáng (`MythicEyeGlow`), không dùng vòng tròn hào quang chung.

## 5. Hào quang (aura) nhiều lớp

`WorldRenderer::DrawMythicAura` (`render/MythicRenderer.cpp`) thay `DrawPetAura` cho pet Mythical:
1. Ba vết nứt dung nham dưới chân xoay chậm, "thở".
2. Quầng nhiệt mềm lệch về phía sau thân (không phải vòng tròn).
3. Chín tàn lửa bay xoắn quanh thân.
4. Bốn giọt dung nham chảy quanh hông.
Độ nóng tăng theo đòn đánh, tung chiêu, tụ lực R và động tác chuẩn bị. Ngoài ra `vfx::MythicAuraTick` (mỗi khung): tàn lửa, giọt dung nham, khói, hơi nóng; lửa ở chóp cánh Phoenix, lửa ở miệng ba đầu Cerberus, khói và lửa đuôi Chimera; một âm lặp `mythic/aura` (âm lượng 0,32) giữ bằng handle, dừng khi pet không còn là Mythical đang đi theo, khi về menu (`SilenceWorld`), không rò kênh.

## 6. VFX

Code: `systems/MythicVfx.cpp` (móc vào khung beast qua `BeastVfx.cpp`: skill có `fx` bắt đầu bằng `m_`), `render/MythicRenderer.cpp` (aura, vùng dung nham, đạn dung nham), `CombatSystem` (đạn `MagmaFeather/MagmaOrb/MagmaBolt`, vùng Magma).
Mỗi chiêu đi đủ nhịp **chuẩn bị → tung → va chạm → dư chấn** bằng `EffectsSystem::SetEmitDelay` (lớp `Beat`).
11 sprite mới (`assets/svg/vfx/mythic/`, `tools/gen_mythic_vfx_svg.py`): `lava_pillar`, `volcano_cone`, `magma_crack` (vết nứt gấp khúc lệch nhịp, mép cháy, dung nham bên trong), `lava_pool` (vũng nhỏ phủ vỏ nguội, khe dung nham sáng, mép lồi lõm), `lava_blob`, `volcanic_rock`, `magma_feather`, `phoenix_spirit`, `hell_maw` (mặt ba đầu), `magma_fang`, `molten_claw`.
Vùng dung nham (`DrawMagmaZone`): đất cháy xém + nhiều vũng dung nham nhỏ cỡ không đều + vết nứt từ tâm, không còn đĩa phẳng; vùng có lửa liếm, bong bóng vỡ thành giọt, tàn lửa (`MagmaFieldTick`).
Rung màn hình chỉ ở va chạm lớn (R, Molten Pounce, Infernal Charge, cú cắn cuối), đi qua cài đặt Screen Shake. Hạt thêm chỉ ở VFX Quality ≥ High (`Extras()`).
Ánh sáng cộng (`Light`) giới hạn ở lớp Over, cỡ tối đa 420, độ sáng ×0,6: lượt chụp đầu R của Phoenix bị trắng xoá cả vùng nên đã giảm.
**Làm lại E Serpent Lash của Magma Chimera (2026-12-10, chủ dự án thấy sơ sài, chưa mạnh):** bản cũ chỉ rải cục dung nham, lửa nhỏ và vết nứt dọc một cung nên trông như sợi dây gai mảnh. Giờ: đuôi rắn ngóc lên sau lưng và rít, phun tàn lửa; đầu rắn magma (sprite mới `magma_serpent`: hàm mở trên họng dung nham, nanh, sừng, mắt rực, vảy obsidian có viền mực) lao quét hết vùng quạt 150° trong 0,26 s, thân dung nham kéo theo sau và mờ dần, tường lửa và dung nham hắt ra ngoài dọc đường quét, đá cháy văng, đất cháy xém và vũng dung nham nhỏ ở mép ngoài; cuối cung rắn đớp xuống: nổ magma, lửa bùng, rung 0,35; sau đó luồng nhiệt chạy qua vùng đã quét và dải đất cháy còn lửa liếm, khói, tàn lửa khoảng 1 s. Không đổi số liệu, hitbox, âm (phát thêm `mythic/bite`, `mythic/explosion` có sẵn). Sprite Magma giờ là 12. Ảnh `outputs/mythic/lash/`.

## 7. Âm thanh

`systems/MythicAudio.cpp`: 41 công thức tổng hợp nhiều lớp (`aura`, `boil` lặp; `step`, `wing_flap`, `feather_shot/hit`, `orb_cast/burst`, `eruption(_big)`, `explosion(_big)`, `rock_crack`, `rumble`, `pressure`, `bite`, `fang_hit`, `lunge`, `growl` (ba đầu), `roar3`, `hellgate`, `charge`, `claw_scrape`, `charge_hit`, `pounce`, `slam`, `maul`, `claw_hit`, `goat_bleat`, `bolt_cast/burst`, `hiss`, `tail_lash`, `lava_splash`, `volcano`, `bomb`, `phoenix_cry`, `dive`, `rebirth`, `fire_wave`, `evolve`). Đăng ký sau âm beast (`RegisterMythicSounds`). Mỗi âm đã chuẩn hoá, có giới hạn lặp trong khoảng ngắn; mixer có limiter; âm lượng theo Settings. **Bên triển khai không nghe được âm: chưa ai nghe các âm này.**

**Volcanic Eruption bùng nổ hơn (2026-12-10, chủ dự án yêu cầu tiếng nổ dai dẳng + dung nham sôi sùng sục):** thêm `volcano_roar` (nổ lăn dai dẳng 3,6 s), `blast_chain` (5 tiếng nổ dồn dập), `lava_boil` (vòng lặp sôi sùng sục), `lava_glug` (cụm bọt lớn vỡ). Phát: núi lửa phun → `volcano_roar` + `explosion_big`; mỗi lần phun lại → `blast_chain` + `eruption`; suốt vùng → `lava_boil` + ~10 `lava_glug`; đá cháy rơi kèm tiếng nổ. Tổng cộng 45 công thức. `TestMythicSoundSynthesis` kiểm tra mọi công thức tạo được âm thật.

## 8. Icon

18 icon chiêu (`tools/gen_base_pet_icons.py`, thêm bảng màu Magma: dung nham trên obsidian) + 3 plate Magma (`tools/gen_magma_plates.py`, recolor plate Fire sang obsidian có tim đỏ). Chủ thể mới: `volcano` (núi lửa phun), `jaw3` (ba hàm dung nham), `fissure` (đất nứt với lưỡi lửa nghiêng cao thấp không đều, không có cột đứng).

## 9. Kiểm chứng

- `TestMythicPets` (+ chạy riêng bằng biến môi trường `ELYMON_TEST_ONLY=mythic`): dữ liệu (tiến hoá từ đâu, cùng tag, Magma, cỡ, 6 chiêu riêng có `m_` fx, có icon, có plate), tiến hoá Lv 39 → 40 giữ cấp và rank + đầy máu, một bản ghi loài, save/Continue giữ Phoenix, đổi pet đi rồi về vẫn là Phoenix, VFX Lab không tiến hoá Lion Lv 40, mọi chiêu của ba pet tung được và mọi âm được gọi đều có trong bank, Triple Bite xếp đúng 2 cú cắn phụ và cả hai trúng.
- Lỗi tìm ra nhờ test: `hits`, `hitInterval`, `followUpPct` chưa có trong bảng chỉ số kỹ năng nên bị bỏ khi đọc → Triple Bite trong game chỉ cắn một lần. Đã thêm vào `SkillStatRegistry`.
- Hiệu năng (Release, uncapped, Cerberus tung Gates of Hell mỗi 2 s, 8 s): trung bình 750 FPS, 1 % thấp 515 FPS, khung lâu nhất 2,7 ms, tối đa 992 hạt. Số "FPS 4" trên ảnh chụp có `--fixed-step` là do bộ đếm FPS khi chạy bước cố định (Red Fox cũng hiện 4), không phải game chậm.
- Ảnh: `outputs/mythic/` (rig, icon, idle, Q/E/F/R từng pet, tiến hoá, bộ sưu tập).

## 10. Cờ dev

- `--vfx-lab phoenix|magma_chimera|cerberus` (hoặc `Test Pets.cmd` rồi P chọn pet), `--lab-cast QEFR N`.
- `--quickstart red_fox|lion|african_wild_dog --pet-level 40` → tiến hoá ngay khi vào game.
- `--quickstart lion --pet-level 40 --open-collection` → bộ sưu tập với dạng Mythical.

## 11. Giới hạn còn mở

- Âm chưa nghe. Số liệu là số thử.
- Dạng Mythical chưa có trang Gallery riêng.
- Trúng đòn và gục dùng animation chung của pet (lắc, nghiêng, mờ), chưa có tư thế riêng cho Mythical.

## 12. Đợt GLACIAL (2026-12-10): Yeti, Glacial Qilin, Frost Wyrm

Chủ dự án gửi brief "ĐỢT 2 – GLACIAL" và ba ảnh tham khảo (Yeti, Glacial Qilin, Frost Wyrm), yêu cầu thêm: đóng băng của hệ Glacial khống chế **3 s**, boss cũng bị nhưng **2,5 s**, và khi hết đóng băng thì băng vỡ tan từ thân mục tiêu. Chưa commit, chờ chủ dự án xem và chơi thử.

### 12.1 Tiến hoá (bên triển khai chọn theo hệ Ice và vai trò, chủ dự án chưa xác nhận)

| Pet gốc (Ice) | Mythical | Vai trò | Lý do |
|---|---|---|---|
| Polar Bear | **Yeti** | Tank / Crowd Control | thú to, đánh tay gần |
| Reindeer | **Glacial Qilin** | Mage / Precision DPS | thú có gạc, chạy nhanh |
| Snowy Owl | **Frost Wyrm** | Artillery / AOE DPS | biết bay, bắn xa (khối `frost_dragon` dự kiến trước đây của Owl đổi thành `frost_wyrm`) |

Cùng luật như MAGMA: tiến hoá ở pet Lv 40, giữ cấp, EXP, rank, hồi đầy máu; hiệu ứng tiến hoá Glacial là cột băng trồi lên quanh pet, nổ băng, tuyết xoáy.

### 12.2 Đóng băng Glacial (luật mới)

- Đòn Glacial có cờ `HitPayload::glacial` → `UnitSystem::ApplyGlacialFreeze`: quái thường bị Freeze **3 s** (`StatusRules::glacialFreeze` trong `include/combat/StatusEffects.h`), boss **2,5 s** (`glacialBossFreeze`; không bị giảm 70 % như Freeze thường lên boss).
- **Thêm của bên triển khai (cần chủ dự án xem):** sau khi một boss tan băng, boss miễn đóng băng Glacial **4 s** (`glacialBossGuard`) để ba pet Glacial không khoá boss liên tục. Số này ở `StatusRules::glacialBossGuard` (cùng file).
- Khi bị đóng băng: mục tiêu nằm trong khối băng nhiều mặt cắt (sprite `ice_tomb`, có viền mực, cụm tinh thể nhô ở đỉnh và một bên; thân vẫn thấy mờ bên trong), khối mọc lên trong 0,18 s, 0,6 s cuối rung và nứt.
- Khi hết: `vfx::GlacialShatter` = mảnh băng văng ra từ thân, bụi băng, sương, âm `glacial/shatter`. Đóng băng Ice thường (Base Pet) không đổi.

### 12.3 Chiêu (số ở rank cao nhất; số thử)

**Yeti** (bán kính 50, vẽ ×1,5; 3100 HP, ATK 230, DEF 185): Basic Frost Fist (nắm đấm băng, văng 45 % trong 85) · Passive Glacier Hide (giảm 25 % sát thương) · **Q Frozen Smash** (đập đất 160 + 0,85 ATK, bán kính 150, choáng 0,5 s, mặt đất băng 3 s) · **E Avalanche Charge** (cuộn thành quả cầu tuyết lăn 400, hất 220, nổ tuyết lở cuối đường) · **F Absolute Frost** (gầm gọi bão tuyết, bán kính 270, đóng băng 3 s) · **R Glacial Cataclysm** (tụ lực 0,6 s, đấm đất: khối băng khổng lồ trồi lên lần lượt theo xoắn ốc trong bán kính 380, 380 + 1,35 ATK, đóng băng 3 s, sau đó bão tuyết 5 s; hồi 48 s).

**Glacial Qilin** (42, ×1,55; 1650 HP, ATK 260): Basic Rime Bolt (tia băng) · Passive Frostbite Precision (mỗi đòn thứ 3 thêm 0,6 ATK + chậm) · **Q Frost Lance** (giáo băng xuyên, tầm 640) · **E Glacial Dash** (lướt 420 để lại vệt băng 3 s) · **F Crystal Prison** (khoá một mục tiêu trong tinh thể, đóng băng 3 s) · **R Eternal Winter** (tụ lực 0,6 s, vùng 330 trong 4 s, 14 ngọn giáo băng rơi từ trời).

**Frost Wyrm** (46, ×1,6; 1900 HP, ATK 250): Basic Frost Orb · Passive Rime Scales (mỗi đòn làm chậm 25 %) · **Q Frost Breath** (hơi thở băng quạt 70°, tầm 330, đóng băng 3 s) · **E Ice Spikes** (một hàng gai băng trồi lần lượt dọc đường thẳng 520, choáng 0,6 s) · **F Blizzard Wings** (vỗ cánh bão tuyết, bán kính 280, hất 200) · **R Absolute Zero** (tụ lực 0,8 s, tia băng bắn thẳng xuống, 280 + 1,0 ATK + đóng băng 3 s, mặt đất đóng băng, 12 cột băng tiếp tục trồi lên trong 4 s; hồi 48 s).

### 12.4 Hình, aura, VFX, âm, icon

- Rig SVG mới `tools/gen_glacial_pets_svg.py` (dùng lại phần rig `head2`/`back` của đợt MAGMA): Yeti lông trắng xám xù, sừng xoắn xám, mặt xanh xám, nanh, tay đen vuốt băng, giáp băng nhỏ trên vai; Qilin bờm sư tử, gạc băng vuốt ra sau, vảy óng, dải băng như lửa ở vai, đuôi có chùm; Frost Wyrm rồng thân dài xanh thép, vương miện gai băng, mắt và hàm phát sáng xanh, cánh màng xanh. Mắt rực xanh băng, không dễ thương.
- Aura (`render/GlacialRenderer.cpp`): mảng sương giá dưới chân, vết nứt khi tung chiêu, quầng lạnh, đốm sáng xoắn, mảnh băng bay quanh (không phải vòng tròn); âm lặp `glacial/aura` giữ bằng handle, đổi đúng khi đổi pet.
- VFX `systems/GlacialVfx.cpp` (mỗi hàm `Mythic*` chuyển sang bản `Glacial*` khi `fx` bắt đầu `g_`), 11 sprite `assets/svg/vfx/glacial/` (`tools/gen_glacial_vfx_svg.py`): khối băng, cột băng, giáo băng, tia băng, đất đóng băng, vết nứt mảnh, lọn bão tuyết, khối đóng băng, ba hồn (Yeti, Qilin, Wyrm). Gai băng là cụm phiến chân rộng, cao thấp không đều, đỉnh vát.
- Âm `systems/GlacialAudio.cpp`: 38 công thức tổng hợp nhiều lớp (gió rít, bão tuyết gầm, sông băng chuyển, băng nứt, va chạm trầm nặng; `aura`, `storm_loop`, `frost_loop` lặp).
- Icon: 18 icon chiêu + 3 plate Glacial (`tools/gen_base_pet_icons.py` thêm bảng màu và chủ thể glacier, lance, prison, spears, beam, spikes, snowball, breath, shard; `tools/gen_glacial_plates.py`).
- Tab Mythical của Pet Collection giờ có 6 thẻ, hai hàng theo hệ (Magma trên, Glacial dưới).

### 12.5 Kiểm chứng

- Release/Debug **1743 checks/bản, 0 failures** (cũ 1710). `TestMythicPets` mở rộng cho 6 dạng (hệ, tiền tố `fx`, rig, plate, âm, tung mọi chiêu trong lab); `TestGlacialFreeze` mới: Frost Breath đóng băng quái thường 3 s (2,9 s vẫn băng, sau 3 s vỡ và có âm), boss 2,5 s rồi vỡ, miễn 4 s chặn đóng băng lại, sau 4 s đóng băng được, đòn Ice thường không phải Glacial.
- Ảnh trên màn hình laptop: `outputs/mythic/glacial/` (rig, idle, từng chiêu B/Q/E/F/R, khối đóng băng và vỡ băng, tiến hoá Yeti, bộ sưu tập 6 thẻ trong lab và trong game thường).
- Âm chưa nghe. Số liệu là số thử.
- Sửa sau review (2026-12-10): Q Frost Lance của Qilin bay đúng nhưng giáo băng bị vẽ dựng dọc (renderer xoay thêm 90° như sprite hướng lên, trong khi sprite `ice_lance` hướng +X). Bỏ 90° cho giáo băng và cho mảnh băng của đòn thường Rime Bolt (cùng lỗi). Ảnh `outputs/mythic/glacial/skills/qilin_Q_fix_*.png`, `qilin_B_fix.png`.
- Sửa sau review (2026-12-10, lượt 3): mỗi cọc băng của R Eternal Winter chạm đất giờ vỡ nhiều hơn hẳn (cọc gãy thành mảnh xoay văng, hai lớp mảnh băng bắn lên và trượt dọc đất, cục băng, bụi băng, sương, thêm âm `glacial/shatter` nhỏ). Ảnh `outputs/mythic/winter/`.

## 13. Đợt TIDAL (2026-12-10): Leviathan, Kraken, Hippocampus

Theo brief của chủ dự án (phần TIDAL: sóng lớn, xoáy nước, thuỷ triều, áp lực nước, biển sâu; Ultimate là sóng khổng lồ; xúc tu Kraken cử động độc lập). Chưa commit, chờ chủ dự án xem và chơi thử. Không đổi Base Pet, boss, túi đồ, save (save vẫn v5).

### 13.1 Tiến hoá (bên triển khai chọn theo hệ Water và dáng con vật, chủ dự án chưa xác nhận)

| Pet gốc (Water) | Mythical | Vai trò | Lý do |
|---|---|---|---|
| Crocodile | **Leviathan** | AOE Controller / Heavy DPS | hàm dài có giáp, thú phục kích dưới nước |
| Octopus | **Kraken** | Controller / Multi-target DPS | cùng loài tám tay |
| Otter | **Hippocampus** | Mobility / Burst DPS | bơi nhanh nhất; khối dự kiến cũ của Otter tên Leviathan đổi thành Hippocampus |

Sea Turtle và Blue Crab chưa có dạng Mythical. Cùng luật: tiến hoá ở pet Lv 40, giữ cấp, EXP, rank, hồi đầy máu; hiệu ứng tiến hoá Tidal là cột nước dâng quanh pet, xoáy nước, nổ áp lực, âm `tidal/evolve`.

### 13.2 Cơ chế mới

- Vùng Tidal kéo mục tiêu vào tâm mỗi nhịp (`tickPull`) và có thể sụp ở cuối thành đòn nổ (`endDamage`, `endScaling`, `endStun`): Maelstrom, Tidal Prison. Khoá mới phải có trong `SkillStatRegistry` (`src/data/PetDatabase.cpp`).
- Đòn chỉ định mục tiêu có thể bắn lan quanh mục tiêu (`splashRadius`, `splashPct`): Abyssal Fang, Abyssal Bite.
- Đạn mới: `AbyssOrb` (cầu nước biển sâu của Kraken), `TideSpear` (giáo nước của Hippocampus).
- Phần rig mới `arm` (Kraken): một sprite xúc tu vẽ 8 lần bằng `DrawSpriteBent`, mỗi xúc tu có lò xo riêng 4 đoạn (`PetAnimState::arm[8][4]`), pha và tốc độ riêng; xoè rộng khi tụ lực và khi bơi, cặp trước quất tới khi đánh, cuộn lên khi chuẩn bị đòn, khép vào khi tung chiêu.
- Sprite tĩnh của Tidal giờ xoay đúng góc (`VfxSpec::angle`, mặc định 0 nên hệ khác không đổi). Trước đó sprite tĩnh bỏ qua góc nên xúc tu E Abyssal Grasp đứng dựng thay vì vươn tới mục tiêu.

### 13.3 Chiêu (số ở rank cao nhất; số thử)

**Leviathan** (bán kính 50, vẽ ×1,55; 2600 HP, ATK 260, DEF 140): Basic Abyssal Fang (cắn, nước kéo theo lan 45 % trong 90) · Passive Crushing Depths (mỗi cú cắn thứ 3 thêm 0,8 ATK, chậm 30 %) · **Q Abyssal Bite** (lao tới mục tiêu cắn, nổ áp lực lan 60 % trong 140, choáng 0,7 s) · **E Tidal Surge** (sóng lớn quạt 100°, tầm 360, hất 240, chậm) · **F Maelstrom** (xoáy nước bán kính 200 trong 2,5 s, kéo vào tâm, cuối cùng sụp 210 + 0,9 ATK, choáng 0,6 s) · **R Wrath of the Deep** (tụ lực 0,8 s, cột nước khổng lồ dâng quanh Leviathan rồi sụp thành sóng thần bán kính 420, 400 + 1,4 ATK, hất 200, vùng ngập 4 s; hồi 48 s).

**Kraken** (48, ×1,55; 2200 HP, ATK 250): Basic Abyssal Ink (cầu nước sâu) · Passive Crushing Grip (mỗi đòn thứ 3 xúc tu quật xuống, thêm 0,7 ATK, chậm 35 %) · **Q Crushing Tentacles** (xúc tu trồi lên quanh một điểm rồi quật xuống lần lượt, choáng 0,8 s, nước xoáy còn lại 2 s) · **E Abyssal Grasp** (xúc tu khổng lồ vươn ra quấn mục tiêu, kéo về 320, giữ 0,9 s) · **F Tidal Prison** (vòng xúc tu quanh xoáy nước 4 s, kéo vào, chậm 55 %) · **R Kraken's Wrath** (tụ lực 0,7 s, xúc tu khổng lồ từ biển quật xuống 13 lần trong 4 s trên vùng 360; hồi 48 s).

**Hippocampus** (42, ×1,55; 1750 HP, ATK 275, tốc độ 345): Basic Tide Hoof (móng guốc) · Passive Riptide (mỗi đòn thứ 3 sóng đập vào, thêm 0,8 ATK, hất 90) · **Q Tidal Spear** (giáo nước áp lực cao xuyên mọi mục tiêu, tầm 620) · **E Oceanic Rush** (phi nước đại 440 trong xoáy nước biển, hất sang hai bên) · **F Whirlpool Kick** (chồm lên xoay trên đuôi, xoáy nước bung bán kính 240, hất 240) · **R Tsunami Breaker** (tụ lực 0,6 s, nhảy cao gọi sóng thần, lao xuyên qua 560 rồi đáp xuống, nổ nước bán kính 270, 390 + 1,4 ATK; hồi 48 s).

### 13.4 Hình, aura, VFX, âm, icon

- Rig SVG `tools/gen_tidal_pets_svg.py`: **Leviathan** rắn biển dài có giáp vảy và tấm xương, 7 gai lưng móc, đầu xương rộng với hai sừng lớn cong về sau, hàm răng nanh, đường khép hàm và mắt phát sáng xanh, vây ngực, đuôi có gai và vây đuôi gai (uốn kiểu rắn, `slither`). **Kraken** thân vỏ giáp kiểu ốc anh vũ có gai, tấm giáp chân mày, mỏ, mắt hổ phách con ngươi ngang, 8 xúc tu có giác hút một bên, giáp và gai móc bên kia. **Hippocampus** ngực ngựa rộng có san hô trên vai, đầu ngựa mõm loe, tai vây chóp san hô, bờm nước, lưỡi pha lê trên lưng, móng có giáp, vây hông, đuôi cá vây chẻ, mắt ngọc lam.
- Aura (`render/TidalRenderer.cpp`): mảng đất ướt xoay ngược chiều dưới chân, xoáy nước mở ra khi tung chiêu, ánh sáng sâu lệch sau lưng, dòng giọt nước xoắn quanh thân, bong bóng, ánh lấp lánh; Kraken thêm xúc tu nhỏ thò lên. Âm lặp `tidal/aura` giữ bằng handle như hai hệ trước.
- VFX `systems/TidalVfx.cpp` (tiền tố `fx` `t_`), 11 sprite `assets/svg/vfx/tidal/` (`tools/gen_tidal_vfx_svg.py`): ngọn sóng, xoáy nước, cột nước, nổ áp lực, xúc tu khổng lồ, giáo nước, cầu nước sâu, đất ướt, pha lê biển, hồn Leviathan, hồn Hippocampus. Sóng thần là các ngọn sóng rời nhau, lệch góc, lệch lúc xuất phát và tầm, không khép thành vòng.
- Âm `systems/TidalAudio.cpp`: 35 công thức tổng hợp nhiều lớp (sóng vỗ, sóng đổ, áp lực nước trầm, bắn nước, xoáy, gầm biển sâu, hí ngựa biển, xúc tu trồi và quật, móng guốc; `aura`, `sea_loop`, `surf_loop`, `whirl_loop` lặp).
- Icon: 18 icon chiêu (`tools/gen_base_pet_icons.py` thêm bảng màu Tidal và chủ thể tsunami, whirlpool, column, fangs, pressure, slam, kraken, hoof, tspear) + 3 plate Tidal (`tools/gen_tidal_plates.py`, từ plate Water đổi sang xanh biển sâu viền ngọc lam).
- Tab Mythical có 9 thẻ, ba hàng theo hệ (Magma, Glacial, Tidal). Chân dung trong bộ sưu tập vẽ đủ 8 xúc tu Kraken và sừng Leviathan.

### 13.5 Kiểm chứng

- Release/Debug **1772 checks/bản, 0 failures** (cũ 1745). `TestMythicPets` mở rộng cho 9 dạng (hệ Tidal, tiền tố `t_`, rig, phần `arm`, plate, âm, tung mọi chiêu trong lab, mọi âm được gọi đều có trong bank); `TestTidalMechanics` mới: Maelstrom kéo mục tiêu từ 130 vào gần tâm rồi sụp có âm `tidal/collapse` và sát thương cuối, Abyssal Bite trúng mục tiêu và lan sang mục tiêu bên cạnh (nhẹ hơn); `TestMythicSoundSynthesis` gồm cả 35 công thức Tidal.
- Đo Release (tung Q/E/F/R mỗi 2 s, uncapped, 12 s): Leviathan 774 FPS trung bình, khung lâu nhất 7,6 ms; Kraken 738 FPS, 2,7 ms; Hippocampus 794 FPS, 5,5 ms; không khung nào quá 16,7 ms.
- Ảnh trên màn hình laptop: `outputs/mythic/tidal/` (rig ghép, từng chiêu Q/E/F/R `skills/`, tiến hoá Crocodile/Octopus/Otter ở Lv 40, tab Mythical 9 thẻ trong lab và trong game thường).
- Âm chưa nghe. Số liệu là số thử.
- Giới hạn: nhìn từ trên xuống, Hippocampus vẫn hơi nghiêng về dáng cá/lươn (ngực ngựa, móng và đầu ngựa đọc được rõ nhất khi đứng yên hoặc khi chồm lên ở F).

### 13.6 Làm lại R Tsunami Breaker (2026-12-10, lượt 5)
Chủ dự án thấy R của Hippocampus chưa đủ lực. Chỉ đổi hình và âm; số liệu, hitbox, hồi chiêu giữ nguyên.
- Tụ lực: xoáy nước dưới chân, nước bị hút về móng, móng giậm bắn nước, rung tăng dần.
- Bật nhảy: nổ nước dưới móng, bức tường 5–7 ngọn sóng ngang hướng lao (không phải vòng), 3 quạt tia nước sau tường, hồn Hippocampus lớn phóng trước. Âm `tidal/breaker_wall`.
- Đường lao: ngọn sóng hất ra hai bên, bóng hồn nối đuôi, vệt nước, bọt, mảnh pha lê.
- Đáp xuống: chớp sáng (giới hạn như mọi ánh sáng Tidal), nổ áp lực, hồn chồm lên, xoáy nước, đất ngập, mảnh pha lê; tường sóng đổ qua điểm đáp; 8–12 quạt tia nước xoắn ốc ra ngoài (`tidal/geyser`); hai đợt sóng thần; sương; mưa nước rơi lại (`tidal/spray_rain`); dư chấn. `tidal/breaker_impact` làm lại nặng hơn.
- `VfxSpec::mirror`: sprite lật ngang, để hồn nhìn nghiêng luôn đứng thẳng khi lao sang trái.
- Đo: 760 FPS trung bình, khung lâu nhất 3,5 ms, tối đa 2068 hạt (tung R mỗi 2 s, Release, Ultra).
