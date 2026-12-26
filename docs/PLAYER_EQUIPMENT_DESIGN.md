# PLAYER_EQUIPMENT_DESIGN.md — Giáp người chơi, Shop overlay, Minimap (2026-12-14)

Theo brief "ELYMON – PLAYER EQUIPMENT SYSTEM, CHARACTER VISUAL OVERHAUL & UI IMPROVEMENTS". Chờ chủ dự án xem và chơi thử, chưa commit. Mọi số giáp là số của brief.

## 1. Ô trang bị
- Bốn ô giáp: Helmet, Chestplate, Pants, Boots (`GearSlot`; `Armor` cũ đổi tên `Chestplate`, `Pants` thêm vào cuối enum nên save cũ vẫn đọc đúng). Accessory giữ nguyên.
- Mua xong đồ vào túi, không tự mặc. Mặc/tháo ở Inventory (Tab) → Player Equipments như trước. Có thể mặc lẫn các bộ.
- DuckFeed Boots vẫn ở ô Boots (không đổi cơ chế): mang DuckFeed thì không mang được giày giáp, và ngược lại.
- Như luật cũ: chết thì mất đồ người chơi (cả giáp), đồ pet giữ lại.

## 2. Năm bộ giáp (`core/Armor.cpp`, `data/economy.json`)
| Bộ | Lv | Giá (Boots / Pants / Chest / Helmet) | Armor / Max HP (Boots, Pants, Chest, Helmet) | Thưởng đủ bộ |
|---|---|---|---|---|
| Leather | 1 | 15 / 20 / 30 / 15 Feather | 2/10, 2/15, 3/25, 3/10 | — |
| Knight | 17 | 150 / 180 / 250 / 150 Gold | 4/20, 4/25, 6/40, 5/25 | — |
| Royal Guardian | 25 | 300 / 400 / 600 / 300 Gold (cả bộ 1600); Chest + 1 Guardian Emblem | 6/30, 6/35, 8/55, 7/30 | — |
| Elemental | 32 | 600 / 700 / 1100 / 600 Gold (cả bộ 3000) + Elemental Shard 2 / 3 / 5 / 2 | 7/35, 7/40, 10/65, 8/35 | −8 % sát thương nguyên tố |
| Celestial | 40 | 3200 / 3600 / 5000 / 3200 Gold (cả bộ 15 000) + Celestial Shard 6 / 8 / 12 / 6 + Elemental Core 1 / 1 / 2 / 1; Chest + 1 Crystal Essence | 9/45, 9/50, 12/80, 10/45 | dưới 30 % HP: khiên 25 % Max HP trong 8 s, hồi 60 s, không chồng |

- Giá Guardian / Elemental / Celestial nâng ngày 2026-12-26 theo yêu cầu chủ dự án (trước: cả bộ 780 / 930 / 2100 Gold); nguyên liệu, cấp, chỉ số không đổi; bán lại vẫn 1/3 giá Gold.
- **Guardian Emblem** (vật phẩm mới): Sub-Boss luôn rơi 1; thú Elite (9 loài có cờ `elite`, ví dụ Bear, Tiger, Lion, Polar Bear) rơi 8 % (số thử). Không dùng Sub Boss Core.
- Không có Iron Ore/Ingot, không có 6 bộ Elemental.

## 3. Công thức
- `GameSession::SyncGear` mỗi khung tính lại từ đồ đang mặc (`GearStatsOf`): Armor cộng vào Defense, HP cộng vào Max HP. Tính lại hoàn toàn nên không cộng trùng. Mặc giáp không hồi máu; tháo giáp thì HP bị kẹp theo Max HP mới.
- Sát thương nhận = thô × max(0,4; 100 / (100 + Defense)): Defense giảm dần hiệu quả và không bao giờ cắt quá 60 %, người chơi không thể bất tử.
- "Sát thương nguyên tố" = đòn của boss và Celestial (`BossSystem::HitPlayer`) cùng các nhịp độc/bỏng của boss; bộ Elemental giảm 8 % các đòn đó.
- Save: đồ mặc lưu theo khoá vật phẩm và ô như cũ (vẫn v5); khi load, `SyncGear` chạy trước khi khôi phục HP nên HP vượt mức gốc vẫn giữ.

## 4. Hình nhân vật (`gfx/ArmorArt.cpp`, `render/WorldRenderer.cpp`)
- Thân người chơi tách thành ba lô + đầu (`player/head`). Mỗi bộ có các lớp riêng vẽ quanh thân và chạy theo animation sẵn có: tassets (quần, đung đưa khi đi), hai giày (bước theo nhịp đi), áo choàng (chỉ Royal Guardian), giáp ngực + vai, mũ, găng thay cho bàn tay. Mỗi lớp chỉ hiện khi mặc món đó.
- Leather: mũ phi công có kính, lông vũ xanh, đai da. Knight: mũ kín có khe nhìn, chùm lông xanh navy, vai thép tán đinh. Royal Guardian: giáp trắng viền vàng, vương miện năm mũi, vai lớn, áo choàng đỏ có huy hiệu mặt trời. Elemental: kim loại xanh bạc, vạch năng lượng, lõi sáng sau lưng, pha lê tím. Celestial: quầng pha lê, cánh pha lê, ngôi sao vàng, mắt sáng, mảnh pha lê bay quanh và hào quang theo số món đang mặc.
- Gallery trang 12 (`--gallery-page 11`): 6 cột (không giáp + 5 bộ) × 3 tư thế (đứng, đi, chém kiếm).

## 5. Shop
- Shop là overlay không dừng game (như Inventory), một khung **1000 × 660** đơn vị nhân Interface Scale (2026-12-26; trước đó chiếm ~94 % màn hình và không theo Interface Scale; `ShopMenu::PanelRect`); danh sách Buy / Sell cuộn bằng lăn chuột (có thanh cuộn, hàng khuất không bấm được): mở bằng nút **Shop** trên HUD (cạnh trái minimap, có hover/nhấn), đóng bằng **Close**, Esc hoặc bấm lại nút. Mọi cú nhấp khi Shop mở không lọt xuống gameplay. Esc lần đầu đóng Shop, lần sau mới mở Pause. Pause Menu không còn mục Shop.
- Tab mới **Player Equipments** với ba nhóm: **Armor** (5 nút bộ, chấm đỏ = chưa đủ cấp; 4 thẻ món: icon, tên, Armor/HP, cấp yêu cầu, Gold và từng nguyên liệu có/cần, trạng thái Available / Need Gold / Need materials / Locked / Owned / Equipped, nút Buy), **Weapons** (Serpent Fang, Execution Cleaver), **Pet Equipment** (DuckFeed Boots, Pet Float — theo brief, dù giày là đồ người chơi). Đây là chính các offer cũ được gắn nhóm, không nhân bản; tab Buy không liệt kê lại chúng.
- Mua trừ một lần, đồ đã sở hữu (trong túi hoặc đang mặc) không bán lại, không đủ cấp thì bị từ chối (`TradeResult::LevelTooLow / AlreadyOwned`), có dòng báo lý do.

## 6. Minimap
(2026-12-15: minimap giờ hình tròn có nút + / − và icon đầu lâu, waypoint được lưu; xem `docs/WEAPONS_DESIGN.md` §5.)
- Khung mới (viền vàng, bóng trong, huy hiệu N đỏ, chỉ số zoom), mũi tên người chơi có quầng sáng.
- Boss: Main Boss = ngọc lớn có vương miện và nhịp sáng (đỏ ở tâm khi boss đang xuất hiện, nếu không thì là đền của nó); Sub-Boss = ngọc nhỏ viền đỏ, chỉ khi đang lang thang. Chỉ biome đã khám phá, lấy cùng nguồn với World Map nên tự đổi khi boss chết hoặc biome xoay.
- Lăn chuột trên minimap: zoom ×0,5 → ×4, mượt, giữ điểm dưới con trỏ đứng yên; rời chuột thì khung nhìn trôi về người chơi.
- Nhấp trái: đặt waypoint (toạ độ thế giới, kẹp trong bản đồ; nhấp mới thay cái cũ); nhấp phải: xoá. Trên minimap: ghim + đường chấm; ra ngoài khung thì mũi tên ở mép. Trên màn hình: ghim nhấp nháy nếu thấy, không thì mũi tên quanh người chơi kèm khoảng cách (50 đơn vị = 1 m). Tới gần 180 đơn vị: "Waypoint reached". World Map cũng vẽ waypoint.
- Mọi phép đổi toạ độ dùng `Minimap::ScreenToWorld/WorldToScreen` chung với hàm vẽ, theo `world.Bounds()` (không ghi cứng cỡ bản đồ).

## 7. Cờ dev
`--armor leather|knight|guardian|elemental|celestial`, `--shop-sample` (Lv 30, 2400 Gold, nguyên liệu, mặc mũ + áo Knight), `--open-shop armor|weapons|petgear [bộ 0-4]`, `--minimap-zoom Z`, `--waypoint X,Y`, Gallery `--gallery-page 11`.

Celestial Test (2026-12-15): K đổi vòng bộ giáp (không giáp, Leather … Celestial), hồi đầy máu, mặc lại sau khi hồi sinh; `Test Celestials.cmd <hệ> <bậc> <cấp> <pet> <bộ>` chọn bộ từ đầu.

## 8. Chưa làm / giới hạn
- Minimap không hiện pha lê Celestial (chỉ boss, trại, Training Ground, pet, waypoint).
- Waypoint không lưu vào save.
- Ảnh chỉ chụp tĩnh; chưa xem animation đi/chém của giáp khi chạy thật ngoài Gallery. Âm click/discover dùng lại âm có sẵn.

**Shop gọn (2026-12-26).** Ở 100 % trên 1920 × 1080 khung là 1000 × 660 thay vì ~1523 × 1015. Chữ nhỏ nhất 17 đơn vị; thẻ, icon, nút và khoảng cách thu nhỏ theo mức khác nhau chứ không đều. Mọi thứ, kể cả vùng bấm, dùng cùng một tỉ lệ `ctx.scale` (đã gồm Interface Scale, không nhân hai lần); chỉ khi cửa sổ quá nhỏ mới bị giới hạn để không tràn màn hình. HUD nằm dưới Shop không còn sáng lên hay nhận cú bấm (`Game::OverShop`). Mở Build hoặc Storage Chest thì Shop tự đóng.
