# NPC & Quest System (2026-12-16)

Theo brief "ELYMON – FANTASY NPC DESIGN & QUEST SYSTEM" và ảnh "ELYMON NPC CONCEPT DESIGN" của chủ dự án. Chưa commit.

## 1. 12 NPC (2 mỗi biome)

| Biome | NPC | Loài / dạng | Loại quest |
|---|---|---|---|
| Verdant Forest | Forest Ranger | Cáo đỏ, áo choàng xanh, cung nhỏ, ống tên | Hunting, Boss |
| Verdant Forest | Herbalist | Myconid (mũ nấm), túi thảo dược, gậy phép | Gathering, Exploration |
| Frozen Tundra | Arctic Explorer | Sói Bắc Cực, áo lông, kính, balo | Exploration, Hunting |
| Frozen Tundra | Crystal Researcher | Cú tuyết, kính, tinh thể băng phát sáng | Gathering, Boss |
| Shadow Woods | Shadow Warden | Linh miêu đen mắt tím, áo choàng tối, giáp nhẹ | Hunting, Boss |
| Shadow Woods | Ancient Scholar | Quạ linh hồn, cánh ánh tím, sách cổ | Exploration, Gathering |
| Golden Dunes | Desert Merchant | **Người**, khăn trùm, balo hàng, phụ kiện vàng | Gathering, Hunting |
| Golden Dunes | Treasure Hunter | **Bọ hung**, giáp vàng đồng, kính, xẻng | Exploration, Boss |
| Azure Coast | Sea Explorer | Rái cá biển, đồ thuỷ thủ, ống nhòm | Exploration, Hunting |
| Azure Coast | Marine Researcher | Tide Sprite (thân nước, tinh thể sáng) | Gathering, Boss |
| Inferno Highlands | Flame Sentinel | Ember Drake: sừng, cánh nhỏ, giáp đá núi lửa | Hunting, Exploration |
| Inferno Highlands | Dragon Hunter | **Người**, giáp chống nhiệt, áo choàng đỏ sẫm | Gathering, Boss |

- Ảnh concept vẽ Desert Merchant và Treasure Hunter là chó/cáo; làm theo brief chữ (Người / bọ hung), lấy màu và trang phục từ ảnh.
- 10 NPC là động vật nhân hoá / thực thể fantasy, 2 là người (đúng giới hạn).
- Hai NPC cùng biome không bao giờ giao cùng loại quest (có test).

## 2. Hình

- `tools/gen_npc_svg.py` → `assets/svg/npcs/<id>/`: `back.svg` (áo choàng, cánh, đuôi, balo: đung đưa quanh pivot riêng), `body.svg`, `blink.svg` (mắt nhắm), `mouth.svg` (miệng mở). Canvas 160×200, `data-units="1.5"`, chân ở (80,194). Mỗi phần là một `<g data-layer>` (bóng chỉ nằm trong phần đó), viền mực `#2B1D1A`.
- Đăng ký và vẽ: `gfx/NpcArt.cpp` (bake 3 px / đơn vị, oversample 2×). NPC đứng thẳng, nhìn chính diện, không xoay (như pha lê, cây); lật ngang để quay về phía người chơi.
- Animation: thở, nghiêng nhẹ, lớp back đung đưa, chớp mắt; khi nói miệng mở/đóng và đung đưa mạnh hơn; người chơi tới gần thì nhún hai cái; có quest mới / chờ báo cáo thì thỉnh thoảng nhún; trả thưởng thì nhảy cổ vũ + lấp lánh.
- Portrait trong hội thoại = phần đầu-vai của chính các lớp đó vẽ to trong khung màu biome (không phải hình riêng).
- Trong thế giới: cỡ ×1,1 (`kNpcScale`, `render/NpcRenderer.cpp`), vẽ trước người chơi khi đứng phía trên, sau khi đứng phía dưới.

## 3. Biểu tượng

`DrawQuestMark` (`gfx/NpcArt.cpp`): "!" vàng = có quest mới, kim cương vàng = đang làm, "?" xanh = xong, chờ báo cáo, dấu tích xanh = đã hoàn thành (Journal). Không có gì khi quest bị khoá theo cấp hoặc đã hết chuỗi. Icon nằm trên đầu, nhấp nhô nhẹ, không che mặt; cùng icon trên minimap và World Map (chú thích "Quest NPC").

## 4. Tương tác

- Lại gần: bảng tên màu biome trên đầu; trong 175 (mép người chơi tới mép NPC): "E  Talk" dưới chân.
- **E** mở hội thoại (khi đứng cạnh NPC, phím E dùng cho NPC; chiêu E của pet không chạy khung đó). **G** cũng mở được. **J** mở Quest Journal.
- Hội thoại (`ui/QuestScreens.cpp`, `GameState::Dialogue`, thế giới dừng như World Map): portrait, tên, loài, lời thoại hiện dần theo tính cách. Có quest: [Quest Details] → mô tả + mục tiêu + phần thưởng → [Accept] / [Decline]. Đang làm: tiến độ + [Abandon Quest]. Xong: [Turn In] → lời cảm ơn → [Continue]. Bị khoá: "Next quest unlocks at Lv X". Đang Biome Shift: [Accept] bị khoá. Esc đóng; Enter = nút chính.
- Quest Journal (`GameState::Journal`): tab Active (n) / Completed / History; mỗi dòng có portrait, tên quest, NPC + biome, tiến độ (thanh), phần thưởng, icon trạng thái, [Abandon].
- Quest Tracker trên HUD dưới minimap (tối đa 4 quest) + dòng "Biome Shift on hold".

## 5. Quest

`core/Quests.cpp`: 37 quest, mỗi NPC một chuỗi 3 (Dragon Hunter 4), giao lần lượt, mở theo cấp người chơi. Không lặp lại (không farm vô hạn).

- Hunting: giết N thú loài X (`RewardKill` → `QuestBook::OnKill`).
- Gathering: mang N vật phẩm (đọc thẳng từ túi đồ; khi Turn In thì lấy đi). Mọi vật phẩm đều kiếm được (prop theo biome hoặc thú rơi).
- Exploration: tới landmark của vùng đang mang biome của NPC (tự đặt waypoint khi nhận; trong 520 là xong).
- Boss Challenge: Elite (gấu, hổ, báo đốm, gấu Bắc Cực...), Sub-Boss của biome, và Infernal Dragon (Main Boss) ở cuối chuỗi Dragon Hunter (`RewardBoss` → `OnKill`).
- Thưởng: Gold, EXP người chơi = % EXP cần cho cấp hiện tại (như "15% EXP" trong ảnh), EXP pet = % tương tự, vật phẩm hiếm cho quest khó (Guardian Emblem, Elemental Core, Celestial Shard, Crystal Essence, Healing Salve). `TurnIn` tăng bước **trước** khi trả thưởng: một quest không bao giờ trả hai lần.
- Số liệu là số thử.

## 6. Biome Shift

- `GameSession::UpdateRotation`: `if (quests_.HoldsShift()) return;` đặt ngay trước `shiftTimer_ -= dt`, cạnh điều kiện giữ khi đánh boss. Timer **dừng**, không reset; nhận thưởng xong thì chạy tiếp từ chỗ dừng.
- `HoldsShift` = còn ít nhất một quest đã nhận mà chưa nhận thưởng (kể cả đã xong nhưng chưa báo cáo).
- Abandon (Journal hoặc hội thoại): không thưởng, nhả khoá nếu không còn quest nào.
- Không nhận quest trong lúc đất đang chuyển (pha Shifting).
- Đồng hồ HUD đổi thành "Biome Shift held (quest)  mm:ss".

## 7. Đặt vị trí NPC

`GameSession::PlaceNpcs` (`core/NpcActions.cpp`), chạy khi: lượt chơi mới, **cuối mỗi lần shift** (sau Wildlife, Boss, Celestial), dev jump, và khi load save thiếu vị trí.

- NPC đi theo biome gốc: tìm vùng đang hiển thị biome đó. Hai NPC của biome đứng gần nhau (260–560), cách mọi NPC khác ≥ 220.
- NPC đang có quest giữ nguyên chỗ (không bị dời).
- Thứ tự kiểm tra: trong biên (lề 700) → sâu trong biome (trọng số vùng ≥ 0,97 ở tâm, ≥ 0,92 ở vòng 700 quanh) → đứng được (khô, không nước/dung nham, `MoveFree`, cách mép thế giới ≥ 600, trống 150 xung quanh, không đè gốc cây/đá/tán cây) → **xa Sub-Boss ≥ 2400** (hang hiện tại, nhà, thân đang sống) → xa bãi boss / hang biển ≥ 1900 → xa trại, bãi cỏ phía đông trại, landmark, công trình → xa tổ thú hung dữ / Elite (750) và pha lê Celestial (850).
- 900 lượt thử ngẫu nhiên (từ lượt 450 nới tổ thú/pha lê còn 55 %, **không bao giờ nới** Sub-Boss, bãi boss, điều kiện đứng được), rồi quét lưới vùng. Không có chỗ hợp lệ thì NPC tạm ẩn tới lần shift sau, không bao giờ đứng ở chỗ sai.
- Sub-Boss không chọn hang gần NPC (`BossSystem::SetLairAvoid`), công trình không đặt đè NPC, prop mọc sau shift không đè NPC (`Occupied`).
- NPC không phải Unit: quái không đánh được, không chết.

## 8. Save / Load

Khoá tuỳ chọn `quests` (save vẫn v5): mỗi NPC `id, placed, x, y, step, active, progress, target` + nhật ký. Load kiểm tra trước (NPC trùng = lỗi, id lạ bỏ qua, bước bị kẹp); sau khi load: NPC về đúng chỗ, tiến độ đúng, NPC chờ báo cáo vẫn "?", shift vẫn dừng nếu còn quest, không trả thưởng lại. NPC không quest mà chỗ cũ không còn hợp lệ thì được đặt chỗ mới. Save cũ không có khoá thì NPC được đặt như lượt mới.

## 9. Cờ dev

`--meet-npc <id>` (người chơi cạnh NPC), `--npc-dialogue 0|1` (mở hội thoại ở khung 90: lời chào / chi tiết quest), `--open-journal`, `--quest-demo` (Lv 20, nhận quest Ranger 4/8, Herbalist đủ đồ, Arctic Explorer).

## 10. Test

`TestNpcQuests` trong `tests/test_main.cpp`: 2 NPC mỗi biome không trùng loại quest; vị trí hợp lệ ở lượt mới, ba layout khác và sau một lần shift thật; dừng/tiếp tục timer; hai quest cùng lúc; đã xong chưa báo cáo vẫn dừng; không trả hai lần; Gathering lấy đồ; Abandon; không nhận khi đang shift; save/load giữ vị trí, tiến độ, trạng thái Ready, khoá và thời gian còn lại; save sau khi trả thưởng không trả lại.
