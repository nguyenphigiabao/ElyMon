# INVENTORY_DESIGN.md — Vật phẩm, túi đồ, hotbar, cung tên (Phase 4C-1)

Cập nhật: 2026-11-30. Code: `core/Inventory` (bảng vật phẩm + túi đồ 81 ô từ 2026-12-26, trước 33), `core/GameSession` (hotbar, ăn, cung tên, túi rơi, chế tạo),
`ui/InventoryScreen`, `ui/ItemIcon`, `ui/HUD` (hotbar 9 ô), `ui/CraftingMenu` (5 thẻ), `gfx/ItemArt` (icon mới + túi đồ trên đất),
`render/WorldRenderer.cpp` / `CombatRenderer.cpp` (cầm cung, cầm thịt, tên bay, túi đồ). Dữ liệu: `data/items.json` (tên, mô tả, stack),
`data/balance.json` → `items` (thịt, cung, tên, túi), `data/wildlife.json` → `drops`.

**Số liệu là số thử, chờ chủ dự án duyệt.**

## 1. Vật phẩm

| Vật phẩm | Nhóm | Stack | Có từ | Dùng |
|---|---|---|---|---|
| Wood, Stone | Resource | 999 | chặt cây/khúc gỗ, đào đá | chế tạo |
| Apple | Food | 999 (`appleMaxStack`) | 20% mỗi nhát chặt cây | ăn hồi 15 HP / bắn cho pet |
| Meat | Food | 50 | thú (thỏ, hươu, lợn, gấu...) | ăn hồi **30 HP** (chung cooldown với táo); mồi thuần hoá (4E); G cạnh pet: pet hồi **70 HP** (§9) |
| Hide, Fang, Feather, Silk, Chitin, Shell, Ember | Material | 99 | thú (bảng §5) | vật liệu chế tạo / bán ở Shop (4D) |
| Elemental Shard, Boss Core | Special | 99 | thú hiếm / boss (4G) | như trước |
| Sword, Axe, Pickaxe | Weapon / Tool | 1 | chế tạo (C) | như trước, tự lên tier theo level |
| Apple Crossbow | Tool | 1 | đồ khởi đầu | như trước |
| Bow | Weapon | 1 | chế tạo, **Lv 5, 40 Wood + 15 Stone** | §4 |
| Arrow | Weapon | 99 | chế tạo **10 Wood + 2 Stone → 10 Arrow** | đạn của Bow |

Code quyết định vật phẩm nào tồn tại (`ItemId`); `data/items.json` chỉ đổi tên, mô tả, stack. Icon mới vẽ cùng ngôn ngữ với icon tài
nguyên (mảng màu phẳng, mặt sáng, một viền mực), xem Graphics Preview trang 3 "Items & Icons".

## 2. Túi đồ (một vùng chứa 81 ô; trước 2026-12-26 là 33)

- Ô 0–8 = **hotbar** (phím 1–9, cũng là hotbar dưới màn hình), ô 9–80 = **ba lô** (9 × 8). Một dữ liệu duy nhất, không có hai bản sao. Gold là
  số dư riêng.
- Vật phẩm nhận vào: (1) dồn vào stack sẵn có, (2) ô "nhà" nếu trống — Sword phím 1, Axe 2, Pickaxe 3, Apple 5, Apple Crossbow 6, Bow 7 —,
  (3) ô trống: công cụ/vũ khí/đồ ăn ưu tiên hotbar (phím 8, 9, 4 trước để giữ chỗ cho ô nhà), vật liệu ưu tiên ba lô.
- **Q7 (đã duyệt)**: phím 1–3 của công cụ chưa chế tạo là ô khoá có gợi ý ("craft it with N Wood (C)"); chọn ô đó báo cách chế tạo.
  Ô trống = tay không. Ô táo luôn hiện số đếm (0 màu đỏ) như trước.
- **Q6 (đã duyệt)**: đầy túi → phần dư rơi thành **túi đồ trên đất** (gộp với túi gần đó trong 90 u), thông báo "Inventory full: dropped a bag"
  (không lặp liên tục). Đi qua túi khi có chỗ → nhặt lại (nhặt được bao nhiêu lấy bấy nhiêu). Túi tự mất sau **10 phút** (`bagLifetime`), mờ dần
  10 giây cuối. Chưa lưu vào save (4C-3).

## 3. Màn hình túi đồ (Tab)

- **Không dừng thế giới** (game sinh tồn): vẫn đi lại, dùng kỹ năng pet, phím 1–9; chuột trên bảng không vung công cụ / không ra lệnh pet.
- Kéo thả: chuyển / gộp stack cùng loại / đổi chỗ. **Shift + click**: hotbar ↔ ba lô. **Chuột phải**: chia đôi stack. **Sort**: gộp và xếp ba lô
  theo nhóm. Lọc **All / Gear / Food / Materials** làm mờ vật phẩm khác nhóm. Tooltip: tên, số lượng, nhóm, mô tả. Gold ở góc phải.
- Tab **Statistics** = bảng chỉ số player/pet cũ (Q13: Tab = Inventory, Statistics nằm trong Inventory). Tab hoặc Esc đóng.

## 4. Cung (Bow) — độc lập với Apple Crossbow

- Giữ chuột trái để kéo dây (0,6 s đầy lực, tiếng kẹt gỗ khi bắt đầu), thả để bắn một mũi tên (tiếng "tưng" dây).
- Sát thương **10 → 22** theo lực kéo + Attack Bonus theo cấp; tầm **700** (60% khi kéo nhẹ), tốc độ tên 1150 u/s; hồi 0,8 s; không lên tier.
- Tên trúng thú / bia tập (tính là đòn của player cho thưởng/assist), đẩy lùi nhẹ; gặp cây/đá/biên thế giới thì cắm lại một lúc rồi mờ.
- Hết tên: không kéo được, thông báo cách chế tạo. Ô cung hiện số tên còn lại và thanh lực kéo.
- Hình: cung vector (thân gỗ, dây sáng) trước nhân vật, tay sau kéo dây theo lực, mũi tên lắp khi kéo; tên bay có vệt; âm `bow/draw`, `bow/shoot`,
  `bow/hit` tổng hợp (chưa ai nghe).

## 5. Vật phẩm rơi từ thú (`data/wildlife.json` → `drops`)

| Loài | Rơi |
|---|---|
| Rabbit | Meat 1; Hide 30% |
| Deer / Reindeer | Meat 1–2 / 2; Hide 60% / 70% |
| Wild Fox, Wild Otter, Wild Cheetah | Hide 50–60% |
| Wild Boar | Meat 2; Hide 50% |
| Wolf / Snow Wolf | Hide 1; Fang 60% |
| Bear / Polar Bear | Meat 3, Hide 2, Fang 1 |
| Tiger / Lion | Hide 2, Fang 1, Meat 1–2 |
| Crocodile | Hide 2, Fang 2, Meat 2 |
| Hyena / Wildcat | Hide 60%; Fang 60% / 30% |
| Bat | Hide 30%, Fang 30% |
| Snow Owl | Feather 1–2 |
| Spider | Silk 1–2 |
| Wild Pangolin / Scorpion / Magma Beetle | Chitin 60% / 1 / 2 (+ Ember 2 cho Magma Beetle) |
| Crab / Sea Turtle | Shell 1 (+ Meat 50%) / Shell 1–2 |
| Wild Cobra | Fang 50% |
| Salamander / Cinder Toad | Ember 1 / 80% |

Vật phẩm rơi vào thẳng túi đồ (chữ nổi "+2 Meat"), đầy thì thành túi đồ trên đất.

## 6. Chết

Mất toàn bộ túi đồ (kể cả Bow, Arrow, vật liệu) và Gold như Q3; Apple Crossbow (đồ khởi đầu) được trả lại ở phím 6; hồi sinh cầm tay không.
Death Screen liệt kê mọi vật phẩm bị mất.

## 7. Công cụ dev

`--sample-items` (Lv 6, ba công cụ, Bow, 34 Arrow, táo, thịt, vật liệu, 240 Gold), `--open-inventory`, `--open-crafting`,
`--hold-use FROM TO` (giữ chuột trái trong khoảng frame, ngắm sang phải: chụp kéo cung / tên bay).

## 8. Trang bị: Player Equipments và Pet Equipments (2026-12-05, chờ chơi thử)

Màn hình Tab có bốn thẻ: **Items**, **Player Equipments**, **Pet Equipments**, **Statistics** (`InventoryScreen::Tab`). Hai thẻ trang bị vẽ hình người/pet ở giữa, các ô trang bị hai bên, ba lô bên phải để kéo đồ vào.
- Ô của player (`GearSlot`): Helmet, Armor, Boots, Accessory. Ô của pet (`PetGearSlot`): Armor, Collar, Accessory. Chủ dự án sẽ nghĩ thêm giáp cho player và pet sau; hiện chỉ Boots và Accessory của pet có đồ.
- Mặc: kéo vật phẩm từ ba lô thả vào đúng ô, hoặc chuột phải vào vật phẩm. Thả vào ô sai loại thì không mặc. Tháo: click vào ô đang có đồ. Chỉ vật phẩm hợp thẻ (đồ player / đồ pet) mới kéo được. Âm `ui/equip`. Dưới các ô ghi tác dụng đang có.
- Trang bị player nằm trong `Inventory::gear` và **mất khi chết** như túi đồ (Death Screen thêm dòng "Worn gear"). Trang bị pet nằm ở `GameSession::petGear_` và **được giữ** như pet. Save vẫn v5, thêm khoá tuỳ chọn `gear`, `petGear`.

Vật phẩm mới (nhóm Equipment / Weapon, số thử):
| Vật phẩm | Giá cửa hàng | Tác dụng |
|---|---|---|
| DuckFeed Boots (Boots) | 150 Gold | Player đi trên mặt nước với tốc độ như trên đất. Dung nham và biên thế giới vẫn chặn. |
| Pet Float (pet, Accessory) | 200 Gold | Pet bơi trên mặt nước, theo player ra biển. |
| Serpent Fang (kiếm) | 1000 Gold + 50 Fang | Thay kiếm khi cầm, sát thương 110. Trúng mục tiêu gây Decay: giảm 70 % hồi máu trong 5 s (khắc chế boss Azure Coast). |
| Execution Cleaver (vũ khí, 2026-12-05) | 1200 Gold + 40 Chitin | Thay kiếm khi cầm: sát thương 180 (kiếm Diamond 100, Serpent Fang 110), chém chậm 1,1 lần/s (kiếm 2), tầm và vùng chém +10. Nội tại **Armor Crush**: mỗi đòn giảm 10 % giáp mục tiêu, tối đa 6 stack (60 %), mất sau 6 s; đánh vào khiên mạnh hơn 10 %/stack. Âm cộng stack cao dần, âm vỡ vụn khi phá khiên hoặc đủ 6 stack. Khắc chế Thorn Colossus. Boss Test Colossus cầm sẵn. |

Cửa hàng có 23 mặt hàng. Mặt hàng cần vật phẩm kèm (Fang, Chitin) ghi giá phụ và từ chối khi thiếu. Icon: `assets/svg/items/` (`tools/gen_gear_svg.py`). Cờ dev: `--inventory-tab 0..3` (mở đúng thẻ với `--open-inventory`), `--water-gear` (mặc Boots + Float, thêm Serpent Fang).

## 9. Cho pet ăn thịt + Healing Salve 150 HP (2026-12-09)

- **G cạnh pet** (mép người chơi tới mép pet ≤ `petMeatRange` 150): trừ 1 Meat trong túi đồ (không cần cầm), pet hồi `petMeatHeal` **70 HP**.
  Không cooldown; mỗi lần bấm một miếng. Không cho ăn và không mất thịt khi pet đầy máu, đang gục, hết thịt hay ở xa (có thông báo).
- G ưu tiên: mở rương > dâng vật phẩm ở bàn thờ boss > cho pet ăn.
- Biển gợi ý "G   Feed Meat to <pet>   (+70 HP)" chỉ hiện khi pet bị thương, ở gần và người chơi có thịt. Từ 2026-12-18 biển chỉ hiện 5 s, rồi ẩn tới khi điều kiện mất rồi có lại (không che thanh máu boss).
- **Healing Salve** hồi `salveHeal` **150 HP** (cũ 60).
- Số liệu `data/balance.json` → `items`. Code `GameSession::PetWithinMeatReach`, `GameSession::FeedPetMeat`. Cờ dev `--feed-meat-at N`.

## 10. Hotbar trừ đúng ô + Saddle (2026-12-19)

- `Inventory::Remove(id, n, fromSlot)`: ô đang cầm bị trừ trước, rồi mới tới ba lô (trước đây ba lô trước, nên ăn thịt / cho pet ăn từ hotbar trông như vô hạn).
- **Saddle** (1500 Gold, nhóm `petgear`): ô trang bị pet thứ tư `PetGearSlot::Saddle` (cuối enum, save cũ đọc được). Chỉ pet Mythical đeo được. Left Ctrl bấm riêng gần pet: lên / xuống yên. Khi cưỡi người chơi đi bằng tốc độ và cách qua nước của pet, không nghẹt thở; Shift phi ×1,5 bằng stamina riêng (100, hao 4/s, nghỉ 0,4 s rồi hồi 55/s); máu mất của người này cũng trừ vào người kia. Pet gục, đổi pet, tháo yên hay người chơi chết: tự xuống. Code `core/MountActions.cpp`, vẽ `WorldRenderer::DrawSaddle`.

## 11. Vứt đồ xuống đất (2026-12-19)

Trong túi đồ (Tab), kéo một ô ra ngoài bảng và thả: cả chồng rơi thành túi đồ trước mặt người chơi (cách thân 80, ngoài tầm nhặt; chờ 2 s mới nhặt được). Nhặt lại bằng cách đi đè lên như mọi túi đồ; túi mất sau `bagLifetime` (600 s). Thả trong bảng hoặc trên hàng tab thì không vứt. Code: `GameSession::InventoryDrop`, `InventoryScreen::OutsidePanel`.

## 12. Túi 81 ô có cuộn (2026-12-26)

- `Inventory::kSlots` 33 → **81**: hotbar 9 ô như cũ, ba lô 24 → 72 ô (9 cột × 8 hàng). Xếp chồng, số tối đa mỗi chồng, Sort, chia đôi, vứt đồ, luật mất đồ khi chết không đổi.
- Tab Items hiện 4 hàng, lăn chuột để cuộn, kể cả khi đang kéo đồ. Hàng khuất không vẽ và không nhận chuột (`InventoryScreen::SlotView`). Hotbar luôn hiện, không cuộn. Mở lại túi thì về đầu.
- Tab Player / Pet Equipments: túi nhỏ bên phải hiện hotbar + 5 hàng, cuộn như trên. Storage Chest: khung rộng 900 → 1040, túi bên trái 9 cột, 5 hàng, có cuộn; rương vẫn 16 ô (lượt 14 cùng ngày: xem §13).
- Cuộn dùng chung `ui::Scroll`, `ui::UpdateScroll`, `ui::DrawScrollbar` (`ui/UI.h`), Shop cũng dùng. Thanh cuộn chỉ để xem, chưa kéo được bằng chuột.
- Save vẫn v5 vì mỗi món được ghi kèm số ô: save cũ mở ra giữ đúng chỗ, 48 ô mới trống. Bản game cũ (v0.4.0-alpha) không mở được save có đồ ở ô 33 trở lên.

## 13. Storage Chest 48 ô (2026-12-26)

- 16 → **48 ô** (`kMaxChestSlots`, `storageSlots` trong `data/buildings.json`). Rương đã đặt cũng có 48 ô; save cũ giữ đúng từng ô vì mỗi món ghi kèm số ô.
- Bảng rộng 1155 đơn vị: túi 9 cột, rương 6 cột, mỗi bên hiện 5 hàng và cuộn riêng theo chỗ con trỏ. Hàng khuất không nhận chuột.
- Bản game cũ không mở được save có đồ ở ô 16 trở lên của rương.
