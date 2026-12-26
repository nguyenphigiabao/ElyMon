# WEAPONS_DESIGN.md — Weapon Expansion + Minimap tròn (2026-12-15)

Theo brief "WEAPON EXPANSION & MINIMAP OVERHAUL" và ảnh mẫu của chủ dự án. Chờ chủ dự án xem, nghe và chơi thử, chưa commit. Mọi số liệu là số thử.

## 1. Cách đánh (chung cho 7 vũ khí)
- Cầm vũ khí ở hotbar như mọi vật phẩm (`HeldItem::Weapon`).
- **Nhấp LMB** = đòn thường (khi vũ khí đã hồi).
- **Giữ LMB** = tụ lực (sau 0,22 s, vòng tụ lực quanh chân người chơi và thanh trên ô hotbar). **Thả khi đầy** = đòn tụ lực. Nếu thả lúc đầy mà vũ khí chưa hồi xong, đòn tụ lực tự ra ngay khi hồi xong.
- Attack của người chơi (theo cấp) cộng vào mỗi đòn **theo nhịp đánh**: vũ khí chậm được nhiều hơn mỗi đòn, vũ khí nhanh ít hơn, nên cộng cùng một lượng sát thương mỗi giây.
- Choáng (STAGGERED) chỉ áp dụng cho thú hoang; cùng một con không bị choáng lại trong 3 s sau khi hết choáng. Boss và Celestial không bao giờ bị choáng bởi vũ khí.
- Quả cầu phép (Arcane Staff) và đạn pha lê (Crystal Launcher) nổ ở **vị trí con trỏ** (hoặc khi trúng kẻ địch đầu tiên, hoặc khi hết tầm).

## 2. Bảy vũ khí (`core/Weapons.cpp`, Shop → Player Equipments → Weapons, 900 Gold mỗi món, Crystal Launcher 2700 Gold từ 2026-12-19, không cần nguyên liệu)
| Vũ khí | Vai trò | Đòn thường | Tốc độ | Đòn tụ lực |
|---|---|---|---|---|
| Heavy Crossbow | Một mục tiêu, xuyên giáp | Mũi tên nỏ 190, xuyên 3 kẻ địch (mỗi lần xuyên còn 80 %), +25 % lên Elite / boss / Celestial | 1 phát / 1,35 s (quay tay nạp lại) | Siege Bolt: 320, xuyên 6 |
| Arcane Staff | Phép diện rộng | Quả cầu 70 + nổ 90 bán kính 130 | 1 / s | Arcane Nova: nổ 220 bán kính 200 + vùng phép 2 s (25 mỗi 0,4 s) |
| Crystal Launcher | Nổ diện rộng nặng (endgame) | Đạn pha lê bay chậm, nổ 240 bán kính 170 + 6 mảnh pha lê (45) | 1 / 2,2 s | Crystal Cataclysm: nổ 400 bán kính 240 + 12 mảnh, rung màn hình mạnh |
| Greatsword | Cận chiến diện rộng | Chém cung 150° tầm 112, trúng mọi kẻ địch trong cung (tối đa 8), 175 | 1 / 1,1 s | Sword Wave: chém + kiếm khí bay 560, 230 lên mọi kẻ địch trên đường |
| Dual Daggers | DPS nhanh, chí mạng | Hai nhát (mỗi tay một nhát) 42, chí mạng 30 % ×1,8, tối đa 2 mục tiêu | 1 đòn / 0,42 s | Shadow Dash: lướt 280, 5 nhát lên mọi kẻ địch đi qua |
| Warhammer | Nổ mạnh, khống chế | Đập 260 bán kính 95 trước mặt, hất lùi, choáng thú 0,5 s | 1 / 1,8 s | Earthshatter: sóng chấn bán kính 280 quanh người chơi, 340 ở tâm → 60 % ở rìa, choáng thú 1 s |
| Spear | Tầm xa cận chiến, xuyên | Đâm thẳng tầm 190, xuyên mọi kẻ địch trên đường, 140 | 1 / 0,87 s | Lunge: lao tới 320, 220 lên mọi kẻ địch trên đường |

Sát thương mỗi giây lên một mục tiêu (chưa tính Attack của người chơi): Crossbow ~140 (175 lên Elite/boss), Staff ~160 (nổ diện rộng), Launcher ~110 + mảnh (diện rộng lớn nhất), Greatsword ~160 (diện rộng), Daggers ~250 (chỉ 1–2 mục tiêu, tầm ngắn), Warhammer ~145 (diện rộng + khống chế), Spear ~160 (tầm xa nhất trong cận chiến). Để so: Serpent Fang ~220, Execution Cleaver ~200. Chưa đo trên Elite / Celestial / boss thật trong lúc chơi.

## 3. Hình, động tác, VFX, SFX
- Hình (SVG, `tools/gen_weapon_svg.py` → `assets/svg/items/`): icon túi đồ / Shop và hình cầm tay của từng vũ khí theo màu ảnh mẫu (đại kiếm thép bộ vàng ngọc xanh, dao găm tím / hồng lưỡi lượn sóng, chuôi lưỡi liềm, cán đỏ thẫm (vẽ lại theo ảnh chủ dự án 2026-12-15), búa đồng thau đá hổ phách, giáo bạc vạch năng lượng xanh, nỏ gỗ tối khung vàng, trượng tím pha lê, súng pha lê tím xanh) + mũi tên nỏ, đạn pha lê, mảnh pha lê (`gfx/WeaponArt.cpp`).
- Động tác (`render/WeaponRenderer.cpp`, `WorldRenderer::PoseWeapon`): Greatsword hai tay, vung lấy đà sang phải rồi quét ngang; Dual Daggers mỗi tay một dao, chém luân phiên, khi lướt hai dao bắt chéo phía trước; Warhammer nhấc búa ra sau (búa to lên vì gần camera) rồi bổ xuống; Spear đâm thẳng, kéo lùi khi tụ lực; Crossbow giật lùi khi bắn, tay phải quay tay quay nạp dây, mũi tên chỉ hiện lại khi nạp xong; Arcane Staff đẩy trượng tới, pha lê sáng dần khi tụ lực; Crystal Launcher vác vai, giật lùi mạnh, lõi sáng. Vệt chém (xanh thép, tím/hồng, vàng) và vòng tụ lực.
- VFX (`systems/WeaponVfx.cpp`): mỗi vũ khí một bộ màu; tia lửa, lấp lánh, sóng chấn cung, vết nứt đất, đá văng, gai đá (Earthshatter), cầu phép nhiều lớp + vùng phép xoay, đạn pha lê + gai pha lê và mảnh pha lê khi nổ. Theo VFX Quality hiện có; rung màn hình qua `EffectsSystem::Shake` (theo tuỳ chọn Screen Shake hiện có).
- SFX (`systems/WeaponAudio.cpp`): 31 âm tổng hợp riêng (`weapon/*`: vung, bắn, tụ lực, trúng, nổ, đập đất, kiếm khí, quay nạp nỏ, tụ lực đầy). Bên triển khai không nghe được; đặt file `assets/audio/sfx/weapon/<tên>.wav` để thay.

## 4. Shop / túi đồ / save
- 7 offer mới trong `data/economy.json` (nhóm `weapon`, 900 Gold, bán lại 300). Tab Weapons giờ có 9 món (thêm Serpent Fang, Execution Cleaver), cuộn bằng lăn chuột. Thẻ hiện sát thương, nhịp đánh, tên đòn tụ lực, trạng thái Available / Need Gold / Owned. Không mua trùng, mua xong vào túi, không tự cầm.
- Hotbar: tooltip cách đánh, vệt hồi chiêu, thanh tụ lực.
- Save: vũ khí là vật phẩm thường nên đi theo túi đồ (vẫn v5). Như mọi đồ người chơi, mất khi chết.

## 5. Minimap tròn (theo ảnh mẫu) + waypoint
- Bản đồ hình tròn (vẽ bằng quạt tam giác có toạ độ texture), viền đá tối + vòng vàng, vạch la bàn, huy hiệu N đỏ, bóng mờ mép trong.
- Marker: người chơi mũi tên xanh có quầng; **Mini Boss** (Sub-Boss đang lang thang) = đầu lâu đỏ nhỏ; **Boss** (Main Boss đang xuất hiện) = đầu lâu đỏ có sừng vàng, nhịp sáng; Main Boss đang ngủ = biểu tượng đền nhỏ (không vẽ như boss còn sống). Chỉ biome đã khám phá; tự cập nhật khi boss chết hoặc biome xoay. Pha lê Celestial không hiện (giữ việc tự đi tìm).
- Nút **+ / −** trên vành (phóng to / thu nhỏ ×1,5 mượt), lăn chuột để zoom quanh con trỏ (×0,5 → ×4), nhấp trái đặt waypoint, nhấp phải xoá; tooltip khi rê chuột "Scroll: zoom · Left click: set a waypoint · Right click: clear it". Mọi cú nhấp trên bản đồ và nút không lọt xuống gameplay.
- Bản đồ lớn (M), 2026-12-15 lượt 5: nhấp trái đặt waypoint, nhấp phải xoá, ghim + đường chấm + khoảng cách, cùng bộ icon (tên hiện khi rê chuột), bảng chú thích; đóng bản đồ thì mũi tên HUD chỉ đường.
- Waypoint lưu trong save (khoá tuỳ chọn `waypoint`, kẹp trong biên bản đồ khi đọc).

## 6. Cờ dev
`--weapon <heavy_crossbow|arcane_staff|crystal_launcher|greatsword|dual_daggers|warhammer|spear|all>` (cho vào túi, cầm món đó), `--hold-use FROM TO` (giữ LMB từ frame FROM tới TO, ngắm sang phải: FROM = đòn thường, thả ở TO = đòn tụ lực nếu đã đầy), `--open-shop weapons`, `--waypoint X,Y`, `--minimap-zoom Z`. Kèm `--fixed-step` để frame chụp đúng thời điểm.

Celestial Test (`Test Celestials.cmd`): hotbar 1–7 là 7 vũ khí (Greatsword, Dual Daggers, Warhammer, Spear, Heavy Crossbow, Arcane Staff, Crystal Launcher), 8 là Meat ×50; không còn công cụ.

## 7. Chưa làm / giới hạn
- Chưa có trang Gallery riêng cho vũ khí; chưa đo FPS khi nhiều vũ khí cùng nổ (chỉ chạy thử ngắn).
- Vũ khí không chặt cây / đào đá (chỉ đánh kẻ địch).
- Âm chưa nghe; số liệu cân bằng là số thử, chưa thử với Elite / Celestial / boss trong trận thật.

## Crystal Launcher làm lại (2026-12-19)

Chủ dự án yêu cầu: giá 900 → **2700 Gold** (bán lại 900), hiệu ứng đẹp hơn, nhiều hạt hơn. `systems/WeaponVfx.cpp`: bảng màu lăng kính `kPrism` (xanh băng, tím, hồng, trắng). Đầu nòng: hạt lấp lánh 4 màu theo hình quạt, mảnh pha lê bắn ra, vòng sáng. Đạn: đuôi sao chổi lấp lánh 75–110 hạt/s, quầng màu đổi liên tục, mảnh pha lê rơi dọc đường. Nổ: chớp trắng, 4 quầng màu, mảnh pha lê 4 màu, kim tuyến lơ lửng 1,2–1,6 s, hai vòng gai pha lê (vòng ngoài trễ 0,12 s, gai tím), vết nứt băng. Số liệu chiến đấu không đổi.

## Crystal Launcher pháo hoa, Arcane Staff tiến hoá, ElemenStaff, đổi phím (2026-12-21)

Theo yêu cầu chủ dự án (kèm ảnh mẫu cây trượng).

**Crystal Launcher:** bỏ vòng gai pha lê trồi từ đất và vết nứt băng. Khi nổ, quả đạn tung ra 9 hạt tinh thể (đòn tụ lực 16), mỗi hạt bay chậm dần rồi tự nổ theo ngòi riêng 0,18–0,6 s (nổ sớm nếu chạm địch): nổ lần lượt như pháo hoa chùm. Mỗi hạt nổ: chớp trắng, tia sắc toả tròn có trọng lực, kim tuyến 4 màu lăng kính, âm mới `weapon/crystal_pop`; sát thương 32 trong bán kính 66 (tụ lực 80). Số cũ: 6 / 12 mảnh, 45 sát thương. Code `GameSession::CrystalSpark`, `weaponvfx::CrystalPop`.

**Arcane Staff:** vụ nổ thêm vết cháy, ba cung sáng xoay ngược nhau, sao 8 tia, sao lấp lánh bay lên; quả cầu có vòng rune xoay. **Tiến hoá (nội tại):** hạ kẻ địch bằng trượng (đòn cuối từ trượng) cộng stack: thú thường +1, thú Elite (Bear, Tiger, Lion, Polar Bear, Crocodile, Magma Beetle, Jaguar, Rhino, Elephant) +3, Celestial Small +3 / Large +5 / Ancient +15, Sub-Boss +10, Main Boss +20; tối đa 200. Chữ "+N Evolution (x/200)" trên đầu, số x/200 dưới ô hotbar, thông báo khi đủ 200. Stack lưu trong save (khoá `staff`), không mất khi chết, không bị trừ khi nâng cấp. Code `GameSession::StaffStacksFor / AddStaffStacks`, `lastWeapon_` (vũ khí Shop cuối cùng đánh trúng mỗi con).

**ElemenStaff:** Shop → Weapons, cần đủ 200 stack + Arcane Staff + 20 Elemental Shard + 2000 Gold (bán lại 1000); dưới 200 thẻ bị khoá, ghi "Evolution x/200". Mua xong ElemenStaff vào đúng ô của Arcane Staff, nguyên tố mặc định Nature. Số liệu (số thử): đòn thường 85, nổ 110 bán kính 140, 1 phát/s (Lightning nhanh hơn: ×0,7 thời gian chờ); đòn tụ lực Elemental Orb 270, bán kính 230. Bấm lại số ô của nó (hoặc nhấp ô đó trên hotbar) khi đang cầm = đổi nguyên tố theo vòng Nature → Fire → Ice → Water → Earth → Lightning → Poison.

| Nguyên tố | Màu | Đòn thường | Đòn tụ lực |
|---|---|---|---|
| Nature | xanh lá | trói 1,2 s | dây leo quanh vùng, trói 2,2 s, vùng dây leo 3 s trói tiếp |
| Fire | đỏ | Bỏng 3 s (14/s mỗi tầng, tối đa 3) | quả cầu lửa to (+15 % sát thương), cháy 2 tầng, vùng lửa 3 s |
| Ice | xanh nhạt | làm chậm 35 %; trúng 3 lần (trong 4 s) đóng băng 1,6 s | đóng băng cả vùng 2,2 s, đất băng 3 s làm chậm |
| Water | xanh đậm | đẩy văng ngắn | xoáy nước 3 s hút địch vào tâm |
| Earth | xám đá (trước nâu vàng, đổi 2026-12-21 vì giống Lightning) | choáng 0,6 s (không choáng liên tục) | choáng 1,4 s diện rộng, đá vỡ |
| Lightning | vàng kim | nhảy sang 2 địch gần (50 %), đánh nhanh hơn | sét đánh từng địch, choáng 1,2 s diện rộng |
| Poison | xanh đậm | Độc 4 s (9/s mỗi tầng, tối đa 4) | vùng độc 4 s: làm chậm + độc ai bước vào |

Khống chế cứng (trói, đóng băng, choáng, đẩy, hút) chỉ áp lên thú; boss và Celestial nhận phần nhẹ (làm chậm, bỏng, độc), như mọi vũ khí khác. **Hình:** theo ảnh mẫu (`tools/gen_weapon_svg.py` → `assets/svg/items/elemenstaff_<nguyên tố>[_held].svg`, 16 file): cán quấn màu nguyên tố, khâu vàng, cánh vàng, ngọc giữa, mũi vàng; ba viên kim cương nổi xoay quanh đầu trượng khi cầm (vẽ trong `render/WeaponRenderer.cpp`); icon túi đồ / hotbar / Shop đổi màu theo nguyên tố. Aura mỗi nguyên tố quanh người chơi khi cầm (`weaponvfx::ElemenAura`), hiệu ứng đổi nguyên tố (`ElemenSwitch`). Âm: mỗi nguyên tố một bộ riêng, không có tiếng nào của Arcane Staff (xem "Âm theo nguyên tố" bên dưới).

**Tốc độ đạn Crystal Launcher (2026-12-21, theo chủ dự án):** đạn thường 560 → **1000**, đạn tụ lực 480 → **860** (`core/Weapons.cpp`, `WeaponAttack`); tầm, sát thương, nhịp bắn không đổi.

**Âm theo nguyên tố (2026-12-26, theo yêu cầu chủ dự án: bỏ hết tiếng "ting ting" của Arcane Staff).** Trước đây ElemenStaff dùng chung khoá âm `staff` với Arcane Staff, nên bắn, nổ, trúng địch, mỗi nhịp 0,4 s của vùng đất, tụ lực đầy và đổi nguyên tố đều có chuông ngân. Giờ bảng `ElemenSfx` trong `src/core/WeaponActions.cpp` cho mỗi nguyên tố bảy âm: bắn, nổ, tụ lực, tụ lực đầy (cũng là âm đổi nguyên tố), thả đòn tụ lực, nổ lớn, vòng lặp của vùng đất còn lại.

| Nguyên tố | Âm |
|---|---|
| Fire | `elemen/fire_*` mới: lửa bùng, nổ trầm, lửa gầm, xèo bỏng, than lách tách |
| Ice | `elemen/ice_*` mới: băng dày nứt và vỡ vụn (dùng chung cách tạo tiếng nứt của Snowy Owl, `systems/SfxFracture.h`), gió buốt; đóng băng ở đòn thứ 3 là `ice/freeze` |
| Water | `elemen/water_*` mới: "ọc ọc", bong bóng, nước đổ, xoáy nước |
| Nature | `boss/roots`, `boss/creak`, `boss/sprout` (có sẵn) |
| Earth | `quake/impact`, `quake/grind`, `quake/slam` (có sẵn) |
| Lightning | `thunder/bolt_hit`, `thunder/static_build`, `thunder/clap_huge` (có sẵn), cộng âm sét của hiệu ứng như trước |
| Poison | `venom/splat`, `venom/bubble`, `venom/burst_big`, `venom/sizzle_loop` (có sẵn) |

Đòn trúng của ElemenStaff không có âm riêng nữa: tiếng nổ và tiếng nền của vùng đất đã thể hiện. `level` trong bảng nâng âm mượn của Nature, Earth, Poison cho cân với các hệ khác. Test `TestElemenStaffSounds` chặn âm `weapon/*` quay lại và đo mọi âm của trượng không được ngân một nốt cao quá 60 ms (các âm chuông của Arcane Staff vượt ngưỡng này, dài nhất 476 ms). Âm của Arcane Staff và vũ khí khác giữ nguyên.

**Cờ dev:** `--weapon elemenstaff`, `--staff-element N` (0 Nature … 6 Poison), `--staff-stacks N`.

**Staff Test:** nhấp đúp `Test Staff.cmd [pet]` (= `--quickstart <pet> --pet-level 40 --staff-test --monitor laptop`): Verdant Forest, người chơi Lv 50 mặc bộ Celestial, hotbar 1 ElemenStaff, 3 Crystal Launcher, 4 Meat (ô 2 trống từ 2026-12-22); 10 con thú quanh người chơi (có Bear, Tiger, Elephant, Rhino Elite), **N** gọi thêm một vòng thú; chết hồi lại đủ bộ; không ghi save thật. Code `GameSession::DevStaffKit / DevStaffTargets`.

**Giới hạn:** tia sét dùng hiệu ứng `ElectricStrike` sẵn có (màu xanh điện, không vàng kim); âm chưa nghe; số liệu chưa thử với boss trong trận thật.

## ElemenStaff thay hẳn Arcane Staff (2026-12-22, theo chủ dự án)
Tiến hoá xong và mua ElemenStaff thì Arcane Staff bị lấy đi (đã vậy từ 2026-12-21) và **không mua lại được**: khi đang có ElemenStaff (trong túi hoặc hotbar), thẻ Arcane Staff trong Shop ghi "Evolved", nút bị khoá, tooltip "Your Arcane Staff became the ElemenStaff: the two are never carried together." (`CheckTrade` trả `AlreadyOwned`). Mất ElemenStaff (chết) thì mua lại Arcane Staff được như thường. Staff Test (`Test Staff.cmd`) không còn phát Arcane Staff ở ô 2.

## Starfall Glaive, vũ khí Celestial cuối game (2026-12-22)

Kích dài cận chiến, độ hiếm Legendary / Celestial. Là vũ khí thứ 9 (`WeaponKind::StarfallGlaive`, `ItemId::StarfallGlaive`), dùng lại hệ vũ khí chung: cầm từ hotbar, nhấp LMB đánh, giữ LMB tụ lực.

### Chỉ số (số thử, `core/Weapons.cpp` và hằng số trong `core/Weapons.h`)

| Mục | Giá trị | Chỉnh ở |
|---|---|---|
| Đòn thường | 185, mỗi 0,95 s, tầm 150, cung 160°, chí mạng 10 % ×1,6, tối đa 8 mục tiêu | `WeaponDef` |
| Năng lượng đầy | 5 cú vung trúng | `kGlaiveEnergyMax` |
| Astral Wave | 160, rộng 230, tầm 480, xuyên, mỗi mục tiêu một lần | `kAstralWave*` |
| Starfall Nova | 600, bán kính 320, tụ lực 0,9 s, nổ sau 0,74 s, hồi 12 s | `WeaponDef`, `kNovaCooldown` |

Mọi đòn cộng Attack của người chơi như vũ khí khác. Ước tính sát thương/giây lên một mục tiêu, chưa tính Attack: đòn thường ~206 (có chí mạng), sóng ~28, Nova ~35, tổng ~270. So sánh: Dual Daggers ~248, Serpent Fang ~220, Execution Cleaver ~200, Greatsword và Spear ~160. Serpent Fang vẫn hơn ở giảm hồi máu, Cleaver ở phá giáp, vũ khí tầm xa ở khoảng cách.

### Cách đánh
- **Combo** (`WeaponAnim::step`): quét phải sang trái, lật lưỡi quét ngược lại, xoay một vòng 360° (trúng cả phía sau, sát thương như hai đòn kia). Nghỉ quá 0,7 s sau nhịp đánh, hoặc vừa tung Nova, thì combo về đòn đầu. Người chơi vẫn đi được khi đánh.
- **Astral Resonance:** một cú vung trúng ít nhất một địch = +1, dù trúng bao nhiêu con. Đầy thì có chuông báo, lõi sáng mạnh, sao vàng xoay quanh lõi. Cú vung kế tiếp xả hết: bắn đúng một sóng, và cú đó không cộng năng lượng.
- **Starfall Nova:** gây sát thương một lần, đúng khung nổ. Trong lúc hồi chiêu, giữ LMB không tụ lực và có dòng báo còn mấy giây; hồi chiêu vẫn chạy khi cầm vũ khí khác.
- Chết thì mất vũ khí như mọi đồ khác của người chơi; năng lượng và hồi chiêu về 0.

### Shop, HUD, save
- `data/economy.json`: Lv 40, 5500 Gold, 20 Celestial Shard, 2 Elemental Core, 1 Crystal Essence (giá chủ dự án chốt 2026-12-22); bán lại 1000 Gold. Tỉ lệ rơi của Celestial không đổi. Thẻ riêng `ShopMenu::DrawGlaiveCard` (Locked / Need Gold / Need materials / Available / Owned / Equipped).
- Ô hotbar: 5 chấm năng lượng, số giây hồi Nova.
- Save: khoá tuỳ chọn `glaive` {energy, nova}, vẫn v5.

### Hình, VFX, âm
- `tools/gen_weapon_svg.py` `glaive()`; động tác, vệt chém, vòng phép (`DrawNovaCircle`, viền ngoài đúng bằng vùng trúng) và pha lê quanh lưỡi (`DrawGlaiveCrystals`) ở `render/WeaponRenderer.cpp`; hạt ở `systems/WeaponVfx.cpp` (`Resonance`, `AstralWave`, `NovaGather`, `Nova`); đèn ở `render/WorldLights.cpp`.
- **Vụ nổ của Starfall Nova (làm lại 2026-12-22, lượt 8).** Không dùng cọc hay cụm pha lê trồi lên (chủ dự án không thích). Bốn nhịp trong `weaponvfx::Nova`: nổ (mây sao bốn lớp, ba cỡ hạt sáng, đất đá), chuỗi 13 sao nhỏ theo xoắn ốc (0,10–0,50 s), 15 sao chổi, bụi sao bốc lên tới ~3 s. Tia sáng, sóng năng lượng mép gồ ghề và chớp ở `WorldRenderer::DrawNovaBlast` (chớp tắt sau 0,10 s, hạt bắt đầu cách tâm để không che nhân vật).
- **Mặt đất vỡ.** `GameSession::LastNova()` ghi chỗ nổ, tuổi, seed (không lưu vào save). `NovaScar::Build` cắt vùng 0,66 bán kính thành mảng Voronoi, mép mẻ, vành ngoài không đều, 11 khe nứt; chỗ nước và dung nham không vỡ. `PoseNovaPlate` cho độ cao, dịch, xoay, nghiêng theo thời gian: hất tung 0,35–0,9 s, nằm lại thành miệng hố (giữa −22, vành +19), liền lại lúc 6,6–9 s. `DrawNovaScar` vẽ đáy hố và ánh sao, bóng, thành đất, rồi mặt trên bằng chính shader nền (`TerrainRenderer::DrawPieces`), nên luôn khớp biome, đường mòn, tuyết, mưa. Màu đất ở `weaponvfx::Soil`. Chỉnh độ cao, độ sâu, thời gian trong `PoseNovaPlate` và `kNovaScarLife`.
- Hiệu ứng nổ bắt đầu quanh người chơi, không ở giữa, để không che nhân vật và pet.
- Âm tổng hợp nguyên bản, không dùng file ngoài: `weapon/glaive_swing` (3 biến thể), `glaive_hit` (3), `glaive_resonance`, `glaive_wave`, `glaive_charged` (tụ), `glaive_nova` (nổ).

Thử nhanh: `Test Glaive.cmd [pet]` (Lv 50, giáp Celestial, thú quanh người chơi, N gọi thêm; không ghi save thật), hoặc phím 9 trong `Test Ride.cmd` để đánh khi đang cưỡi pet Mythical.

## Hiệu ứng ElemenStaff và Warhammer (2026-12-23, chỉ hình)
Không đổi sát thương, bán kính, trạng thái, nhịp đánh, lúc trúng đòn, âm.

**Vì sao ElemenStaff trông xấu đi:** đợt làm lại 30 pet đã đổi hình của hàm sét dùng chung (`vfx::ElectricStrike`) thành vuốt sét xanh của Cheetah. ElemenStaff Lightning gọi hàm đó nên mất tia sét từ trời và tia nhảy giữa địch. Poison và Earth không đổi code, chỉ trông yếu khi đứng cạnh hiệu ứng pet mới. Giờ ElemenStaff có hiệu ứng riêng, không gọi hàm của pet nữa.

| Nguyên tố | Đòn thường | Đòn tụ lực |
|---|---|---|
| Nature | dây leo quất, lá tung | dây leo cuộn quanh vùng, lá và hạt, nhựa xanh |
| Fire | cầu lửa, than đỏ | vụ nổ nhiều lớp, vết cháy + ngọn lửa nhỏ |
| Ice | hoa băng, mảnh băng | nổ băng, mảnh bay, vết sương giá |
| Water | nước nổ tung | xoáy nước lớn có bọt |
| Earth | đá văng, bụi | đất vỡ, đá tảng, bụi dày |
| Lightning | hai tia sét vàng từ trời, nổ vàng | sét lớn, tia lan trên đất, thêm sét quanh vùng, vết cháy |
| Poison | nọc nổ xanh axit, khói | nọc sôi, bọt, đầu lâu bốc lên, vết nọc + khói |

Từ lượt 3 cùng ngày, vết trên đất của gậy và búa chỉ còn một tông mềm, không còn mảng lỏng (`docs/VFX_OVERHAUL.md` §2c). Đạn bay là sao chổi của nguyên tố, mang theo lá, băng hoặc đá. Code `systems/ElemenStaffVfx.cpp`, `WorldRenderer::DrawElemenOrb / DrawElemenField`.

**Warhammer:** đầu búa giờ chạm đất đúng lúc trúng đòn (trước đó hình búa chậm hơn sát thương 0,07 s ở đòn thường, 0,11 s ở Earthshatter). Đòn thường: chớp vàng, lửa vàng toé dọc đất, đá vụn, bụi, vết cháy. Earthshatter: 15 luồng lực vàng toả ra, đá tảng và bụi, đất vỡ có chiều sâu quanh người, nhịp dư chấn thứ hai, ánh vàng tắt dần dưới khe. Tụ lực: sỏi nảy khỏi mặt đất. Code `weaponvfx::Slam`.

## Thanh hồi đòn dưới con trỏ (2026-12-26)

Theo yêu cầu chủ dự án (ảnh thanh kiếm pixel chỉ là tham khảo). Vừa dùng món đang cầm thì một lưỡi pha lê nhỏ hiện dưới con trỏ và đầy dần; đầy = dùng lại được: thanh loé sáng 0,22 s rồi biến mất. Sát mép dưới màn hình thì thanh nằm phía trên con trỏ.

- **Áp dụng:** 9 vũ khí Shop, kiếm, Serpent Fang, Execution Cleaver, rìu, cuốc, tay không (theo nhịp vung), Bow, Apple Crossbow, táo / Meat / Healing Salve. Hồi chiêu 12 s của Starfall Nova chỉ hiện ở hotbar.
- **Số liệu thật:** `GameSession::AttackReady()` (0 vừa đánh .. 1 đánh được) đọc chính bộ đếm hồi của game; `WeaponAnim::cooldownTotal` giữ tổng thời gian hồi của đòn vừa đánh (gồm Attack Speed, đòn tụ lực, nhịp nhanh của Lightning). Lớp phủ hồi ở ô hotbar giờ dùng cùng con số (trước tính sai sau đòn tụ lực).
- **Chỉ hiện khi đang chơi:** ẩn khi mở túi đồ, Shop, bản đồ, menu.
- **Hình:** `tools/gen_cursor_svg.py` → `assets/svg/ui/attack_bar.svg` (chuôi vàng + lưỡi rỗng) và `attack_bar_fill.svg` (lưỡi sáng), vẽ ở `ui::Cursor::DrawAttackBar`, cỡ theo Interface Scale.
- Chụp ảnh: `--weapon greatsword --ui-mouse 1150 420 --hold-use 300 302 --fixed-step --shot-frame 325`.
