# WEAPONS_DESIGN.md — Weapon Expansion + Minimap tròn (2026-12-15)

Theo brief "WEAPON EXPANSION & MINIMAP OVERHAUL" và ảnh mẫu của chủ dự án. Chờ chủ dự án xem, nghe và chơi thử, chưa commit. Mọi số liệu là số thử.

## 1. Cách đánh (chung cho 7 vũ khí)
- Cầm vũ khí ở hotbar như mọi vật phẩm (`HeldItem::Weapon`).
- **Nhấp LMB** = đòn thường (khi vũ khí đã hồi).
- **Giữ LMB** = tụ lực (sau 0,22 s, vòng tụ lực quanh chân người chơi và thanh trên ô hotbar). **Thả khi đầy** = đòn tụ lực. Nếu thả lúc đầy mà vũ khí chưa hồi xong, đòn tụ lực tự ra ngay khi hồi xong.
- Attack của người chơi (theo cấp) cộng vào mỗi đòn **theo nhịp đánh**: vũ khí chậm được nhiều hơn mỗi đòn, vũ khí nhanh ít hơn, nên cộng cùng một lượng sát thương mỗi giây.
- Choáng (STAGGERED) chỉ áp dụng cho thú hoang; cùng một con không bị choáng lại trong 3 s sau khi hết choáng. Boss và Celestial không bao giờ bị choáng bởi vũ khí.
- Quả cầu phép (Arcane Staff) và đạn pha lê (Crystal Launcher) nổ ở **vị trí con trỏ** (hoặc khi trúng kẻ địch đầu tiên, hoặc khi hết tầm).

## 2. Bảy vũ khí (`core/Weapons.cpp`, Shop → Player Equipments → Weapons, 900 Gold mỗi món, không cần nguyên liệu)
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
