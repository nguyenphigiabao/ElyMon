# ELYMON – Mythical Pets (thiết kế và triển khai)

Trạng thái 2026-12-09: **đợt MAGMA** (Phoenix, Magma Chimera, Cerberus) + tab Base / Mythical đã commit `698df8a` theo yêu cầu chủ dự án.
Các đợt sau (GLACIAL, TIDAL, QUAKE, THUNDER, VENOM) chỉ làm khi chủ dự án xác nhận.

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

## 7. Âm thanh

`systems/MythicAudio.cpp`: 41 công thức tổng hợp nhiều lớp (`aura`, `boil` lặp; `step`, `wing_flap`, `feather_shot/hit`, `orb_cast/burst`, `eruption(_big)`, `explosion(_big)`, `rock_crack`, `rumble`, `pressure`, `bite`, `fang_hit`, `lunge`, `growl` (ba đầu), `roar3`, `hellgate`, `charge`, `claw_scrape`, `charge_hit`, `pounce`, `slam`, `maul`, `claw_hit`, `goat_bleat`, `bolt_cast/burst`, `hiss`, `tail_lash`, `lava_splash`, `volcano`, `bomb`, `phoenix_cry`, `dive`, `rebirth`, `fire_wave`, `evolve`). Đăng ký sau âm beast (`RegisterMythicSounds`). Mỗi âm đã chuẩn hoá, có giới hạn lặp trong khoảng ngắn; mixer có limiter; âm lượng theo Settings. **Bên triển khai không nghe được âm: chưa ai nghe các âm này.**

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
