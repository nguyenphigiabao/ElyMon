# Kế hoạch: Bestiary & Discovery Journal và Dynamic World Events

**Ngày:** 2026-12-27. **Trạng thái:** chủ dự án đã duyệt cả 12 đề xuất ở mục 11 (2026-12-27). Phase 1 và 2 đã làm, đã duyệt,
commit `33d7833`. Phase 3, 4 (A–D) và 5 đã làm ngày 2026-12-27 theo yêu cầu chủ dự án, chờ xem và chơi thử; đã commit theo yêu cầu chủ dự án (2026-12-27).
Không làm vì chưa được yêu cầu: thưởng mốc Bestiary (điểm 12) và mọi mục **[TC]**.

**Khác kế hoạch khi làm:** không cần sprite SVG mới (thiên thạch và lõi vẽ bằng hình có sẵn); `CelestialSystem::ClusterSpots` chọn chỗ mọc
pha lê ngay lúc báo trước; sự kiện tắt trong các lượt test và chụp ảnh, trừ khi gọi bằng `--event`; hồ sơ sự kiện vẫn được giữ trong save
khi hệ thống bị tắt hoặc file dữ liệu hỏng.

**Độ phức tạp:** Bestiary trung bình. World Events cao (chủ yếu vì đụng thú hoang, save và nhiều hiệu ứng).

Nhãn dùng trong tài liệu: **[BB]** bắt buộc để đủ brief; **[TC]** cải tiến tuỳ chọn, không làm nếu không được yêu cầu;
**[DUYỆT]** đổi gameplay hoặc cân bằng, cần duyệt riêng.

---

## 0. Tóm tắt

- **Bestiary** là một màn hình riêng (phím **L**, thêm nút cạnh minimap), 5 nhóm, tổng **120 mục**. Phần lớn trạng thái
  (đã thuần, đã tiến hoá, đã hạ boss, đã hạ Celestial) **đã nằm sẵn trong save**, nên chỉ cần lưu thêm: đã gặp loài thú nào,
  đã gặp boss nào, đã hạ mỗi loài thú bao nhiêu con.
- **World Events** là một hệ thống nhỏ có đồng hồ riêng, mỗi lúc một sự kiện, dùng lại pha lê Celestial, thú hoang, thời tiết,
  hiệu ứng và âm sẵn có. Không thêm kẻ địch mới, không thêm vật phẩm mới, không gây sát thương lên người chơi.
- Save vẫn **v5**, thêm hai khoá tuỳ chọn `bestiary` và `events`. Save cũ mở bình thường; bản game cũ vẫn mở được save mới
  (nó bỏ qua hai khoá này, và sẽ mất chúng nếu lưu lại bằng bản cũ).
- Cần chủ dự án quyết **12 điểm** (mục 11), mỗi điểm có sẵn một đề xuất.

---

## 1. Kết quả khảo sát mã nguồn

### 1.1 Mẫu có sẵn sẽ làm theo

| Việc | Mẫu | Ghi chú |
|---|---|---|
| Lớp tự lưu, tự kiểm tra | `QuestBook` (`include/core/Quests.h:70`, `src/core/Quests.cpp`) | `Save()` / `Load(json, error)`: kiểm tra trước, lỗi thì không đổi gì |
| Phần việc của GameSession tách file | `src/core/BossActions.cpp`, `src/core/NpcActions.cpp` | Thêm `src/core/EventActions.cpp` theo đúng kiểu này |
| Hệ thống trả về sự kiện, GameSession lo thông báo | `BossSystem::Report`, `CelestialSystem::Update` (`src/core/BossActions.cpp:33`) | `WorldEventSystem` làm giống vậy |
| Khám phá lần đầu | `GameSession::UpdateExploration` (`src/core/GameSession.cpp:306`) | Có sẵn câu "Discovered: …" và âm `ui/discover` |
| Khoá save tuỳ chọn | `quests`, `celestials`, `waypoint` (`src/core/SessionSave.cpp:293`, `:537`) | Có thì đọc, không có thì dùng mặc định |
| Số liệu chỉnh được | `data/environment.json` | Thêm `data/world_events.json` |
| Màn hình tạm dừng thế giới | `GameState::Journal` (`src/core/Game.cpp:1248`, `:2453`) | Bestiary dùng cùng cách |
| Test | `tests/test_main.cpp`, hàm `Check`, `ELYMON_TEST_ONLY`, `ELYMON_TEST_PART` | Thêm nhóm `bestiary` và `events` |

### 1.2 Hệ thống liên quan

- **Thú hoang.** `WildlifeSystem` quản lý "tổ" (`Nest`): tâm tổ, thành viên, giờ hồi sinh. Thú quanh quẩn gần `Unit::home`.
  Xa người chơi quá 4200 thì ngủ hẳn. Toàn bản đồ khoảng 7900 con.
- **Boss và Celestial.** Cùng `BossDatabase`, cùng `BossSystem`. Sự kiện `Engaged` = boss phát hiện người chơi. Sự kiện
  `Awakened` = Celestial thức dậy từ pha lê. `BossSystem::Defeats(def)` đếm số lần hạ cho **cả 30** (12 boss và 18 Celestial)
  và **đã được lưu** (`src/core/SessionSave.cpp`, khoá `bosses`).
- **Pet.** `petCollection_` giữ loài, nguồn gốc (Starter / Tamed / Purchased) và dạng (Mythical khi pet lên Lv 40). Không bao giờ mất.
- **Pha lê Celestial.** Mỗi chu kỳ rải khoảng 1100 pha lê. `Usable()` kiểm tra chỗ đặt, `DevPlace()` đặt thêm được một cây
  vào chu kỳ hiện tại, mọi pha lê được lưu từng cây. Khi đất xoay biome xong thì tất cả bị xoá và rải lại.
- **Biome Shift.** 720 s, cảnh báo 60 s, chuyển 6 s. Đồng hồ này **đứng yên khi đang có quest hoặc đang đánh boss**
  (`RotationHeld`, `include/core/GameSession.h:119`), nên World Events không được dựa vào nó.
- **Thời tiết và ngày đêm.** `EnvironmentSystem` chỉ để nhìn và nghe: gameplay không đọc, không lưu, và người chơi **tắt được**
  trong Settings. Mỗi biome có bầu trời riêng. Hiện chỉ có `DevForceWeather` ép cả thế giới, chưa ép được một biome.
- **Hiệu ứng.** `vfxkit` (`include/systems/VfxKit.h`) có vụ nổ nhiều lớp, tia sét trời, khói, đất đá văng. `EffectsSystem::Break`
  làm đất vỡ có chiều sâu mà **chỉ là hình vẽ**, đúng thứ cần cho thiên thạch.
- **Bản đồ và HUD.** `Minimap::Markers` dùng chung cho minimap và World Map. Thanh boss nằm giữa phía trên; thông báo nằm ngay dưới.
- **Phím còn trống** ngoài các bản test: L, H, O, T, U, I, V, X, Y, Z. (N và K đang dùng trong Celestial Test / Boss Test.)

### 1.3 Điều brief chưa tính tới

1. **Pet Collection đang hiện tên cả pet chưa có**, kèm biome và món ăn nó thích (`PetCollectionScreen::DrawUnowned`). Pet Shop,
   màn chọn pet đầu game, quest săn thú và tên boss trên World Map cũng vậy. Bestiary che tên thì thông tin đó vẫn xem được ở chỗ khác.
2. **Chỉ 6 trong 18 Celestial là bậc Ancient.** Gọi cả nhóm là "Ancient Celestials" sẽ sai, nên đề xuất tên nhóm là **Celestials**.
3. **Thú hoang, boss và Celestial chưa có đoạn mô tả nào** (boss chỉ có danh hiệu). Phải viết mới 72 câu tiếng Anh.
4. **Boss chưa có hình tĩnh để vẽ trong giao diện.** Pet, thú và Celestial thì có.
5. **30 Base Pet đều có đúng một dạng thú hoang**, nên gặp một con Wild Fox liên quan tới hai mục: Red Fox và Wild Fox.
6. **12 Base Pet không có dạng Mythical.**
7. Tên "Journal" đã dùng cho Quest Journal (phím J), nên trong game đề xuất ghi tiêu đề là **BESTIARY**.

---

## 2. Danh sách sinh vật thực tế và nguồn dữ liệu

| Nhóm | Số mục | Nguồn | Có sẵn |
|---|---|---|---|
| Base Pets | 30 | `data/pets.json`, pet không có `evolvesFrom` | tên, hệ, vai trò, mô tả, hình |
| Mythical Pets | 18 | `data/pets.json`, pet có `evolvesFrom` | tên, hệ, vai trò, mô tả, hình, pet gốc |
| Wild Creatures | 42 | `data/wildlife.json` | tên, biome, tính cách, elite, món thuần, đồ rơi, hình; **thiếu mô tả** |
| Bosses | 12 | `data/bosses.json` | tên, danh hiệu, biome, Sub/Main, cấp, đồ rơi; **thiếu mô tả và hình tĩnh** |
| Celestials | 18 | `data/celestials.json` (sinh từ `tools/gen_celestials_data.py`) | tên, biome, bậc, dải cấp, hình; **thiếu mô tả** |
| **Tổng** | **120** | đếm lúc chạy từ các bảng trên, không ghi cứng | |

- **Base Pets:** Fire: Red Fox, African Wild Dog, Bengal Tiger, Lion, Fire Salamander. Ice: Snowy Owl, Arctic Fox, Polar Bear,
  Snow Leopard, Reindeer. Water: Otter, Sea Turtle, Crocodile, Octopus, Blue Crab. Earth: Pangolin, Wild Boar, Rhinoceros, Elephant,
  Armadillo. Lightning: Cheetah, Jaguar, Golden Eagle, Electric Eel, Peregrine Falcon. Poison: Cobra, Scorpion, Tarantula,
  Poison Dart Frog, Komodo Dragon.
- **Mythical:** Phoenix, Magma Chimera, Cerberus, Yeti, Glacial Qilin, Frost Wyrm, Leviathan, Kraken, Hippocampus, Thunderbird,
  Raiju, Storm Pegasus, Behemoth, World Turtle, Gargoyle, Hydra, Basilisk, Manticore.
- **Wild chỉ có ngoài tự nhiên (12, không thuần được):** Rabbit, Deer, Wolf, Bear, Bat, Spider, Wildcat, Snow Wolf, Hyena, Crab,
  Magma Beetle, Cinder Toad. 30 loài còn lại là dạng hoang của 30 Base Pet. 9 loài elite: Bear, Tiger, Jaguar, Lion, Rhinoceros,
  Elephant, Polar Bear, Crocodile, Magma Beetle.
- **Bosses:** Brambleback, Ancient Treant; Rimefang, Frostwing Dragon; Duskweaver, Mycelium King; Sandscar Scorpion, Thorn Colossus;
  Reefbreaker, Abyssal Kraken; Cindermaw, Infernal Dragon.
- **Celestials:** Verdant, Glacial, Shadow, Solar, Tidal, Magma × Small, Large, Ancient.

Quái phụ do boss gọi ra (bóng của Duskweaver, quái nấm, xúc tu Kraken) **không** thành mục riêng, vì chúng không có trong bảng loài nào.

**Mô tả [BB]:** thêm trường `description` ngay trong `wildlife.json`, `bosses.json` và công cụ sinh `celestials.json`. Không tạo file
Bestiary riêng, để mỗi con vật chỉ có một nơi khai báo.

---

## 3. Discovery Tracking gắn vào sự kiện gameplay

Mỗi dòng chỉ thêm một lời gọi vào chỗ đã có sẵn. Không bao giờ ghi nhận khi mở menu.

| Chuyện xảy ra | Chỗ gắn | Ghi gì |
|---|---|---|
| Thấy một con thú | `GameSession::Update` (`src/core/GameSession.cpp:800`), quét 4 lần mỗi giây | `SeeWild(id)`: loài đó và Base Pet tương ứng thành "discovered" |
| Hạ một con thú | `RewardKill` (`src/core/GameSession.cpp:1526`), cạnh `QuestKill` | `CountKill(id)` (cũng tính là đã thấy) |
| Thuần thành công | không cần gắn | "Tamed" suy ra từ nguồn gốc pet trong bộ sưu tập, nên save cũ cũng đúng |
| Có pet (starter, mua, thuần) | không cần gắn | suy ra từ `petCollection_` |
| Tiến hoá Mythical | `UpdateEvolution` (`src/core/PetCollection.cpp:83`) | chỉ thêm thông báo "New entry"; trạng thái suy ra từ `evolution` |
| Gặp boss | nhánh `Engaged` trong `UpdateBosses` (`src/core/BossActions.cpp:33`) | `Meet(id)` |
| Celestial thức dậy | nhánh `Awakened` trong cùng hàm | `Meet(id)` |
| Hạ boss / Celestial | không cần gắn | suy ra từ `bosses_.Defeats(def)` |

**"Thấy" một con thú** nghĩa là: nó còn sống, không ngủ xa, không ẩn mình, và nằm trong khung 800 × 440 đơn vị quanh người chơi
(gần bằng màn hình ở zoom mặc định 1,15). Khung cố định, không phụ thuộc độ phân giải.

**Chống trùng:** hàm trả về "lần đầu" đúng một lần, nên chỉ lần đó có thông báo và âm. Nhiều loài cùng lúc thì gộp thành một thông báo
"3 new Bestiary entries".

**Ba mức thông tin:**

| Mức | Hiện gì |
|---|---|
| Unknown | bóng đen, tên "???", dòng "Not yet encountered". Không tên, không biome, không gợi ý |
| Discovered | hình thật, tên, biome, phân loại, mô tả |
| Mastered (đã thuần / tiến hoá / hạ) | thêm nguồn gốc pet, số lần hạ, đồ rơi, dải cấp, vật phẩm gọi boss: tất cả lấy từ dữ liệu có sẵn |

**Mythical** có thêm một mức giữa: khi người chơi đã có pet gốc thì mục hiện bóng đen và dòng "Evolves from Red Fox at Lv 40"
(tab Mythical của Pet Collection đã hiện đúng như vậy). Con số X/18 chỉ đếm pet đã tiến hoá.

> Từ 2026-12-28 (bản 1.1.0): gợi ý hiện khi người chơi có một pet bất kỳ của hệ đó, và ghi "Unlocked by: Any Fire pet at Lv 40".

---

## 4. Bestiary: cấu trúc dữ liệu và giao diện

### 4.1 Dữ liệu

File mới `include/core/Bestiary.h`, `src/core/Bestiary.cpp`:

```cpp
class Bestiary {                             // chỉ giữ điều không suy ra được từ nơi khác
public:
    void See(const std::string& species);
    void AddKill(const std::string& species);   // cũng là đã thấy
    void Meet(const std::string& boss);         // boss và Celestial
    nlohmann::json Save() const;
    bool Load(const nlohmann::json&, std::string* error);   // id lạ: giữ nguyên, không tính vào tiến độ
private:
    std::map<std::string, int> wild_;        // loài -> số con đã hạ; có mặt trong bảng = đã thấy
    std::set<std::string> met_;
};
```

Danh sách mục và trạng thái được dựng **mỗi lần mở màn hình** từ bốn bảng dữ liệu, `Bestiary`, `petCollection_` và
`bosses_.Defeats`. Vì vậy tiến độ (30, 18, 42, 12, 18) luôn đúng với dữ liệu, kể cả khi sau này thêm loài.

### 4.2 Chỗ đặt trong game

**Đề xuất: màn hình riêng.** Phím **L** (đổi được trong Settings), và một nút hình cuốn sách ngay dưới nút Shop, bên trái minimap.
Chỗ này đang trống: minimap cao 178, nút Shop cao 66, còn đủ cho một nút 66 nữa. Mở ra thì thế giới dừng, giống Quest Journal và
Pet Collection.

Không gộp vào Quest Journal (J), vì cửa sổ đó 1120 × 760 đã đầy với ba tab, và gộp thì phải thiết kế lại nó. Không gộp vào Pet
Collection, vì đó là chỗ trang bị pet.

### 4.3 Bố cục

Khung 1360 × 780 đơn vị ở 100 %. Ở 130 % là 1768 × 1014, vẫn nằm gọn trong 1920 × 1080.

```
┌ BESTIARY ────────────────────────────  Overall 37 / 120  ▓▓▓░░░ ┐
│ Base Pets   12/30 ▓▓░ │ [ Search...          ]                  │
│ Mythical     1/18 ▓░░ │ ┌────┐┌────┐┌────┐┌────┐┌────┐ │  [hình] │
│ Wild        18/42 ▓▓░ │ │    ││ ?? ││    ││ ?? ││    │ │  Tên    │
│ Bosses       4/12 ▓░░ │ └────┘└────┘└────┘└────┘└────┘ │  Biome  │
│ Celestials   2/18 ▓░░ │   lưới 5 cột, lăn chuột        │  Mô tả  │
│ World Events          │                                │  Status │
└──────────────────────────────────────────────  L / Esc: close ──┘
```

- Mỗi lúc thấy khoảng 20 thẻ, phần còn lại cuộn bằng `ui::Scroll` (đang dùng cho túi đồ và Shop). Thẻ nằm ngoài khung cuộn không nhận chuột.
- Thẻ có bốn trạng thái nhìn khác nhau: thường, rê chuột, đang chọn, chưa khám phá. Mục vừa mở có chấm vàng cho tới khi được xem
  (chỉ trong phiên chơi, không lưu).
- **Ô tìm kiếm** gõ như ô tên người chơi (`StarterSelect::HandleTyping`). Khi đang gõ thì L, WASD, Enter không điều khiển màn hình;
  Esc lần đầu bỏ chữ, lần sau đóng. Kết quả **chỉ gồm mục đã khám phá**, để không dò được tên con chưa gặp.
- Mọi kích thước đi qua `ctx.S`, vùng bấm và vùng vẽ dùng chung một `Rectangle`, nên theo đúng Interface Scale 80–130 %.
- Không đổi Quest Journal, Pet Collection hay Shop.

### 4.4 Hình

| Nhóm | Cách vẽ |
|---|---|
| Pet, Mythical, thú | `DrawPetRigStill` (đã có, tô đen được để làm bóng) |
| Celestials | `WorldRenderer::PreviewCelestial` (đã có, Gallery trang 11 đang dùng) |
| Bosses | thêm `WorldRenderer::PreviewBoss`: gọi lại chính các hàm vẽ boss với một boss đứng yên |

Boss và Celestial được vẽ **một lần** vào ảnh nhỏ, mỗi khung một con khi mở màn hình lần đầu. Sau đó chỉ vẽ ảnh (tô đen khi chưa gặp).
Không cần vẽ thêm SVG nào ngoài một icon cuốn sách và bốn icon sự kiện.

---

## 5. World Events: kiến trúc và lịch

### 5.1 Kiến trúc

- `systems/WorldEventSystem.{h,cpp}`: đồng hồ, chọn sự kiện, trạng thái, lưu. Phần lịch không cần bản đồ nên test được riêng.
- `src/core/EventActions.cpp`: phần nối vào GameSession (chọn chỗ, đặt pha lê, gọi đàn thú, thưởng, thông báo).
- `data/world_events.json`: thời lượng, khoảng nghỉ, cấp tối thiểu, loài di cư. Có khoá `enabled` để tắt cả hệ thống.
- **Độc lập:** `Bestiary` không biết gì về sự kiện. Số lần hoàn thành sự kiện do `WorldEventSystem` giữ; trang "World Events" của
  Bestiary chỉ đọc, và ẩn đi nếu hệ thống tắt. Thú di cư và Celestial từ Surge là con thật của hệ thống cũ, nên tự vào Bestiary mà
  không cần code riêng.

### 5.2 Trạng thái

`Idle` (đếm giờ nghỉ) → `Warning` (30 s: thông báo, đánh dấu bản đồ) → `Active` → `Ending` (vài giây tan đi) → `Idle`.
"Completed" là một cờ đặt trong lúc `Active`, thưởng đúng một lần.

### 5.3 Quy tắc bắt đầu

Chỉ bắt đầu khi **tất cả** đúng:

1. Đồng hồ nghỉ đã hết (8–14 phút, ngẫu nhiên). Sự kiện đầu tiên của lượt chơi mới sau ít nhất 6 phút, và người chơi từ Lv 5.
2. Không có sự kiện nào khác. Không lặp lại loại vừa xong; mỗi loại nghỉ ít nhất 25 phút.
3. Không đang đánh boss hay Ancient Celestial, người chơi còn sống.
4. Đất đang yên, và Biome Shift còn xa hơn tổng thời lượng sự kiện. Vì vậy trong lượt chơi bình thường, sự kiện **luôn kết thúc
   trước khi đất xoay**.
5. Tìm được chỗ hợp lệ: đúng biome người chơi đang đứng, trên đất, cách người chơi 900–1800, xa trại, landmark, công trình, NPC, hang và
   bãi boss. Dùng lại luật của NPC (`NpcKeepOut`, `Standable` trong `src/core/NpcActions.cpp:40`). Không tìm được thì hoãn 60 s.

### 5.4 Khi đang diễn ra

| Tình huống | Xử lý |
|---|---|
| Người chơi bỏ qua | Sự kiện tự hết giờ. Không phạt gì |
| Bắt đầu đánh boss | Đồng hồ sự kiện đứng yên tới khi trận xong |
| Có quest NPC | Không ảnh hưởng nhau. Biome Shift bị giữ, sự kiện vẫn chạy theo đồng hồ riêng |
| Người chơi chết | Thế giới dừng như hiện tại, hồi sinh xong thì chạy tiếp |
| Đất xoay (chỉ xảy ra khi ép bằng cờ dev) | Chuyển sang `Ending`. Đồng hồ nghỉ không bị đặt lại |
| Ngày đổi sang đêm | Không ảnh hưởng: sự kiện không đọc giờ trong ngày |
| Người chơi tắt thời tiết | Storm vẫn chạy và vẫn có thông báo, chỉ không vẽ mưa gió |

### 5.5 Hiển thị

- **Thông báo** bắt đầu và kết thúc qua `NotificationFeed` có sẵn, có ghi hướng: "Meteor Shower: north-east, 24 m".
- **Một thanh nhỏ** giữa phía trên màn hình: icon, tên, tiến độ, giờ còn lại. Nó nằm đúng chỗ thanh boss và ẩn khi có boss, nên hai
  thứ không bao giờ chồng nhau.
- **Bản đồ:** thêm `EventMark` vào `Minimap::Markers`: icon trên minimap và World Map, vòng khu vực mờ, một dòng "World Event" trong chú
  thích. Không tự ghi đè waypoint của người chơi.
- **Âm:** bốn âm mới tổng hợp trong `systems/EventAudio.cpp`: báo sự kiện, hoàn thành, tiếng thiên thạch lao xuống, tiếng va đất. Còn
  lại dùng âm có sẵn. Tất cả theo Master × SFX. **Bên triển khai không nghe được âm, chủ dự án cần nghe thử.** Không thêm nhạc.

---

## 6. Từng sự kiện: dùng lại gì, thêm gì

### A. Meteor Shower: 150 s

- 8 thiên thạch rơi lần lượt trong vùng bán kính 700, cách nhau 3–6 s. Mỗi điểm rơi sáng lên trước 2 s.
- **Rơi:** vệt lửa và khói có độ cao, bóng dưới đất lớn dần, chớp sáng, vụ nổ nhiều lớp, đất đá văng. Đất vỡ bằng `EffectsSystem::Break`
  (tự liền lại). Theo góp ý cũ của chủ dự án: không vòng tròn đồng tâm, không mảng chất lỏng, không cọc trồi lên.
- **An toàn:** không sát thương, không đổi địa hình hay va chạm. Thiên thạch chờ nếu người chơi đứng trong 260 quanh điểm rơi.
- **Nhặt:** mỗi hố để lại một lõi thiên thạch còn ấm, đi tới là nhặt (cách của túi đồ rơi, `UpdateBags`). Viên cuối là **Star Core**, đáng giá hơn.
- **Hoàn thành:** nhặt 5 trong 8 lõi.
- Hình cần thêm: một sprite thiên thạch, một lõi (công cụ sinh SVG trong `tools/`).

### B. Ancient Crystal Surge: 180 s

- Một cụm 4 pha lê đúng hệ của biome mọc lên ở chỗ hợp lệ, với cột sáng nhìn thấy từ xa. Người chơi dưới Lv 25 gặp cụm Small, từ Lv 25
  có một cây Large.
- **Dùng lại trọn vẹn `CelestialSystem`:** thêm hàm `AddCluster` (viết từ `DevPlace` và `Usable`). Tỉ lệ thức 70 %, tối đa 2 Celestial
  mỗi cụm và 6 cả thế giới, đồ rơi: **giữ nguyên**. Không có hệ thống triệu hồi thứ hai.
- Hết giờ thì cây chưa chạm tắt sáng. Celestial đã thức vẫn ở lại như bình thường.
- **Hoàn thành:** hạ một Celestial của cụm. Không thưởng thêm ngoài đồ Celestial vốn đã rơi.

### C. Wild Beast Migration: 180 s

- Một đàn 6–8 con thật đi theo tuyến khoảng 5000 đơn vị, ngang qua gần người chơi. Chỉ dùng loài **hiền hoặc tự vệ** có sẵn ở biome:

| Biome | Loài | Biome | Loài |
|---|---|---|---|
| Verdant | Deer, Reindeer | Dunes | Elephant (3 con, xem mục 11) |
| Tundra | Reindeer | Coast | Sea Turtle, Crab |
| Shadow | Poison Dart Frog | Inferno | Salamander |

- **Cách làm:** một "tổ" tạm có **tâm di chuyển** theo tuyến. Thú vốn đã quanh quẩn theo `home`, nên chỉ cần dời `home` cùng tâm tổ. AI
  chạy trốn, đánh lại, thuần, chết đều giữ nguyên. Tổ này không hồi sinh; hết giờ thì `retired = true`, và code có sẵn cho chúng rời đi.
- Đàn vẫn thuần được và vẫn tính vào quest săn.
- **Hoàn thành:** ở gần đàn (dưới 700) đủ 15 s. Không cần giết con nào.
- **Biến thể hiếm [DUYỆT]:** một con đầu đàn to hơn 25 %, ánh vàng, chỉ số y hệt con thường.

### D. Elemental Storm: 180 s

- Một biome bị bão nguyên tố phủ, dùng thời tiết có sẵn ở mức mạnh:

| Biome | Thời tiết nền | Hiệu ứng thêm |
|---|---|---|
| Verdant | Thunderstorm | lá và gió xoáy |
| Tundra | Blizzard | tinh thể tuyết |
| Shadow | Fog | đốm hồn tím |
| Dunes | HeatHaze, bụi | gió cát vàng |
| Coast | HeavyRain | nước tạt ngang |
| Inferno | Ashfall | tàn lửa, tro đỏ |

- `EnvironmentSystem` thêm một hàm `Hold(biome, weather)`: chỉ giữ bầu trời của biome đó, các biome khác và ngày đêm chạy như thường. Thả
  ra thì trời quang dần theo nhịp cũ. `Game` gọi hàm này mỗi khung từ trạng thái sự kiện, nên load save giữa bão vẫn đúng.
- **Việc để làm trong bão:** 8 đốm nguyên tố (Storm Motes) trôi quanh người chơi, chạm vào là thu. **Hoàn thành:** đủ 8.
- **Không gây sát thương, không làm chậm, không phạt.** Tia sét chỉ để nhìn, luôn cách người chơi ít nhất 300.
- **Thú tránh bão [TC]:** thú hiền nghỉ nhiều hơn trong biome đang bão.

---

## 7. Save/Load

Save giữ **version 5**, thêm hai khoá tuỳ chọn:

```json
"bestiary": { "wild": { "wolf": 12, "rabbit": 0 }, "met": ["brambleback", "celestial_verdant_small"] },
"events":   { "next": 512.0, "last": "meteor_shower", "cool": { "meteor_shower": 900.0 },
              "done": { "meteor_shower": 2 },
              "active": { "kind": "meteor_shower", "phase": 2, "left": 88.0, "x": 0, "y": 0,
                          "biome": 0, "seed": 1234, "mask": 3 } }
```

**Load một sự kiện đang chạy** dựng lại từ `seed` và `mask`: Meteor biết lõi nào đã nhặt; Surge đọc pha lê từ khoá `celestials` có sẵn;
Migration gọi lại đúng số con còn sống tại vị trí của đàn; Storm chỉ cần biome và giờ còn lại. Đồ thưởng và cờ "đã hoàn thành" được lưu
cùng lúc, nên load lại không nhân đôi thưởng.

| Rủi ro | Mức | Cách xử lý |
|---|---|---|
| Save cũ thiếu khoá | Thấp | Coi như chưa gặp gì. Pet đã có, boss và Celestial đã hạ vẫn hiện đúng vì suy ra từ dữ liệu cũ (điểm 2, mục 11) |
| Khoá `bestiary` hỏng | Thấp | Báo save lỗi và thử `.bak`, như khoá `quests` |
| Khoá `events` hỏng | Thấp | Bỏ sự kiện, đếm lại giờ nghỉ, **không** từ chối cả save |
| Bản game cũ mở save mới | Thấp | Mở được, vì không có vật phẩm, pet hay boss id mới. Lưu lại bằng bản cũ thì mất hai khoá mới |
| Bản đồ đổi cỡ | Thấp | Toạ độ sự kiện cộng `moved` như mọi toạ độ khác |
| New Game | Thấp | Đặt lại cả hai trong `StartNewRun`. Chết thì **giữ** Bestiary, như giữ pet |

Lượt test (Pet Test, Boss Test, Celestial Test, `--quickstart`) vốn không ghi save thật, nên không làm bẩn Bestiary.

---

## 8. File phải sửa

**Tạo mới**

| File | Việc |
|---|---|
| `include/core/Bestiary.h`, `src/core/Bestiary.cpp` | dữ liệu đã gặp, save |
| `include/ui/BestiaryScreen.h`, `src/ui/BestiaryScreen.cpp` | màn hình, tìm kiếm, tiến độ |
| `include/systems/WorldEventSystem.h`, `src/systems/WorldEventSystem.cpp` | lịch, trạng thái, save |
| `src/core/EventActions.cpp` | nối sự kiện vào GameSession |
| `src/render/EventRenderer.cpp` | thiên thạch, cột sáng, đốm bão |
| `src/systems/EventAudio.cpp` | bốn âm mới |
| `data/world_events.json` | số liệu |
| `tools/gen_event_svg.py` | icon và sprite |

**Sửa**

| File | Việc |
|---|---|
| `include/core/GameSession.h`, `src/core/GameSession.cpp`, `BossActions.cpp`, `PetCollection.cpp` | các điểm gắn ở mục 3, reset, update |
| `src/core/SessionSave.cpp` | hai khoá mới |
| `include/core/GameStateManager.h` và `.cpp`, `Game.h`, `Game.cpp` | `GameState::Bestiary`, phím, nút HUD, cờ dev |
| `include/core/InputManager.h`, `src/core/InputManager.cpp` | `Action::Bestiary`; phím đã bị người chơi gán cho việc khác thì không trùng. Dòng `SelectPickaxe` để nguyên |
| `include/render/WorldRenderer.h`, `src/render/BossRenderer.cpp`, `WorldLights.cpp` | `PreviewBoss`, đèn cho sự kiện |
| `include/render/Minimap.h`, `src/render/Minimap.cpp`, `src/ui/HUD.cpp` | dấu sự kiện, thanh sự kiện |
| `src/systems/CelestialSystem.cpp` và `.h` | `AddCluster` |
| `src/systems/WildlifeSystem.cpp` và `.h` | tổ di chuyển |
| `src/systems/EnvironmentSystem.cpp` và `.h` | `Hold` cho một biome |
| `data/wildlife.json`, `bosses.json`, `tools/gen_celestials_data.py`, các file `*Database` | trường `description` |
| `tests/test_main.cpp`, `docs/*` | test và tài liệu |

CMake tự nhận file mới trong `src/`, nên không sửa cấu hình build và không thêm thư viện.

---

## 9. Hiệu năng

| Rủi ro | Mức | Cách xử lý |
|---|---|---|
| Quét khoảng 7900 thú để biết "đã thấy" | Thấp | 4 lần mỗi giây, bỏ qua thú đang ngủ, ngừng hẳn khi đủ 42 loài |
| Vẽ nhiều con trong Bestiary | Thấp | chỉ vẽ thẻ đang thấy; boss và Celestial vẽ sẵn một lần |
| Nhiều vụ nổ thiên thạch | Trung bình | tối đa hai vụ cùng lúc, số hạt theo VFX Quality, dùng chung bể 3000 hạt |
| Bão chồng lên mưa sẵn có | Trung bình | thay thời tiết của biome chứ không cộng thêm lớp; hạt thêm theo Graphics Quality |
| Đàn thú | Thấp | thêm tối đa 8 con, đúng AI cũ; xa thì ngủ như thú khác |
| Chọn chỗ (`Standable` tốn kém) | Trung bình | chia nhỏ: vài lần thử mỗi khung thay vì 900 lần một lúc |

**Ngưỡng nghiệm thu:** không khung nào quá 16,7 ms khi sự kiện diễn ra (không khoá FPS, Ultra, cắm sạc). Ngoài sự kiện, FPS không giảm đo được.

---

## 10. Thứ tự triển khai

Giữ thứ tự của brief, chỉ đổi một điểm: **dấu bản đồ và thanh HUD chuyển từ Phase 5 lên Phase 3**, vì cần chúng để thử từng sự kiện.
Mỗi phase dừng lại chờ chủ dự án xem.

| Phase | Nội dung | Phụ thuộc | Cỡ |
|---|---|---|---|
| **1** | `Bestiary`, các điểm gắn, save, 72 câu mô tả, test. Game chưa có gì mới để nhìn ngoài thông báo | không | Trung bình |
| **2** | Màn hình Bestiary, `PreviewBoss`, phím L, nút HUD, tìm kiếm | 1 | Trung bình |
| **3** | `WorldEventSystem`, lịch, save, thông báo, thanh HUD, dấu bản đồ, bốn âm. Thử bằng cờ dev | không | Trung bình |
| **4A** | Meteor Shower | 3 | Trung bình |
| **4B** | Ancient Crystal Surge | 3 | Thấp |
| **4C** | Wild Beast Migration | 3 | Cao, vì đụng AI thú |
| **4D** | Elemental Storm | 3 | Trung bình |
| **5** | Trang World Events trong Bestiary, thưởng mốc nếu được duyệt, đo hiệu năng, test hồi quy, tài liệu | 2, 4 | Thấp |

### Test

**Bestiary** (`TestBestiary`, `ELYMON_TEST_ONLY=bestiary`)
- Lượt mới: 0 mục, trừ pet starter. Mở màn hình nhiều lần và load save không thêm mục nào.
- Thú trong khung nhìn được ghi một lần; thú ở xa, đang ngủ hoặc đang ẩn thì không.
- Hạ, thuần, mua, tiến hoá, gặp boss, hạ boss, Celestial thức dậy, hạ Celestial: đúng mục, đúng mức.
- Mỗi id trong bốn bảng thuộc đúng một nhóm, có mô tả, có hình. Tổng bằng kích thước bảng.
- Mục chưa gặp không lộ tên, kể cả qua ô tìm kiếm.
- Lưu rồi load giống hệt; save cũ không có khoá vẫn mở; save hỏng bị từ chối mà không đổi lượt chơi.

**World Events** (`TestWorldEvents`, `ELYMON_TEST_ONLY=events`)
- Chạy nhanh lịch nhiều giờ: khoảng nghỉ đúng, không lặp loại vừa xong, không bao giờ có hai sự kiện.
- Không bắt đầu khi đánh boss, khi chết, khi sắp Biome Shift.
- 200 chỗ được chọn ở 6 biome: trên đất, cách người chơi ít nhất 900, ngoài mọi khu bảo vệ.
- Thưởng đúng một lần, kể cả lưu và load ngay lúc hoàn thành.
- Meteor: không ai mất máu, va chạm địa hình trước và sau giống nhau. Surge: vẫn đúng giới hạn 2 và 6. Migration: đàn không hồi sinh, tổ
  tạm biến mất, số thú trở lại như trước. Storm: chỉ một biome đổi, thả ra thì chu kỳ thường chạy lại.
- Lưu và load giữa từng sự kiện ở từng trạng thái.
- Tắt World Events thì Bestiary vẫn chạy đủ.

**Hồi quy:** toàn bộ bộ test hiện có, Release và Debug (mốc gần nhất ghi trong `HANDOFF.md`: 3291 checks). Thêm lượt ảnh ở 80 / 100 / 130 %,
ban đêm, mức Low, và một lượt chơi trên **bản sao** save của chủ dự án.

**Chủ dự án thử tay:** nghe bốn âm mới, đọc mô tả, cảm giác nhịp sự kiện.

### Các bước sau khi được duyệt

- Viết test trước, rồi code.
- Review code cuối mỗi phase, trên diff của phase đó.
- Kiểm tra riêng phần save (Phase 1 và 3).
- Xác nhận cuối cùng: build hai cấu hình, test, ảnh, đo FPS.

---

## 11. Điểm cần chủ dự án duyệt

### 11.1 Lựa chọn thiết kế

| # | Câu hỏi | Đề xuất | Cách khác |
|---|---|---|---|
| 1 | Wild Creatures đếm bao nhiêu? | **42** loài, tổng 120. Gặp Wild Fox mở cả Wild Fox lẫn Red Fox | 12 loài không có dạng pet, tổng 90 |
| 2 | Save cũ: công nhận thành tích đã có? | **Có.** Pet đã có, đã tiến hoá, boss và Celestial đã hạ hiện ngay, vì đó là việc đã làm thật. Thú hoang bắt đầu từ 0, trừ loài đã thuần | Bắt đầu lại từ 0 hết |
| 3 | Pet Collection đang hiện tên pet chưa có | **Để nguyên** | Che tên ở đó nữa |
| 4 | Tên nhóm thứ năm | **Celestials** | Ancient Celestials (sai với 12 trên 18 con) |
| 5 | Chỗ mở | **Phím L và nút dưới nút Shop** | Chỉ phím, hoặc gộp vào Journal (J) |
| 6 | Nhịp sự kiện | **Nghỉ 8–14 phút**, từ Lv 5; khoảng 4 sự kiện mỗi giờ | Thưa hơn: 15–25 phút, khoảng 2 mỗi giờ |

### 11.2 Đổi gameplay và cân bằng **[DUYỆT]**

Không có điểm nào dưới đây được bật nếu chưa duyệt. Vật phẩm đều có sẵn, không có tiền tệ mới, không đổi tỉ lệ rơi ở nơi khác.

| # | Nội dung | Đề xuất | Đánh giá |
|---|---|---|---|
| 7 | Thưởng Meteor | mỗi lõi 4 Stone và 20 % ra 1 Elemental Shard; Star Core: 1 Elemental Shard và 25 Gold | trung bình 2,4 Shard mỗi trận, bằng hạ khoảng 7 thú elite (elite rơi 30–50 %) |
| 8 | Thưởng Storm | đủ 8 đốm: 2 Elemental Shard và 25 Gold | bằng khoảng 5–6 thú elite |
| 9 | Thưởng Migration | 40 Gold và EXP bằng 5 % cấp hiện tại | nhỏ, để săn đàn không phải cách kiếm chính |
| 10 | Thưởng Surge | không thêm gì ngoài đồ Celestial vốn có | chỉ bớt quãng đường đi tìm: bản đồ đã có khoảng 1100 pha lê |
| 11 | Đàn ở Golden Dunes | 3 Elephant (elite, tự vệ, 1600 máu mỗi con) | hạ cả đàn được 66 Gold, khoảng 1,2 Shard và 2880 EXP. Không muốn thì dùng 6 Armadillo |
| 12 | Con đầu đàn hiếm; thưởng mốc Bestiary | con đầu đàn: **có**, chỉ khác hình. Thưởng mốc: **chưa làm** | nếu muốn thưởng mốc: Gold 150 / 400 / 1000 / 2500 ở 25 / 50 / 75 / 100 % |

**Tổng cộng** nếu làm hết mọi sự kiện: khoảng 4–5 Elemental Shard và 90 Gold mỗi giờ. Bộ giáp Elemental cần 12 Shard, ElemenStaff cần 20,
nên sự kiện giúp thêm chứ không thay được việc săn.

**Sát thương của sự kiện lên người chơi: không có**, và kế hoạch không đề xuất thêm.

### 11.3 Cải tiến tuỳ chọn **[TC]**, chỉ làm khi được yêu cầu

- Công tắc World Events trong Settings.
- Thú hiền trú bão trong Elemental Storm.
- Nhạc riêng cho sự kiện (cần file nhạc của chủ dự án).
- Bộ lọc "chỉ hiện mục còn thiếu" trong Bestiary.
