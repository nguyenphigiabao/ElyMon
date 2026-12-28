# ELYMON – Mythical Pets (thiết kế và triển khai)

Trạng thái 2026-12-10: **đợt MAGMA** (Phoenix, Magma Chimera, Cerberus) + tab Base / Mythical đã commit `698df8a`. **Đợt GLACIAL** (Yeti, Glacial Qilin, Frost Wyrm, §12) đã làm, chưa commit, chờ chủ dự án xem.
Các đợt sau (TIDAL, QUAKE, THUNDER, VENOM) chỉ làm khi chủ dự án xác nhận.

## 1. Quyết định của chủ dự án

| Câu hỏi | Chọn |
|---|---|
| Pet Magma thứ ba | **Cerberus** (boss Infernal Dragon giữ nguyên, không đụng) |
| Cách có Mythical (tới 1.0.2; luật mới ở §2) | **Tiến hoá ở pet Lv 40**: Red Fox → Phoenix, Lion → Magma Chimera, African Wild Dog → Cerberus. Giữ cấp, EXP, rank chiêu |
| Âm thanh | **Tổng hợp nhiều lớp** (như các đợt trước); file trong `assets/audio/sfx/mythic/` sẽ thay bản tổng hợp |

Thứ tự các đợt theo brief: MAGMA → GLACIAL (Yeti, Glacial Qilin, Frost Wyrm) → TIDAL (Leviathan, Kraken, Hippocampus) → QUAKE (Behemoth, World Turtle, Erymanthian Boar) → THUNDER (Thunderbird, Raiju, Storm Pegasus) → VENOM (Hydra, Basilisk, Manticore).

## 2. Mở khoá Mythical (từ 2026-12-28)

Theo yêu cầu chủ dự án: người chơi không phải cày một con pet mình không thích.

- **Lượt chọn:** mỗi Base Pet của hệ đạt Lv 40 (`pets.rules.mythicalLevel`) = một lượt mở khoá một Mythical bất kỳ của hệ đó (Fire → Magma, Ice → Glacial, Water → Tidal, Lightning → Thunder, Earth → Quake, Poison → Venom). Năm pet mỗi hệ nhưng chỉ có ba Mythical, nên tối đa ba lượt. Không có biến đếm trong save: số lượt = số Base Pet Lv 40 của hệ − số Mythical đã có (`GameSession::MythicalPicks`).
- **Mở khoá:** Pet Collection > tab Mythical > Unlock, bấm lần hai để xác nhận (`GameSession::UnlockMythical`). Pet mới là một bản ghi riêng: Lv 40, mọi chiêu đủ bậc (Lv 40 có đúng 16 điểm), đầy máu; ra trận ngay với hiệu ứng `vfx::MythicEvolution`, không chờ 15 s đổi pet; pet hiện tại đang bận thì nó vào bộ sưu tập. Base Pet không mất.
- **Mỗi Mythical là một pet riêng:** `tag` riêng, bản ghi riêng. `evolvesFrom` trong `data/pets.json` giờ chỉ cho biết hệ của nó; khối `"mythical"` của pet gốc chỉ còn dùng để đọc save cũ.
- **Save cũ (tới 1.0.2):** bản ghi pet gốc có `evolution = "mythical"` tách thành hai pet: Mythical (giữ cấp, EXP, rank, máu, hồi chiêu) và Base Pet (cùng cấp, rank, đầy máu). Lượt chọn coi như đã dùng. Save vẫn v5; bản game cũ mở save mới thì thấy Mythical như một loài riêng.
- Pet Test, Boss Test, Celestial Test và Ride Test có sẵn đủ 48 pet (`DevOwnAllPets`). `--quickstart <mythical id>` vào thẳng với Mythical đó.

### Luật cũ, tới bản 1.0.2 (lịch sử)

- Dạng Mythical là một mục riêng trong `data/pets.json` có `evolvesFrom` (pet gốc) và `artScale` (cỡ vẽ). Pet gốc ghi ngược lại trong khối `"mythical"`. Dữ liệu sinh bằng `tools/gen_mythic_pets_data.py`.
- Dạng Mythical dùng chung `tag` với pet gốc (cùng một loài trong combat và EXP), không xuất hiện trong shop, không có ô riêng trong lưới Pet Collection: bản ghi bộ sưu tập vẫn theo pet gốc (`PetDatabase::SpeciesKey`), có `evolution = Mythical`.
- `GameSession::UpdateEvolution` (mỗi khung): pet đang đi theo đạt `pets.rules.mythicalLevel` (40) và có dạng Mythical → `Pet::ChangeForm`: giữ cấp, EXP, rank (áp lại theo slot), hồi đầy máu, xoá hồi chiêu, tụ lực, lướt, cú cắn phụ. Chờ khi pet đang gục, tụ lực, lướt hoặc đang tung chiêu.
- Hiệu ứng tiến hoá `vfx::MythicEvolution` (cột lửa, nổ dung nham, rung) + chữ "MYTHICAL EVOLUTION!" + thông báo "Red Fox evolved into Phoenix!".
- Đổi pet trong bộ sưu tập: bản ghi đã tiến hoá dựng lại dạng Mythical (`GameSession::RecordForm`). Equip pet gốc khi dạng Mythical của nó đang đi theo bị từ chối "already by your side".
- Save vẫn v5: trường `evolution` nhận thêm giá trị `"mythical"`; save cũ không đổi.
- VFX Lab / Pet Test và Boss Test không tiến hoá (`SetEvolutionEnabled(false)`, cả trong `DevPrepareLab`): pet được thử đúng như đã chọn. Trong lab có thể chọn thẳng `phoenix`, `magma_chimera`, `cerberus`.
- `--open-collection` gọi tiến hoá trước khi mở, để ảnh chụp pet Lv 40 hiện đúng dạng.

### Tab Base / Mythical trong Pet Collection (2026-12-09, lượt 5; chữ và nút của tab Mythical đổi theo luật mới 2026-12-28)

Pet Collection có hai tab dưới lưới thẻ (theo hình chủ dự án khoanh): **Base Pets** (mở mặc định khi bấm P) và **Mythical Pets**. Tab Mythical liệt kê 3 pet Mythical hiện có (Phoenix, Magma Chimera, Cerberus) bằng thẻ lớn: chưa tiến hoá thì thấy bóng đen, "Evolves from Red Fox at Lv 40" và thanh tiến độ cấp của pet gốc (hoặc "Bond with a ... first" khi chưa có pet gốc); bảng bên phải hiện chỉ số ở Lv 40 và 6 chiêu (chưa có rank), nút "Not Awakened" bị khoá, lý do "Phoenix awakens when Red Fox reaches Lv 40.". Đã tiến hoá thì thẻ sáng, chọn và Equip như pet thường. Đổi tab: bấm vào tab, Tab, hoặc 1 / 2; mỗi tab nhớ pet đang chọn. Trong Pet Test (VFX Lab) tab Base giữ dạng Base của 30 pet, tab Mythical cho chọn cả 3 pet Mythical (đổi ngay). Code: `ui/PetCollectionScreen` (`DrawTabs`, `DrawMythicCard`, `DrawLockedMythic`), `PetSwapBlock::NotEvolved` (equip dạng Mythical khi pet gốc chưa tiến hoá bị từ chối), `GameSession::BuildPet(record, form)`. Cờ chụp ảnh: `--open-collection --swap-pet phoenix` mở thẳng tab Mythical với pet đó.

## 3. Ba pet MAGMA

Số liệu là số thử. Bán kính va chạm 40–48 (Base Pet 36–47), cỡ vẽ ×1,5–1,62 nên trông cỡ Sub-Boss. Pet to đi theo lùi xa người chơi hơn (`PetController` cộng thêm phần thân vẽ vượt hitbox) để không đứng đè lên người chơi.

**Dung nham đốt quái (2026-12-23, chủ dự án: "đốt khá đau").** Quái nào đứng trên dung nham của ba pet này đều dính `Inferno` 120 sát thương/giây, giữ thêm 2 s sau khi rời, không cộng dồn
giữa các vũng; cộng với sát thương vùng có sẵn của Q E R. Số thử, bằng khoảng nửa ATK mỗi giây. Vũng để lại sau đòn (`CombatSystem::LeaveLava`, `poolRadius` / `poolDuration` trong dữ liệu):

| Chiêu | Bán kính | Thời gian |
|---|---|---|
| Phoenix đòn thường | 35 | 1,9 s |
| Phoenix F | 124–143 | 3,4 s |
| Chimera Q (mỗi tia) | 70 | 3,2 s |
| Chimera F | 126–147 | 3,6 s |
| Chimera R (mỗi tảng đá rơi) | 43–54 | 2,6 s |
| Cerberus E (cuối đường húc) | 137–158 | 3,6 s |

Vũng còn lại là vùng của chiêu, đốt suốt thời gian của nó: Phoenix Q E R, Cerberus R, vệt đường húc của Cerberus E. R Chimera đốt mọi quái trong vùng suốt 4 s vì mỗi đợt đá đều trúng.
Chỉnh độ đau: `LAVA` trong `tools/gen_mythic_pets_data.py`.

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

**Từ 2026-12-23 hiệu ứng của cả 18 pet đã làm lại**, xem `docs/VFX_OVERHAUL.md` §2d và §2e (góp ý của chủ dự án: dung nham, khối băng, cột đá, kim độc). Code: `src/systems/pets/{Magma,Glacial,Tidal,Thunder,Quake,Venom}Pets.cpp`,
`systems/MythicVfx.cpp`, `render/MythicRenderer.cpp`. Mô tả hình và tên file `*Vfx.cpp`, `*Renderer.cpp` của từng đợt trong tài liệu này là lịch sử; số liệu và âm vẫn đúng.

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

## 14. Đợt THUNDER (2026-12-10, lượt 6): Thunderbird, Raiju, Storm Pegasus

Theo brief "ĐỢT 5 – THUNDER" và ba ảnh mẫu của chủ dự án (lần lượt cho Thunderbird, Raiju, Storm Pegasus). GLACIAL và TIDAL đã commit `58ed46b`; THUNDER chưa commit, chờ chủ dự án xem và chơi thử. Không đổi Base Pet, boss, túi đồ, save (save vẫn v5).

### 14.1 Tiến hoá (bên triển khai chọn, chủ dự án chưa xác nhận)

| Pet gốc (Lightning) | Mythical | Vai trò | Lý do |
|---|---|---|---|
| Golden Eagle | **Thunderbird** | Aerial Artillery / AOE DPS | đại bàng, ảnh mẫu là đại bàng bão |
| Cheetah (starter) | **Raiju** | Assassin / Burst DPS | khối dự kiến cũ của Cheetah đã tên Raiju; mèo lớn nhanh nhất |
| Peregrine Falcon | **Storm Pegasus** | Mobility / Support DPS | chim bay nhanh nhất, có cánh |

Electric Eel và Jaguar chưa có dạng Mythical. Hệ hiển thị là **Thunder**, màu tím xanh (150, 140, 255) để tách khỏi Glacial trên dải màu ở tab Mythical. Hiệu ứng tiến hoá: bóng bão nhạt, mây mỏng, tia sét lớn, tiếng sấm `thunder/clap_huge`, 7 tia sét quanh pet, âm `thunder/evolve` (lần đầu khói xám quá đậm che pet, đã làm nhạt).

### 14.2 Hình (theo ảnh mẫu)

Rig SVG `tools/gen_thunder_pets_svg.py`:
- **Thunderbird** (ảnh 1): thân lông xanh navy có hàng lông, cổ và đầu trắng, mỏ vàng móc, mắt sáng xanh, mào lông trắng nhọn, cánh rất rộng (lông xanh navy và xanh dương, mặt dưới và chóp lông màu vàng nâu, 4 lông ngón như đại bàng, sét xanh chạy trên cánh), móng vuốt vàng, đuôi quạt.
- **Raiju** (ảnh 2): mèo lớn dài, vai và hông nở, eo thắt; lông xanh dựng nhọn (bờm má nhọn, chùm lông trên lưng, chóp tai nhọn, vương miện lông nhọn), vạch sét vàng dọc thân, ký hiệu vàng trên trán và vạch vàng trên má, nanh, vuốt dài màu nhạt, đuôi gai có chùm sét vàng. **Mắt vàng cam phát sáng** theo ảnh mẫu (brief viết mắt xanh trắng; chủ dự án dặn bám ảnh nên chọn vàng). Bóng dáng khác hẳn sói xám Base (đầu to, thân mèo, lông gai).
- **Storm Pegasus** (ảnh 3): ngựa chiến lông bạc xám, giáp ngực thép với tinh thể bão, giáp vai có tinh thể, mặt nạ thép sáng trên đầu dài, mào tinh thể trên trán, mắt xanh nhạt, bờm và đuôi là mây giông (mây xám đậm có sợi khói và tia sét), móng có giáp, cánh lông vũ xám rất lớn.
- `PetRig.cpp`: Thunderbird không chân (bay), vỗ cánh 32; Raiju 4 chân, dáng chạy nhanh, đuôi 6 đoạn; Pegasus 4 chân, vỗ cánh 26, bờm lay như lửa (crestMode 0), đuôi 4 đoạn. Bán kính 48 / 44 / 46, vẽ ×1,6 / 1,55 / 1,55 (cỡ Sub-Boss).

### 14.3 Chiêu (số ở rank cao nhất; số thử)

Tiền tố `fx` `s_` (`tools/gen_mythic_pets_data.py`).

**Thunderbird** (1850 HP, ATK 265, DEF 90, tốc độ 290, tầm 360): Basic Thunder Quill (lông vũ bão có sét) · Passive Sky's Judgement (mỗi lông thứ 3 gọi sét từ trời, +80 % ATK, choáng ngắn) · **Q Thunder Talons** (sà xuống vồ, sét trong móng nổ quanh mục tiêu) · **E Storm Dive** (vút lên mây rồi lao xuống như tia sét, nổ sấm chỗ đáp) · **F Lightning Barrage** (đám mây bão trên vùng, sét đánh liên tiếp) · **R Wrath of the Storm** (sải cánh gọi giông: tia sét khổng lồ đánh liên tục khắp vùng, kết thúc bằng tiếng sấm nổ lớn làm choáng mọi thứ dưới cơn bão; `endDamage` của vùng sét).

**Raiju** (1700 HP, ATK 285, DEF 85, tốc độ 360, tốc đánh 1,7/s): Basic Thunder Rake (cào vuốt điện) · Passive Static Charge (mỗi cú cào thứ 3 xả điện, +90 % ATK, choáng ngắn) · **Q Lightning Claw** (vồ lên mục tiêu, 5 cú cào nhanh như chớp, mỗi cú bắn tia lửa điện, cú cuối choáng) · **E Flashstep** (biến thành tia sét lao thẳng xuyên qua địch, để lại vệt đất tích điện; lúc lao không vẽ thân mà vẽ tia sét vàng hình Raiju) · **F Chain Thunder** (ném sét vào địch gần con trỏ, nhảy tiếp từ địch này sang địch khác) · **R Thunder God Rampage** (tụ lực, lao như tia sét từ địch này sang địch khác, cuối cùng đập xuống mục tiêu cuối thành cú sét khổng lồ và sóng chấn; cơ chế mới `finishRadius/finishDamage/finishScaling/finishStun`).

**Storm Pegasus** (2000 HP, ATK 255, DEF 110, tốc độ 335): Basic Storm Hoof (móng bọc tinh thể bão, sấm nổ mỗi cú) · Passive Sky Current (người chơi gần đó +15 % tốc độ) · **Q Storm Hooves** (chồm lên giậm hai móng trước, sóng sét bò trên đất phía trước, choáng và làm chậm) · **E Tempest Flight** (bay thấp qua chiến trường trong cơn gió, đánh mọi thứ trên đường, để lại gió tích điện, che khiên cho người chơi) · **F Cyclone Wings** (vỗ cánh thành lốc xoáy lớn, kéo địch vào trong (`tickPull`), sét quất trong lốc) · **R Heaven's Thunder** (bay vút lên gọi cơn bão khổng lồ rồi cưỡi tia sét khổng lồ lao xuống: nổ sấm choáng, che khiên cho người chơi).

### 14.4 Aura, VFX, âm, icon

- Aura (`render/ThunderRenderer.cpp`, không phải vòng): Thunderbird có mây giông nhỏ bay quanh, loé sáng bên trong, tia điện chạy trên cánh và móng; Raiju có tia điện vàng dọc sống lưng và chân, khi chạy để lại dải sét kéo theo; Pegasus có gió và mây quanh thân, tia điện trên chân và bờm; cả ba có đốm điện nhấp nháy. Mắt sáng theo màu từng pet. Âm lặp `thunder/aura` giữ bằng handle như các hệ trước.
- VFX `systems/ThunderVfx.cpp`: sét phân nhánh tự nhiên (`EffectsSystem::BoltPath`, lõi trắng `LightningBolt::core`), mây giông, chớp, sét đánh xuống đất, sét nhảy giữa mục tiêu, vết cháy sét trên đất, mưa, lốc xoáy có mảnh vụn. 10 sprite `assets/svg/vfx/thunder/` (`tools/gen_thunder_vfx_svg.py`): mây bão, lốc xoáy, vụ nổ sấm, vuốt sét, lông vũ sét, tinh thể bão, vết cháy sét, hồn Thunderbird, hồn Raiju, hồn Pegasus. Ba hồn linh thú bake ở 512 px (các sprite lớn khác 256 px) để không vỡ khối khi vẽ to.
- Âm `systems/ThunderAudio.cpp`: 33 công thức tổng hợp nhiều lớp (tiếng nổ sét, tiếng ầm trầm, sấm rền dài, sấm vang vọng, gió, mưa rào, tiếng vút, tiếng vỗ cánh): sấm nổ (`clap` 3 biến thể, `clap_huge`), sấm rền (`roll`, `roll_short`, `distant`), sét đánh, tia điện (lớp phụ, không phải âm chính), tiếng đại bàng kêu, Raiju gầm và gừ, Pegasus hí, móng guốc, tiếng vỗ cánh, gió giật, lốc xoáy; `aura`, `storm_loop`, `cyclone_loop` lặp. Bộ lọc thông thấp giữ ≤ 5000 Hz (trên 8000 Hz bộ lọc SVF mất ổn định, ra NaN: test bắt được).
- Icon: 18 icon chiêu (`tools/gen_base_pet_icons.py` thêm bảng màu Thunder, chủ thể `thunder_cloud`, `skybolt`, `cyclone`, từ khoá Thunder chỉ áp cho chiêu hệ Thunder nên icon Base Pet không đổi) + 3 plate Thunder (`tools/gen_thunder_plates.py`, từ plate Water đổi sang xanh navy bão viền xanh điện).
- Tab Mythical có 12 thẻ, bốn hàng theo hệ. Thẻ thấp (bốn hàng) bỏ dòng vai trò và dòng "Evolves from" (bảng bên phải vẫn hiện), trước đó chữ chồng lên nhau.

### 14.5 Kiểm chứng

- Release/Debug **1800 checks/bản, 0 failures** (cũ 1772). `TestMythicPets` mở rộng cho 12 dạng (hệ Thunder, tiền tố `s_`, rig, plate, âm); `TestThunderMechanics` mới: Wrath of the Storm đánh sét và nổ `clap_huge` cuối, Raiju R có cú đập cuối (âm gầm, `clap_huge`, sát thương), Heaven's Thunder có tiếng sấm và sát thương, lốc xoáy kéo mục tiêu vào gần tâm; `TestMythicSoundSynthesis` gồm cả 33 công thức Thunder.
- Đo Release (tung Q/E/F/R mỗi 2 s, uncapped, 10 s, Ultra): Thunderbird 721 FPS trung bình, khung lâu nhất 5,4 ms; Raiju 738 FPS, lần đầu 3 khung quá 16,7 ms (lâu nhất 42 ms), chạy lại 788 FPS, lâu nhất 2,5 ms, không lặp lại; Storm Pegasus 685 FPS, 3,8 ms. Không hạt nào bị ghi đè.
- Ảnh trên màn hình laptop: `outputs/mythic/thunder/` (rig ghép `rig_*.svg`, từng chiêu `v2_*`, R các khung `v2_*_R_*`, `v4_thunderbird_R_175`, tiến hoá `v3_evolve_raiju`, tab Mythical 12 thẻ `v2_coll`).
- Sau ảnh đầu đã sửa: hồn linh thú ở R quá to (che cả màn hình) và mờ → giới hạn cỡ, bake 512 px, lông cánh hồn Thunderbird vẽ lại thành lưỡi nhọn thon (trước là thanh chữ nhật); vết cháy sét trên đất quá đậm như mạng rễ đen → nhạt và nhỏ lại; khói tiến hoá quá đậm.
- Âm chưa nghe. Số liệu là số thử.

### 14.6 Vàng kim + âm sấm thật + tia sét từ lốc xoáy (2026-12-11, lượt 7)

Chủ dự án xem bản đầu và yêu cầu: hiệu ứng chiêu của cả ba pet tone vàng kim; âm còn quá hiền, nghe như tiếng điện hơn là sấm, cần tiếng sấm chớp, tham khảo video "Thunder Sound Effect | No Copyright" (YouTube `xK_m77VZYnc`, 34 s); F của Pegasus có thêm tia sét bắn ra từ lốc xoáy giật địch.
- **Vàng kim:** mọi tia sét, chớp, tia lửa, gió, mưa, vùng đất tích điện, bóng bão (`ThunderVfx.cpp`, `ThunderRenderer.cpp`), màu hệ Thunder trong `BeastVfx` và 10 sprite. Sprite đổi bằng một bước trong `tools/gen_thunder_vfx_svg.py` (`golden()`): màu xanh đổi sang vàng/đồng cùng độ sáng; xám (mây, gió, thân lốc, ngựa) giữ xám gần trung tính để sét vàng nổi lên (lần đầu thân lốc thành nâu như thùng gỗ, đã sửa). Ba hồn linh thú thành hồn vàng. Không đổi: hình pet (theo ảnh mẫu), mắt, icon chiêu, dải màu hệ trong giao diện.
- **Âm sấm làm lại** (`ThunderAudio.cpp`): bản đầu có nhiều lớp lách tách 2,6–3,4 kHz nên nghe như tia điện, và nhẹ. Giờ tự dựng bằng bộ lọc một cực ổn định ở mọi tần số: tiếng rền từ nhiễu nâu qua hai tầng lọc, có độ rung thô (biên độ nhảy 15–45 lần/s, tiếng "rầm rầm" của sấm), các đợt rền lệch nhịp, đợt nặng xen kẽ; tiếng nổ xé (chuỗi hạt nhiễu dày dần rồi nổ "đoàng" có bộ lọc sập từ sáng xuống đục) + thân trầm; tiếng ầm sâu có sóng sine 58→30 Hz; hai lớp rền (trầm sâu và trầm vừa, vì loa laptop ít phát dưới 100 Hz); bão hoà tanh cho âm dày, to. Bỏ hết lớp lách tách tần số cao (kể cả ở bước chân, móng, gầm, hí, aura); đòn thường, cào, lông vũ, Flashstep, Chain Thunder giờ đều là tiếng sấm nổ ngắn có đuôi rền. Test mới: 8 âm sấm chính phải có năng lượng dưới 400 Hz lớn hơn ít nhất 4 lần phần trên 2,5 kHz và dài trên 1 s. Bên triển khai không nghe được nên không đối chiếu được với video; chỉ dựng theo cấu trúc sấm thật. Nếu muốn đúng tiếng trong video: đặt file âm (có quyền dùng) vào `assets/audio/sfx/thunder/<tên>.wav` (ví dụ `clap.wav`, `clap_huge.wav`, `strike.wav`, `crack.wav`, `roll.wav`) thì file thay công thức tổng hợp, không cần build lại.
- **F Cyclone Wings** (đổi gameplay theo yêu cầu): mỗi nhịp 0,5 s, lốc xoáy bắn tia sét vàng từ thân lốc ra tối đa 4 địch gần nhất trong 1,9 lần bán kính (cả trong lẫn ngoài lốc), mỗi tia 60 % sát thương nhịp + choáng 0,25 s, lần lượt cách nhau 0,04 s, có chớp, tia lửa, vết cháy, tiếng sấm nổ (`CombatSystem::LashFromCyclone`, `vfx::ThunderCycloneLash`). Mô tả chiêu cập nhật.
- Kiểm chứng: Release/Debug 1801 checks/bản, 0 failures. Pegasus tung Q/E/F/R mỗi 2 s: 755 FPS trung bình, khung lâu nhất 2,8 ms; khởi động 7,8 s (không đổi). Ảnh `outputs/mythic/thunder/gold/`. Âm chưa nghe.

## 15. Review 2026-12-11 (lượt 8): âm sấm "đùng đùng", âm núi lửa cho Magma, R Kraken, cỡ Qilin và Kraken

Chủ dự án yêu cầu: Glacial Qilin to thêm một chút; R Kraken's Wrath tạo hố xoáy nước quá bé, làm lại cho to, Kraken cũng to thêm; âm chiêu của 3 pet Magma nghe như vụ nổ núi lửa phun trào (tham khảo YouTube `1C2we9Xb6oQ`); âm Thunder vẫn còn "điện", muốn "đùng đùng" như sấm ngày giông bão.

- **Vì sao vẫn nghe "điện":** đã ghi tên mọi âm phát ra khi tung chiêu Thunder (chỉ toàn `thunder/*`, không lẫn âm điện cũ) và đo phổ bản lượt 7 (công cụ mới `ELYMON_DUMP_SOUNDS=<thư mục>` cho `elymon_tests.exe` xuất mọi âm Mythic ra WAV). 60–90 % năng lượng nằm dưới 120 Hz, dải loa laptop gần như không phát; phần nghe được chỉ còn tiếng nổ chát và độ rung nhanh 15–45 lần/s của tiếng rền (nghe như rè điện).
- **Khối âm trầm dùng chung mới** `systems/SfxHeavy` (`include/systems/SfxHeavy.h`): `Boom` = tiếng "ĐÙNG" (lực đầu đục, cắt từ ~1,4 kHz xuống trong 28 ms; thân nhiễu 55–330 Hz tắt chậm; nhịp trầm có cao độ 96 → 44 Hz kèm hoạ âm bậc 2–4 để loa nhỏ vẫn nghe ra trầm), `Rumble` (tiếng rền từng đợt chậm, đợt nặng có tiếng đùng bên trong, không rung nhanh), `Roar` (cột khí/gió gầm, đợt gió chậm), `Rocks` (đá rơi lộp cộp), `Glugs` (bọt dung nham), `Finish` (cắt hạ âm ăn mất độ to, nén, lọc bớt tiếng rè của bộ nén, chuẩn hoá). Bộ lọc một cực, ổn định ở mọi tần số.
- **Thunder:** mỗi tiếng sấm giờ là "ĐÙNG ... đùng (... đùng)" (2–4 tiếng nổ trầm nối nhau) rồi tiếng rền có đùng bên trong; bỏ hẳn tiếng xé và tiếng nổ chát (chỉ giữ một chút tiếng tách đục, cắt ~2 kHz); bộ nén nhẹ hơn và có lọc 1,5 kHz sau nén; tiếng vụt gió của cào, lông vũ, Flashstep, lao xuống hạ thấp; mưa không còn tiếng rít cao. Đo được: phần trên 2,5 kHz còn ~1 % (trước 2–20 %), dải 120–800 Hz ~50 % (trước ~15–25 %), độ to phần loa laptop phát được gấp khoảng 2 lần.
- **Magma (Phoenix, Magma Chimera, Cerberus):** `Boom` chung của Magma giờ là vụ nổ núi lửa: tiếng "BÙM" trầm làm rung đất + tiếng nổ thứ hai ngay sau, cột khí và tro gầm lên, đá rơi xuống. Mọi đòn đánh trúng (lông vũ, cào, cắn, nanh) có một vụ nổ nhỏ; các chiêu nổ, phun, núi lửa, chuỗi nổ có vụ nổ lớn và tiếng gầm phun kéo dài; tiếng lách tách sáng (1,5–3 kHz) hạ xuống thành tiếng bắn tóe đục; bộ đệm đòn đánh dài ra (0,3–0,5 → 0,8–1,0 s) để vụ nổ không bị cắt cụt. Tiếng gầm, kêu của thú giữ nguyên. Đo được: độ to phần laptop phát được gấp 2–3 lần, phần trên 2,5 kHz 1–2 %.
- Release/Debug 1802 checks/bản, 0 failures. Kraken tung Q/E/F/R mỗi 2 s: 804 FPS, khung lâu nhất 2,4 ms; khởi động 7,8 s.
- Test mới: 22 âm sấm và nổ núi lửa chính phải có ≥ 28 % năng lượng ở 120–800 Hz và ≤ 4 % trên 2,5 kHz (bản cũ trượt). Bên triển khai không nghe được âm và không nghe được hai video tham khảo; WAV để chủ dự án nghe nhanh ngoài game nằm ở `outputs/audio/nghe_thu/` (thư mục con `ban_cu/` là vài âm bản trước để so).
- **R Kraken's Wrath:** sprite mới `tidal/kraken_maelstrom` (bake 512 px, `tools/gen_tidal_vfx_svg.py`): hố xoáy khổng lồ, nước tối dần theo từng lớp về một lỗ đen ở tâm, 7 nhánh xoáy có bọt trên đỉnh, rãnh tối giữa các nhánh, bọt sóng vỡ ở mép (từng mảng, không thành vòng), tia nước chạy vòng. Vẽ đường kính ~2,1 lần bán kính vùng (phủ cả vùng 300–360), mở rộng ra trong 0,6 s, một lớp thứ hai quay nhanh hơn bên trong, xoáy nhỏ quay nhanh ở tâm (`WorldRenderer::DrawTidalZone`). Trước: một xoáy đường kính bằng bán kính vùng. Không đổi số liệu, hitbox.
- **Cỡ vẽ** (`artScale`, không đổi hitbox): Glacial Qilin 1,55 → 1,8, Kraken 1,55 → 1,8 (pet to đi theo lùi xa người chơi hơn tương ứng).

## 16. Đợt QUAKE (2026-12-13): Behemoth, World Turtle, Gargoyle

Theo brief "ĐỢT 4 – QUAKE" và ba ảnh mẫu của chủ dự án (theo thứ tự: Behemoth, World Turtle, Gargoyle). Hệ hiển thị **Quake**, màu hổ phách động đất `{206,150,76}`; `fx` bắt đầu bằng `q_`. VFX theo brief: vết nứt địa tầng, đá tảng khổng lồ, bụi, sóng chấn, rung đất, đất sụp; SFX: đá nghiến, địa tầng vỡ, va chạm sâu nặng, tiếng rền động đất.

**Tiến hoá ở pet Lv 40 (bên triển khai chọn, chủ dự án chưa xác nhận):** Elephant → **Behemoth** (Heavy Bruiser / Frontline Tank, 3000 HP, bán kính 54), Pangolin (starter) → **World Turtle** (Ultimate Tank / Defensive Support, 3400 HP, bán kính 56), Rhinoceros → **Gargoyle** (Aerial Bruiser / Ambush DPS, 2150 HP, bán kính 46). Vẽ ×1,6–1,65.

**Hình (rig SVG `tools/gen_quake_pets_svg.py`, theo ảnh mẫu):**
- Behemoth: dáng voi ma mút, giáp đá xanh ngọc viền vàng trên lưng có gai đá và tinh thể, bờm nâu, ngà cong dài, sừng lớn hai bên đầu, vòi, mắt vàng rực. Bước nặng, đầu nện xuống khi đánh (như Elephant).
- World Turtle: mai địa tầng nhiều lớp có rêu, đỉnh núi đá, cây nhỏ, tinh thể ngọc lam và vết nứt phát sáng; chân cột có móng đá; đầu da đá có sừng và gai, mỏ tối, thò hẳn ra trước mai, mắt vàng. Khi dùng E (Fortress Shell) đầu thụt vào mai, chân và đuôi co lại.
- Gargoyle: thân đá xám, cánh dơi đá rách có gai và vết nứt cam, đuôi dài có gai, sừng, nanh, mắt cam dữ. Lúc đứng cánh gập sát thân như tượng (`wingRestDeg` −26), thở rất nhẹ; cánh xoè khi vỗ và khi tung chiêu.

**Chiêu (số thử, `tools/gen_mythic_pets_data.py`):**
- **Behemoth:** Q **Titan Slam** (chồm lên giẫm xuống, quake lan quanh thân 230–280, 90–170 sát thương, chậm 30 %); E **Mountain Charge** (húc lao, hất địch 220, 80–150; "phá vật cản" chỉ là hiệu ứng đá vỡ dọc đường vì game chưa có vật cản phá được); F **Stone Fortress** (giáp đá mọc thành pháo đài: khiên 220–420 trong 5 s, phiến đá xoay quanh thân và cào địch đứng sát 30–55/nhịp, vùng đi theo pet); R **Worldbreaker** (hồn Behemoth dậy sau lưng, một cú giẫm, 8/10/12 lần đá tảng trồi lên lần lượt trong vùng 340–400 suốt 3 s, mỗi lần 50–70, cuối cùng cả vùng sụp thành vụ nổ địa chấn lớn 220–360).
- **World Turtle:** Q **Tectonic Stomp** (giẫm, 3–4 vết nứt chạy về phía trước tới 340–420, phiến địa tầng trồi dọc vết nứt, đá tảng bung ở cuối, 85–160, chậm 35 %); E **Fortress Shell** (thụt vào mai 3 s, khiên 300–560, đứng yên; hết giờ bật ra thành sóng chấn 120–220, hất 160, choáng 0,6 s); F **Earth Guardian** (10 bức tường đá dựng thành vòng 200–240 quanh rùa trong 5 s: địch bên trong bị tường đẩy ra ngoài và không vào lại được, người chơi nhận khiên 120–240; tường **không chặn đạn** vì hệ thống chưa có va chạm đạn với vùng); R **Continental Collapse** (hồn rùa dậy, ba vòng phiến địa tầng khổng lồ trồi lên lần lượt, nứt toàn vùng 360–420, 240–400 sát thương; chiến trường còn biến dạng 5 s: phiến đá nghiêng, đá vụn, vết nứt sáng, 30–46/nhịp, chậm 35 %).
- **Gargoyle:** Q **Stone Talons** (sà xuống cào bằng hai vuốt đá, đá vỡ văng, tầm 400, 70–130); E **Ruinous Dive** (vỗ cánh bay lên rồi bổ nhào cắm đất: chấn động, hất 150, 100–185); F **Earthen Wings** (xoè cánh vỗ xuống, xoáy bụi và mảnh đá sắc 220–260 trong 2,5 s, 70–130 + 18–32/nhịp, chậm 35 %); R **Colossus Awakening** (bay vút lên khi năng lượng tụ trong thân đá, bổ nhào xuống chiến trường 260–420, hất 200, đất vỡ, rồi 6/7/8 cột đá khổng lồ trồi lên lần lượt quanh điểm đáp, mỗi cột gây sát thương riêng).

**Cơ chế mới (chỉ dùng cho Quake, hệ khác không đổi):**
- `GroundZone::followPet`: vùng đi theo pet (Stone Fortress, Fortress Shell).
- `GroundZone::wall`: vùng tường, mỗi nhịp đẩy địch bên trong ra ngoài vòng (Earth Guardian).
- `Pet::shellTimer`: pet đứng yên trong mai, renderer giấu đầu, co chân và đuôi.
- `Pet::dashPillars` + `dashPillarHit`: lướt xong thì sinh vùng cột đá trồi lần lượt (Colossus Awakening).
- Khoá chỉ số mới `pillars`, `pillarDamage`, `pillarScaling` (`SkillStatRegistry`). Nhãn khoá `strikes` đổi từ "Lightning strikes" thành "Strikes" (giờ dùng chung cho sét Thunder và đá tảng Quake).
- Kiểu vùng `quake_zone`: quake, fortress, shell, walls, broken, dust whirl, pillars.

**VFX** (`systems/QuakeVfx.cpp`, `render/QuakeRenderer.cpp`): vết nứt chạy ra từ điểm va chạm theo từng đoạn (trễ theo khoảng cách), đá tảng bật lên rồi rơi xuống vỡ, phiến địa tầng trồi, cột đá neo ở chân, bụi cuộn từng đám không đều, mảnh đá văng theo trọng lực, ánh hổ phách trong khe nứt (ánh cộng bị giới hạn). Không có vòng hay đĩa chung. 14 sprite (`tools/gen_quake_vfx_svg.py`, `assets/svg/vfx/quake/`): đá tảng, cột đá, phiến địa tầng, vết nứt, khe nứt, đá vụn, tường đá, vuốt đá, mảnh đá, bụi, tinh thể, và ba hồn linh thú (Behemoth, World Turtle, Gargoyle; vẽ sau pet và trong suốt vừa phải để không che pet). Vật rắn có viền mực, bụi và hồn linh thú không viền. Aura: bóng nặng, vết nứt sáng dưới chân, đá tảng và tinh thể bay quanh, bụi bốc lên mỗi bước.

**Âm** (`systems/QuakeAudio.cpp`, 30 âm tổng hợp, dùng khối trầm `SfxHeavy`): đá nghiến, địa tầng nứt, va chạm sâu, tiếng rền động đất, đá tảng, cột đá trồi, sụp đổ, tường đá dựng, đá vụn, mai đóng và bật, húc, ngà, hàm, vuốt, mảnh đá, cánh đá, gió bổ nhào, cú đâm đất, gầm Behemoth, gầm rùa, tiếng rít Gargoyle, tiến hoá, ba vòng lặp (aura, rền, nghiến). Test: 10 âm va chạm chính của Quake phải nặng ở 120–800 Hz và gần như không có gì trên 2,5 kHz (cùng ngưỡng với sấm và núi lửa). Bên triển khai không nghe được âm.

**Icon:** 18 icon (`tools/gen_base_pet_icons.py`, thêm bộ hình Quake: đá tảng, địa tầng, cột đá, tường) + 3 plate Quake (`tools/gen_quake_plates.py`, nền đá phiến tối viền hổ phách).

**Tab Mythical:** 15 thẻ, năm hàng theo hệ (vừa khung, đã chụp).

**Kiểm chứng:** Release/Debug **1831 checks/bản, 0 failures** (+29: TestQuakeMechanics — Worldbreaker đá trồi lần lượt rồi sụp, Colossus Awakening bổ nhào rồi ≥ 4 cột đá, Continental Collapse nứt và trúng, Stone Fortress đi theo pet và cào địch sát bên, Fortress Shell khiên + bật ra trúng địch, Earth Guardian đẩy địch ra ngoài vòng; phần Quake của TestMythicPets và TestMythicSoundSynthesis). Trong lúc test, tường Earth Guardian ban đầu đẩy chưa đủ mạnh (địch đi lại vào được) nên lực đẩy tăng (1,2 × khoảng cần ra, 40–240). Đo Release tung Q/E/F/R mỗi 2 s trong 10 s: Behemoth 628 FPS (khung lâu nhất 6,6 ms), World Turtle 564 FPS (một khung 129 ms ở lần đo đầu, đo lại 682 FPS, lâu nhất 7,3 ms, không lặp lại), Gargoyle 660 FPS (4,7 ms). Khởi động 9,3–10,9 s (trước 7,8 s) do bake thêm sprite, rig và icon. Đã xem ảnh trên màn hình laptop (`outputs/mythic/quake/`): ba pet đứng, cả Q/E/F/R mỗi pet, tab Mythical. Sau ảnh đầu đã sửa: hồn linh thú to che kín pet (thu nhỏ, đặt sau pet), phiến địa tầng quá to, tường Earth Guardian chồng thành khối (còn 10 tường thưa), vết nứt quá chói, đầu World Turtle nằm lọt trong mai (thò ra trước), sừng Behemoth to thêm, cánh Gargoyle nhỏ lại và gập khi đứng.

**Giới hạn còn mở:** mapping tiến hoá chưa được chủ dự án xác nhận; Mountain Charge không phá vật cản thật; tường Earth Guardian không chặn đạn; âm chưa nghe; số liệu là số thử; khởi động chậm thêm ~2 s.

## 17. Review 2026-12-13 (lượt 2): đất đá R Quake, R Storm Pegasus, cánh, Raiju, Phoenix, sóng R Tidal

Chủ dự án xem QUAKE/THUNDER/MAGMA/TIDAL và yêu cầu: R ba pet Quake giữ hiệu ứng đất vỡ, đá và tường trồi lâu hơn (Gargoyle 7 s, Behemoth và World Turtle 10 s); R Storm Pegasus chưa "đủ wow", cần thêm hiệu ứng và bùng nổ hơn; cánh Storm Pegasus to so với thân, Thunderbird nhỏ lại xíu; Raiju thêm hiệu ứng và to hơn; Phoenix to hơn; sóng cuồn cuộn ở R Leviathan và Hippocampus lâu hơn một chút.

**Quake: đổ nát sau R.** Vùng mới chỉ để nhìn: `quake_zone::kRuins` (8), `GroundZone::inert` (không bao giờ tick sát thương), `CombatSystem::AddQuakeRuins(at, radius, seconds, riseFrom, riseSpan, variant)`. `render/QuakeRenderer.cpp` vẽ tối đa 24 khối đứng: mỗi khối trồi ở một thời điểm riêng trong `riseSpan` (bật lên, rung khi đáp), có bóng, sắp theo y; vết nứt lan theo thời gian, đá vụn quanh chân, ánh hổ phách nguội dần trong 8 s; 1,6 s cuối các khối lún xuống lần lượt. Biến thể: 0 Behemoth (cột đá, đá tảng, phiến địa tầng trộn), 1 World Turtle (phiến địa tầng + tường đá), 2 Gargoyle (cột đá cao). `QuakeFieldTick` thêm sỏi rơi, bụi và thỉnh thoảng tiếng đá vụn nhỏ. Thời gian: Worldbreaker và Continental Collapse ≥ 10 s, Colossus Awakening 6,4 s sau cú đáp (cùng 0,6 s bổ nhào ≈ 7 s). Vùng sát thương của Continental Collapse dùng `kHidden` (9) để không vẽ chồng. Sát thương, thời gian vùng sát thương, hồi chiêu không đổi.

**Storm Pegasus R Heaven's Thunder.** VFX (`ThunderImpact` nhánh `s_heaven`): bóng bão rộng 1,7 bán kính trong 4,2 s, mây; tia sét giữa to hơn + 4 tia hội tụ từ trời; tiếng sấm lớn; vết cháy sét rộng; hồn Pegasus tới 250 px; tinh thể, lông vũ, bụi; 8–12 nhánh sét xoắn toả trên đất, mỗi nhánh để vết cháy. Ba vòng nổ (0,15 / 0,35 / 0,55 s, 5 / 7 / 9 điểm, thêm điểm ở chất lượng cao): tia sét + chớp + gió + tia lửa + bụi ở mỗi điểm, một tiếng sấm và rung mỗi vòng. 1,15 s: tia sét khổng lồ thứ hai giữa hố, hai nhánh hội tụ, tiếng sấm lớn thứ hai, 9–14 luồng gió quét ra, tinh thể, tiếng rền. 1,5 s: mưa, đốm vàng, tia điện bò. **Gameplay (số thử, đổi theo yêu cầu "chiêu thức phải bùng nổ hơn"):** `pillars` 6 / 8 / 10, `pillarDamage` 30 / 38 / 46, `pillarScaling` 0,12: sau cú đáp một vùng bão 2,4 s đánh sét lần lượt quanh hố (cơ chế cột đá của Gargoyle tổng quát hoá trong `PetController`: hệ Quake 1,7 s + đổ nát, hệ khác 2,4 s style 2). Nhãn chỉ số: "Follow-up Strikes / Follow-up Damage / Follow-up Scaling".

**Cánh.** `tools/gen_thunder_pets_svg.py`: Storm Pegasus `feathered_wing` 205 / 38 / 118 / 13 lông → 128 / 26 / 76 / 11 (span / sweep / depth / số lông), PetRig `wingRestDeg` 8 → −12, `wingFlapDeg` 26 → 22: tầm cánh trên màn hình ngắn ~25 % và gập về sau. Thunderbird 190 / 22 / 112 → 162 / 20 / 96 (~15 %).

**Raiju.** `artScale` 1,55 → 1,85. R Thunder God Rampage (`ThunderChain` `s_rampage`): mỗi chặng thêm bóng Raiju lao dọc kênh sét, vết vuốt chéo thứ hai (lật), nổ vàng, ánh sáng, tia điện trên đất, bụi, 1–2 tia sét phụ quanh mục tiêu, rung mạnh hơn. Cú kết: hồn Raiju 240 px, vết cháy rộng, hai vòng sét (6 rồi 9 điểm) mỗi điểm có tia sét + vuốt + tia lửa, tiếng sấm và rung mỗi vòng. F Chain Thunder: mỗi bước nhảy có tia sét từ trời + tia điện trên đất.

**Phoenix.** `artScale` 1,62 → 1,95. Hitbox mọi pet không đổi.

**Tidal.** Leviathan Wrath of the Deep (`TidalNova`): hai đợt sóng thần sống 0,55 / 0,5 s → 1,0 / 0,95 s, tầm xa hơn một chút, thêm đợt thứ ba ở 0,8 s; vùng ngập (style 4) có ngọn sóng to hơn 1,3 lần, đi xa hơn và sống 0,9 s (trước 0,5 s), có bọt. Hippocampus Tsunami Breaker (đáp xuống): hai đợt sóng 0,5 / 0,55 s → 1,0 / 1,05 s, thêm đợt thứ ba ở 0,95 s. Chỉ đổi hình và âm sóng.

**Sửa kèm.** `src/core/InputManager.cpp` dòng 28 có một chữ "Q" gõ nhầm (`Q{Key(KEY_TWO)}`) làm build hỏng; không phải code bên triển khai viết; đã trả lại như bản trong git.

**Kiểm chứng:** Release/Debug **1835 checks/bản, 0 failures** (+4: Worldbreaker và Continental Collapse giữ đổ nát 9–11,5 s, Colossus Awakening 6–8,5 s; Heaven's Thunder ≥ 2 tiếng sấm lớn, ≥ 3 tiếng sấm, trúng, 10 tia đánh tiếp ở rank 3). Đo Release tung Q/E/F/R mỗi 2 s trong 10 s: Storm Pegasus 590 FPS (khung lâu nhất 3,0 ms, tối đa 299 hạt), Raiju 629 FPS (6,2 ms), Behemoth 618 FPS (3,3 ms); không khung nào quá 16,7 ms; khởi động ~10,2 s. Ảnh trên màn hình laptop: `outputs/mythic/quake/ruins/` (đổ nát Behemoth 4 s / 9 s, World Turtle 4 s / 9 s, Gargoyle 3 s / 6 s), `outputs/mythic/review1213/` (Pegasus đứng trước/sau, R ba thời điểm; Thunderbird, Raiju, Phoenix đứng; Raiju R; Leviathan R và Hippocampus R ở hai thời điểm).

**Giới hạn còn mở:** âm chưa nghe; số Heaven's Thunder đánh tiếp là số thử; cánh Pegasus chỉnh hai nấc theo mắt bên triển khai, chủ dự án cần xem lại.

## 18. Đợt VENOM (2026-12-13): Hydra, Basilisk, Manticore

Theo brief "ĐỢT 6 – VENOM" và ba ảnh mẫu của chủ dự án (theo thứ tự: Hydra, Basilisk, Manticore; chủ dự án dặn bám sát ảnh). Hệ hiển thị **Venom** (trước tên tạm `Blight`, đổi trong `GameTypes`), màu xanh độc axit `{132,214,64}`, màu phụ tím nọc `{176,96,236}`; `fx` bắt đầu bằng `v_`. VFX theo brief: sương độc, chất lỏng ăn mòn, mây độc, vũng ăn mòn, độc lan và tích tụ trên mục tiêu; SFX: rắn rít, nanh cắn, phun độc, sủi bọt ăn mòn, độc tấn công liên tục, mỗi nhịp mất máu vì độc có một đợt âm.

**Tiến hoá ở pet Lv 40 (bên triển khai chọn, chủ dự án chưa xác nhận):** Cobra (starter) → **Hydra** (Multi-target DPS / Sustained Damage, 2300 HP, bán kính 50, vẽ ×1,6), Komodo Dragon → **Basilisk** (Assassin / Debuff / Control, 1850 HP, bán kính 44, ×1,7), Scorpion → **Manticore** (Aggressive Assassin / Burst DPS, 1950 HP, tốc độ 340, bán kính 46, ×1,6).

**Hình (rig SVG `tools/gen_venom_pets_svg.py`, theo ảnh mẫu):**
- **Hydra:** thân rắn đầm lầy vảy xám xanh đậm, bụng ô liu nhạt có gân, túi nọc phát sáng dọc hai sườn, gai lưng, đuôi dày có gai. **Năm cổ**, mỗi cổ cử động độc lập trên lò xo riêng (phần rig mới `neck`, vẽ 5 lần, pha và nhịp khác nhau). **Đầu không nhân bản:** đầu giữa (`head`) to nhất, có sừng và diềm gai rộng; cặp trong (`head2`) mảnh, dài, nanh rất dài; cặp ngoài (`head3`, mới) ngắn, cùn, có gai đỉnh, há miệng rộng nhất. Mọi đầu mắt vàng, miệng đỏ, nanh nhỏ giọt nọc. Đánh thường thì đầu tới lượt (`Pet::headTurn` vòng 5) lao ra cắn; tung chiêu thì cả năm lao lệch nhịp; tụ lực R thì các cổ chồm lên xoè rộng, đầu phình to. Không có chân.
- **Basilisk:** rắn chúa thân dài vảy xanh, chữ V nọc tím dọc sống lưng, gai dài sau đầu và dọc lưng, đuôi dài có ngạnh. Đầu hình nêm, **mỏ vàng quặp** như ảnh, nanh, **yếm đỏ** hai bên hàm, **mào gà đỏ** trên đỉnh (crest tĩnh). **Hai chân trước có vuốt** (cờ mới `RigMotion::twoLegs`). Mắt phát sáng **xanh độc** theo brief (ảnh mẫu mắt cam).
- **Manticore:** thân sư tử lông nâu xù, **bờm gai đỏ sẫm**, mặt gầm, mắt đỏ, sừng ngắn trong bờm; giáp kitin đen viền tím trên lưng, gai nọc đầu tím trên vai và sống lưng. **Đuôi bọ cạp khổng lồ** (đốt kitin, bầu nọc tím, ngòi quặp) vẽ **trên thân**, từ mông vòng qua lưng về phía trước (cờ mới `RigMotion::tailOver`), luôn đung đưa dò tìm, co lại khi tụ lực, duỗi thẳng ra đâm khi đánh/tung chiêu, chóp ngòi sáng tím. **Không có cánh** theo ảnh mẫu (bảng chủ dự án gửi ghi "có cánh"; cần chủ dự án xem).

**Chiêu (số thử, `tools/gen_mythic_pets_data.py`):**
- **Hydra:** Basic Hydra Fangs; Passive Many-Fanged Venom; Q **Venom Bite** (3 cú cắn liên tiếp, 90–165, độc); E **Serpent Barrage** (cả đàn đầu cắn tứ phía, 5–8 lần cắn nhảy giữa các địch quanh Hydra, 55–95 mỗi cú, độc); F **Toxic Spit** (phun cục độc, 60–110 + vũng độc 20–36/s); R **Eternal Venom** (cơn bão độc 5 s vùng 330–390: 12/14/16 cột độc trút xuống lần lượt, 34–50, chậm 30 %, độc 12–20/s tối đa 10 tầng, cuối cùng nổ độc 180–300).
- **Basilisk:** Basic Basilisk Fang; Passive Baleful Venom; Q **Petrifying Gaze** (tia nhìn hoá đá 0,8–1,2 s, 70–130, chậm 45 %); E **Venom Strike** (lao như rắn mổ, 90–170, để lại vũng độc nhỏ 18–32/s); F **Corrosive Tail** (quật đuôi quanh thân 210–250, 80–150, vùng ăn mòn 4 s, chậm 30 %); R **Death Stare** (tụ lực 0,8 s, ánh mắt phủ vùng 300–360: hoá đá ngay 0,9–1,3 s, 10/12/14 đòn đè nén lần lượt 36–52, chậm 50 %, độc 12–20/s tối đa 10 tầng, hết 4 s thì bùng nổ độc 240–380 + choáng 0,8 s).
- **Manticore:** Basic Manticore Claws; Passive Scorpion's Sting (mỗi đòn thứ ba đuôi đâm, +100 % ATK + độc nặng); Q **Venom Claw** (vồ lên mục tiêu cào 3 lần, 55–100, độc); E **Scorpion Rush** (lao, vồ, cắm đuôi vào chỗ đáp, 90–170); F **Toxic Spikes** (bắn loạt gai độc từ đuôi, 50–90, chỗ gai cắm thành vũng 14–26/s); R **Plague Execution** (gầm, nhảy cao, 8/10/12 gai độc khổng lồ rơi xuống chiến trường, bổ nhào ngòi xuống, nổ độc lớn 280–440 vùng 240–290, để lại vùng dịch).

**Cơ chế (dùng chung cơ chế có sẵn, chỉ thêm ít):**
- Độc Venom: `HitPayload` hệ Venom gắn `strength2 = 1` vào Poison; `StatusEffects` giữ `strength2` lớn nhất khi cộng tầng; `UnitSystem` thấy `strength2 > 0,5` thì gọi `vfx::VenomPoisonTick` thay cho nhịp độc thường. Độc thường (Cobra, hệ Poison) không đổi.
- Khoá chỉ số mới `volley`, `bites` (`SkillStatRegistry`); `Pet::dashPoolRadius/Duration/Dps` (vũng sau cú lướt của Venom Strike); kiểu vùng `venom_zone`: pool, storm, stare, corrode, spikes, plague.
- Death Stare hoá đá mọi mục tiêu trong vùng ngay khi tung; Plague Execution dùng lại cơ chế cột trồi lần lượt sau cú lướt (`pillars`) cho gai độc rơi.

**VFX** (`systems/VenomVfx.cpp`, `render/VenomRenderer.cpp`): khí độc tím xanh cuộn sát đất, sương độc, giọt nọc rơi theo trọng lực, bọt sủi, vết ăn mòn và vũng axit loang không đều (không đĩa tròn), đầu rắn lao ra khi cắn, vết nanh, vết cào độc, gai độc rơi neo ở chân, mắt Basilisk trên vùng nhìn, ánh cộng bị giới hạn. 16 sprite (`tools/gen_venom_vfx_svg.py`, `assets/svg/vfx/venom/`): mây độc, vũng axit, vết ăn mòn, bắn tóe nọc, giọt nọc, cục nọc, gai nọc, gai dịch khổng lồ, vết nanh, vết cào, đầu rắn, ngòi bọ cạp, con mắt, ba hồn linh thú (512 px). Hồn linh thú giới hạn ~160–190 px, trong suốt ~0,5–0,6 (ảnh đầu: to và đặc che kín màn hình, đã thu nhỏ). Aura: vệt ăn mòn dưới chân, khói độc quanh đầu/đuôi, đốm độc bay; mắt sáng theo pet (vàng Hydra, xanh độc Basilisk, đỏ máu Manticore).

**Âm** (`systems/VenomAudio.cpp`, 36 âm tổng hợp): rít (một, nhiều đầu, trầm), cắn, tiêm nọc, phun, tóe, xèo xèo, sủi bọt, ăn mòn ba mức, loạt cắn, đầu chồm, dòng độc, tụ ánh mắt, ánh mắt nghiền, Death Stare, lao, quật đuôi, cào, cào ba lần, đuôi xé gió, đâm ngòi, bắn gai, gai cắm đất, lao vồ, gầm sư tử, nổ độc nhỏ/lớn, Plague, lướt, tiến hoá, ba vòng lặp (aura, bão, xèo). **Độc tấn công không ngừng:** mỗi nhịp độc Venom phát một đợt âm ăn mòn theo số tầng: dưới 4 tầng tiếng ăn mòn nhẹ; 4–7 tầng tiếng ăn mòn nặng + một đợt nhẹ 0,12 s sau; từ 8 tầng tiếng ăn mòn dữ dội + một đợt nặng 0,14 s sau. Bên triển khai không nghe được âm.

**Icon:** 18 icon (`tools/gen_base_pet_icons.py`, thêm bộ hình Venom: nhiều đầu rắn, bão độc, ánh mắt chết, ngòi bọ cạp cắm xuống) + 3 plate Venom (`tools/gen_venom_plates.py`, nền tím đen viền xanh axit).

**Tab Mythical:** 18 thẻ, sáu hàng theo hệ (đã chụp, chữ không chồng).

**Kiểm chứng:** Release/Debug **1866 checks/bản, 0 failures** (+31: phần Venom của TestMythicPets, TestVenomMechanics — Eternal Venom đầu chồm, bão độc, độc Venom thấm vào mục tiêu; Death Stare tụ lực, hoá đá, đè nén, bùng nổ cuối; Plague Execution gầm, ≥ 3 gai rơi, nổ; Petrifying Gaze hoá đá; độc Venom mỗi nhịp có âm ăn mòn tăng theo tầng, độc thường không có; Serpent Barrage trúng ≥ 3 địch; Venom Strike để lại vũng; 36 âm Venom trong TestMythicSoundSynthesis). Test bắt được: hình nộm Lv 40 bị Manticore hạ ngay nên không đo được nhịp độc trong Training Ground, đổi sang thử thẳng hệ thống độc trên mục tiêu nhiều máu. Đo Release tung Q/E/F/R mỗi 2 s trong 10 s: Hydra 577 FPS (một khung 41,8 ms ở lần đầu; đo lại 585 FPS, lâu nhất 2,9 ms, không lặp lại), Basilisk 595 FPS (3,8 ms), Manticore 650 FPS (2,8 ms). Khởi động ~10,7–11,0 s. Ảnh trên màn hình laptop (`outputs/mythic/venom/`): ba pet đứng (toàn cảnh + cận cảnh trước/sau khi sửa), R mỗi pet ở hai thời điểm (trước/sau khi thu nhỏ hồn linh thú), tab Mythical. Sau ảnh đầu đã sửa: Hydra quá dài (cổ ngắn lại và dày hơn, đuôi ngắn lại), mào Basilisk giống răng cưa (đổi thành 5 thuỳ tròn), đuôi Manticore nằm thẳng dọc lưng che thân như con rết (giờ cong sang sườn, lộ mặt và bờm), hồn linh thú quá to.

**Giới hạn còn mở:** mapping tiến hoá chưa được chủ dự án xác nhận; Manticore không có cánh (theo ảnh, khác bảng); mắt Basilisk xanh (theo brief, khác ảnh); âm chưa nghe; số liệu là số thử; chưa xem riêng Q/E/F từng pet trên ảnh (chỉ R và dáng đứng), chỉ có test chạy qua.

### 18.1 Review 2026-12-13 (lượt 4): Hydra thân trăn, 4 đầu; Manticore to hơn

Chủ dự án: thân Hydra to béo, chưa ưng; muốn thân dài, thon như trăn thật, cắt bớt một đầu còn 4 đầu cho cân đối; tăng kích thước Manticore.

- **Thân Hydra** (`tools/gen_venom_pets_svg.py`): hình ngư lôi dài +66…−178 đơn vị, rộng ±38 (bản cũ ±78); vằn yên ngựa tối viền nhạt kiểu trăn dọc lưng; bụng ô liu lộ hai sườn; túi nọc nhỏ (3 mỗi bên) thấp trên sườn; gai lưng thấp. Đuôi trăn 240 đơn vị, 6 đoạn, thon tới chóp, vằn tiếp tục; `tailSwayDeg` 10 → 15, `tailRunDeg` 7 → 11.
- **4 cổ, 4 đầu** (`HydraNeckOf` trong `render/PetRenderer.cpp`, dùng cho cả game và chân dung): ngoài trái `head3` (ngắn, cùn, gai đỉnh, há rộng nhất), trong trái `head` (lớn nhất, sừng, diềm gai rộng), trong phải `head2` (mảnh, nanh rất dài), ngoài phải `head4` mới (vương miện sừng, hai gai đỉnh, há vừa); cổ trong xoè 18°, cổ ngoài 50°. `PetRig::necks` 5 → 4, `Pet::headTurn` của Hydra vòng 4. Mô tả pet đổi "five heads" thành "four heads".
- **Manticore:** `artScale` 1,6 → 1,95 (to cỡ Phoenix). Hitbox mọi pet không đổi.

**Kiểm chứng:** Release/Debug 1866 checks/bản, 0 failures (test rig Hydra kiểm thêm `head4`). Đo Release tung Q/E/F/R mỗi 2 s trong 10 s: Hydra 569 FPS (lâu nhất 3,4 ms), Manticore 653 FPS (2,8 ms). Ảnh `outputs/mythic/venom/v2/`: Hydra và Manticore đứng (toàn cảnh, cận cảnh), Hydra tụ lực R (thấy đủ 4 đầu chồm lên).

### 18.2 Review 2026-12-13 (lượt 5): khiên người chơi ở F Behemoth, Q Storm Pegasus dày hơn

- **Behemoth F Stone Fortress:** thêm `playerShield` 150 → 300 theo 5 rank (số thử) vào chiêu; khiên 5 s cho người chơi trong bán kính chiêu + 300 quanh Behemoth (luật chung của `playerShield` trong `SkillSystem`). Mô tả chiêu ghi thêm khiên cho người chơi.
- **Storm Pegasus Q Storm Hooves:** chủ dự án thấy hiệu ứng qua loa. Thêm ba đợt bão lăn ra trong vùng quạt sau cú giậm (0,35 / 0,65 / 0,95 tầm, 2 / 3 / 4 điểm mỗi đợt): bóng mây giông phủ vùng, tia điện bò trên đất, bụi, tia lửa, sét từ trời giáng xen kẽ kèm mảnh tinh thể, rung nhẹ tăng dần. Chỉ là hình ảnh.
- Kiểm chứng: Release/Debug 1866 checks/bản, 0 failures; ảnh `outputs/mythic/review1213b/`. FPS đo khi laptop chạy pin (Pegasus 366, đối chứng Hydra 322).

### 18.3 Cân bằng 2026-12-16: Venom yếu đi, mỗi pet một chiêu giảm hồi máu

Chủ dự án thấy hệ Venom sát thương quá to. Sát thương trực tiếp khoảng −25 %, độc mỗi tầng khoảng −40 %, tối đa 5 tầng (R 6; trước 8 / 10), vũng độc và cột/gai cũng giảm tương ứng. Giảm hồi máu 50 % (`healingReductionPct`, trạng thái `Decay`): Hydra Q Venom Bite (5 s), Basilisk F Corrosive Tail (4 s, trước 40 %), Manticore Q Venom Claw (5 s). Hình, âm, hitbox, hồi chiêu không đổi.

## 19. Qua nước bằng aura (2026-12-19)

Chủ dự án yêu cầu. `GameSession::PetWaterOf`: Magma tạo phiến obsidian (nước sôi, hơi nước, lửa), Glacial tạo phiến băng dày đục có sương băng (đóng trước một chút theo hướng đi), Quake tạo phiến đất đá; phiến sống 4,5 s, tan / chìm 1,3 s, tối đa 48 (`core/WaterActions.cpp`, `render/WaterPlatformRenderer.cpp`). Tidal bơi ×1,4 tốc độ trên cạn, Venom bơi ×0,6 (bên triển khai chọn), Thunderbird và Storm Pegasus bay qua nước và biển, Raiju bơi như pet thường. Hydra `artScale` 1,6 → 1,4. Saddle (cưỡi pet Mythical): `docs/INVENTORY_DESIGN.md` §10.

**Dung nham (2026-12-20, chủ dự án):** `GameSession::PetLavaOf`. Chim + Thunderbird + Storm Pegasus bay qua; Magma bơi trong dung nham; Glacial đóng băng (phiến giữ 3 s, tan 0,5 s, hơi nước dày, âm `glacial/lava_sizzle`); Quake nâng đất đá; Tidal nâng đá cuội (`PetWater::Cobble`). Các pet này va chạm bằng `CollisionSystem::Mode::Over`. Người chơi đi được trên mọi phiến (trên nước không bơi; trên dung nham `GameSession::PlayerGround` giữ người chơi trên phiến). Yeti `artScale` 1,5 → 1,7, Frost Wyrm 1,6 → 1,8.
