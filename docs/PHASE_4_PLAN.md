# PHASE_4_PLAN.md — World Expansion, Survival, Building & Pet Taming

Ngày lập: 2026-11-29. Trạng thái: **kế hoạch đã được chủ dự án duyệt "theo đề xuất" (2026-11-29)**;
quyết định ghi ở §10. **4A-1 đã được chủ dự án duyệt** (báo cáo §12). **4A-2 đã triển khai, chờ duyệt** (báo cáo §13). **Quyết định bổ sung Q3/Q8/Biome Rotation: §14; phân tích §15 (R1–R8 đã duyệt theo đề xuất); nền tảng rotation đã được duyệt: §16.** 4A-2 trở đi chưa bắt đầu.

Nguồn yêu cầu: bản "PHASE 4 — WORLD EXPANSION, SURVIVAL, BUILDING & PET TAMING" của chủ dự án (chat
2026-11-29, §1–38). Trong tài liệu này gọi tắt là **"yêu cầu P4"**; số mục `P4 §n` trỏ tới bản đó.
Roadmap cũ: `GAME_DESIGN.md` §30 + Design Update 1 §9.

Mọi con số trong tài liệu này là **đề xuất**, chưa phải giá trị chính thức. Mục nào ghi "cần duyệt"
thì không triển khai trước khi chủ dự án trả lời.

---

## 0. Tóm tắt cho chủ dự án

- Nền tảng hiện có đủ tốt để mở rộng mà không viết lại: world sinh theo seed, spatial grid, culling,
  SVG rig + bake lúc khởi động, VFX v2, mixer âm thanh, `Unit` đã có chỗ cho quái/boss, `Pet` đã giữ
  level/EXP/rank/cooldown riêng, shader đã dùng được (OpenGL 3.3, `ui/SkillSlot`).
- Những phần **chưa có** và phải xây: biome thật (hiện cả bản đồ 6000×6000 là một màu nền + decal),
  nước/sông/bờ, item system dữ liệu hoá (hiện `Inventory` là 6 biến số nguyên cố định, hotbar 6 ô cố
  định), quái thật + AI, player gây damage lên mục tiêu, Kill/Assist EXP, Player death, save game,
  building, shop, taming, Pet Collection nhiều instance.
- Yêu cầu P4 **gộp và thay** các Phase cũ 4 (Combat & Bosses), 6 (Pet Collection/Switch), 7 (World
  Expansion) và một phần 8 (Save/Load), đồng thời **mở** hai thứ mà bản yêu cầu gốc §4 từng loại trừ
  (Base Building, bán vật phẩm). Danh sách khác biệt ở §2 — cần chủ dự án xác nhận.
- Đề xuất Phase 4A bắt đầu bằng **4A-1: hạ tầng world v2 + Verdant Forest mẫu**, dừng duyệt, rồi
  mới làm 5 biome còn lại (§9).
- Trang wiki tham chiếu `tamingio.fandom.com/wiki/Biomes` **không truy cập được** (HTTP 402 khi
  fetch). Thiết kế biome dưới đây dựa hoàn toàn vào yêu cầu P4 và tài liệu dự án.

---

## 1. Hiện trạng đã kiểm chứng (2026-11-29)

| Hạng mục | Kết quả |
|---|---|
| Git | Nhánh `phase-3.5h-d-complete-skill-vfx-sfx`, HEAD `6f462b9` (D6+D7), working tree sạch trước khi tạo file này. `master` = `ca6c3f6`. Không remote |
| Build | `cmake --build --preset release` và `debug`: `ninja: no work to do` (incremental, không clean rebuild) |
| Test | `ctest --preset release` và `debug`: 1 target `elymon_tests`, đạt (719 checks theo D7) |
| Ảnh | `outputs/p4_audit/forest_now.png` (quickstart Red Fox, frame 240), đã xem: 143 FPS |
| Tài liệu | File riêng cho bản yêu cầu và `ROADMAP.md` không tồn tại; nội dung nằm trong `GAME_DESIGN.md` (§1–32 + Design Update 1) |

### 1.1 Audit hệ thống liên quan Phase 4

| Hệ thống | Hiện có (file) | Tái sử dụng được | Thiếu cho Phase 4 |
|---|---|---|---|
| World gen | `world/World.cpp`: seed `mt19937`, đặt prop ngẫu nhiên đều trên 6000×6000, kiểm tra chồng lấn bằng `solidGrid_`, vùng spawn trống + 5 khúc gỗ, Training Ground | Deterministic, chống chồng lấn, 3 spatial grid, `QueryVisible`/`QueryColliders` | Trường biome, nước, sông, bờ, độ dày rừng theo vùng; luật đặt prop theo biome; `BiomeAt()` luôn trả Green Forest |
| Biome | `world/Biome.h`: enum 7 biome theo thiết kế cũ (Green Forest, Stone Highlands, Azure Coast, Frozen Peaks, Thunder Plains, Toxic Swamp, Volcanic Lands) | Chỗ cắm sẵn | Phải thay bằng 6 biome của yêu cầu P4 |
| Render nền | `WorldRenderer::Render`: một `DrawRectangleRec` màu `#4B7C35` + GroundPatch/LeafDecal/cỏ/hoa/sỏi | Lớp vẽ, canopy fade, culling | Không có địa hình, nước, chuyển tiếp. Ảnh audit: nền phẳng một màu, rừng rải đều, thiếu điểm nhấn → cần nâng cấp trước khi coi Forest là mẫu |
| Prop | `PropKind` cố định 9 loại (Tree, Rock, Log, Bush, decal...), 2–3 biến thể vẽ procedural (`gfx/ProceduralArt`) | Painter + bake, ánh sáng trên-trái, gió | Bảng prop theo biome dữ liệu hoá; prop mới (thông, cây cọ, xương rồng, nấm lớn, san hô, đá núi lửa...) |
| Tài nguyên | `ResourceSystem`: node gắn prop (tree/log/rock), durability, respawn, `goldOnDeplete` 4/2/6 | Cơ chế node + respawn + shake | Loại tài nguyên mới; hiện `ResourceType` chỉ có Wood/Stone |
| Item / inventory | `GameTypes.h`: `struct Inventory { wood, stone, gold, elementalShards, bossCores, apples }`; `HeldItem` 6 giá trị cố định | Logic Apple, Feeder, tool tier tự động | Item ID, định nghĩa dữ liệu, ô chứa, stack, kéo thả, hotbar tham chiếu inventory |
| Trang bị | `EquipmentSystem`: Sword/Axe/Pickaxe sở hữu bool + tier theo level; crafting phím C | Giữ nguyên quy tắc tier | Bow, công cụ là item trong inventory |
| Player | `Player::TakeDamage` giữ HP ≥ 1 ("Death and Respawn arrive in Phase 8"); `PerformImpact` chỉ đánh resource node | Swing/impact, status | **Player chưa gây damage lên mục tiêu**; chưa có death |
| Mục tiêu | `UnitSystem`: `Unit` (TrainingDummy/MovingTarget/SparringDummy), `isBoss`, status, knockback, damage formula | Toàn bộ combat của pet đã nhắm `Unit` → quái mới vào cùng danh sách là dùng được mọi skill | Loài, AI, spawn/territory, reward, culling AI theo khoảng cách |
| Pet | `entities/Pet`: một pet active (`GameSession::pet_`), level/EXP/rank/cooldown/respawn riêng trong object | Toàn bộ progression đã duyệt | Nhiều instance, lưu pet không active, swap |
| EXP | Feeding EXP có. **Kill/Assist EXP chưa có** (Design Update §9 xếp vào Phase 4 cũ) | — | Theo dõi đóng góp sát thương/khống chế/hỗ trợ |
| Save | Chỉ `saves/settings.json` (`GameSettings`). Không có save tiến trình | Đọc/ghi JSON, chống ghi đè từ lượt `--shot` | Save game có version, migration, ghi atomic + backup |
| UI | State stack `MainMenu/StarterSelect/Playing/Paused/Settings/Crafting`; HUD hotbar 6 ô; phím đã khai báo nhưng chưa dùng: `P` Pet Collection, `M` World Map | `ui/UI` toolkit, `SkillSlot`, theme | Inventory, Chest, Shop, Build, Pet Collection, Map, Boss bar |
| Audio | Mixer 16 one-shot + 8 loop, attenuation, SFX synth recipes, file override | Ambient loop theo biome dùng chung loop | Recipe mới cho môi trường/mob/UI |
| Hiệu năng | D7: 140–144 FPS capped, 0,9–1,2 ms/frame uncapped, ~4 000 prop | Công cụ `--bench-*` | Đo lại với bản đồ lớn |

### 1.2 Phím hiện tại và xung đột với yêu cầu P4

| Phím | Hiện tại | Yêu cầu P4 | Xung đột / đề xuất |
|---|---|---|---|
| Tab | **Giữ** để xem Statistics | Inventory | Xung đột. Đề xuất: Tab bật/tắt Inventory; Statistics thành một trang trong cửa sổ Inventory (Character) — **cần duyệt** |
| ` (KEY_GRAVE) | Trống | Pet Collection | Không xung đột. Đề xuất giữ `P` làm phím phụ (đang khai báo sẵn cho Pet Collection) |
| B | Trống | Building Menu | Không xung đột |
| M | Khai báo WorldMap, chưa dùng (VFX Lab dùng M = mute, chỉ trong lab) | World Map | Không xung đột trong gameplay |
| 1–9 | 1–6 chọn Sword/Axe/Pickaxe/Hands/Apple/Feeder | Hotbar 9 ô | Mở rộng; bố cục mặc định giữ đúng vị trí 1–6 cũ (§6.3) |
| C | Crafting | — | Giữ |
| E | Pet skill E | — | **Không dùng E để tương tác** (chest/shop) |
| Tương tác | Chưa có | Chest, Shop, Taming | Đề xuất phím **G** (trống) cho mở chest/shop/xem thông tin thú; cho ăn thuần hoá dùng chuột trái khi cầm thức ăn (giống Apple/Feeder) — **cần duyệt** |
| Esc | Pause / MenuBack | Đóng menu | Esc đóng menu trên cùng trước, chỉ mở Pause khi không có menu nào |
| Space | Recall pet, MenuConfirm | — | Giữ |

---

## 2. Đối chiếu roadmap cũ với yêu cầu P4 (cần chủ dự án xác nhận)

| # | Roadmap/thiết kế cũ | Yêu cầu P4 | Đề xuất cách hiểu |
|---|---|---|---|
| D1 | Phase 4 cũ = Combat & Bosses (quái, reward, 5 boss, Kill/Assist EXP, KnockedOut trong combat) | Phase 4 mới = world + wildlife + item + building + economy + taming + collection + boss + save | Yêu cầu P4 thay roadmap cũ từ Phase 4 tới phần Save của Phase 8. Phase 5 (Mythical) giữ nguyên, chưa mở |
| D2 | Bản yêu cầu gốc §4 **loại trừ** Base Building và Trading System | Building System, Spike, Windmill, Chest; Shop có Sell | Yêu cầu P4 mở hai tính năng này. Quest/NPC/Hunger/multiplayer vẫn loại trừ. Shop không phải NPC (menu) — xem D8 |
| D3 | §5: 7 vùng (Green Forest, Stone Highlands, Azure Coast, Frozen Peaks, Thunder Plains, Toxic Swamp, Volcanic Lands), bản đồ 6000×6000 | 6 biome: Verdant Forest, Frozen Tundra, Shadow Woods, Golden Dunes, Azure Coast, Inferno Highlands | Dùng 6 biome mới; enum `Biome` đổi tên. Bản đồ lớn hơn (§4.1) |
| D4 | §22: 6 quái (Green Slime → Elemental Drake), §23: 5 boss (King Slime → Elemental Overlord, boss cuối, Victory Screen) | Động vật hoang dã theo biome, 1 boss/biome | Bỏ danh sách cũ. **Hỏi:** có cần một boss cuối / Victory Screen trong Phase 4 không? Đề xuất: không, để sau |
| D5 | §19/Phase 6: Pet Shop bán 18 pet mới (3500/5000/7000 Gold), Elemental Nexus mở nguyên tố | Thuần hoá là chính, chỉ 6 loài đã có; Shop chỉ bổ trợ | 18 pet cũ và Elemental Nexus **hoãn** (không thuộc Phase 4). Shop Phase 4 không bán pet nguyên tố (đề xuất §7.5) |
| D6 | §21: đổi pet có **Pet Switch Cooldown 15 s**; pet KnockedOut không được chọn | Swap bằng backtick, chống khai thác, "không thêm giới hạn quá phức tạp" | Giữ đúng quy tắc §21 cũ (đơn giản, đã có trong thiết kế) — chi tiết §7.7 |
| D7 | §24 Death: Player về Level 1, mất Sword/Axe/Pickaxe, Wood, Stone, Apple; giữ Gold và pet | Yêu cầu P4 không nói về Player death, nhưng có mob aggressive và boss | **Bắt buộc phải quyết** trước 4B: Player chết thế nào khi có inventory/building/chest? Xem câu hỏi Q3 (§10) |
| D8 | §19: Pet Shop nằm trong Pause Menu | Shop có UI riêng | Đề xuất: Shop mở từ Pause Menu và từ công trình "Trading Post" nếu chủ dự án muốn sau này. Phase 4 chỉ cần mở từ Pause Menu/phím — **cần duyệt** |
| D9 | §8: Tab = Statistics, P = Pet Collection | Tab = Inventory, ` = Pet Collection | Xem §1.2 |
| D10 | "Awakened" = giai đoạn tiến hóa Lv 20 (Phase 5) | "Elemental Awakening" = thú hoang thành pet nguyên tố khi thuần hoá | Trùng chữ. Đề xuất tên UI cho sự kiện thuần hoá: **"Elemental Bond"** (hiệu ứng vẫn là thức tỉnh nguyên tố), để chữ "Awakened" chỉ dùng cho tiến hóa — **cần duyệt** |
| D11 | Save System nằm ở Phase 8 | Save/load trong 4H; nhưng 4C/4D yêu cầu "không mất item khi save/load", building persistence | Kỹ thuật: để kiểm chứng được 4C/4D cần một khung save tối thiểu sớm hơn 4H. Chủ dự án chọn: đưa khung save vào 4C, hay chấp nhận kiểm chứng save ở 4H — câu hỏi Q8 |
| D12 | Gold có sẵn từ khai thác (cây 4, khúc gỗ 2, đá 6 khi khai thác hết node) | Gold economy chính thức | Giữ các số này làm mốc; bảng kinh tế §7.4 |

---

## 3. Hệ thống tái sử dụng và hướng kiến trúc

Nguyên tắc: mở rộng module có sẵn, gameplay không vẽ, renderer chỉ đọc state, không load/bake trong
game loop, dữ liệu cân bằng nằm trong `data/*.json`.

| Mới | Cách làm | Dựa trên |
|---|---|---|
| `world/Terrain` (trường biome/địa hình) | Lưới thô (ô 32 đơn vị) sinh từ seed lúc khởi động: biome id + trọng số trộn, độ sâu nước, độ dày rừng, cờ sông/bờ/đường đi | `World::Generate`, seed |
| Ground renderer | **Shader nền** đọc lưới địa hình dạng texture nhỏ + texture noise; trộn bảng màu từng biome theo biên hữu cơ (domain-warp), vẽ bờ/bọt/nước động. Một draw call cho vùng nhìn thấy. Phương án dự phòng: bake chunk bằng RenderTexture có cache LRU quanh camera | Shader đã dùng ở `SkillSlot`; `LoadRenderTexture` ở AssetManager |
| `data/biomes.json` + bảng prop | Mỗi biome: bảng màu, luật mật độ prop, tài nguyên, mob, ambient SFX/VFX | `Config` hiện đọc `greenForest` |
| Prop dữ liệu hoá | `PropKind` cố định → `PropType` registry (art id, layer, collider, resource, biome) | `PropKind`, painter |
| `data/items.json` + `ItemDatabase` | Item ID, category, icon, stack, rarity, thuộc tính | Mẫu `PetDatabase` |
| `ItemContainer` | Một lớp chung cho Player Inventory, Hotbar và Chest (ô + stack + move/split/merge) | — |
| `data/wildlife.json` + `WildlifeSystem` | Loài, AI category, territory, spawn, reward; thực thể là `Unit` mở rộng | `UnitSystem`, `PetController` (pathing, sidestep) |
| `BuildingSystem` | Footprint, placement validation, HP, sở hữu, persistence | `World` collision grid, `CollisionSystem` |
| `EconomySystem` / `data/economy.json` | Gold, giá mua/bán, windmill, giao dịch kiểm tra trước | `Inventory.gold` |
| `PetRoster` | Danh sách pet instance; pet active vẫn là `Pet` trong session | `Pet` |
| `SaveGame` | `saves/slot_1.json`, version, migration, ghi file tạm → rename, giữ `.bak` | `GameSettings` I/O |
| Wild SVG variant | Dạng hoang dã của 6 pet = **biến thể rig mới** `assets/svg/pets/<pet>/wild/` cùng silhouette đã duyệt nhưng bỏ dấu nguyên tố/điểm phát sáng, màu lông tự nhiên → khi thuần hoá thấy rõ "chính con thú đó thức tỉnh" | `gfx/PetRig` variants |

---

## 4. Thiết kế 6 biome (đề xuất chính thức)

### 4.1 Bố cục bản đồ

- Kích thước đề xuất **14 400 × 14 400** (gấp 2,4 lần cạnh hiện tại; diện tích ×5,76). Player 280 u/s
  đi ngang bản đồ khoảng 51 s; từ spawn ra biên Verdant khoảng 10–12 s. Giá trị nằm trong
  `balance.json`, chỉnh được.
- Bố cục theo yêu cầu P4 §6, biên bị bẻ cong bằng noise (không có cạnh thẳng):

```
                 [ Frozen Tundra ]            Bắc
     [ Shadow Woods ]  [ VERDANT ]  [ Golden Dunes ]
                       ( spawn )
   [ Inferno Highlands ]        [ Azure Coast ]  → biển mở ở góc Đông Nam
```

- Verdant ở trung tâm, chiếm khoảng 22% diện tích; mỗi biome ngoài 12–16%.
- **Đường tiếp cận:** mỗi biome ngoài có ít nhất 2 lối đi tự nhiên từ Verdant (thung lũng, cầu đá,
  bãi cạn). Vùng chuyển tiếp rộng 300–600 đơn vị: cỏ thưa dần thành tuyết, cát, đất tím...
- **Sông:** một con sông uốn cong chảy từ Tundra (hồ băng) qua Verdant ra Azure Coast; có 2–3 chỗ cạn/
  đá bước qua được. Hồ nhỏ trong Verdant; ốc đảo trong Dunes; đầm lầy nhỏ trong Shadow Woods; sông
  dung nham trong Inferno (không đi qua được, có cầu đá).
- **Biên thế giới:** thay khung chữ nhật hiện tại bằng biên tự nhiên — biển (Đông Nam, Nam), núi tuyết
  (Bắc), vách đá (Tây), cồn cát cao (Đông). Va chạm vẫn là biên chữ nhật bên trong.
- **Spawn an toàn:** giữ khoảng trống spawn + khúc gỗ hiện có, Training Ground gần spawn; bán kính
  không có mob aggressive quanh spawn (~1 500 u).
- **Độ khó tự nhiên:** Verdant dễ; Azure Coast và Shadow Woods trung bình; Golden Dunes và Frozen
  Tundra khá; Inferno Highlands khó nhất. Không khoá vùng theo level.

### 4.2 Sáu biome

| Biome | Bản sắc hình ảnh | Môi trường động | Tài nguyên (đề xuất) | Âm môi trường |
|---|---|---|---|---|
| **Verdant Forest** (khởi đầu) | Đồng cỏ xanh, rừng cụm dày xen bãi trống, hồ, suối, đường mòn đất; cây táo/hoa/sồi đã có + cây bạch dương mới, bụi berry, sậy, lá súng | Cỏ đung đưa, lá rơi gần camera, gợn nước, bướm (VFX) | Wood, Stone, Apple, **Berries** | Chim hót thưa, gió lá, nước chảy gần sông |
| **Frozen Tundra** (Bắc) | Tuyết trắng xanh, rừng thông phủ tuyết, hồ băng nứt, tinh thể băng, đá phủ tuyết | Tuyết rơi, gió tuyết thổi lệch hạt, hơi lạnh mặt đất | **Pine Wood**, Stone, **Ice Crystal**, **Frost Berry** | Gió hú nhẹ, băng kêu lách tách |
| **Shadow Woods** (Tây) | Đất tím than, cây cổ thụ rễ to, nấm khổng lồ, đầm nhỏ, sương tím; tông tối hơn nhưng nhân vật vẫn đọc rõ | Đom đóm, nấm phát sáng nhịp thở, sương trôi | **Dark Wood**, **Mushroom**, **Shadow Crystal** | Côn trùng đêm, giọt nước, gió trầm |
| **Golden Dunes** (Đông) | Cồn cát vàng có sọc gió, rìa đá khô/thảo nguyên vàng giáp Verdant, xương rồng, ốc đảo cây cọ | Cát bay sát đất, sóng nhiệt nhẹ (shader, chỉ hình) | Stone, **Gold Ore** (node), **Cactus**, **Desert Mineral** | Gió cát, côn trùng sa mạc |
| **Azure Coast** (Đông Nam) | Bãi cát trắng, nước nông xanh ngọc, san hô, đảo nhỏ nối bằng bãi cạn, đá ven biển | Sóng vỗ bờ, bọt nước, ánh sáng mặt nước, cá bơi (trang trí) | **Shell**, **Pearl**, **Coral**, **Coastal Stone**, **Fish** (điểm câu/đàn cá nông) | Sóng, mòng biển xa |
| **Inferno Highlands** (Tây Nam) | Đá bazan tối, vết nứt phát sáng cam, sông dung nham, tinh thể lửa, cây cháy trơ | Tro bay, tàn lửa bốc lên, dung nham chảy | **Volcanic Stone**, **Obsidian**, **Fire Crystal** | Dung nham sôi, lửa lách tách, gió nóng |

Ghi chú:
- Dung nham và nước sâu là vùng không đi vào (collision theo lưới địa hình); nước nông đi được và làm
  chậm nhẹ — **cần duyệt** vì đổi tốc độ di chuyển là gameplay.
- Mọi tài nguyên mới đều có công dụng (crafting/building/taming/shop) — bảng §7.2. Không thêm tài
  nguyên chỉ để lấp inventory.
- Chất lượng: mỗi prop mới là SVG/painter có cel shading + ink theo ART_DIRECTION §1–§8; Verdant là
  mẫu chuẩn; không tileset ô vuông.

---

## 5. Wildlife — danh sách 24 loài đề xuất

Kí hiệu AI: **P** passive (bỏ chạy), **N** neutral (tự vệ khi bị đánh), **A** aggressive (chủ động
khi trong tầm phát hiện). ★ = loài thuần hoá được (6 loài). Mỗi loài có SVG rig riêng; các loài dùng
chung **khung xương code** (bốn chân, chim, rắn, chân đốt) nhưng silhouette, tỉ lệ và bộ phận vẽ riêng
— không đổi màu một sprite.

| Biome | Loài | AI | Đòn cơ bản | Ghi chú silhouette |
|---|---|---|---|---|
| Verdant | Rabbit | P | — | Nhỏ, tai dài, nhảy |
| Verdant | Deer | P | — | Chân dài, gạc nhánh |
| Verdant | **Wild Fox ★** | P (nhút nhát) | Cắn nhẹ khi bị dồn | Dạng hoang của Red Fox |
| Verdant | Wild Boar | N | Húc lao thẳng | Thân thùng, nanh |
| Verdant | Wolf | A (bầy 2–3, xa spawn) | Cắn + vồ | Lưng thẳng, đuôi bông |
| Tundra | **Snow Owl ★** | P | — | Dạng hoang của Snowy Owl, đậu trên đá/cây thông |
| Tundra | Reindeer | P | — | Gạc rộng, lông cổ dày |
| Tundra | Snow Wolf | A | Cắn | Bờm cổ to, thân nặng hơn Wolf |
| Tundra | Polar Bear | A (elite) | Vả hai tay, đứng dậy | Khối lớn tròn |
| Shadow | **Wild Pangolin ★** | P (cuộn tròn khi sợ) | — | Dạng hoang của Pangolin |
| Shadow | Bat | A (đàn nhỏ, bay) | Lao cắn | Cánh màng, bay lượn |
| Shadow | Spider | A | Nhả tơ (chậm nhẹ) + cắn | 8 chân, thân hai đốt |
| Shadow | Wildcat | N | Vồ cào | Mèo rừng tai chóp lông |
| Dunes | **Wild Cobra ★** | N | Mổ | Dạng hoang của Cobra |
| Dunes | **Wild Cheetah ★** | P (chạy rất nhanh) | — | Dạng hoang của Cheetah, sống ở rìa thảo nguyên khô giáp Verdant |
| Dunes | Scorpion | A | Kẹp + chích | Đuôi cong |
| Dunes | Hyena | A (bầy) | Cắn | Lưng dốc, tai tròn |
| Coast | **Wild Otter ★** | P | — | Dạng hoang của Otter, bơi ở bãi cạn |
| Coast | Crab | N | Kẹp | Đi ngang |
| Coast | Sea Turtle | P | — | Mai lớn, chậm |
| Coast | Crocodile | A (elite, cửa sông) | Đớp | Thân dài thấp |
| Inferno | Salamander | N | Phun tàn lửa ngắn | Thằn lằn có đốm phát sáng |
| Inferno | Magma Beetle | A | Húc, vỏ cứng (DEF cao) | Bọ giáp, khe dung nham |
| Inferno | Cinder Toad | A | Nhổ cục than (đạn chậm) | Cóc to, lưng đá |

- Không loài hoang nào dùng Q/E/F/R. Đòn cơ bản có VFX/SFX riêng nhỏ gọn theo loài.
- Cá, chim mòng biển, bướm, đom đóm = **trang trí môi trường**, không phải mob.
- Bỏ khỏi danh sách concept để tránh trùng silhouette: Bear (Verdant, trùng Polar Bear), Arctic Fox và
  Desert Fox (trùng fox), Dark Wolf (trùng wolf thứ ba), Raven (trùng Bat bay), Lizard/Fire Lizard
  (trùng Salamander). Có thể thêm sau.
- Trạng thái AI dùng: Idle, Wander, Rest, Flee, Chase, BasicAttack, ReturnToTerritory, Taming, (Tamed =
  chuyển thành pet). Mỗi loài có territory tròn, giới hạn đuổi (leash), trở về hồi máu dần.
- Spawn: theo "ổ" (spawner) cố định trong biome, mỗi ổ có số lượng tối đa và respawn ngoài tầm nhìn
  camera, không sinh trong bán kính ~900 u quanh player.

### 5.1 Sáu loài thuần hoá — đối chiếu source

Source có đúng 6 pet: `red_fox` (Fire), `snowy_owl` (Ice), `otter` (Water), `pangolin` (Earth),
`cheetah` (Lightning), `cobra` (Poison) — `data/pets.json`, đều `starter: true`, `price: 0`.

| Pet | Dạng hoang | Biome | Lý do |
|---|---|---|---|
| Red Fox | Wild Fox | Verdant Forest | Yêu cầu P4 nêu rõ |
| Snowy Owl | Snow Owl | Frozen Tundra | Yêu cầu P4 có Snow Owl ở Tundra |
| Cobra | Wild Cobra | Golden Dunes | Yêu cầu P4 nêu rõ |
| Otter | Wild Otter | Azure Coast (bãi cạn, cửa sông) | Nước |
| Pangolin | Wild Pangolin | Shadow Woods | Thiết kế "Grove Spirit" có rêu/hoa, hợp rừng cổ thụ; Shadow Woods không có loài khác thuần hoá được |
| Cheetah | Wild Cheetah | Rìa thảo nguyên của Golden Dunes | Cheetah sống ở đồng cỏ khô |

Inferno Highlands không có loài thuần hoá trong Phase 4 (vùng cuối: tài nguyên + boss). Phương án khác:
chuyển Pangolin sang Inferno — **câu hỏi Q5**.

---

## 6. Item, Inventory, Hotbar, Bow, Building

### 6.1 Item system
- `data/items.json`: `id`, `name`, `description`, `category` (Equipment, Tool, Consumable, Resource,
  BuildingMaterial, Taming, Special), `icon`, `stack`, `rarity`, thuộc tính (heal, damage, food-for...).
- Icon: SVG minh họa cùng ngôn ngữ icon kỹ năng (cel shading + ink, đọc rõ ở 48 px), qua pipeline
  `SkillIcons` có fallback.
- Tool tier tự động theo level giữ nguyên: item `sword` là một item duy nhất, tên/hình theo tier.

### 6.2 Inventory và hotbar
- Inventory 24 ô, hotbar 9 ô, **cùng một `ItemContainer` 33 ô** (hotbar = ô 0–8) → không có hai bản
  sao dữ liệu. Gold là số dư riêng.
- Tính năng theo P4 §12: stack, split (chuột phải kéo / Shift), merge, swap, sort, lọc category,
  tooltip, kéo thả, Shift-click chuyển nhanh inventory ↔ hotbar ↔ chest.
- Đầy inventory: không mất vật phẩm âm thầm. Đề xuất: vật phẩm khai thác/nhặt dư rơi thành **túi đồ
  trên đất** (lưu trong save, tự mất sau 10 phút) + thông báo "Inventory full" — **câu hỏi Q6**.
- Mở inventory tạm dừng thế giới hay không: đề xuất **không dừng** (game survival), nhưng chặn input
  gameplay (chuột không vung tool/không cast khi trỏ vào UI). Crafting hiện tạm dừng — giữ.

### 6.3 Chuyển đổi hotbar hiện tại (giữ starter items)
- Bố cục mặc định khi New Game: 1 Sword, 2 Axe, 3 Pickaxe, 4 trống (= Bare Hands), 5 Apple,
  6 Apple Crossbow, 7–9 trống. Chọn ô trống = tay không (giống ô Hands cũ).
- Sword/Axe/Pickaxe chưa chế tạo: đề xuất giữ ô khoá có gợi ý ở ô 1–3 như hiện nay cho tới khi chế
  tạo; phương án khác là bỏ ô khoá và để ô trống — **câu hỏi Q7**.
- Apple tiếp tục tự vào hotbar khi rơi (Design Update §1). Apple Crossbow cấp lại khi hồi sinh.

### 6.4 Bow (độc lập Apple Crossbow)
- Đề xuất: chế tạo ở Crafting, **40 Wood + 15 Stone**, mở khi Player Lv 5. Dùng **Arrow** (craft 10 Wood + 2 Stone = 10 Arrow; Shop cũng bán).
- Giữ chuột trái để kéo dây (0,6 s đầy lực), thả để bắn; damage 10 (thiếu lực) → 22 (đầy lực) + bonus
  level Player; tầm 700; cooldown 0,8 s. Không nâng tier. Số liệu cần duyệt ở 4C.
- Asset: icon, hình cầm tay, animation kéo/bắn, mũi tên + vệt, SFX kéo/bắn/trúng.

### 6.5 Building
- Phím B mở Build Menu; preview xanh/đỏ theo ô hợp lệ; chuột trái đặt, chuột phải/Esc huỷ.
  Không đặt chồng player/pet/mob/prop rắn/nước/dung nham/công trình khác; không đặt trong Training
  Ground và vùng boss.
- Công trình có HP, có thể bị mob aggressive/boss phá. Gỡ công trình (Build Menu → Remove) hoàn trả
  50% vật liệu.

| Công trình | Chi phí đề xuất | HP | Hành vi | Giới hạn |
|---|---|---|---|---|
| Spike Block | 20 Wood + 10 Stone | 300 | Mob chạm vùng gai nhận 20 damage, mỗi mob tối đa 1 lần/0,8 s; đẩy lùi nhẹ; không hại player/pet | 30 |
| Wooden Wall | 15 Wood | 400 | Chặn đường | 80 |
| Windmill | 60 Wood + 40 Stone + 20 Gold | 250 | Cánh quay; +6 Gold mỗi 60 s game time (không offline, không theo frame) | 4 |
| Storage Chest | 40 Wood + 10 Stone | 200 | 48 ô (16 trước 2026-12-26), ID riêng | 10 |

- Chest bị phá: vật phẩm rơi thành túi đồ trên đất tại chỗ (không biến mất) — cùng cơ chế §6.2.
- Windmill 4 cái × 6 Gold/phút = 24 Gold/phút tối đa. So sánh: chặt hết một cây (10 nhát) = 4 Gold.

---

## 7. Kinh tế, Shop, Taming, Pet Collection, Boss (đề xuất sơ bộ)

Các mục này **chỉ là phác thảo** để chủ dự án thấy hướng; bảng chi tiết làm và trình duyệt tại subphase
tương ứng (4B–4G).

### 7.1 Phần thưởng mob (bảng cân bằng đề xuất, chưa chốt)

Đường EXP hiện tại (`expBase 100`, `expExponent 1.5`): Lv1→2 cần 100 EXP, Lv10 → 3 162, Lv25 → 12 500,
Lv40 → 25 298. Kill EXP pet = 100%, Assist = 60%, không nhận cả hai từ một mục tiêu (giữ nguyên).

| Nhóm | Ví dụ | HP | EXP | Gold | Vật phẩm |
|---|---|---|---|---|---|
| Passive nhỏ | Rabbit | 40 | 15 | 1 | Hide (Rabbit/Deer), Meat |
| Passive lớn | Deer, Reindeer, Turtle | 120 | 35 | 2 | Hide, Meat |
| Neutral | Boar, Crab, Wildcat, Salamander | 180–260 | 60–90 | 3–5 | Meat, vật liệu biome |
| Aggressive | Wolf, Spider, Hyena, Scorpion | 220–420 | 80–180 | 4–8 | Fang/Silk/Chitin |
| Elite | Polar Bear, Crocodile, Magma Beetle | 900–1 400 | 350–500 | 15–25 | Vật liệu hiếm |
| Boss | 1 boss/biome | 6 000–30 000 | 1 500–5 000 | 200–800 | Boss Core + vật phẩm riêng |

Thú thuần hoá được khi đánh chết vẫn cho reward như passive, và bị **mất tiến độ thuần hoá**.

### 7.2 Tài nguyên mới và công dụng

| Tài nguyên | Dùng cho |
|---|---|
| Berries, Frost Berry, Fish, Meat, Cactus Fruit, Desert Egg, Glow Grub | Thức ăn thuần hoá, hồi máu nhỏ |
| Pine Wood, Dark Wood | Công trình nâng cấp sau này, Bow/Arrow, bán |
| Ice/Shadow/Fire Crystal, Pearl, Obsidian, Gold Ore, Desert Mineral | Bán Gold, chế vật phẩm hỗ trợ pet, nguyên liệu Elemental Shard |
| Hide, Fang, Silk, Chitin, Shell, Coral | Crafting (Arrow tốt, tấm chắn), bán |

Danh sách sẽ rút gọn ở 4C nếu một tài nguyên không có công thức dùng.

### 7.3 Gold
Số dư riêng, không âm, kiểm tra trước giao dịch, hiển thị HUD + Inventory, hiệu ứng/âm khi nhận,
save/load. Không có tiền thật.

### 7.4 Shop
Menu Shop (từ Pause Menu, và có thể từ một công trình sau này): Apple 5 Gold, thức ăn thuần hoá
15–40 Gold, Arrow 10 cái 12 Gold, vật liệu xây dựng, Healing Salve. Bán tài nguyên giá bằng 30–40% giá
mua. Không bán pet nguyên tố trong Phase 4; không bán Mythical item.

### 7.5 Taming (tiến trình rõ ràng, không quay xổ số)
1. Thú ★ hiện biểu tượng "bond" khi player ở gần và cầm đúng thức ăn.
2. Player tiến chậm (đi nhanh/đánh gần làm thú sợ, tiến độ giảm).
3. Cho ăn bằng chuột trái (ném như Apple Crossbow): mỗi lần +Trust theo bảng; giữa các lần có
   "thời gian nhai" 2 s.
4. Trust 100% → **Elemental Bond**: thú dừng lại, vòng ánh sáng nguyên tố, dạng hoang chuyển sang thiết
   kế Spirit đã duyệt, pet mới vào Pet Collection ở **Level 1**.
5. Bị tấn công / player bỏ đi xa / quá 60 s không cho ăn → Trust giảm dần về 0. Không tốn Gold bắt buộc.

| Loài | Thức ăn | Số lần (đề xuất) |
|---|---|---|
| Wild Fox | Berries | 6 |
| Wild Otter | Fish | 6 |
| Snow Owl | Frost Berry | 7 |
| Wild Pangolin | Glow Grub (từ khúc gỗ mục Shadow Woods) | 7 |
| Wild Cobra | Desert Egg / Cactus Fruit | 8 |
| Wild Cheetah | Meat | 8 |

Pet trùng loài: đề xuất Phase 4 **mỗi loài chỉ một instance**; thú hoang của loài đã sở hữu không hiện
biểu tượng bond — **câu hỏi Q9**. Starter pet giữ cơ chế chọn 1/6 hiện tại; 5 loài còn lại mở qua
thuần hoá. Gallery/Training Ground/VFX Lab vẫn xem được cả 6.

### 7.6 Pet Collection (` hoặc P)
Grid 6 thẻ: portrait rig đã duyệt, tên, nguyên tố, level/EXP/HP, skill + rank, trạng thái active,
KnockedOut, chưa khám phá (silhouette + biome gợi ý), nút **Equip Pet**. Mỗi instance lưu riêng
level, EXP, HP, skill points, ranks, cooldown, respawn timer, evolution, nguồn có được.

### 7.7 Pet Swap (quy tắc đề xuất)
- Chỉ pet đã sở hữu, không KnockedOut. Pet Switch Cooldown 15 s (thiết kế §21 cũ).
- Không swap khi pet đang tụ R/đang cast/đang dash; lệnh bị từ chối với thông báo.
- HP, cooldown, respawn timer **tiếp tục đếm** khi pet nằm trong collection; HP **không** tự hồi trong
  collection (tránh hồi máu bằng đổi pet) — **câu hỏi Q10**.
- Pet active bị KnockedOut: được swap sang pet khác nếu Switch Cooldown đã hồi.
- Hiệu ứng: pet cũ tan thành hạt nguyên tố bay về player, pet mới hiện ra từ vòng nguyên tố; SFX riêng;
  HUD/Skill HUD/tooltip cập nhật.

### 7.8 Boss (concept, trình bày chi tiết và duyệt từng con ở 4G)

| Biome | Boss | Bản sắc | Cơ chế chính (phác thảo) |
|---|---|---|---|
| Verdant | Ancient Treant | Cây cổ thụ đi bằng rễ, mặt gỗ, tán có tổ chim | Rễ trồi theo đường thẳng có cảnh báo, gọi mầm cây nhỏ, giáp vỏ cây giảm damage tới khi phá 3 nút nhựa |
| Tundra | Frostwing Dragon | Rồng mảnh, cánh tinh thể, bay lượn | Bay vòng rồi bổ nhào, thở băng hình quạt, mưa cột băng có vòng cảnh báo |
| Shadow | Mycelium King | Nấm khổng lồ có vương miện mũ nấm, thân sợi nấm | Đám bào tử độc, vòng nấm triệu hồi, chui đất dịch chuyển |
| Dunes | Thorn Colossus | Người khổng lồ xương rồng + đá cát | Bắn gai toả tròn, lao húc, cột cát trồi |
| Coast | Abyssal Kraken | Đầu trong nước sâu, xúc tu trồi lên quanh đảo | Xúc tu đập, mực che tầm nhìn, xoáy nước kéo vào |
| Inferno | Infernal Dragon | Rồng nặng bốn chân, giáp đá núi lửa | Thở lửa, thiên thạch, để lại vũng dung nham |

Hai rồng phải khác silhouette rõ (Frostwing mảnh, bay; Infernal nặng, chủ yếu trên mặt đất). Phương án
khác cho Inferno: Magma Colossus — **câu hỏi Q11**. Boss giảm 70% thời lượng hard CC (quy tắc cũ).

---

## 8. Hiệu năng và kỹ thuật

- Ước tính prop tăng từ ~4 000 lên ~20 000 (×5,76 diện tích, mật độ thay đổi theo biome). Culling bằng
  `visualGrid_` đã tỉ lệ theo vùng nhìn, không theo tổng → chi phí vẽ gần như không đổi.
  `ResourceSystem::Update` duyệt mọi node mỗi frame → sẽ đo; nếu cần chỉ cập nhật node đang hồi.
- Mob: cập nhật đầy đủ trong ~1,5 màn hình, cập nhật thưa (5 Hz) tới ~3 màn hình, ngoài đó ngủ (chỉ
  đếm respawn). Spatial grid riêng cho mob.
- Nền: shader một draw call; lưới địa hình 450×450 ô (≈810 KB nếu RGBA8). Minimap/World Map bake một
  ảnh nhỏ lúc khởi động.
- Đo trước/sau bằng `--bench-*` (lượt ngắn, theo ghi nhớ không chạy sweep dài). Mục tiêu ≥ 60 FPS, giữ
  ~140 FPS capped trên máy phát triển.
- Thời gian khởi động: thêm sinh địa hình + bake SVG mới; mục tiêu tổng < 3 s. Đo ở 4A.

---

## 9. Phạm vi Phase 4A đề xuất

Phase 4A chia hai bước duyệt.

### 4A-1 — Hạ tầng world v2 + Verdant Forest mẫu (bước đầu tiên, dừng duyệt)
1. `world/Terrain` + `data/biomes.json`: trường biome deterministic cho cả bản đồ 14 400², nhưng trong
   4A-1 **chỉ Verdant được dựng đầy đủ**; vùng ngoài Verdant tạm thời bị chặn bằng biên tự nhiên (rừng
   rậm/vách) để game vẫn liền mạch và không lộ vùng trống.
2. Ground shader: nền nhiều tông có biên hữu cơ, đường mòn đất, bờ hồ/suối, nước nông/sâu động, bọt
   bờ. Phương án bake chunk nếu shader không đạt.
3. Verdant: hồ, một đoạn sông có chỗ lội qua, rừng cụm dày xen đồng cỏ, prop mới (bạch dương, bụi
   berry — **chỉ trang trí ở 4A**, thành tài nguyên ở 4C —, sậy, lá súng, gốc cây, đá ven nước), cỏ
   đung đưa, lá rơi, bướm; ambient SFX (chim, gió, nước) theo vị trí.
4. Giữ nguyên gameplay: Wood/Stone/Apple, số lượng/độ bền/respawn/Gold của node, spawn clearing,
   khúc gỗ khởi đầu, Training Ground. Thay đổi duy nhất về "luật" là nước sâu không đi qua được.
5. Graphics Preview trang mới **"Biomes"**: prop, nền, nước, chuyển tiếp; flag `--biome-preview`.
   Minimap tạm (góc HUD) để xem bố cục — World Map đầy đủ (phím M) ở 4A-2.
6. Kiểm thử: test determinism (cùng seed → cùng lưới/prop), không prop rắn trong nước, spawn an toàn,
   có Wood/Stone trong bán kính khởi đầu, đường tới mọi biome tồn tại (flood-fill). Build Release/
   Debug, CTest, ảnh in-game + gallery, benchmark ngắn trước/sau.

### 4A-2 — Năm biome còn lại (sau khi Verdant được duyệt)
Tundra, Shadow Woods, Golden Dunes, Azure Coast, Inferno Highlands theo cùng chuẩn; chuyển tiếp biome,
biên thế giới tự nhiên, sông lớn, World Map (M) + chỉ báo biome, ambient VFX/SFX từng biome. Có thể tách
thêm điểm duyệt giữa chừng nếu chủ dự án muốn.

### Không làm trong 4A
Mob/boss, item/inventory, building, Gold economy, taming, collection, save game. Prop của biome mới chỉ
là môi trường; tài nguyên mới chỉ có hình, chưa khai thác được (trừ khi chủ dự án muốn khác).

### Git
Đề xuất tạo nhánh `phase-4a-world-biomes` từ `6f462b9` khi bắt đầu 4A. Không merge/push. Commit checkpoint
chỉ khi chủ dự án yêu cầu. File kế hoạch này hiện chưa commit.

### Tài liệu
Yêu cầu P4 §36 liệt kê 8 tài liệu thiết kế. Đề xuất: tài liệu này là kế hoạch tổng; mỗi tài liệu chuyên
đề (`WORLD_BIOME_DESIGN.md`, `WILDLIFE_DESIGN.md`, `ITEM_BUILDING_DESIGN.md`, `ECONOMY_DESIGN.md`,
`PET_TAMING_DESIGN.md`, `PET_COLLECTION_DESIGN.md`, `BOSS_DESIGN.md`) được tạo khi subphase tương ứng
bắt đầu, tách từ mục tương ứng ở đây, để không có hai bản dữ liệu lệch nhau. `ROADMAP.md` chưa tồn
tại; đề xuất ghi roadmap Phase 4 vào `GAME_DESIGN.md` (Design Change Log + một mục mới) thay vì tạo file
trùng — **câu hỏi Q12**.

---

## 10. Câu hỏi và quyết định

**Quyết định 2026-11-29:** chủ dự án trả lời "Duyệt theo đề xuất". Mọi câu có đề xuất được chốt theo cột
"Đề xuất". Q3 (Player death) và Q8 (khung save sớm) không có đề xuất cụ thể nên **vẫn mở**; cả hai không
ảnh hưởng 4A và phải được trả lời trước 4B (Q3) / 4C (Q8). Q15: chặn nước sâu/dung nham đã chốt; làm chậm
nước nông chưa duyệt nên chưa làm.

| # | Câu hỏi | Đề xuất của kế hoạch |
|---|---|---|
| Q1 | Xác nhận yêu cầu P4 thay roadmap cũ Phase 4/6/7 + Save của Phase 8, và mở Base Building/Sell (§2 D1–D2)? | Có |
| Q2 | Bỏ danh sách quái/boss cũ (Slime, Golem, Elemental Overlord, Victory Screen) trong Phase 4? | Có, boss cuối để sau |
| Q3 | Player death khi có mob/boss: giữ quy tắc §24 cũ (về Lv 1, mất tool/Wood/Stone/Apple), hay nhẹ hơn (giữ level, rơi một phần vật phẩm thành túi đồ tại chỗ chết)? | Cần chủ dự án chọn; ảnh hưởng thiết kế inventory/chest/building |
| Q4 | Bản đồ 14 400 × 14 400 có phù hợp? | Có |
| Q5 | Pangolin hoang ở Shadow Woods (Inferno không có loài thuần hoá), hay chuyển sang Inferno? | Shadow Woods |
| Q6 | Inventory đầy: rơi túi đồ trên đất (10 phút) hay từ chối nhận? | Túi đồ |
| Q7 | Tool chưa chế tạo: bỏ ô khoá trên hotbar hay giữ ô khoá có gợi ý như hiện nay? | Giữ ô khoá gợi ý cho Sword/Axe/Pickaxe ở ô 1–3 tới khi chế tạo |
| Q8 | Khung save tối thiểu đưa vào 4C (để kiểm chứng item/chest/building), hay để toàn bộ ở 4H? | Chủ dự án chọn |
| Q9 | Mỗi loài pet chỉ một instance trong Phase 4? | Có |
| Q10 | Pet trong collection không tự hồi HP; cooldown/respawn vẫn đếm? Giữ Switch Cooldown 15 s? | Có |
| Q11 | Boss Inferno: Infernal Dragon hay Magma Colossus? | Infernal Dragon (silhouette khác Frostwing) |
| Q12 | Không tạo `ROADMAP.md` hay file yêu cầu riêng; ghi vào `GAME_DESIGN.md`? Tài liệu chuyên đề tạo theo subphase? | Có |
| Q13 | Phím: Tab = Inventory (Statistics vào trong Inventory), G = tương tác, ` + P = Pet Collection? | Có |
| Q14 | Tên sự kiện thuần hoá "Elemental Bond" để tránh trùng "Awakened"? | Có |
| Q15 | Nước nông làm chậm player/pet (ví dụ −25%), nước sâu/dung nham chặn? | Chặn nước sâu/dung nham; làm chậm nước nông chờ duyệt |

---

## 11. Rủi ro và giới hạn

- **Khối lượng art lớn:** 24 loài wild + 6 dạng hoang pet + ~60 prop mới + 6 boss + ~50 icon item, mỗi
  thứ theo chuẩn Spirit series. Đây là phần tốn thời gian nhất; làm theo từng biome/loài, dừng duyệt.
- **Bên triển khai không nghe được âm thanh** và không tự chơi thử cảm giác điều khiển; số liệu cân bằng cần chủ
  dự án chơi thử.
- Shader nền: phụ thuộc OpenGL 3.3 (đã dùng ở `SkillSlot`); phải giữ đường dự phòng.
- Kích thước bản đồ lớn tăng thời gian sinh/bake lúc khởi động — đo ở 4A-1.
- Kill/Assist EXP chưa có: là việc bắt buộc của 4B, chỉ áp dụng đúng quy tắc Design Update §3, không
  đổi số.
- Wiki Taming.io không truy cập được (HTTP 402).

---

## 12. Báo cáo 4A-1 — hạ tầng world v2 + Verdant Forest mẫu (2026-11-29, đã duyệt)

**Review chủ dự án 2026-11-29:** "Ok tôi duyệt phần này, map đẹp" + yêu cầu tiếng sông/suối nhỏ xuống một chút.
Đã giảm âm lượng bed suối 0,42 → 0,30 (≈ −3 dB, `AmbientAudio.cpp`); recipe, gió, chim không đổi. Build Release/Debug
+ CTest 762 checks/bản đạt. Âm lượng mới chưa được nghe lại (bên triển khai không nghe được).

Nhánh `phase-4a-world-biomes` (tạo từ `6f462b9`). **Chưa commit.** Thiết kế chi tiết: `docs/WORLD_BIOME_DESIGN.md`.

### Đã làm
- Bản đồ 14 400 × 14 400, spawn ở tâm; `world/Terrain` sinh từ seed: biên Verdant hữu cơ (bán kính ~3 700),
  trường 6 biome đúng bố cục §4.1, 3 hồ (hồ đầu cách trại ~1,4–2 km), một sông uốn lượn có 3 chỗ lội có đá kê,
  5 đường mòn từ bãi trại về 5 hướng biome (vòng tránh Training Ground) + đường mòn tới hồ, rừng cụm/đồng cỏ.
- Va chạm: nước sâu và biên rừng đẩy player/pet/đơn vị ra như thân cây (`CollisionSystem::PushOutOfTerrain`);
  `Overlaps` coi nước sâu là vật cản (pet teleport/respawn không rơi vào hồ).
- Đặt prop theo địa hình; giữ đúng 175 cây, 150 đá, 70 + 5 khúc gỗ (seed mặc định), không prop rắn trong nước
  hay trên đường mòn, không khe hẹp giữa hai collider.
- Shader nền (`render/TerrainRenderer`), prop mới (bạch dương, bụi berry, sậy, lá súng, đá kê, rừng rậm biên),
  lá rơi + bướm, minimap tạm, Graphics Preview trang 7 "Biomes", cờ `--view`.
- Âm môi trường: gió/suối/chim (3 recipe tổng hợp), pool loop riêng trong mixer cho âm môi trường
  (`SoundPriority::Ambient`), thêm `SetLoopVolume`/`LoopActive`.

### Không đổi
Damage, cooldown, EXP, AI, hitbox, độ bền/hồi sinh/Gold của node, Apple drop, Training Ground, kỹ năng, VFX/SFX
pet. Luật mới duy nhất: không đi qua nước sâu và biên rừng (đã duyệt Q15). Bụi berry chỉ là trang trí.
Nhãn HUD đổi "Green Forest" → "Verdant Forest".

### Kiểm chứng
- Build Release + Debug: 0 lỗi, 0 cảnh báo. CTest Release và Debug: **762 checks/bản, 0 failures**
  (+43: `TestTerrain`, `TestEnvironmentAudio`). Flood-fill: 100% ô đi được nối với trại.
- Ảnh đã xem (`outputs/p4a/`): `v1_lake`, `v2_spawn`, `v2_ford`, `v2_grove`, `v4_edge`, `v4_menu`,
  `v4_river`, `v3_lake` (minimap), `gallery_biomes`.
- Hiệu năng (Release, 10 s, cùng máy D7): đi vòng capped 142,5 FPS (D7 142,5); uncapped **914 FPS / 1,09 ms**
  (D7 1 109 FPS / 0,90 ms → shader nền + ambient tốn ~0,19 ms/frame), 1% low 365 FPS; biên rừng uncapped
  945 FPS. RAM working set ~171 MB (D7 ~155 MB: lưới địa hình + texture 3,1 MB + minimap). Khởi động ~1,6 s (D7 ~1,3 s).

### Giới hạn / chưa làm
- **Chưa nghe** âm môi trường (bên triển khai không nghe được). Chưa chơi thử cảm giác lội/đi dọc bờ.
- Ngoài biên Verdant hiện là rừng rậm không đi được; 5 biome còn lại, World Map (M), chuyển tiếp biome: 4A-2.
- Minimap là bản tạm; marker nhỏ ở cửa sổ 1651 px.
- Nhãn "Training Ground" vẫn có thể bị bảng tài nguyên che (lỗi cũ, D7 §1).
- Bộ test chạy với seed mặc định; seed khác chỉ được kiểm tra "khác layout".

---

## 13. Báo cáo 4A-2 — năm biome còn lại + World Map (2026-11-29, chờ duyệt)

Chủ dự án duyệt 4A-1 và yêu cầu "bắt đầu phần tiếp theo". Cùng nhánh `phase-4a-world-biomes`; **4A-1 và 4A-2 đều chưa commit.**
Thiết kế chi tiết: `docs/WORLD_BIOME_DESIGN.md` §8–§12.

### Đã làm
- **Terrain v2:** giữ nguyên cách sinh Verdant đã duyệt (cùng seed, cùng thứ tự; Verdant vẫn 175 cây/150 đá/75 khúc gỗ),
  thêm trọng số 6 biome (chuyển tiếp mềm ~560 đơn vị giữa Verdant và vùng ngoài, ~340 giữa hai biome ngoài), biên thế giới
  tự nhiên (dải 340–940 đơn vị quanh mép bản đồ), sông kéo dài từ hồ băng ở Tundra tới cửa biển ở Coast, 5 đường mòn kéo tới
  landmark mỗi biome (có chỗ lội khi cắt sông ở hạ lưu).
- **Nước theo biome:** Tundra 3 hồ băng (đi được trên băng), Shadow Woods 6 đầm lầy, Golden Dunes 2 ốc đảo, Inferno 5 hồ dung nham
  + 2 kênh dung nham (chặn gần sát mép), Azure Coast biển + 4 đảo nối bờ bằng bãi cạn đi được.
- **Shader nền 6 biome** + chuyển tiếp, đường mòn/bờ/chất lỏng/biên theo biome (§9 thiết kế).
- **26 loại scenery** (bảng dữ liệu `world/Scenery.cpp`, art vector `src/gfx/BiomeArt.inc`, 59 sprite mới): Tundra (thông phủ tuyết,
  đá tuyết, tinh thể băng, bụi sương, gò tuyết), Shadow (cây cổ thụ, nấm khổng lồ, nấm phát sáng, tinh thể bóng tối, dương xỉ),
  Dunes (3 kiểu xương rồng, cọ ốc đảo, sa thạch, bụi khô), Coast (cọ, đá ven biển, san hô, vỏ sò/sao biển, gỗ trôi, cỏ biển),
  Inferno (bazan khe lửa, obsidian, tinh thể lửa, cây cháy, miệng phun, tro than). Rừng biên Shadow Woods dùng tán tối.
- **Hiệu ứng môi trường:** tuyết rơi, đom đóm + bào tử, cát bay, tàn lửa bốc + tro rơi, hải âu bay ngang có bóng; vật phát sáng
  nhấp nháy; tông ánh sáng từng biome (Shadow tím tối, Inferno ấm đỏ, Tundra lạnh, Dunes nắng).
- **Âm thanh:** 5 bed nền mới chuyển mượt theo trọng số biome (bão tuyết, đêm rừng tối, gió cát, sóng biển, dung nham) + tiếng
  điểm xuyết (hải âu, băng nứt, côn trùng đêm, bọt dung nham) + tiếng "Discovered". Suối chỉ cho sông/hồ/đầm (âm lượng 0,30).
- **World Map (M):** trạng thái riêng (tạm dừng như Crafting, Esc/M đóng), cả bản đồ + sương mù vùng chưa đi, tên biome đã khám phá
  ("???" nếu chưa), trại, pet, người chơi. Lần đầu vào biome hiện "Discovered: <tên>". Minimap + nhãn vùng đổi màu theo biome.
- Graphics Preview trang 7 "Biomes (Phase 4A)": 10 khung nền thật + toàn bộ prop mới. `--view` thêm 9 điểm, `--open-map`.

### Quyết định mình tự chọn, cần chủ dự án xác nhận
1. **Nước đóng băng ở Tundra đi được** (hồ băng + thượng nguồn sông) — trông như băng nên mình cho đi trên được.
2. **Scenery ở 5 biome chỉ là vật cản/trang trí**, chưa khai thác được; Wood/Stone/Apple vẫn chỉ ở Verdant cho tới 4C
   (đúng kế hoạch §9 "tài nguyên mới chỉ có hình").
3. **World Map tạm dừng game** (giống Crafting); sương mù khám phá **đặt lại mỗi lần New Game** (chưa có save tới 4H).
4. Đảo nối bờ bằng bãi cạn đi được; biển sâu, dung nham, đầm lầy sâu chặn đường (Q15).

### Không đổi
Toàn bộ Verdant và số liệu gameplay (damage, cooldown, EXP, AI, hitbox, node, Gold, Apple, Training Ground, kỹ năng, VFX/SFX pet).

### Kiểm chứng
- Build Release + Debug: 0 lỗi, 0 cảnh báo. CTest Release/Debug: **832 checks/bản, 0 failures** (+57 cho 4A-2: trọng số, landmark,
  nước theo biome, đảo, biên, scenery đúng biome/không trong nước, khám phá + thông báo). Flood-fill: 100% ô đi được nối với trại
  (gồm cả đảo).
- Ảnh đã xem (`outputs/p4a/`): `b1_tundra/shadow/dunes/coast/inferno`, `b2_map`, `b3_gallery`, `b4_transition`, `b4_island`, `b4_edge`.
- Hiệu năng (Release, 8–10 s mỗi lượt, cửa sổ 1920×1080 lần đo này): uncapped Verdant đi vòng 1 064 FPS, Shadow 895, Coast 1 051,
  Inferno 951, chuyển tiếp 1 063; capped Inferno 140,5 FPS (1% low 127). RAM working set ~190 MB (4A-1 ~171), texture 108,8 MB
  (+59 sprite), khởi động ~1,9 s.

### Giới hạn
- Bên triển khai **không nghe được** âm mới; chưa chơi thử cảm giác đi trên băng / bãi cạn.
- Vài prop ven biển đặt được ít hơn số mục tiêu (dải bờ hẹp) — log WORLD ghi rõ, không ảnh hưởng gameplay.
- Kích thước cửa sổ khác giữa các lượt chụp (1766×993 trước, 1920×1080 lần này) nên số FPS không so trực tiếp được với 4A-1.

---

## 14. Quyết định bổ sung 2026-11-29 (Q3, Q8, Dynamic Biome Rotation)

Nguồn: bản yêu cầu "PHASE 4 — ADDITIONAL DESIGN DECISIONS & DYNAMIC BIOME ROTATION" của chủ dự án. Các quyết định dưới đây
**thay thế** những chỗ mâu thuẫn trong kế hoạch cũ.

### 14.1 Q3 — Player Death & Respawn (chốt, làm ở 4B)

| Mất khi chết | Giữ lại |
|---|---|
| Player Level → 1, Player EXP → 0 | Pet Collection, Pet Level/EXP/Skill Points/Skill Levels, tiến hóa pet |
| Toàn bộ Inventory + Hotbar | Công trình, Windmill, Storage Chest và đồ trong Chest |
| Toàn bộ trang bị (Sword/Axe/Pickaxe đã chế tạo) | World Progress, Biome Rotation Timer, Settings |
| Gold → 0 | |

- Hồi sinh: cấp lại starter items theo hệ thống hiện có (tay không + Apple Crossbow miễn phí); HP đầy; tại trại (spawn, vùng
  được bảo vệ). Hình phạt chỉ áp dụng **một lần** cho mỗi lần chết (cờ "dead/penalty applied" lưu trong save từ 4C).
- Death Screen: "YOU DIED", làm tối cảnh, tóm tắt thứ bị mất / được giữ, nút **RESPAWN** và **SAVE GAME & RETURN TO MENU**.
  Trước 4C nút lưu hiển thị nhưng **khoá** ("Save system arrives with the Save Foundation"), không giả lập lưu.
- Đối chiếu source: Player Level/EXP **đã có** (`Player::Level/AddExperience/SetLevel`, đường EXP `balance.json`), Gold
  nằm trong `Inventory::gold`, trang bị = cờ sở hữu trong `EquipmentSystem`. Chưa có death: `Player::TakeDamage` giữ HP ≥ 1
  ("Death and Respawn arrive in Phase 8"). Không cần thêm hệ level mới.
- Khác thiết kế cũ (`GAME_DESIGN.md` §24): cũ **giữ Gold**, mới **reset Gold về 0**; cũ mất Wood/Stone/Apple, mới mất toàn
  bộ Inventory/Hotbar. Quyết định mới được áp dụng.
- Đề xuất (cần xác nhận, không chặn): pet đang hoạt động đi theo người chơi về trại, **giữ HP và trạng thái KnockedOut/hồi
  sinh hiện tại** (không hồi máu miễn phí khi người chơi chết).

### 14.2 Q8 — Save Foundation trong 4C (chốt)

4C: `SaveManager`, định dạng có version, serialize Player/Inventory/Hotbar, nền world state + building, lưu trạng thái chết,
kiểm tra hợp lệ, backup, ghi an toàn (file tạm → đổi tên, giữ `.bak`). Mỗi subphase sau mở rộng save cùng tính năng:
4D Gold/Shop, 4E Taming, 4F Pet Collection, 4G Boss/World Progression, 4H migration + regression + validation.
Không xoá/ghi đè save cũ không tương thích (đổi tên sang `.incompatible` và báo người chơi).

### 14.3 Dynamic Biome Rotation (chốt hướng, chi tiết kỹ thuật cần thống nhất — §15)

- 6 biome luôn cùng tồn tại; mỗi chu kỳ vị trí biome được xáo trộn. Không bao giờ chỉ còn một biome.
- Mặc định: chu kỳ **12 phút**, cảnh báo **60 s** trước, chuyển đổi **5–8 s** (mình đề xuất 6 s). Cấu hình trong `balance.json`.
- Timer theo thời gian thế giới: không đếm khi game đóng, ở Main Menu, hoặc khi thế giới thật sự dừng (Pause, Settings,
  Crafting, World Map, cửa sổ thu nhỏ). Lưu thời gian còn lại + chỉ số chu kỳ vào save từ 4C.
- **Thay đổi so với bản yêu cầu Phase 4 gốc §5** ("Không sử dụng cơ chế thay đổi biome theo thời gian"): quyết định mới thay thế.

### 14.4 Phạm vi subphase cập nhật

| Subphase | Thêm vào |
|---|---|
| 4A | Nền tảng Biome Rotation: vùng cố định + gán biome theo seed/chu kỳ, timer, chuyển tiếp hình/âm, HUD đếm ngược, preview, chuẩn bị bảo vệ địa hình/căn cứ, công cụ dev |
| 4B | Wildlife theo biome hiện tại + chuyển tiếp an toàn khi xoay; Player Death & Respawn + Death Screen |
| 4C | Building Protection thật (vùng bảo vệ quanh công trình) + Save Foundation (gồm timer xoay, trạng thái chết) |
| 4D | Gold/Windmill khi xoay (Windmill không bị ảnh hưởng) |
| 4E | Bảo toàn tương tác thuần hoá đang diễn ra khi xoay |
| 4F | Pet Collection không bị ảnh hưởng |
| 4G | Boss encounter rotation (giữ encounter, khoá khu vực tới khi xong) |
| 4H | Tích hợp, persistence, test, tối ưu |

---

## 15. Phân tích khả thi Dynamic Biome Rotation (chờ thống nhất trước khi sửa code)

### 15.1 Kiến trúc hiện tại (sau 4A-2) và chỗ vướng

| Thành phần | Hiện tại | Vướng gì khi xoay |
|---|---|---|
| Vùng biome | 6 vùng cố định: tâm (Verdant) + 5 cung quanh; trọng số tính sẵn **theo biome** | Trọng số gắn chặt biome ↔ vị trí |
| Nước | Mỗi biome có thân nước riêng trong vùng của nó: hồ Verdant + sông, biển + đảo (Coast), hồ băng, đầm, ốc đảo, hồ/kênh dung nham | Nếu biome dời đi mà nước ở lại, nước phải đổi "kiểu" theo biome mới |
| Va chạm nước | Phụ thuộc biome: băng **đi được**, dung nham chặn sát mép (12) còn nước chặn ở 46 | Đổi biome làm đổi va chạm → người đang đứng trên băng có thể bị kẹt giữa hồ khi băng thành nước |
| Prop | Verdant: 175 cây/150 đá/75 khúc gỗ là **node tài nguyên**; 5 biome ngoài: scenery **không** khai thác được | Nếu Verdant dời khỏi trại, trại không còn gỗ/đá → người mới không chế tạo được gì |
| Shader/minimap | Đọc 2 texture trọng số biome cố định; minimap bake 1 lần (~vài chục ms) | Phải đổi được phân bố biome lúc chạy, có chuyển mượt |
| Sinh thế giới | Toàn bộ thế giới sinh lúc khởi động ~73 ms (terrain + prop + node) | Sinh lại sinh thái trong 1 frame sẽ gây giật 40–70 ms |

Kết luận: **khả thi mà không viết lại World System** nếu tách hai lớp — *địa hình cố định* (vùng, nước, sông, đường mòn,
trại, biên) và *lớp sinh thái theo biome* (màu nền, kiểu nước, prop, tài nguyên, hạt, âm, sau này mob/boss).

### 15.2 Thiết kế đề xuất

1. **Vùng cố định + bảng gán.** Giữ 6 vùng hiện có (tâm + 5 cung) làm *region*. Lưu trọng số **theo region** (thay cho theo
   biome). Bảng gán `assignment[region] = biome` sinh từ `(seed, rotationIndex)` bằng hoán vị có seed → luôn đủ 6 biome
   (hoán vị không thể làm mất biome). `BiomeWeight(p, b) = Σ regionWeight(p, r) · [assignment[r] == b]` — rẻ, không cần sinh lại lưới.
2. **Địa hình và va chạm không bao giờ đổi khi xoay.** Mọi thân nước giữ nguyên hình và **cùng một quy tắc va chạm** (đề xuất:
   bỏ "băng đi được" và gộp ngưỡng dung nham về cùng mức với nước sâu). Chỉ *cách vẽ* đổi theo biome hiện tại: hồ của vùng thành
   hồ băng, đầm lầy, ốc đảo hay hồ dung nham. Nhờ đó không ai bị kẹt vì nước/dung nham xuất hiện dưới chân, và không có nước/dung
   nham mới xuất hiện dưới công trình (công trình chỉ đặt được trên đất khô từ 4C).
3. **Lớp sinh thái sinh lại theo (seed, region, biome).** Mỗi lần xoay, sinh tập prop mới cho từng vùng từ địa hình cố định +
   bảng prop của biome mới (cùng luật đặt đang dùng). Làm **rải rác trong 60 s cảnh báo** (ngân sách ~2 ms/frame, hoặc luồng
   phụ cho phần tính toán thuần) → lúc chuyển chỉ bật/tắt, không giật.
4. **Chuyển tiếp 6 s "loang tự nhiên".** Shader nhận bảng gán cũ, bảng gán mới và tiến độ `t`; mỗi điểm chuyển khi
   `noise(p) < t` với mép mềm → tuyết/cát/tro **lan dần** trên mặt đất thay vì đổi màu cả màn hình. Prop cũ co/mờ đi và prop mới
   mọc lên theo cùng mặt nạ noise tại vị trí của chúng. Hạt, ánh sáng, âm nền crossfade theo trọng số cũ → mới. Hiệu ứng tính theo
   toạ độ thế giới (không phụ thuộc camera).
5. **An toàn khi bật prop mới.** Prop có collider chỉ xuất hiện nếu không đè lên player, pet, mob, công trình hay vùng bảo vệ;
   nếu đang có vật ở đó thì *chờ tới khi trống* (giống cách node tài nguyên đang hồi sinh). Vùng bảo vệ cố định: bãi trại,
   Training Ground, landmark; từ 4C thêm vùng quanh mỗi công trình.
6. **Tài nguyên.** Node đang bị khai thác hoặc ở gần người chơi giữ nguyên tới khi cạn/ra khỏi màn hình rồi mới chuyển. Node
   mới sinh ra ở trạng thái bình thường; vì node hồi sinh 30–60 s còn chu kỳ là 12 phút nên xoay biome không tạo thêm nguồn
   tài nguyên đáng kể. Trạng thái cạn của node trong layout hiện tại được lưu theo id ổn định `(region, biome, index)` từ 4C.
7. **HUD:** nhãn vùng hiện có + icon biome + "Next Biome Shift: mm:ss"; còn 60 s: banner "The world is about to shift!" + âm cảnh
   báo; xong: "Entering <biome nơi người chơi đứng>". Không lộ biome kế tiếp. Minimap/World Map được bake lại cho bảng gán mới trong
   thời gian cảnh báo và đổi cùng lúc chuyển.
8. **Âm thanh:** các bed theo biome đã có sẵn và đã trộn theo trọng số → tự crossfade khi trọng số đổi.
9. **Timer:** `BiomeRotation` trong `GameSession`, chạy bằng dt của thế giới (đứng yên khi pause/menu/thu nhỏ).
10. **Công cụ dev** (chỉ build `ELYMON_DEV_TOOLS` + cờ dòng lệnh): ép xoay ngay, đặt lại timer, dừng timer, chọn bảng gán thử,
    overlay debug (F3) hiện bảng gán region→biome, đồng hồ, vùng bảo vệ. Cờ `--rotation-interval S`, `--rotate-at-frame N`.
    Graphics Preview: trang xem trước chuyển tiếp từng cặp biome.
11. **Hiệu năng ước tính:** shader thêm 1 phép trộn hai bảng gán (rẻ); bộ nhớ giữ hai tập prop trong 6 s (~+7 000 prop);
    sinh lại sinh thái + bake minimap được chia nhỏ trong 60 s. Mục tiêu: không frame nào > 16,7 ms do xoay.
12. **Save (4C):** seed, rotationIndex, thời gian còn lại, pha (bình thường/cảnh báo/chuyển), trạng thái node; sinh thái tái tạo
    tất định từ (seed, index) khi load.

### 15.3 Vấn đề cần chủ dự án chốt trước khi mình sửa code

| # | Vấn đề | Lựa chọn | Đề xuất |
|---|---|---|---|
| R1 | **Azure Coast và biển** — biển + đảo là địa hình cố định ở vùng Đông Nam | A) Coast **cố định** ở vùng có biển, 5 biome còn lại xoay giữa 5 vùng (gồm vùng trung tâm). B) Cả 6 biome xoay; biển giữ nguyên hình nhưng đổi kiểu theo biome mới (biển băng trôi, đầm tối, "biển dung nham"...), còn Coast ở vùng khác chỉ có bãi cát + đầm phá từ các hồ của vùng đó | **A** — giữ bản sắc bãi biển, không có biển dung nham khổng lồ; vẫn đủ yêu cầu "Verdant có thể thành Tundra"… |
| R2 | **Va chạm nước khi xoay** | A) Mọi chất lỏng chặn như nhau, không đổi khi xoay (bỏ băng đi được). B) Giữ băng đi được → phải đẩy người chơi ra khỏi hồ trước khi băng tan, dễ kẹt | **A** (an toàn, đơn giản; băng vẫn có hình băng) |
| R3 | **Tài nguyên ngoài Verdant** — trại có thể nằm ở Tundra/Inferno sau khi xoay | A) Ngay trong 4A: cây/đá chính của mỗi biome là node Wood/Stone với **đúng số liệu node hiện tại** (độ bền, hồi sinh, Gold, EXP); Apple chỉ rơi từ cây Verdant. B) Chờ 4C mới có tài nguyên biome | **A** (nếu không, người chơi mới ở trại không phải Verdant sẽ không có gỗ để chế tạo) |
| R4 | Mỗi lần xoay mọi vùng đều phải đổi biome? | A) Có (hoán vị không điểm cố định, trừ Coast nếu R1=A). B) Cho phép vài vùng giữ nguyên | **A** — thấy rõ "thế giới đã đổi" |
| R5 | Trại / Training Ground / landmark luôn là vùng bảo vệ (không prop rắn, không mob tấn công trong bán kính trại từ 4B) dù biome là gì | — | Có |
| R6 | Thông báo "Discovered" khi biome đổi vị trí | A) Giữ "Discovered" cho lần đầu thấy biome, thêm "Entering <biome>" sau mỗi lần xoay. B) Bỏ discovery | **A** |
| R7 | Ba điểm 4A-2 bạn chưa trả lời: World Map tạm dừng game; sương mù khám phá đặt lại khi New Game (lưu từ 4C); đảo nối bãi cạn | — | Giữ như đã làm |
| R8 | Đồng hồ "Next Biome Shift" cũng dừng khi mở World Map (vì World Map đang tạm dừng game) | — | Có, nhất quán với "pause thật" |

### 15.4 Những gì đã làm ở 4A-2 sẽ đổi khi triển khai rotation

- `Terrain`: trọng số theo region thay vì theo biome; hồ/đầm/ốc đảo/hồ dung nham trở thành "hồ của vùng" (giữ hình, đổi kiểu);
  bỏ băng đi được (nếu R2=A); thêm bảng gán + 2 texture trọng số region cho shader.
- `World`: prop chia thành *địa hình cố định* (đá kê, trại...) và *sinh thái theo vùng* (sinh lại được); node tài nguyên theo
  biome (nếu R3=A).
- Shader: nhận hai bảng gán + `t`. Minimap/World Map: bake lại theo bảng gán.
- Không viết lại `World`/`Terrain`/`CollisionSystem`; giữ toàn bộ art, shader từng biome, âm, scenery.

---

## 16. Báo cáo — nền tảng Dynamic Biome Rotation (2026-11-29, đã duyệt)

**Review chủ dự án 2026-11-29:** "Duyệt rotation".

Chủ dự án trả lời "Duyệt theo đề xuất" cho R1–R8. Cùng nhánh `phase-4a-world-biomes`, **chưa commit**.

### Đã làm
- **Vùng cố định + bố cục.** `Terrain` lưu 6 vùng (số vùng = biome ban đầu; vùng 4 = Đông Nam có biển). `World::AssignmentFor(k)`:
  bố cục 0 = bản đồ gốc; mỗi bố cục sau là hoán vị theo seed, Coast luôn ở vùng biển (R1), 5 biome còn lại đều đổi vùng (R4).
- **Địa hình và va chạm không đổi** (R2): mọi chất lỏng chặn ở cùng ngưỡng; băng chỉ còn là hình (không đi được), dung nham chặn như
  nước sâu. Hồ/đầm/ốc đảo/hồ dung nham là "hồ của vùng", đổi kiểu theo biome đang ở đó.
- **Sinh thái theo vùng:** `World::BuildEcology` (thuần, an toàn đa luồng) dựng prop cho từng vùng theo biome được gán: Verdant dùng luật
  4A-1 (số lượng theo diện tích vùng; bố cục 0 vẫn 175 cây/150 đá/70 khúc gỗ), biome khác dùng bảng scenery (thêm `resource`). Prop tĩnh:
  5 khúc gỗ ở trại, đá kê chỗ lội.
- **Tài nguyên mọi biome** (R3): thông tuyết, cây cổ thụ, cọ, cây cháy → Wood (số liệu node cây); gỗ trôi → Wood (khúc gỗ); đá tuyết,
  sa thạch, đá ven biển, bazan → Stone (số liệu node đá). Táo chỉ rơi từ cây Verdant. Cây/đá biome rung khi chặt, để lại gốc/biến mất và
  mọc lại như node Verdant.
- **Đồng hồ** (`balance.json → world.biomeRotation`: 720 s, cảnh báo 60 s, chuyển 6 s): chỉ chạy bằng thời gian thế giới (dừng ở menu, Pause,
  Settings, Crafting, World Map, cửa sổ thu nhỏ). Khi bắt đầu cảnh báo: bố cục kế tiếp được dựng trên luồng phụ, ảnh minimap cũng bake trên
  luồng phụ.
- **Chuyển tiếp 6 s:** shader trộn bố cục cũ → mới theo một mặt trước noise (cùng mặt trước cho prop): tuyết/cát/tro lan dần, có dải lấp lánh
  dọc mặt trước; prop cũ co/mờ, prop mới mọc lên; hạt, tông ánh sáng, âm nền đổi theo trọng số; âm cảnh báo + âm "shift".
- **An toàn:** prop mới có collider chỉ hiện khi chỗ trống (player, pet, mục tiêu); node đang chặt gần người chơi được giữ tới khi xong hoặc
  rời xa; vùng bảo vệ (trại, Training Ground, 5 landmark) không bao giờ có vật cản mới (R5). Chưa có công trình (4C sẽ thêm vùng bảo vệ quanh công trình).
- **HUD:** "Next Biome Shift mm:ss" dưới nhãn vùng (biểu tượng xoáy, nhấp nháy cam trong 60 s cuối, thanh tiến độ khi đang xoay); banner
  "The world is about to shift!" và "Entering <biome>" (R6, không lộ biome kế tiếp). Minimap/World Map cập nhật khi xoay xong; tên biome trên
  World Map theo bố cục hiện tại.
- **Công cụ dev:** build `ELYMON_DEV_TOOLS` F1 xoay ngay, F2 đặt lại đồng hồ, F4 dừng/chạy đồng hồ, F5 nhảy bố cục kế; F3 hiện số bố cục, pha,
  vùng→biome và vòng vùng bảo vệ; cờ `--rotation-interval S`, `--rotation-index K`, `--rotate-at-frame N`, `--rotation-freeze T`.
  Graphics Preview trang 7: hàng "Biome rotation preview" (khu trại dưới 5 bố cục đầu).

### Thay đổi so với 4A-2 (theo R2/R3)
- Hồ băng/thượng nguồn đóng băng **không còn đi lên được**; dung nham chặn như nước sâu (ngưỡng chung).
- Cây/đá chính của 5 biome **khai thác được** (Wood/Stone, số liệu node cũ). Verdant không đổi.

### Kiểm chứng
- Build Release + Debug 0 lỗi/0 cảnh báo; CTest **870 checks/bản, 0 failures** (+38: bố cục luôn đủ 6 biome, Coast cố định, mọi biome đổi vùng,
  tất định; sinh thái đúng biome, vùng bảo vệ trống, không vật cản trong nước, có Wood/Stone gần trại ở mọi bố cục; va chạm không đổi sau xoay;
  node đang chặt được giữ rồi bỏ; không vật cản mọc lên người chơi; đồng hồ chỉ chạy theo thời gian thế giới; chu kỳ calm→warning→shifting→calm;
  node tài nguyên dựng lại đủ; banner; New Game quay về bố cục 0).
- Ảnh đã xem: `r1_mid` (đang xoay, trại Verdant → Inferno, HUD "The world is shifting..."), `r1_after` (sau xoay, "Discovered: Inferno Highlands",
  đồng hồ 11:59), `r2_preview` (hàng xem trước bố cục).
- Hiệu năng (Release, đi vòng, chu kỳ ép 20 s để lần xoay nằm trong 28 s đo): lần 2 capped **142,3 FPS, frame dài nhất 8,1 ms, 0 frame > 16,7 ms**;
  uncapped 867 FPS, frame dài nhất 13,6 ms. Lần 1 capped có 3 lần khựng cửa sổ > 100 ms (tổng 1,3 s), không lặp lại ở lần 2 và lượt uncapped —
  cùng loại khựng ở bước swap/poll cửa sổ D7 đã ghi, nhưng chưa loại trừ hẳn. Khởi động ~2,2 s (dựng sinh thái bố cục 0).

### Giới hạn
- Chưa nghe âm cảnh báo/xoay mới. Chưa chơi thử một chu kỳ 12 phút thật.
- Mob (4B), công trình (4C), save đồng hồ xoay (4C), boss (4G) chưa có — chỉ chuẩn bị điểm nối (vùng bảo vệ, `ClearCircle`, remap prop).
- Bố cục xoay quanh 5 vùng nên Verdant có thể quay lại trại sau 2 lần xoay (hoán vị ngẫu nhiên theo seed).

---

## 17. Báo cáo 4B-1 — hệ thống Wildlife + 5 loài Verdant + Player Death & Respawn (2026-11-29, chờ duyệt)

Chủ dự án duyệt và yêu cầu commit 4A (`32adebb`), rồi yêu cầu "làm luôn 4B". 4B được chia: **4B-1** (toàn bộ hệ thống, 5 loài
mẫu ở Verdant, chết/hồi sinh, Death Screen) — lượt này; **4B-2** (19 loài còn lại, đòn xa) — chỉ khi chủ dự án yêu cầu.
Thiết kế đầy đủ, bảng số và câu hỏi mở: `docs/WILDLIFE_DESIGN.md`.

### Đã làm
- **Dữ liệu** `data/wildlife.json` + `data/WildlifeDatabase`: 24 loài theo §5 (HP, DEF, đòn, sát thương, tốc độ, tầm phát hiện,
  leash, lãnh thổ, EXP, Gold, tỉ lệ Shard, số tổ, bầy, respawn, cao độ giọng, loài pet thuần hoá thành). 5 loài Verdant bật.
- **Thú hoang = `Unit` loại `Wild`**: pet, skill, status đánh trúng như mục tiêu thường (không đổi combat/skill của pet).
  `UnitSystem::Damage` ghi nguồn (pet / player); status do pet gây cũng tính là pet chạm; danh sách chết trả về cho GameSession.
- **`systems/WildlifeSystem`**: tổ theo vùng, chỉ tồn tại khi vùng hiển thị biome của loài (layout đầu 66 tổ / 107 con); AI 8 trạng thái;
  passive bỏ chạy (nước rút rồi mệt), Wild Fox cắn trả khi bị dồn, neutral đánh trả kẻ đánh nó, aggressive săn và gọi bầy; trại an toàn 900
  (aggressive không chọn mục tiêu trong trại, né trại, bỏ cuộc khi player vào trại; tổ sói ≥ 1700 từ trại); leash/bỏ cuộc + hồi máu khi về;
  đòn Bite và Charge có telegraph; LOD (đầy đủ 2400, thưa 2400–4200, ngủ > 4200); sinh lại ngoài tầm nhìn; **xoay biome**: tổ của biome
  đã rời vùng nghỉ hưu, con đang đánh đánh nốt, con khác rời đi (mờ dần) hoặc biến mất ngoài tầm nhìn, tổ biome mới sinh dần trong 2–30 s.
- **Player đánh thú**: cú vung tay/công cụ trúng thú trước tài nguyên; sát thương = công cụ + Attack Bonus; đẩy lùi nhẹ.
- **Thưởng**: player nhận EXP + Gold của loài (+ Shard theo tỉ lệ) cho mọi con đội hạ; pet kill 100% EXP, assist 60% (pet gây sát thương /
  status, hoặc đang hồi máu/khiên/buff player trong 10 s), không bao giờ cả hai; chữ nổi "+X EXP", "+X ASSIST EXP", "+X Gold".
- **Player Death (Q3)**: đòn thú gây sát thương "lethal" (`Player::TakeDamage(dmg, true)`), hình nộm sparring vẫn không giết được;
  `GameSession::Die()` áp phạt **một lần** (Lv 1, EXP 0, Inventory + Gold 0, mất công cụ), thế giới dừng; `GameState::Dead`;
  `ui/DeathScreen` (YOU DIED, Defeated by …, LOST/KEPT, RESPAWN, SAVE GAME & RETURN TO MENU khoá + tooltip 4C); **Respawn** ở trại,
  HP đầy, pet về cạnh (giữ máu/trạng thái ngất), 5 s bảo vệ, thú đang săn bỏ cuộc.
- **Hình**: 5 rig SVG mới (`tools/gen_wildlife_svg.py` → `assets/svg/pets/wild_*/a/`): Wild Fox (dáng Red Fox C, lông tự nhiên, không
  lửa), Rabbit, Deer (gạc tĩnh `crestMode 2`), Wild Boar (thân thùng, bờm, nanh), Wolf (xám, bờm cổ). Vẽ qua proxy `Pet` mỗi slot, không aura
  nguyên tố; mờ/thu nhỏ khi xuất hiện/rời đi; tư thế gồng khi telegraph; mắt nhắm khi nằm nghỉ; thanh máu + tên chỉ khi bị thương/đánh nhau;
  dấu "!" khi giật mình/lao vào; khói nhẹ khi bị hạ; bụi khi lợn lao.
- **Âm**: 11 recipe tổng hợp (`systems/WildlifeAudio`), mỗi loài một cao độ (`SoundParams::pitch`, `SoundCue::pitch` mới).
- **Dev**: `--spawn-wild id,id…`, `--die-at-frame N` (nhân vật mẫu Lv 8 bị Wolf hạ); Graphics Preview trang 8 "Wildlife (Phase 4B)".

### Không đổi
- Combat/skill/status/AI của pet, số liệu pet, công cụ, tài nguyên, rotation, sparring dummy (không gây chết). Bài test cũ không bật wildlife
  (`SetWildlife` không gọi → không có thú), nên giữ nguyên kết quả.

### Kiểm chứng
- Build Release + Debug 0 lỗi / 0 cảnh báo; CTest **917 checks/bản, 0 failures** (+47 `TestWildlife`: dữ liệu 24 loài, art, âm; tổ đúng
  vùng/biome, xa trại, không trong nước; LOD ngủ; thỏ chạy và bỏ xa; lợn mặc kệ rồi đánh trả có telegraph, gây sát thương, bỏ cuộc và hồi máu;
  sói săn ngoài trại, không vào trại; thưởng kill/assist/không góp sức, Gold, EXP player; sát thương không lethal không giết; chết → phạt đúng,
  một lần, thế giới đứng; hồi sinh ở trại, đầy máu, bảo vệ 5 s; sau xoay biome tổ khớp biome mới, thú cũ rời đi rồi biến mất, chỗ mới có ≥ 30 con).
- Ảnh đã xem (`outputs/4b/`): `wild_ring2` + `wild_crop` (5 loài trong game), `bite_150` (telegraph quạt cắn của sói), `bite_175`
  (-16 trúng player), `hunt` (sói đuổi, "!" đỏ, thanh máu + tên), `death2` (Death Screen đầy đủ), `gallery_wild` (trang Wildlife).
- Hiệu năng Release, đi vòng trong rừng 15 s: uncapped **938 FPS** (p99 1,68 ms, update 0,024 ms), capped **142,4 FPS**, 0 frame > 16,7 ms,
  RAM ~200 MB như trước. Lượt ép xoay biome bằng `--rotate-at-frame`: 140,4 FPS, 2 frame > 16,7 ms (dài nhất 69 ms ở frame kết thúc xoay, phần
  render: minimap vẽ lại đồng bộ vì đường ép xoay của dev bỏ qua 60 s cảnh báo nên không có bản vẽ minimap chuẩn bị sẵn — có từ 4A, xoay tự
  nhiên chuẩn bị trên luồng phụ). Cập nhật AI thú trong frame đó 0,9 ms.

### Giới hạn / chưa làm
- 19 loài còn lại (4B-2), đòn xa Spit/Web. Âm thú/chết/hồi sinh **chưa ai nghe**. Chưa chơi thử dài để cân bằng (mọi số liệu là số thử).
- Pet không tự đánh trả thú đang tấn công (giữ AI pet hiện có) — câu hỏi mở.
- Thú hoang chưa lưu vào save (4C/4H); nút lưu ở Death Screen khoá tới 4C.
- Nhãn "Training Ground" đè panel tài nguyên ở một số góc camera (lỗi cũ, chưa sửa).

---

## 18. Review 4B-1 lượt 2 (2026-11-30, chờ duyệt)

Chủ dự án yêu cầu commit tạm 4B-1 (`24a36e6`), rồi yêu cầu bốn thay đổi. Hai điểm mơ hồ đã hỏi và chủ dự án chọn: bản đồ **diện tích ×2**
(không phải mỗi cạnh ×2), **gấu và hổ ở Verdant, sư tử ở Golden Dunes**.

### Đã làm
1. **Thú passive không chạy khi thấy người** — Rabbit, Deer, Wild Fox đứng yên / đi lang thang kể cả khi player hoặc pet ở sát bên; chỉ chạy khi
   bị tấn công (sát thương hoặc status/khống chế của player hay pet). Cáo hoang vẫn có 50% cắn trả khi bị dồn.
2. **Thú lớn cấp cao** — `bear`, `tiger` (Verdant), `lion` (Golden Dunes) trong `data/wildlife.json`, `elite: true`:
   HP 850–1100, DEF 9–14, sát thương 26–30, EXP 360–420, Gold 16–20, Shard 30–35%; 1 tổ mỗi vùng chuẩn (sói 3, lợn 9), respawn 300 s,
   tổ cách trại ≥ 3000 (`rules.eliteCampDistance`). Gấu vả (Swipe), sư tử cắn, hổ **vồ** (`WildAttack::Pounce`: gồng 0,45 s, lao 3,2 × runSpeed,
   làn cảnh báo). Tên vàng, thanh máu to, luôn hiện. 3 rig SVG mới trong `tools/gen_wildlife_svg.py` (gấu thân tròn bướu vai, móng sáng; hổ cam
   sọc chữ V, đuôi khoanh; sư tử bờm lớn, đuôi chùm), mỗi con một chuyển động.
3. **EXP pet** — kill 100% → **150%**, assist 60% → **90%** EXP của con thú; vẫn không nhận cả hai. Chỉnh được ở `rules.petKillExp/petAssistExp`.
4. **Bản đồ diện tích ×2** — 14 400² → **20 400²**; Verdant bán kính 3700 → 5230. `Terrain::MapScale()` (≈ 1,417) nhân khoảng cách vùng ngoài (biển,
   ao/hồ, landmark, nguồn/cửa sông, đảo, kênh dung nham); số hồ Verdant, ao vùng ngoài, đảo, kênh dung nham, chỗ lội ×2; kích thước giữ nguyên.
   Số prop trong data là "cho 14 400²", `World` nhân theo diện tích nên mật độ không đổi: 351 cây, 301 đá, 145 khúc gỗ, 803 bụi, 10 422 scenery,
   38 hồ/ao, 6 đảo, 6 chỗ lội, 23 762 prop. Tổ thú cũng theo diện tích: 118 tổ / 189 con.
- **Lỗi cũ sửa kèm**: giữa kênh dung nham chỉ sâu 36–42 (< ngưỡng chặn 46) nên đi xuyên được, trái R2; kênh nay rộng hơn (bán rộng 26–72) và chặn đúng.
  Test cũ không bắt được vì đo ở điểm lệch khỏi kênh.

### Không đổi
- AI/combat/skill pet, công cụ, tài nguyên (số mỗi node), rotation (12 phút / 60 s / 6 s), luật chết/hồi sinh.

### Kiểm chứng
- Build Release + Debug 0 lỗi / 0 cảnh báo; CTest **949 checks/bản, 0 failures** (+32: thỏ/hươu không chạy khi player đi tới, chạy khi bị đánh;
  thú lớn hiếm hơn lợn/sói, mạnh hơn, tổ xa trại, hổ vồ; EXP 150%/90%; bản đồ 20 400², lưới 639², diện tích ×2, hồ Verdant ×2, mật độ cây/đá
  giữ nguyên; test đảo và dung nham chặt hơn).
- Ảnh đã xem (`outputs/4b/`): `gallery_wild2` (8 loài, cận cảnh), `beasts` (gấu/hổ/sư tử trong game, làn vồ của hổ, tên vàng),
  `pounce_120`, `map_big` (World Map 20 400²: bố cục như cũ, rộng hơn).
- Hiệu năng Release, đi vòng 15 s: uncapped **965 FPS** (p99 1,51 ms), capped **141,9 FPS**, 0 frame > 16,7 ms; khởi động ~2,4 s; RAM ~217 MB
  (trước ~200 MB).

### Giới hạn
- Số liệu thú lớn là số thử; chưa chơi thử. Âm thú vẫn chưa ai nghe (gấu/hổ/sư tử dùng chung recipe, cao độ trầm hơn).
- Lần xoay biome dựng sinh thái gấp đôi prop trên luồng phụ trong 60 s cảnh báo — chưa đo một lần xoay tự nhiên trên bản đồ mới.
- Sư tử là loài duy nhất ở Golden Dunes cho tới 4B-2.

---

## 19. Phase 4B-2 + tăng EXP (2026-11-30, chờ duyệt)

Chủ dự án duyệt §18 và yêu cầu: tăng EXP cho player và pet (chặt cây, đào đá, hạ thú) vì nhịp độ game hơi lâu, rồi "qua phần tiếp theo" = 4B-2.

### Đã làm
- **EXP** (`data/balance.json`, `data/wildlife.json` rules):

  | Nguồn | Cũ | Mới |
  |---|---|---|
  | Chặt cây / khúc gỗ (mỗi Wood) | 3 | **6** |
  | Đào đá (mỗi Stone) | 5 | **10** |
  | Cho pet ăn (Apple Crossbow) | 25 | **40** |
  | Hạ thú — player | 100% EXP loài | **200%** (`playerKillExp`) |
  | Hạ thú — pet hạ đòn cuối | 150% | **250%** (`petKillExp`) |
  | Hạ thú — pet assist | 90% | **150%** (`petAssistExp`) |

  Ví dụ: một con sói (90) cho player 180 EXP (Lv 1→2 cần 100), pet 225 nếu tự hạ. Đường cong EXP theo cấp không đổi.
- **19 loài còn lại** bật trong `data/wildlife.json` (đủ 27 loài, mọi biome có thú) với rig SVG riêng — chi tiết `docs/WILDLIFE_DESIGN.md` §10.
- **Đòn xa** Spit / Web (`WildlifeSystem::Shot`): gồng có vạch ngắm, đạn bay vẽ riêng (than: lõi nóng viền tối, vệt khói; tơ: đĩa trắng xoay có sợi), tơ làm chậm,
  âm tổng hợp mới `wild/spit`, `wild/web`; thú bắn xa giữ khoảng cách.
- **Elite vùng ngoài** hiếm như gấu/hổ/sư tử; Magma Beetle thành elite thật. Dơi to hơn (bán kính 16 → 20) để cánh đọc được.
- **Tổ thú hung dữ tránh landmark** cuối đường mòn.
- **Graphics Preview trang 8** thành lưới 27 loài (ô lẻ đang đi để xem dáng đi/đuôi).

### Kiểm chứng
- Build Release + Debug 0 lỗi / 0 cảnh báo; CTest **955 checks/bản, 0 failures** (cập nhật: 27 loài bật, mỗi biome ≥ 3 loài, 6 dạng hoang có mặt, art đủ phần bắt
  buộc, 250–700 con; mới: cóc phun than từ xa và giữ khoảng cách, tơ nhện làm chậm; EXP player 200% / pet 250% / assist 150%; cho ăn 40).
- Ảnh đã xem (`outputs/4b/`): `gallery_all` + `zoom_r2a/r2b/r3a/r3b` (27 loài, cận cảnh 2×), `ranged` (cóc phun trúng −16, nhện), `biome_tundra`
  (tuần lộc, gấu Bắc Cực).
- Hiệu năng Release đi vòng 15 s (474 con trên bản đồ): uncapped **795 FPS** (p99 1,95 ms, update 0,046 ms), capped **141,9 FPS**, 0 frame > 16,7 ms; khởi động
  ~2,8–3,1 s (490 sprite); RAM ~218 MB.

### Giới hạn
- Âm thú/phun/tơ chưa ai nghe. Số liệu 19 loài là số thử, chưa chơi thử.
- Chân của nhện/bọ cạp/cua/bọ hung vẽ cố định trong thân (không bước riêng). Dơi bay nhưng va chạm như thú đi bộ (không bay qua nước).
- Thú vùng Inferno (Salamander, Magma Beetle) tối màu trên nền bazan tối — dễ lẫn hơn các biome khác; có thể tăng viền sáng nếu chủ dự án thấy khó nhìn.
- Dạng hoang chưa thuần hoá được (4E).

---

## 20. Phase 4C-1 — vật phẩm, túi đồ, hotbar, cung tên (2026-11-30, chờ duyệt)

Chủ dự án yêu cầu commit 4B-2 (`2169bf8`) rồi "qua nốt phần tiếp theo" = 4C, kèm yêu cầu chạy game test ở màn hình laptop (màn hình mở rộng).
4C lớn nên chia: **4C-1** vật phẩm / túi đồ / hotbar / cung tên (lượt này); **4C-2** công trình (Build Menu B, Spike, Wooden Wall, Windmill,
Storage Chest, vùng bảo vệ công trình khi xoay biome, thú phá công trình); **4C-3** Save Foundation (§14.2). Mỗi phần dừng duyệt.

### Đã làm
- **Màn hình laptop**: cờ `--monitor laptop|primary|N` (laptop = màn hình vật lý nhỏ nhất, ở đây 1920×1200, 344 mm); mọi lượt test/chụp/đo đều dùng.
- **Vật phẩm** (`core/Inventory`, `data/items.json`): 19 vật phẩm, nhóm, stack, ô nhà, mô tả.
- **Túi đồ 33 ô** = hotbar 0–8 + ba lô 9–32 (một vùng chứa); Gold riêng. Công cụ là vật phẩm; quyền sở hữu suy ra từ túi đồ.
- **Hotbar 9 ô** (phím 1–9, click chuột): ô khoá gợi ý (Q7), ô trống = tay không, số đếm, hồi chiêu, thanh lực kéo cung + số tên.
- **Màn hình túi đồ (Tab)** không dừng thế giới: kéo thả / gộp / đổi chỗ, Shift-click, chuột phải chia đôi, Sort, lọc, tooltip, Gold, tab Statistics.
- **Túi đồ trên đất** (Q6): phần dư khi đầy, gộp túi gần, nhặt khi đi qua, mất sau 10 phút.
- **Meat** ăn hồi 30 HP. **Bow** + **Arrow**: chế tạo (Crafting 5 thẻ), kéo/bắn/tên bay/cắm, âm tổng hợp, sát thương tính là đòn của player.
- **Vật phẩm rơi từ thú**: bảng `drops` cho đủ 27 loài (`docs/INVENTORY_DESIGN.md` §5).
- **Chết**: mất mọi vật phẩm, trả lại Apple Crossbow; Death Screen liệt kê vật phẩm mất.
- **Graphics Preview** trang 3: 10 icon mới + túi đồ.

### Không đổi
- Số liệu công cụ, tài nguyên (mỗi nhát), táo, nỏ táo, pet, thú, rotation; phím cũ 1–6 vẫn đúng chỗ (Sword/Axe/Pickaxe/tay không/Apple/Feeder).

### Kiểm chứng
- Build Release + Debug 0 lỗi / 0 cảnh báo; CTest **992 checks/bản, 0 failures** (+37 `TestInventory`: ô nhà, stack 999, gỡ, kéo thả gộp/đổi, Shift-click,
  chia đôi, Sort, đầy túi; ván mới / ô khoá / công cụ vừa chế tạo vào tay / phím 9; ăn thịt; túi đồ rơi, nhặt, hết hạn; cung cần Lv 5, giá, chỉ một,
  tên theo bó, phím 7, kéo đầy, thả bắn đúng một tên, tên trúng thú, hết tên không kéo; hươu rơi thịt, mọi loài có bảng rơi hợp lệ; chết mất đồ giữ nỏ táo).
  Toàn bộ 955 check cũ vẫn đạt sau khi chuyển túi đồ.
- Ảnh đã xem (`outputs/4c/`): `inventory` (túi đồ + hotbar), `crafting` (5 thẻ), `bow_draw2` (kéo cung, tên lắp), `bow_shot` (tên bay),
  `gallery_items` (icon mới).
- Hiệu năng Release đi vòng 15 s: uncapped **779 FPS**, capped **141,7 FPS**, 0 frame > 16,7 ms, RAM ~219 MB.

### Giới hạn
- Âm cung chưa ai nghe. Số liệu (giá cung/tên, sát thương, thịt hồi 30, bảng rơi) là số thử.
- Bảng túi đồ nằm giữa màn hình nên che nhân vật khi mở (thế giới vẫn chạy).
- Vật liệu thú chưa có công thức dùng ngoài thịt — dành cho Shop (4D), thuần hoá (4E), chế tạo sau này.
- Túi đồ trên đất và túi đồ chưa lưu (4C-3). Chưa có nút vứt vật phẩm.

## 21. Phase 4C-2 — Công trình và cài đặt FPS (2026-12-01)

**B** mở Build. Chọn một thẻ rồi di chuột để xem vị trí đặt. Vòng xanh báo có thể xây, vòng đỏ kèm lý do. Chuột trái đặt liên tiếp, chuột phải hoặc Esc kết thúc. Remove cho phép nhấp lên hình công trình để tháo và hoàn 50% chi phí, làm tròn xuống từng loại.

| Công trình | Khi chơi |
|---|---|
| Spike Block | Thú giẫm gai nhận 20 sát thương cơ bản và bị đẩy nhẹ. Mỗi con chịu tối đa một lần trong 0,8 giây trên cả cụm gai. Player và pet đi qua được. |
| Wooden Wall | Chặn di chuyển. Thú hung dữ tiếp xúc có thể cắn sau khi báo đòn. Công trình hết HP sẽ vỡ. |
| Windmill | Cánh quay và tạo 6 Gold mỗi 60 giây trong thế giới, tối đa 4 cối. Thời gian lẻ được chuyển sang chu kỳ kế tiếp. |
| Storage Chest | G mở rương gần nhất trong tầm 112. Nhấp một chồng vật phẩm để gửi hoặc rút. Khi hết chỗ, phần còn dư ở ô nguồn. Khi tháo hoặc phá rương, đồ đang cất rơi vào túi tại chân rương. |

- Dùng tầm xây/tháo 390 và lưới căn 8 đơn vị. Bảng giá, HP, giới hạn, vùng chọn và kích thước nằm trong `data/buildings.json`. Vị trí xây cần nằm trên đất khô và chừa chỗ cho thực thể, tài nguyên, điểm hồi sinh, sân tập và landmark.
- Công trình, HP, đồng hồ cối và vật phẩm trong rương thuộc thế giới hiện tại. Khi xoay biome, vùng sinh cây đá chừa khoảng trống quanh công trình, kể cả công trình vừa đặt trong thời gian cảnh báo. Lưu thế giới xuống đĩa là phần 4C-3.
- Settings → General → Unlock FPS có hiệu lực ngay khi nhấn. Bật sẽ gỡ giới hạn khung hình và VSync của game. Tắt sẽ khôi phục cấu hình cửa sổ. Tệp settings cũ dùng mặc định Off.
- Mã chính nằm ở `src/core/BuildingActions.cpp`, `src/ui/BuildMenu.cpp`, `src/render/BuildingArt.cpp`, các hệ thống va chạm, thú hoang và xoay biome. Cờ xem thử với `--quickstart otter --monitor laptop` gồm `--open-build`, `--sample-buildings` và `--open-chest`.
- Release và Debug đạt 1.015 kiểm tra mỗi bản. Các trường hợp mới gồm tính phí xây, va chạm, rương đầy, gửi/rút, đồ rơi, tử vong, xoay biome, chu kỳ Gold, hồi chiêu gai, đòn cắn công trình và đọc/ghi cài đặt. Trên màn hình Settings của laptop, bộ đếm hiển thị 141 FPS khi khóa và 644 FPS khi mở. Đây là số đọc tại thời điểm chụp.

## 22. Phase 4C-3 — Save/Load cho bản demo (2026-12-01, chờ chơi thử)

Chủ dự án yêu cầu hệ thống Save/Load tối thiểu để phát hành playable demo. Kiểm tra trước: Save Foundation chỉ có
trong kế hoạch (§14.2), code chưa có SaveManager (chỉ `saves/settings.json`) → viết `core/SaveManager` mới, dùng lại
nlohmann JSON và cách ghi tạm của Settings. Chi tiết định dạng, quy tắc và hạn chế: `docs/SAVE_SYSTEM.md`.

- Lưu: Player Level/EXP/HP/vị trí/tên, 33 ô túi (hotbar + ba lô = trang bị), Gold, ô đang cầm, pet (loài, Level,
  EXP, HP, rank Q/E/F/R → Skill Points tính lại, KO), seed, bố cục + index xoay + thời gian còn lại, công trình (vị
  trí, HP), rương, tiến độ cối xay, túi đồ trên đất, sương mù World Map + biome đã khám phá, số lần chết, trạng thái
  chết + báo cáo Death Screen.
- Auto-save 60 s thời gian chơi; Pause: Save Game, Save & Return to Menu; Main Menu: Continue, New Game có cảnh báo;
  Death Screen: nút lưu đã mở + tự lưu ngay sau hình phạt; đóng cửa sổ khi đang chơi cũng lưu.
- `%LOCALAPPDATA%\ELYMON\slot1.json`, version 1 + checksum, ghi nguyên tử (tmp → đọc lại → thay thế), `.bak` là
  save hợp lệ gần nhất, file hỏng/không tương thích dời sang `slot1.corrupt.json` / `slot1.incompatible.json`.
- Không thời gian trôi khi đóng game: cối xay giữ `millSeconds`, đồng hồ xoay giữ thời gian còn lại.
- Lượt dev không ghi save thật trừ khi có `--save-dir`. Cờ mới: `--save-dir`, `--continue`, `--save-at-frame`,
  `--autosave-seconds`, `--open-pause`, `--confirm-new-game`.

Kiểm chứng: Release/Debug **1062 checks/bản, 0 failures** (+70 `TestSaveSystem`: vỏ file, backup, file hỏng/không
tương thích, chụp → ghi → đọc → khôi phục → chụp lại bằng nhau, tổng item không đổi, load lặp không nhân đôi, save lỗi
không nạp nửa vời, save giữa lúc xoay, save khi chết). Chạy game thật (`--monitor laptop`, thư mục save tạm): lưu ở
frame 150 → thoát → `--continue` cho cùng Lv 6, 920 Gold, hotbar, cối xay/rương/gai, đồng hồ 11:59; chết → tự lưu →
Continue mở lại Death Screen với Lv 1/Gold 0; sửa Gold trong file → checksum bắt, nạp backup; file hỏng không backup
→ thông báo ở Main Menu, Continue khoá. Thư mục save thật không bị lượt test nào ghi. Ảnh: `outputs/save/`.
Chưa đo thời gian ghi/Continue riêng; chưa chơi tay phiên dài với auto-save.

## 23. Phase 4E — Thuần hóa sáu loài (2026-12-02, chờ chơi thử)

Từ thay đổi đang dở của Antigravity, đã hoàn thiện luồng kiếm hoặc mua thức ăn, chọn ở hotbar, nhấp vào đúng thú, tích Trust và nhận pet cấp 1 khi Elemental Bond hoàn tất. Thao tác ném có đường bay ngắn, trạng thái nhai và phản hồi bằng âm thanh. Số phần, vùng, giá thử và cách chơi ghi trong [TAMING_DESIGN.md](TAMING_DESIGN.md).

Trong lần xoay biome, thú đã nhận thức ăn ở gần người chơi có thể được cho ăn tiếp dù tổ cũ đã đóng. Khi rời xa, thú của tổ cũ rút đi. Thú đã thuần hóa được lưu theo loài, gồm cả starter. Save v3 đọc được save v1/v2. Phần quản lý và chuyển pet ở 4F.

Release và Debug đạt 1.113 kiểm tra mỗi bản. Các ca thuần hóa bao phủ sáu loài, chọn mục tiêu, sai thức ăn, nhai, Trust, nhận pet, tải lại, save cũ và cho cùng một con cáo ăn qua lần xoay biome. Đã xem ảnh game trên màn hình laptop với chỉ báo, Trust, túi đồ, Shop, Elemental Bond và dạng Spirit. Giá mới, thời gian thuần hóa ngoài tự nhiên và chất lượng năm âm hiệu chờ đánh giá khi chơi.

Đã kiểm tra lại ảnh sau lần chỉnh cuối. Khi cáo nhai phần Berries thứ ba, hình hiển thị một thanh Trust 50% và quả đang bay. Cảnh xem trước chỉ báo với một con cáo, chạy Release không giới hạn FPS trên laptop, đạt trung bình 973,5 FPS trong 120 khung hình được đo. Lượt đo này chỉ đại diện cho cảnh xem trước đó.

## 24. Phase 4F — Pet Collection & Swap (2026-12-02, đã duyệt)

Phạm vi và luật ở [PET_COLLECTION_DESIGN.md](PET_COLLECTION_DESIGN.md). Tóm tắt: màn hình P/` sáu thẻ, Equip Pet với 15 s chờ, thu/gọi theo nguyên tố, tiến độ và cooldown riêng từng pet, đòn còn sót gắn nhãn loài, save v4.

Kiểm chứng: Release và Debug **1159 checks/bản, 0 failures** (+45 `TestPetSwap`: từ chối giữ nguyên trạng thái và đồng hồ, spam, HP/EXP/rank/Skill Point/cooldown qua lại, KO hai chiều, đang dùng skill, tụ R và lướt, nội tại trước/sau, EXP từ đòn còn sót, hỗ trợ, khiên, táo đang bay, chết và hồi sinh, xoay biome, save v4, v3 nhiều pet, trường hỏng). Chạy game với bản sao save v3 của chủ dự án; mã băm save thật giống hệt trước và sau. Ảnh: `outputs/4f/`.

Chưa làm: nghe hai âm, chơi tay phiên dài, xem ở cửa sổ nhỏ (cờ `--window 1280 720` không đổi cỡ ảnh chụp trên màn hình laptop), đo FPS trước/sau.

## 25. Phase 4G — Biome Bosses, Verdant Forest (2026-12-02, chủ dự án duyệt 2026-12-03)

Thiết kế, đòn và số thử ở [BOSS_DESIGN.md](BOSS_DESIGN.md). Làm Brambleback và Ancient Treant theo ảnh lineup rồi dừng.

Thay đổi đi kèm: bãi boss được dọn trống (ít hơn tối đa 4 % cây/đá so với mật độ cũ), không xây trên bãi, đồng hồ xoay biome dừng khi đang đánh boss, vật phẩm mới Heartseed, save v5.

Kiểm chứng: Release và Debug **1212 checks/bản, 0 failures** (+53). Đã xem ảnh trên màn hình laptop: hai boss, làn lao, vòng gai, quét, dậm, làn rễ, log, grasp, vòng nở, fury với lá bay, lộ tim, chết, đền, thanh máu, bản đồ; khoảng 670–930 FPS không giới hạn khi đánh boss. Ảnh: `outputs/4g/`.

Chưa làm: nghe âm, chơi tay trọn trận (độ khó chưa đánh giá), xem cảnh Quills đang bay và dấu Brambleback trên bản đồ, 5 biome còn lại.

## 26. Stamina + Phase 4G Frozen Tundra (2026-12-03, chủ dự án duyệt, commit `0e63559`)

Chủ dự án duyệt hai boss Verdant (commit `ab77472`), thấy "player đánh với boss ko thở nổi, ko thể đi bộ để né chiêu", yêu cầu thêm stamina (chạy nhanh, cấp càng cao càng hao chậm) và làm boss cho biome tiếp theo. Biome tiếp theo theo thứ tự yêu cầu 4G và ảnh lineup là Frozen Tundra.

**Stamina:** Shift khi di chuyển chạy ×1,5; 100 stamina, hao 24/s ở Lv 1, giảm 1,5 %/cấp, sàn 40 %; hồi 22/s sau 0,8 s; cạn thì hụt hơi tới 25. Thanh vàng dưới HP, gợi ý "Shift Sprint" trên thanh phím, bụi chân khi chạy (bụi tuyết ở Tundra). Code: `Player` (`Stamina`, `IsSprinting`, `IsWinded`, `StaminaDrain`), `InputManager` `Action::Sprint`, `config.player`. Cờ dev `--sprint`.

**Boss Tundra:** Rimefang (Sub Lv 20, sói băng: Snow Burrow, Bite, Snowball, Circle khi điên) và Frostwing Dragon (Main Lv 40, gọi bằng Rime Crystal tại Frost Altar; 3 giai đoạn; bay thì chỉ nhận 30 %, Dive đâm đất làm lộ tim băng 4,5 s ×1,6). Chi tiết bảng đòn và thưởng ở [BOSS_DESIGN.md](BOSS_DESIGN.md).

Khung boss mở rộng để biome sau chỉ thêm dữ liệu + file AI: chữ/âm/vật phẩm gọi boss đọc từ `bosses.json`; strike mới (cột băng, mưa băng, cục tuyết, quạt hơi lạnh, cắn, bổ nhào, đâm đất, vuốt, đuôi, vòng băng), strike có `chill` gây Chill 2 s cho người chơi và pet, vết băng (patch Frost) làm mới thay vì chồng, boss có trạng thái bay (`airborne`, `altitude`). Vật phẩm mới Rime Crystal. Save vẫn v5. 25 âm tổng hợp mới, 3 bộ SVG mới (`tools/gen_boss_tundra_svg.py`).

Kiểm chứng: Release và Debug **1260 checks/bản, 0 failures** (+48: `TestStamina`, `TestTundraBosses`). Đã xem ảnh trên màn hình laptop (`outputs/4g_tundra/`): sói lao + vệt băng + quạt cắn, cục tuyết, rồng hạ cánh, thở băng, mưa băng khi bay, khoá làn Dive, GROUNDED + tim lộ, làn cột băng, vòng Nova, Frost Altar, thanh stamina. FPS không giới hạn khi đánh rồng ~800–890.

Chưa làm: nghe âm (bên triển khai không nghe được), chơi tay trọn trận (độ khó và cảm giác chạy chưa đánh giá), bốn biome còn lại. Mọi số liệu là số thử.

**Review (2026-12-03): thay Lunge của Rimefang.** Chủ dự án thấy cú lao giống húc của Brambleback, muốn chiêu mới nhưng vẫn có lúc boss choáng để phản công. Chiêu mới **Snow Burrow**: đào 0,8 s, chui xuống thành ụ tuyết có tinh thể trên lưng nhô lên, đuổi theo con mồi 330/s, quay chậm, tối đa 2,6 s; dưới tuyết chỉ nhận 20 %. Ụ dừng, vòng cảnh báo 0,6 s, vọt lên cắn 66 + làm chậm, rồi **STUCK!** 2,3 s (×1,3); đâm cây/đá/nước/công trình dưới tuyết thì kẹt 3,2 s. Khi điên: ụ nhanh hơn, vòng to hơn, hất 5 cục tuyết, kẹt 1,9 s. Circle giờ kết bằng một lần chui ngắn. Vệt băng làm chậm chỉ còn ở Circle. Thêm `Boss::burrowed`, `StrikeLook::Erupt`, `bossvfx::Furrow`, 3 âm `boss/wolf_dig`, `boss/snow_rumble`, `boss/wolf_erupt`. Release/Debug **1264 checks/bản, 0 failures**. Đã xem ảnh trên màn hình laptop (rừng và Tundra): ụ tuyết + vây băng + rãnh tuyết, vòng cảnh báo, sói kẹt nửa thân + STUCK!. Âm chưa nghe.

**Review 2 (2026-12-03):** chủ dự án thấy sói tự kẹt cả khi đã cắn trúng là "tự huỷ". Nay chỉ kẹt khi vòng nổ **không trúng người chơi**; trúng thì sói rũ tuyết (Recover 0,6 s) rồi đánh tiếp. `BossStrike::hitPlayer` ghi lại đòn nào đã trúng; bước trồi lên chờ đòn nổ xong mới quyết định. Trúng pet không tính. Release/Debug **1265 checks/bản, 0 failures**. Đã xem ảnh cảnh trúng: sói không kẹt, chuyển ngay sang cắn.

## 27. Phase 4G Shadow Woods (2026-12-03, chủ dự án duyệt và yêu cầu commit)

Chủ dự án yêu cầu commit Boss Test (đã commit `fa99c8b`) và "tiếp tục làm 2 boss tiếp theo", thiết kế theo ảnh lineup. Biome tiếp theo theo thứ tự yêu cầu 4G là Shadow Woods: **Duskweaver** (Sub) và **Mycelium King** (Main). Chi tiết bảng đòn và thưởng ở [BOSS_DESIGN.md](BOSS_DESIGN.md).

**Duskweaver** (Sub Lv 20, sói bóng tối tha hoá): Rend (2 vuốt), Web (quạt 5 cục tơ trói chân), Shadow Step (chìm vào đốm tối, đi trong bóng tối, trồi lên cạnh con mồi), Shadow Split (tách thành con thật + 2–3 bóng vây quanh rồi vồ lần lượt; đánh trúng con thật thì REVEALED!, bóng tan, choáng 2,6 s ×1,3; bóng không có bóng đổ là dấu nhận ra). Rơi **Dusk Spore** (vật phẩm mới).

**Mycelium King** (Main Lv 40, vua nấm khổng lồ, dâng Dusk Spore tại Fungal Ring): 3 ổ bào tử cố định quanh bãi, còn ổ thì vua chỉ nhận 40 %; phá hết ổ thì WILTED! (mang lộ 8 s, ×1,6), rồi ổ mọc lại chỗ khác. Lash, Spores (túi bào tử → mây độc), Ring (vòng nấm), Shift (chìm, mạch sáng chạy tới ổ, trồi lên ở đó); giai đoạn 2 thêm Swarm (sporeling nổ), giai đoạn 3 thêm Spiral (xoắn bào tử). Mây độc 10 sát thương/nhịp.

Code: `src/systems/ShadowBosses.cpp` (AI + dáng), mở rộng `BossSystem` (minion, strike gắn minion, ổ cố định `nodeRing`, đạn tơ trói, patch Gloom/Spores, 9 kiểu strike mới), `BossVfx` (Shadow, Spores, Gloomwave, WebSnare), 27 âm tổng hợp mới (`BossAudio`), 3 bộ SVG mới (`tools/gen_boss_shadow_svg.py`: duskweaver, mycelium_king, shadow), `BossRenderer` (sói bóng + bóng phân thân, vua nấm có mũ xoay/ngửa, xúc tu, ổ + mạch sáng, sporeling, Fungal Ring, viền nấm bãi đấu, đốm tối, mây độc, mạch sáng Shift, túi bào tử, viên bào tử, cục tơ), minimap chữ tím. Save vẫn v5.

Sửa lỗi gặp khi viết test: các làn cảnh báo của Web hết hạn đúng lúc hết wind-up và bị xoá trước khi AI đọc chúng (strike cập nhật trước AI), nên tơ không bao giờ bay ra. Nay làn sống thêm 0,1 s, AI biến từng làn thành một cục tơ rồi tắt làn.

Kiểm chứng: Release và Debug **1307 checks/bản, 0 failures** (+42: `TestShadowBosses`). Đã xem ảnh trên màn hình laptop (`outputs/4g_shadow/`): Duskweaver ở rừng và tại Fungal Ring, Shadow Split (3 con), trồi lên từ bóng tối, đốm tối; Mycelium King trồi lên, 3 ổ + mạch sáng, vòng nấm cảnh báo, sporeling mọc từ ổ, xoắn bào tử, chìm xuống khi Shift + vòng trồi lên, WILTED + mang lộ + ổ vỡ; viền nấm bãi đấu. FPS không giới hạn khi đánh vua nấm ~450–580. Real save không bị ghi (slot1.json vẫn 2026-12-02 22:32).

Chưa làm: nghe âm (bên triển khai không nghe được), chơi tay trọn trận (độ khó chưa đánh giá), chưa xem ảnh cục tơ đang bay sau khi sửa lỗi Web (test xác nhận tơ bay và trói), chưa xem icon Dusk Spore trong túi đồ, ba biome còn lại. Mọi số liệu là số thử.

## 28. Phase 4G — Golden Dunes (2026-12-04, chờ chơi thử)

Sandscar Scorpion và Thorn Colossus dùng chung khung boss, bản đồ, khóa xoay biome, lịch hồi sinh, túi đồ và save v5. Định nghĩa nằm trong `data/bosses.json`, AI trong `src/systems/DunesBosses.cpp`, SVG trong ba thư mục `assets/svg/bosses/{sandscar_scorpion,thorn_colossus,dunes}`. Các đòn, cửa phản công và phần thưởng có trong `docs/BOSS_DESIGN.md`, mục Golden Dunes.

Boss Test dùng `--monitor laptop --spawn-boss sandscar_scorpion` hoặc `--monitor laptop --spawn-boss thorn_colossus`. Menu cho chọn pet. Có thể dùng `--boss-move burrow` hoặc `--boss-move quake` để chỉ định chiêu thử đầu tiên.

Release và Debug đạt 1.321 kiểm tra mỗi bản. Test mới kiểm tra ổ boss, vùng trồi lên, thưởng hai loại core, khóa cấp, trừ lễ vật đúng một lần, hoàn lễ vật khi tải lại và ba pha Colossus. Đã xem ảnh của hai boss cạnh player/pet trong Golden Dunes. Độ khó Lv 20/40 và chất âm khi nghe trong trận còn chờ chơi thử.

## 29. Golden Dunes — tinh chỉnh animation và VFX boss (2026-12-04, chủ dự án duyệt và yêu cầu commit)

Chỉ làm lại phần hình của Sandscar Scorpion và Thorn Colossus, giữ thiết kế gốc. Không đổi HP, sát thương, cooldown, tầm, hitbox, phần thưởng, điều kiện triệu hồi, save hay luật chơi. Không đụng boss biome khác. Không thêm âm mới: mỗi đòn vẫn gọi đúng tên âm cũ.

**Cách làm.** Tư thế của hai boss do `BossBrain::DunesPose` (`src/systems/DunesBosses.cpp`) tính mỗi khung, chỉ đọc trạng thái AI, chỉ ghi vào `BossPose` (trường mới `vent`, `veins`, `turn`, `facing`, `flinch`). Hiệu ứng dùng RNG riêng của `EffectsSystem`, không dùng RNG gameplay. Mỗi đòn đi đủ bốn nhịp: chuẩn bị (tư thế + cảnh báo trên đất), tung đòn (đúng lúc sát thương), va chạm, kết thúc (dư âm nằm lại trên đất rồi tan). `BossStrike.linger` (thời gian dư âm, chỉ để vẽ) và `BossStrike.part` (thứ tự đòn con) được thêm vào. Cảnh báo riêng ở `WorldRenderer::DrawDunesWarning`, dư âm ở `DrawDunesAfter`, thân boss ở `DrawSandscar` và `DrawColossus` (`src/render/BossRenderer.cpp`). Hiệu ứng nổ của từng đòn ở `FireDunesStrike` (`src/systems/BossSystem.cpp`). Hàm VFX cát mới trong `src/systems/BossVfx.cpp`: `SandSpray`, `SandBurst`, `RockChips`, `AmberFlash`, `DustSettle`, `SandRing`, `Thorns`, `SandSink`, `Steam`. Hạt cát nằm ở lớp Under nên không che thân boss, player và pet.

**SVG mới** (sinh từ `tools/gen_boss_dunes_svg.py`, nạp lúc khởi động cùng các bộ boss khác): `dunes/slab` (phiến sa thạch), `dunes/amber_shard` (tinh thể hổ phách), `dunes/crack` (vết nứt có mạch hổ phách), `dunes/spine` (chồi gai xương rồng), `thorn_colossus/shutter` (nắp đá che lõi).

**Sandscar Scorpion.**
- Xuất hiện: nằm vùi nửa thân dưới cát; khi trận bắt đầu thì phá cát chui lên, cát bắn vành, vòng cát và bụi lắng (Boss Test giờ cũng thấy cảnh này).
- Đứng, đi, quay: tám chân bước theo nhịp so le, chân đá cát, đuôi đung đưa, khi đứng yên lún nhẹ.
- Trúng đòn: giật lùi và nghiêng.
- Gầm: hai càng giơ cao.
- Pincer: hai càng kéo lùi rồi bập vào theo hình quạt, có vệt kẹp; cát dồn thành ụ dọc hai mép quạt.
- Sand Surge: một gờ cát chạy dọc làn cảnh báo, tới đầu làn đúng lúc gây sát thương; sau đó còn lại một bức tường cát sụt dần.
- Burrow: lún theo từng nấc kèm cát xoáy, chui xuống thành ụ cát có vệt kéo theo; điểm trồi lên có xoáy cát và vết nứt báo trước; khi trồi lên thì cát nổ tung, để lại hố.
- Amber Pulse: đuôi cong lên, ngòi phát sáng; vòng sáng chạy quanh dải nguy hiểm (khép kín là lúc nổ); vạch nhạt ở mép trong chỉ chỗ an toàn; tinh thể hổ phách trồi lên khắp dải rồi lặn xuống.

**Thorn Colossus** (nặng, cổ, chậm):
- Xuất hiện: trồi từ dưới cát lên, vai đội cát chảy xuống, kết thúc bằng tư thế giơ hai tay chữ V, mạch hổ phách sáng.
- Đi: nhấc từng bàn chân, nện đất, thân lắc nhẹ.
- Quay mặt: mặt nạ, tay và thân nghiêng theo hướng nhìn.
- Trúng đòn, gầm, chuyển pha: mạch sáng chạy khắp thân.
- Ancient Quake: hai tay giơ cao rồi nện xuống; vết nứt chạy nối từ vòng này sang vòng kế tiếp, mỗi vòng bật lên ba phiến sa thạch.
- Thorn Bloom: một tay cắm xuống đất; vết nứt tỏa ra; ngọn gai nhú lên ở từng vòng; mũi tên chỉ lối thoát ở cánh hoa bị khuyết; khi nổ thì gai và xương rồng mọc lên.
- Sun Hammer: tay giơ lên, nắm đấm rực cam, vòng ngắm khoá vào mục tiêu; đập xuống tạo vòng sóng giữa tâm, đá văng, bụi và vết nứt.
- Sandstorm: hai tay quét rộng; mỗi làn có hai lớp vệt cát (lớp xa mờ, lớp gần đậm) chạy theo hướng làn; hành lang giữa các làn vẫn nhìn rõ.
- Awakening: ánh sáng chạy từ lõi qua các mạch tới tay, các tia sáng bò trên đất ra tới từng vành; vòng sáng khép kín trên mỗi vành báo đúng lúc vành đó nổ; mỗi lần nổ thân nhún xuống, mạch lóe, tinh thể trồi lên ở dải vừa nổ.
- Lõi mặt trời: ba chấm dưới lõi đếm chiêu (sáng 1, 2; tới chiêu thứ ba thì chấm cuối nhấp nháy và nắp đá rung, hé khe nóng). Khi lõi mở, hai nắp trượt sang hai bên, lõi lộ ra, hơi nóng bốc lên, cả ba chấm sáng; lúc hết giờ hai nắp khép lại.

**Cờ dev mới** `--fixed-step`: mỗi khung đúng 1/60 s để ảnh `--shot-frame` rơi đúng thời điểm (chỉ ảnh hưởng lượt chạy có cờ).

**Kiểm chứng.** Release và Debug build sạch; CTest 1.321 kiểm tra mỗi bản, 0 lỗi (không đổi test vì không đổi gameplay). Ảnh chụp trên màn hình laptop (`--monitor laptop --fixed-step`) nằm trong `outputs/4g_dunes_fx/after/`: lúc boss xuất hiện (`scorp_entry_*`, `col_*`), lúc ra chiêu và khi chiêu kết thúc (`pin_*`, `surge_*`, `burrow_*`, `amber_*`, `quake_*`, `thorn_*`, `ham_*`, `storm_*`, `wake_*`), trạng thái lõi (`vent_750`/`vent_1200` mở, `vent_1050` đóng 2/3, `vent_1140` sắp mở). Đã đọc lại từng ảnh; đã sửa các chỗ thấy trong ảnh (hạt cát quá dài che thân, ụ cát giống lá cây, ụ khi Colossus trồi quá to, phiến Quake quá nhỏ, vầng sáng búa ngả xanh, gai Thorn quá dài, vòng Awakening phủ trắng cả player).

**Còn mở.** Chưa chơi tay để cảm nhận nhịp và độ dễ đọc khi di chuyển thật. Âm thanh không đổi nhưng chưa nghe lại cùng hình mới. Chưa đo FPS riêng; trong lượt chụp không giới hạn FPS thấy khoảng 250–550 FPS ở cảnh nhiều hiệu ứng (khung chụp có lúc báo rất thấp vì đang ghi file). Một điểm ghi nhận, không đổi: Burrow đặt trạng thái chui xuống ngay khi bắt đầu, còn hình lún mất 0,4 s; nếu muốn khớp tuyệt đối phải đổi thời điểm trong AI, cần chủ dự án duyệt.

## 30. Phase 4G — Azure Coast (2026-12-04, chờ chơi thử, chưa commit)

Chủ dự án yêu cầu "Làm tiếp 2 boss Azure Coast". Hình dựa theo ảnh minh hoạ chủ dự án gửi: Reefbreaker là cá đuối xanh ngọc, mắt và vân phát sáng cyan, bụng trắng; Abyssal Kraken là bạch tuộc xanh đen khổng lồ với vân rune cyan. Hai boss dùng chung khung boss, khóa xoay biome, lịch hồi sinh, túi đồ và save v5. Không đụng boss của biome khác, không đổi số liệu chung.

**Code.**
- Dữ liệu: `data/bosses.json` (`reefbreaker`, `abyssal_kraken`; mọi số là số thử), vật phẩm mới `abyssal_conch` (`core/Inventory`, `data/items.json`). Trường mới `tentacles` → `BossDef::severs` (số xúc tu phải cắt).
- AI: `src/systems/CoastBosses.cpp` (`BossBrain::Coast`, `CoastAttack`, `UpdateTentacles`, `Pull`, `CoastPose`, `BossSystem::SeverTentacle`). Xúc tu là `BossMinion` loại `Tentacle` (Unit BossPart, `ownerUnit = -1`: đánh xúc tu không tính là đánh Kraken).
- VFX: `src/systems/CoastVfx.cpp` (`Splash`, `Foam`, `WaterRing`, `Bubbles`, `InkCloud`, `Spout`, `CoastImpact`). Hạt nước dùng RNG riêng của `EffectsSystem`.
- Hình: `src/render/CoastBossRenderer.cpp` (thân cá đuối xoay theo hướng, Kraken đứng thẳng trong hồ có mép nước che phần dưới, xúc tu vẽ thành dải đốt có giác hút, hồ nước, vành san hô, cảnh báo và dư âm riêng từng chiêu, vũng mực, đạn mực bay vòng cung).
- SVG: 11 file trong `assets/svg/bosses/{reefbreaker,abyssal_kraken,coast}` sinh từ `tools/gen_boss_coast_svg.py` (thân, cánh, đuôi cá đuối; mũ, mặt, mắt Kraken; bàn thờ, san hô, vũng mực, cục mực, icon Abyssal Conch).
- Âm: 21 recipe tổng hợp mới trong `src/systems/BossAudio.cpp`.
- HUD: Kraken hiện "Tentacles" với ba chấm (cyan = đã cắt). Minimap: dấu bàn thờ màu cyan ở Coast; sửa luôn dấu bàn thờ Golden Dunes từ xanh lá sang hổ phách.
- `--boss-hit <frame> -1` với Kraken cắt các xúc tu đang trồi.
- Tidal Altar cần player Lv 40 như Ancient Altar (`summonLevel` 40).

**Kiểm chứng.** Release/Debug **1343 checks/bản, 0 failures** (+22 `TestCoastBosses`): định nghĩa, chỉ cá đuối tự xuất hiện ở Coast, Breach đáp đúng điểm đánh dấu và BEACHED ×1,3, Wave 4 dải, Undertow có vùng hút, thưởng một lần, bàn thờ từ chối Lv 39, trừ một Conch, từ chối dâng trùng, tải lại giữa trận trả Conch, Kraken đứng yên trong hồ và nhận 40 %, xúc tu là mục tiêu riêng, cắt 3 thì SURFACED ×1,6, GĐ2 Whirlpool, GĐ3 Tsunami có lối an toàn, Kraken trả thưởng đúng một lần. Ảnh ở `outputs/4g_coast/` (xem trên màn hình laptop): cá đuối trong hang, Wing Slam, Breach + BEACHED, Kraken trong hồ, xúc tu trồi và quật, cắt 2/3 xúc tu, mực, Whirlpool, cảnh báo Tsunami.

**Còn mở.** Âm chưa nghe. Độ khó chưa chơi tay: player Lv 50 đứng yên trong Boss Test chết sau khoảng 25 s trước Kraken. Chưa chụp được cảnh SURFACED (cần cắt đủ 3 xúc tu trong một lượt chụp; test đã kiểm tra logic).

## 31. Buff boss theo biome + trang bị Player/Pet (2026-12-05, chờ chơi thử, chưa commit)

Chủ dự án báo lỗi Mycelium King kẹt dưới đất và yêu cầu buff boss của năm biome đã làm (né quá dễ khi có stamina, chạy nhanh, Lv 50), đồng thời thêm DuckFeed Boots, Serpent Fang, Pet Float và hai thẻ Player Equipments / Pet Equipments trong Tab. Azure Coast round trước (§30) cũng chưa commit nên gộp chung.

**Sửa lỗi.** Phá ổ bào tử cuối khi King đang Shift dưới đất: King choáng nhưng vẫn ở trạng thái chìm, không nhận sát thương, lặp lại ở các lần sau. `BossSystem::BreakNode` nay bỏ cờ `burrowed/airborne` trước khi vào WILTED!. Giáp hổ phách vỡ cũng làm như vậy.

**Buff** (chi tiết `docs/BOSS_DESIGN.md` mục "Buff boss + hiệu ứng nguyên tố"):
- Hệ thống chung `BossSystem::Afflict`: độc, choáng (có miễn choáng 1,4 s sau mỗi lần), stack băng → FROZEN!, trói dây leo. Trường dữ liệu theo từng chiêu.
- Verdant: Ancient Treant trói player và pet (0,8–1,3 s). Brambleback giữ nguyên.
- Shadow Woods: mọi chiêu gây độc. Duskweaver thêm Venom Spit, King thêm Rot Bloom; thêm hạt độc, mây độc.
- Golden Dunes: mọi chiêu gây choáng. Scorpion thêm Sting Barrage. Colossus đi nhanh hơn (65 → 95), thêm Rush và Leap, khoác Amber Armor 12 % HP mỗi lần chuyển giai đoạn.
- Frozen Tundra: mọi chiêu cộng stack băng, đủ 4 thì đóng băng 1,6 s.
- Azure Coast: hai boss dời ra biển (Terrain `BuildSeaSites`, va chạm `CollisionSystem::Mode::Sea`), hồi máu 0,6 %/s và 0,35 %/s, Reefbreaker thêm Spouts, BEACHED! → DAZED!.

**Trang bị** (chi tiết `docs/INVENTORY_DESIGN.md` §8): Player Equipments (Helmet, Armor, Boots, Accessory) và Pet Equipments (Armor, Collar, Accessory). DuckFeed Boots 150 Gold, Pet Float 200 Gold, Serpent Fang 1000 Gold + 50 Fang. Va chạm mới `Walker` (nước là đất, dung nham và biên vẫn chặn). Save vẫn v5.

**Sửa thêm khi kiểm chứng.**
- Player hồi máu bị nhân giảm hồi máu hai lần (`Player.cpp`).
- Death Screen tràn chữ khi túi đồ dài: nay xuống dòng trong cột (lỗi có từ trước).
- Continue bản lưu: pet không đi được trên nước sau khi tải. `SyncGear` nay chạy cuối `RestoreSave`.
- Độc ban đầu quá mạnh (player Lv 50 đứng yên chết rất nhanh) → chỉnh còn 4/s mỗi stack, tối đa 4 stack.

**Code.** Mới: `src/systems/ElementBossVfx.cpp`, `tools/gen_gear_svg.py`, `assets/svg/items/`. Sửa: `data/bosses.json`, `data/economy.json` (file được ghi lại nhiều dòng), `data/items.json`, `BossSystem`, `ShadowBosses`, `DunesBosses`, `CoastBosses`, `VerdantBosses`, `BossAudio` (5 âm), `BossRenderer` (Colossus trên không), `Terrain` (biển, `WalkerFree`, `SeaFree`), `CollisionSystem`, `Inventory`, `InventoryScreen`, `ItemIcon`, `ShopMenu`, `HUD` (thanh máu: Amber Armor, Regen / Healing -70%), `DeathScreen`, `SessionSave`, `GameSession`, `BossActions` (`DevWaterGear`), `Player`, `Pet`, `PetController`, `EquipmentSystem`, `UnitSystem`, `Minimap`. Cờ dev mới `--inventory-tab N`, `--water-gear`.

**Kiểm chứng.** Release/Debug **1395 checks/bản, 0 failures** (+52): test tái hiện lỗi King (Shift → phá ổ → không còn chìm, choáng, nhận sát thương ×bonus), `TestBossBuffs` (dữ liệu từng biome, chỗ ngoài biển, mặc/tháo trang bị, tốc độ trên nước, pet theo ra biển, save giữ trang bị, chết mất đồ player giữ đồ pet, giá cửa hàng và Fang, từng loại hiệu ứng trên player/pet, miễn choáng, độc xuyên khiên, hồi máu và Decay, Serpent Fang gây Decay, Amber Armor và vỡ giáp, Leap trên không, các chiêu mới chạy được). Ảnh ở `outputs/buff/` (màn hình laptop): thẻ trang bị player/pet, cửa hàng, hai boss biển ngoài khơi với Boots + Float, chữ Regen của Kraken, Frost 3/4 và FROZEN!, STUNNED!, Poison x4, Colossus nhảy và thanh AMBER ARMOR, Reefbreaker DAZED! và Spouts, Sting Barrage, Rot Bloom (mây độc, Poison x4), Death Screen xuống dòng.

**Còn mở.**
- Âm chưa nghe.
- Độ khó chưa chơi tay. Trong Boss Test, player Lv 50 đứng yên trước King chết sau khoảng 7 s giao chiến.
- Khiên Amber Armor trên thân Colossus vẫn dùng bong bóng khiên chung màu xanh nhạt; chỉ thanh máu có màu hổ phách.
- Chưa chụp rõ dây leo Treant quấn player (test đã kiểm tra Root).


## 32. Chỉnh sau chơi thử: Colossus Leap, Execution Cleaver, vị trí boss biển (2026-12-05, chờ chơi thử, chưa commit)

Chủ dự án thấy Thorn Colossus sau buff hơi quá mạnh, muốn thêm vũ khí khắc chế giáp và dời hai boss Azure Coast ra ngoài khơi xa theo hai vùng đã khoanh. Các boss khác giữ nguyên.

**Colossus Leap.** Tối đa một lần mỗi giai đoạn (1–3 lần một trận, `Boss::leaps` trong `DunesBosses.cpp`), hồi chiêu 9,5 → 20 s. Sát thương và vùng đập không đổi.

**Execution Cleaver** (`ItemId::ExecutionCleaver`, số thử): 1200 Gold + 40 Chitin ở cửa hàng; sát thương 180, chém 1,1 lần/s, tầm +10. Mỗi đòn cộng một stack Armor Crush trên mục tiêu (`Unit::crush`, giảm 10 % defense mỗi stack, tối đa 6 = 60 %, mất sau 6 s); đánh vào khiên mạnh hơn 10 %/stack; phá khiên → SHIELD SHATTERED!, đủ 6 stack → ARMOR CRUSHED!. Chữ "Armor -N%" trên đầu mục tiêu và bên trái thanh máu boss. Hiệu ứng tia lửa sắt, mảnh giáp, quầng đỏ lớn dần (`bossvfx::ArmorCrush`, `ArmorShatter`). Âm `item/crush_stack` (cao dần mỗi stack), `item/armor_shatter`. Hình lấy cảm hứng ảnh mẫu của chủ dự án nhưng vẽ mới: rìu chiến lưỡi trăng khuyết thép xanh bạc, móc ngược phía sau, khung xương có đá đỏ, cán sắt quấn đai (`tools/gen_gear_svg.py` → `execution_cleaver.svg`, `execution_cleaver_held.svg`). Boss Test Colossus cầm sẵn Cleaver.

**Boss biển.** `Terrain::BuildSeaSites` chỉ chọn chỗ nước mở xung quanh (vòng 600 và 1100 đều là biển, cách đảo ≥ bán kính + 1200, cách landmark ≥ 2000). Kraken: mép đông xa nhất của vùng nước sâu (góc đông nam bản đồ, cách biên ≥ 1200). Reefbreaker: phía tây xa của dải biển phía nam, lùi 1000 khỏi chỗ tây nhất để không sát bờ Inferno. Biển nhỏ thì dùng chỗ nước mở gần nhất như cũ.

**Kiểm chứng.** Release/Debug **1403 checks/bản, 0 failures** (+8): Leap ≤ 1 ở GĐ1 và ≤ 3 cả trận, hồi chiêu 20 s; Cleaver mạnh hơn và chậm hơn kiếm; mỗi đòn +1 stack, tối đa 6; 6 stack giảm 60 % giáp; phá được khiên; stack hết sau 6 s; giá cửa hàng; Colossus test có Cleaver. Test vị trí biển cũ vẫn đạt (nước biển, cách nhau ≥ 2600). Ảnh `outputs/cleaver/` (màn hình laptop): đánh Colossus bằng Cleaver (tia lửa, "Armor -40%", thanh máu "Armor -60%"), Cleaver trên tay, icon trên hotbar, cửa hàng, World Map hai vị trí mới, Kraken và Reefbreaker giữa biển mở.

**Còn mở.** Âm chưa nghe. Chưa chụp được cảnh SHIELD SHATTERED / ARMOR CRUSHED (test đã kiểm tra). Tần suất Leap trong trận thật chưa chơi tay.

**Bổ sung (2026-12-05, cùng lượt): EXP assist của pet hỗ trợ.** Chủ dự án thấy Otter (Water) và Pangolin (Earth) thiệt vì vai trò hỗ trợ hiếm khi hạ đòn cuối. Nay pet hệ Water/Earth (cả dạng Mythical Tidal/Quake) nhận EXP assist bằng EXP hạ đòn cuối: thú hoang 250 % (thay 150 %), boss `petExp` đủ (thay 60 %). Pet khác giữ nguyên. Chữ nổi vẫn ghi "ASSIST EXP". Code: `GameSession::SupportPet()`, `GrantPetKillExp`. Test +3 (Red Fox không phải pet hỗ trợ; Otter và Pangolin assist = EXP hạ đòn cuối). Release/Debug **1406 checks/bản, 0 failures**. Không đổi hình/âm.

## 33. Bơi qua sông/biển, nghẹt thở ở biển sâu, băng trơn (2026-12-05, chờ chơi thử, chưa commit)

Chủ dự án yêu cầu: không có đồ chân vịt thì qua sông/suối bị chậm 80 % (bơi); biển chỉ lết ra được tới vùng nước hơi sâu, ra vùng xanh đục thì nghẹt thở (10 bong bóng, mỗi quả 1 s, hết thì player và pet trừ Otter mất máu); sông/hồ đóng băng ở Tundra đi lên được nhưng trơn.

**Va chạm.** Player và pet luôn dùng `CollisionSystem::Mode::Walker` (bỏ `WalkMode`): nước không chặn nữa, chỉ dung nham và biên thế giới. Thú hoang, boss, công trình giữ luật cũ. Luật R2 (xoay biome không nhốt ai) vẫn đúng vì nước nào cũng bơi được.

**Bơi.** `GameSession::FootingAt`: qua vạch lội cũ (`Free` < 0, sâu hơn ~46) ở mọi nước không phải băng/dung nham thì tốc độ ×0,2, chuyển dần trong ~14 đơn vị. Chỗ lội, bãi cạn, mép nông vẫn đi bộ. DuckFeed Boots / Pet Float không chậm. **Otter bơi đủ tốc độ** (tôi tự chọn vì Otter là pet nước và không nghẹt thở; đổi lại dễ nếu chủ dự án muốn Otter cũng chậm). Vào nước: âm `water/splash` + bọt nước; khi bơi: gợn sóng, vệt nước sau lưng, lớp nước phủ thân và đường bọt quanh viền.

**Nghẹt thở.** Biển sâu = `Water` > 340 (`Terrain::kSeaDeep`, đúng dải màu xanh đục cuối của shader biển). Player: 10 bong bóng trên HUD (trên chữ Level), mất một quả mỗi giây (âm `water/bubble_pop`), quả đã vỡ còn vòng mờ; hết thì "DROWNING!" nhấp nháy, thông báo "You are drowning!", mất 8 % HP tối đa mỗi giây (2 nhịp/s, bỏ qua giáp và khiên, chữ số xanh nhạt), có thể chết với dòng "Drowned in the deep sea". Lên chỗ không sâu thì hồi 4 bong bóng/s. Pet (trừ Otter): hàng bong bóng nhỏ trên đầu, cùng luật, hết máu thì ngất ("ran out of air!"). Không áp dụng khi đi trên nước bằng đồ. Hồi sinh: đầy hơi.

**Băng.** Nước ở vùng đang là Tundra (`LiquidAt` = Ice): đi lên được, tốc độ giữ nguyên, độ bám ×0,1 (gia tốc 16 → 1,6): khởi động chậm, đổi hướng và dừng đều trượt; bụi tuyết bắn sau lưng khi trượt. Áp dụng cho cả pet.

**Cờ dev.** `--view swim|sea|deepsea|ice` (chỗ nước loại đó gần trại nhất).

**Kiểm chứng.** Release/Debug **1421 checks/bản, 0 failures** (+15): tốc độ bơi 20 %, đồ nước/Otter đủ tốc độ, đất khô đủ tốc độ, băng trơn, biển gần không mất hơi, biển sâu mất hơi (không khi có đồ / Otter), player bơi qua sông còn ~20 % quãng đường, trượt tiếp trên băng sau khi buông phím (đất khô dừng hẳn), 9 s chưa mất máu, 11 s mất máu, pet thường cũng mất máu, lên bờ hồi đầy hơi, chết đuối ghi "the deep", Otter không bao giờ hết hơi; test cũ "biển đẩy player về bờ" đổi thành bơi ra được. Ảnh `outputs/swim/` (màn hình laptop): bơi trong hồ Verdant, bơi ở biển gần, biển sâu còn 4 bong bóng, biển sâu hết hơi (DROWNING!, -4 HP), đứng trên sông băng Tundra. Đợt đầu lớp nước phủ trông như quả cầu kính, đã làm mềm lại.

**Còn mở.** Âm chưa nghe. Chưa chụp được bụi tuyết lúc trượt (cần di chuyển). Cảm giác trượt và tốc độ bơi chưa chơi tay.

**Sửa sau chơi thử (cùng ngày): sinh vật đi trên băng.** Chủ dự án thấy Snow Wolf đuổi tới mép hồ băng thì dừng. Thú hoang, boss, minion giờ di chuyển bằng `Terrain::MoveFree`: như `Free` nhưng ở vùng đang là Frozen Tundra chỉ biên thế giới chặn (mọi nước ở đó là băng). Dùng cho va chạm `Mode::Ground`, lái hướng và chọn chỗ đi lang thang của thú, cú vồ, các kiểm tra di chuyển trong file AI boss. `Free` giữ nguyên cho sinh tổ, đặt prop, chọn chỗ boss phụ (không mọc gì trên băng, vì băng tan khi biome xoay). Sinh vật không bị trơn trên băng. Test +3 (va chạm trên băng, nước thường vẫn chặn, Snow Wolf đuổi ra giữa hồ băng 208 đơn vị). Release/Debug **1424 checks/bản, 0 failures**. Ảnh `outputs/swim/ice_wolves.png`: hai Snow Wolf cắn player giữa sông băng.

## 34. Phase 4G — Inferno Highlands: Cindermaw + Infernal Dragon (2026-12-06, chờ chơi thử, chưa commit)

Chủ dự án yêu cầu hai boss cuối của 4G ở Inferno Highlands. Thiết kế, chiêu và số liệu: `docs/BOSS_DESIGN.md` mục Inferno Highlands. Không viết lại Boss System, không đổi gameplay mười boss cũ.

**Gameplay.** `src/systems/InfernoBosses.cpp` (một file AI như các biome khác, `BossBrain::Inferno` + `InfernoPose`). Khung chung chỉ thêm phần cần thiết: trường `burn` cho chiêu/strike/shot/patch, trạng thái Bỏng (4/s mỗi stack, 4 s, tối đa 3 stack, bỏ qua giáp) trong `BossSystem::Afflict`, 12 `StrikeLook` mới, đạn `Coal`/`Meteor`, vũng `Lava`. Vật phẩm mới **Inferno Heart** (`data/items.json`, `ItemId::InfernoHeart`). Boss Test của Inferno đặt player cạnh hang Cindermaw như Dunes/Coast (`BossActions.cpp`). Minimap tô bàn thờ Inferno màu cam.

**Cân bằng (số thử).** Đo bằng một bài chẩn đoán tạm (player đứng yên cạnh bàn thờ, tự hồi máu, 36 s) rồi gỡ khỏi test: Frostwing ~17,7 sát thương/s, Thorn Colossus ~19,3/s, Infernal Dragon lúc đầu ~26,3/s, sau khi chỉnh còn **~24,3/s** (cao hơn Colossus ~25 %, hợp với boss cuối). Đã chỉnh: Bỏng 5 → 4/s mỗi stack, Claw 98 → 92, Breath 26 → 20 mỗi nhịp, dung nham 10 → 8, `artRadius` 236 → 220, thiên thạch không còn dồn hết vào mục tiêu (viên đầu vào mục tiêu, cứ viên thứ ba quanh mục tiêu, còn lại khắp bãi). Cindermaw hạ người đứng yên trong ~25 s như Sandscar Scorpion.

**Hình.** `tools/gen_boss_inferno_svg.py` sinh 23 SVG: `assets/svg/bosses/cindermaw/` (6 phần), `infernal_dragon/` (10 phần: thân, gai lưng, lõi, tấm giáp ngực, cổ, đầu, cánh, chân, đuôi, mũi đuôi), `inferno/` (bàn thờ, vũng dung nham, than, thiên thạch, đá magma, vết nứt, icon Inferno Heart). `src/render/InfernoBossRenderer.cpp` vẽ bãi đấu (đá bazan, lỗ phun, viền), vũng dung nham sủi bọt, cảnh báo và dấu sau đòn cho từng chiêu, than và thiên thạch (vệt lửa), Cindermaw (chân đi chéo cặp, đuôi uốn, ổ magma khi ngủ, vòng OVERHEATED), rồng (khe nứt khi trồi lên, chân theo đòn, ba đốt đuôi + chuỳ, cánh theo tư thế với mép cháy, tấm giáp ngực mở theo `vent`, cổ dài, mắt vàng, vòng lõi lộ). VFX `src/systems/InfernoVfx.cpp`: than hồng, tro, tia lửa, sóng nhiệt, hơi nước, đá vỡ, lửa phun từ hàm. Hiệu ứng đi qua `EffectsSystem` nên theo VFX Quality; rung màn hình qua `Shake` nên theo Settings Shake.

**Âm.** 26 âm tổng hợp mới, `src/systems/InfernoAudio.cpp` (danh sách ở `docs/AUDIO_ASSET_MANIFEST.md`). Phát qua `AudioSystem` nên theo Volume. Bên triển khai chưa nghe.

**Kiểm chứng.** Release/Debug **1452 checks/bản, 0 failures** (+28, `TestInfernoBosses`): dữ liệu, tier, cỡ hình, vật phẩm gọi boss và rơi, chuẩn bị ≥ 0,6 s, mọi đòn gây Bỏng, vảy giảm sát thương; chỉ Cindermaw tự xuất hiện, hang trong biome, tới gần thì thức; Magma Charge (làn, lao, vệt dung nham, OVERHEATED ≥ ×1,29); Coal Barrage ≥ 9 cục; Burning Ground ≥ 4 chỗ phun + vũng; Infernal Roar nổ + vòng, player bị Bỏng; thưởng Cindermaw trả một lần; bàn thờ từ chối Lv 39, gọi ở Lv 40 và tốn Heart, không gọi rồng thứ hai, lưu giữa trận trả Heart; rồng nhận 65 %, Breath cảnh báo + ≥ 6 nhịp, lõi lộ ×1,6; Dominion 2 góc + ≥ 10 ô ngập + vũng ≥ 6 s; Meteors ≥ 7; Wrath đuôi + cánh; lên GĐ2, GĐ3; Cataclysm bay, lao, đáp lộ lõi; thưởng rồng trả một lần. Build không cảnh báo.

**Ảnh** (`outputs/inferno/`, màn hình laptop, `--fixed-step`): Cindermaw ngủ, đánh, Coal Barrage, OVERHEATED sau Magma Charge; rồng trồi lên, Infernal Breath (lửa ra từ hàm), Lava Dominion, Cataclysm, CORE EXPOSED (tấm giáp mở); Inferno Altar với yêu cầu "Requires player Lv 40"; túi đồ trong Boss Test; ảnh so cỡ với Frostwing, Colossus, Scorpion, Reefbreaker. Đã sửa sau khi xem: vệt lửa Breath dài ~1000 px, lửa xuất phát từ thân thay vì hàm, than/thiên thạch vẽ quá nhỏ.

**Còn mở.** Âm chưa nghe. Số liệu chưa chơi tay. Chưa xem trên VFX Quality thấp.

## 35. Phase 4H — mở rộng bản đồ ×2 mỗi chiều + QA (2026-12-06, chờ chơi thử, chưa commit)

Chủ dự án yêu cầu Phase 4H: bản đồ gấp đôi chiều rộng và chiều cao, giữ 6 biome, phân bố lại nội dung, rồi QA và sửa lỗi. Không thêm boss/biome.

**Mở rộng.** `data/balance.json`: `world.width/height` 20 400 → **40 800**, `terrain.verdantRadius` 5230 → **10 460** (đúng 3700 × `MapScale()`). Hệ thống co giãn có sẵn từ lần ×2 diện tích (§18) lo phần còn lại: khoảng cách vùng ngoài, đường mòn, landmark, số hồ/đảo/kênh dung nham/chỗ lội nhân theo `MapScale()`/`AreaScale()`; kích thước hồ, sông, đảo giữ nguyên nên thế giới rộng ra chứ không phóng to. Kết quả: 1397 cây, 1199 đá, 565 khúc gỗ, 3197 bụi, 41 713 scenery, **94 307 prop**, 141 hồ/vũng, 14 đảo, 8 chỗ lội. Lưới địa hình 1276², texture nền 24,8 MB. World Map giữ bố cục cũ theo tỉ lệ (ảnh `map_v1.png` so `map_old.png`).

**Thú hoang.** `WildlifeSystem::BuildNests` kẹp hệ số tổ mỗi vùng ở 4 nên trên bản đồ mới mật độ chỉ còn một nửa. Nâng kẹp lên **12**: 1180 tổ / **1991 con** (cũ 283 / 474), cùng mật độ. LOD có sẵn nên chi phí cập nhật không đổi (`update_ms` 0,05–0,07). Tổ mới **không đặt trong bãi boss** (bán kính `kBossArenaClear` + lãnh thổ loài): trước đó heo rừng, hươu đứng ngay mép bãi Ancient Treant.

**Boss.** 6 bàn thờ Main Boss và 6 hang Sub Boss đều tìm được chỗ (Tidal Altar và hang Reefbreaker ngoài biển sâu). Boss Test Treant, Kraken, Infernal Dragon chạy đúng trên bản đồ mới.

**Bản lưu.** Save giờ ghi `world.width/height`. Save cũ không có hai khoá này được coi là bản đồ 20 400: người chơi, công trình, túi đồ dời theo trại (+10 200, +10 200). Công trình rơi vào nước, bãi boss, landmark, Training Ground hoặc chồng nhau được dời ra chỗ hợp lệ gần nhất (vòng tìm tới 2400). Sương mù World Map của save cũ bắt đầu lại (lưới khác cỡ, như trước). Save vẫn v5.

**Hiệu năng.** Minimap 16 đơn vị/pixel nên ảnh 2550² (26 MB); tải nguyên ảnh lúc hết xoay biome làm một khung giật. Nay `Minimap::UploadQueued/Pump` tải 256 hàng mỗi khung (~10 khung). Một lần xoay biome thật (`--rotation-interval 70`, 82 s): khung chậm nhất 8,9 ms, BeginShift 7,5 ms, UpdateShift ≤ 6,8 ms/khung trong 6 s chuyển, EndShift 2,7 ms. Khởi động Release 3,2 → ~4,2 s, Debug ~7,7 s; RAM ~310 → ~380 MB; FPS uncapped khi đi bộ không đổi (404 → 410).

**QA, lỗi đã sửa.**
- Thú đang được thuần (đã cho ăn, người chơi trong 120) hết 2 s nhai thì có thể đi lang thang ra ngoài tầm, tiến độ thuần giảm dần về 0 và khi biome xoay thì bỏ đi. Nay nó đứng chờ cạnh người chơi.
- Test cũ phụ thuộc vị trí: heo rừng lao trúng pet đứng chắn thay vì player (đặt heo phía đối diện pet); Cataclysm chờ `move` rỗng nhưng boss giữ tên chiêu cũ (chỉ chờ trạng thái Hunt).

**Kiểm chứng.** Release/Debug **1613 checks/bản, 0 failures**. Test mới `TestWorldExpansion` (+~25): bản đồ 40 800, trại ở tâm, 6 vùng rộng, landmark/bãi boss trong bản đồ, bãi boss khô và thoáng, Tidal Altar và hang Reefbreaker ngoài biển sâu, đủ 12 bàn thờ/hang, ≥ 1500 thú và có thú xa trại > 14 000, save mới ghi kích thước, save cũ dời người chơi và công trình đúng chỗ, công trình rơi xuống hồ được dời lên đất khô, save mới không dời gì. Ảnh `outputs/4h/` (màn hình laptop): World Map, trại, Tundra, Coast, Inferno, Boss Test Treant (trước/sau luật tổ), Kraken, Infernal Dragon.

**Còn mở.** Chưa chơi tay: thời gian đi bộ giữa các biome gấp đôi (trại tới landmark xa nhất > 12 000 đơn vị). Chưa cân bằng lại độ khó/phần thưởng giữa các biome (không thấy lỗi số liệu khi QA tự động; các số boss vẫn là số thử). Không nghe âm.

## 36. Base Pet Expansion — 30 Base Pets, thuần 20 %, Advanced Pet Shop (2026-12-06, chờ chơi thử, chưa commit)

Chủ dự án gửi spec "ELYMON – BASE PET EXPANSION: 30 UNIQUE ANIMAL PETS": 6 hệ × 5 Base Pet (giữ 6 starter), thuần pet mới 20 %, Advanced Pet Shop mở theo hệ khi có pet Lv 25, art "Spirit series", animation, VFX/SFX theo hệ, save tương thích. Không thêm Mythical/biome/boss. Thiết kế đầy đủ, danh sách 30 pet và bảng skill ở `docs/BASE_PETS_DESIGN.md`.

**Đã làm.**
- **Dữ liệu.** 24 pet mới trong `data/pets.json` và 144 skill mới trong `data/skills.json`, đều do `tools/gen_base_pets_data.py` sinh. Mỗi pet có Basic, Passive, Q, E, F, R riêng. Vai trò gồm Heavy Melee, Assassin, Tank/Support và Ranged.
- **Khung "beast".**
  - Skill có `fx` dùng các khoá mới trong `HitPayload`/`CombatSystem`/`SkillSystem`/`PetController`: nhảy, kéo, hất, kết liễu máu thấp, đòn thứ N, hút máu, sát thương thêm theo trạng thái, khiên cho player, giảm giáp/hồi máu.
  - VFX nằm ở `systems/BeastVfx.cpp`; 32 âm tổng hợp nằm ở `systems/BeastAudio.cpp`.
  - Nhánh starter không đổi.
- **Art.** 24 rig Spirit cùng 14 rig thú hoang (`tools/gen_base_pets_svg.py`) và 144 icon skill (`tools/gen_base_pet_icons.py`).
- **Animation.** Animation nhảy, trúng đòn và gục thêm vào `PetRenderer`/`CombatRenderer`; pet gục được vẽ cho tới khi mờ hẳn.
- **Gallery.** Trang 9 "Base Pets (30)".
- **Thuần.**
  - `wildlife.json` có 41 loài (14 loài mới, 10 loài cũ gắn `tame`).
  - Khoá mới `tameChance` (mặc định 0,5); pet mới dùng 0,2.
  - Khi thất bại: hiện "BOND FAILED" kèm thông báo, con thú về AI thường.
  - Thú hung dữ không tấn công khi người chơi cầm đúng thức ăn của nó và chưa có pet đó.
- **Shop.**
  - 6 shard hệ (vật phẩm mới, có icon). Mỗi viên giá 50 Gold + Elemental Shard + nguyên liệu (`ShopOffer::costItem2`).
  - Tab **Pets** có 6 trang hệ, thẻ có ảnh, khoá/mở và lý do khi không mua được.
  - `src/core/PetShop.cpp`: mở trang khi pet Lv 25 (thông báo một lần); mua với giá 850 Gold + 1 shard, trừ một lần, không mua trùng; nguồn "Purchased".
- **Save.** Vẫn v5, thêm `petShop` và origin `purchased`. Save cũ tự mở lại các trang theo pet Lv ≥ 25.
- **Pet Collection.** 30 thẻ, 6 hàng theo hệ.
- **VFX Lab.** Chạy được với cả 30 pet.
- **Cờ dev.** `--open-shop pets N`, `--unlock-pet-shop all|mask`.

**Kiểm chứng.**
- Release và Debug: mỗi bản **1644 checks, 0 failures**.
- `TestBasePets` (+31) kiểm:
  - 30 pet, mỗi hệ 5 con; đủ 6 skill và không trùng; 144 skill dùng beast fx.
  - Giá 850 + shard đúng hệ.
  - 30 pet thuần được; pet mới 0,2, starter giữ nguyên.
  - Đủ 6 shard trong Shop; mua shard thiếu nguyên liệu thì không mất gì.
  - Khoá ở Lv 24, mở ở Lv 25, chỉ hệ đó.
  - Thiếu shard hoặc Gold thì không trừ; mua trừ đúng một lần; mua lại bị chặn.
  - Save/load giữ trang và Purchased; save cũ dựng lại trang.
- 4 test cũ đổi số đếm: 27 → 41 loài, thuần được 6 → 30, Shop 23 → 29 món.
- Đã xem ảnh trên màn hình laptop, lưu ở `outputs/basepets/`:
  - Gallery 30 pet.
  - VFX Lab: Tiger Q/R, Elephant R, Octopus R, Electric Eel E, Sea Turtle R.
  - Icon Octopus và Elephant.
  - Shop tab Pets (Fire mở, Ice khoá) và tab Buy có 6 shard.
  - Pet Collection 30 thẻ.

**Còn mở.**
- Mọi số liệu của 24 pet là số thử, chưa chơi tay.
- Chưa nghe âm.
- Khởi động Release chậm hơn: ~4,2 s → **~5,8–7,0 s** (bake ~380 sprite rig + 144 icon, ~3,7 s); RAM texture ~337 MB.
- Chưa chụp từng skill của cả 24 pet (đã xem Tiger, Elephant, Octopus, Electric Eel, Sea Turtle và Gallery đánh thường).

**Chỉnh sau khi tự xem ảnh.** Discharge của Electric Eel (và các đòn nổ năng lượng/nước khác như Ancient Tide, Kraken Embrace) trước đây để lại vết nứt đất và bụi nâu, trông như hệ Earth. Nay chỉ đòn đập đất mới có vết nứt; Lightning toả tia điện, Water có gợn nước. Icon: nhiều pet dùng cùng một `fx` cho cả bộ skill (Eel dùng `shock` cho cả 6) nên icon trông giống nhau. Nay chủ thể chọn theo tên skill và 6 icon của mỗi pet luôn khác nhau.
- Thêm 2026-12-07: cờ `--pet-level N` (với `--quickstart`) để chủ dự án thử từng pet ở Lv 25; `GameSession::DevSetPetLevel`.

### 36.1 Chỉnh theo review của chủ dự án (2026-12-07, chờ xem lại, chưa commit)

- Gray Wolf → **Jaguar** (Lightning, Assassin / Bruiser): rig mới, 6 skill mới, Q Skull Crusher (dịch chuyển, cắn sọ, sét, choáng, chí mạng). Cơ chế chí mạng mới (`critPct`, `critMultiplier`). Thú hoang `jaguar` ở Shadow Woods; sói không thuần được; 42 loài; save `gray_wolf` → `jaguar`.
- VFX đúng hệ: lông vũ điện cho Golden Eagle B/E và Peregrine E, cầu plasma cho Electric Eel B.
- Tarantula: cục tơ (Q), mạng nhện thật có giọt nọc riêng (E/R), kén tơ (R).
- Poison Dart Frog R: mưa giọt độc xanh lam chấm đen thành vết loang, giữ khói.
- 24 pet mới to và mạnh hơn starter (bán kính ×1,25, HP ×1,25, DEF ×1,2, ATK ×1,15).
- Release/Debug **1653 checks/bản, 0 failures**. Âm chưa nghe. Chi tiết `docs/BASE_PETS_DESIGN.md` §9.

### 36.2 Dấu trúng đòn riêng + pet to thêm (2026-12-07 lượt 2, chờ xem lại, chưa commit)

- Bỏ chùm tia chung ở mọi đòn của Base Pet (kiểu đó chỉ còn ở Execution Cleaver); mỗi pet một dấu riêng, 13 sprite mới.
- Bán kính pet mới ×1,38 (36–47). Cờ `--no-cooldown`.
- Release/Debug **1657 checks/bản, 0 failures**. Chi tiết `docs/BASE_PETS_DESIGN.md` §10.

### 36.3 Hiệu ứng chiêu có hình riêng (2026-12-08, chờ xem lại, chưa commit)

- Bỏ vòng loang, sóng âm đồng tâm và cung vệt ở chiêu quạt / nổ / nova / buff / cú đáp của 24 Base Pet; mỗi pet dùng hình của nó.
- Tiger: 3 sprite mới (mặt hổ lửa, vuốt lửa, sọc cháy), R Infernal Maul làm lại hoàn toàn.
- Release/Debug **1657 checks/bản, 0 failures**. Chi tiết `docs/BASE_PETS_DESIGN.md` §11.

### 36.4 Chiêu có lực, băng có sương + hạt (2026-12-08 lượt 2, chờ xem lại, chưa commit)

- Theo 20 ảnh chủ dự án: sửa Reindeer E tràn màn hình, hạt băng thành tia vàng, bụi nâu chung, cột đá trùm Rhino, vết nứt đất thành que đen.
- Băng: sương băng + hạt băng ở mọi chiêu, nổ băng khi trúng mạnh; Reindeer R mọc mảnh băng trên đường húc, đâm trúng là nổ băng.
- Lớp không khí theo hệ ở mọi chiêu lớn; vùng đất mới cho Crocodile R, Boar R, Scorpion R (không còn đĩa phẳng).
- Release/Debug **1657 checks/bản, 0 failures**. Chi tiết `docs/BASE_PETS_DESIGN.md` §12.
