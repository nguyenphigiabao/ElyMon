# WILDLIFE_DESIGN.md — Thú hoang, AI, phần thưởng, chết & hồi sinh (Phase 4B)

Cập nhật: 2026-11-30 (4B-1 + review lượt 2 + **4B-2: đủ 27 loài, đòn xa, tăng EXP** — xem §10). Dữ liệu: `data/wildlife.json`. Code: `systems/WildlifeSystem`, `data/WildlifeDatabase`,
`systems/UnitSystem` (Unit loại `Wild`), `core/GameSession` (thưởng, chết/hồi sinh), `ui/DeathScreen`,
`render/CombatRenderer.cpp` (vẽ thú, telegraph), `systems/WildlifeAudio` (âm tổng hợp), art `assets/svg/pets/wild_*`
(sinh bởi `tools/gen_wildlife_svg.py`).

**Mọi con số trong file này là số thử để chơi thử, chờ chủ dự án duyệt** (§5).

## 1. Phạm vi 4B-1 (lượt này) và 4B-2

| | 4B-1 (đã làm) | 4B-2 (sau khi duyệt 4B-1) |
|---|---|---|
| Hệ thống | Toàn bộ: dữ liệu 24 loài, tổ theo vùng/biome, AI, LOD, đòn cắn/húc, thưởng, chết/hồi sinh, Death Screen, xoay biome | Đòn xa (spit/web), đòn đặc biệt (vả của gấu, bay của dơi) |
| Loài xuất hiện | 7 loài Verdant: Rabbit, Deer, Wild Fox, Wild Boar, Wolf, **Bear**, **Tiger**; **Lion** ở Golden Dunes | 19 loài còn lại (art SVG riêng từng loài) |
| Art | 8 rig SVG mới | 19 rig |

19 loài còn lại đã có trong `wildlife.json` với `enabled: false` và `art: ""` (chưa sinh ra ở thế giới). Khi một biome
chưa có loài nào được bật, vùng đó chưa có thú.

## 2. Thú hoang là gì trong code

- Mỗi con là một `Unit` loại `UnitKind::Wild`. Pet, skill, status (Burn, Freeze, Petrify...) đánh trúng chúng như mục tiêu
  bất kỳ: **không đổi gì ở combat/skill của pet**.
- Thú hoang **không** dùng Q/E/F/R, chỉ đòn cơ bản theo loài.
- Hình: rig SVG của hệ thống pet (`gfx/PetRig`) với bộ phận riêng từng loài; vẽ qua một `Pet` giả (proxy) mỗi slot,
  nguyên tố `Neutral` nên **không có aura nguyên tố**. Gạc hươu dùng `crestMode 2` (tĩnh, quay theo đầu).
- Nhãn trên đầu: thanh máu + tên chỉ hiện khi con vật bị thương hoặc đang đánh nhau; dấu "!" vàng khi giật mình,
  đỏ khi lao vào tấn công.

## 3. AI

| Trạng thái | Ý nghĩa |
|---|---|
| Idle / Wander / Rest | Đứng, đi lang thang trong lãnh thổ (tâm tổ + `territory`), nằm nghỉ (mắt nhắm; chỉ loài passive) |
| Flee | Chạy khỏi player/pet: nước rút 3,5 s ở `runSpeed`, sau đó chạy mệt (~62% `runSpeed`) — người chơi/pet đuổi kịp được |
| Chase | Đuổi mục tiêu (player hoặc pet) |
| Attack | Gồng đòn (telegraph) rồi ra đòn |
| Return | Bỏ cuộc, về tổ, hồi `returnHealPerSecond` × Max HP mỗi giây |
| Leaving | Biome của vùng đã đổi: đi xa khỏi player và mờ dần (1,6 s), tan thành làn khói nhẹ |

Hành vi theo nhóm:

- **Passive** (Rabbit, Deer, Wild Fox): **không** chạy khi thấy player hay pet (chủ dự án, review 2026-11-30) — chỉ chạy khi bị tấn công
  (sát thương hoặc status/khống chế của player hay pet), kêu "giật mình". **Wild Fox** có đòn cắn: khi bị dồn sát (< 150) có 50% cắn trả một lần rồi chạy.
- **Neutral** (Wild Boar): mặc kệ người chơi; bị player hoặc pet đánh (kể cả khống chế) thì quay lại đánh kẻ vừa đánh nó.
- **Elite / thú lớn** (Bear, Tiger, Lion): aggressive, ít gặp hơn hẳn (1 tổ/vùng chuẩn, respawn 300 s), sống sâu trong biome (tổ cách trại
  ≥ `eliteCampDistance` 3000), gồng đòn lâu hơn (0,45 s) nên dễ né hơn nhưng đau; tên vàng + thanh máu lớn luôn hiện.
- **Aggressive** (Wolf): thấy player/pet trong `detect` thì đuổi; gọi cả bầy (cùng tổ, trong 900) đuổi theo.
  **Không bao giờ vào trại** (vùng an toàn `campSafeRadius` 900 quanh điểm spawn): không chọn mục tiêu trong trại, né trại
  khi di chuyển, bỏ cuộc khi player chạy vào trại. Bỏ qua player trong `respawnProtection` (5 s) sau khi hồi sinh.

Bỏ cuộc (Chase → Return): mục tiêu chết / được bảo vệ / vào trại, mục tiêu bỏ xa hơn `max(2,5 × detect, 600)`, con vật
đi quá `leash` tính từ tổ, hoặc 8 s không áp sát được.

Đòn đánh (có telegraph trên mặt đất, màu đỏ):

| Đòn | Cách ra đòn | Telegraph |
|---|---|---|
| Bite (Wolf, Wild Fox) | Gồng 0,35 s, cắn nếu mục tiêu còn trong tầm × 1,5 | Hình quạt 84° trước miệng, đầy dần |
| Charge (Wild Boar) | Ở xa ≥ 150: cào đất 0,6 s (khoá hướng ở 0,2 s cuối) rồi lao thẳng 2,6 × `runSpeed`, trúng một lần; ở gần: húc ngắn như cắn | Làn chạy đỏ có mũi tên, đầy dần; bụi tung sau lưng khi lao |
| Pounce (Tiger) | Như Charge nhưng gồng 0,45 s và lao nhanh hơn (3,2 × `runSpeed`), gầm khi bật | Làn đỏ có mũi tên |
| Swipe (Bear) / Sting | Dùng luồng Bite (gấu vả trong tầm 44 × 1,5) | như Bite |
| Spit / Web | Chưa có loài nào bật; làm ở 4B-2 | — |

Sát thương lên player qua `Player::TakeDamage(dmg, lethal = true)` (DEF + khiên như cũ); hình nộm sparring vẫn **không
thể** giết người chơi. Sát thương lên pet qua `Pet::TakeDamage` (có thể làm pet ngất, có thông báo).

## 4. Sinh và hồi sinh (tổ theo vùng — gắn với Dynamic Biome Rotation)

- Bản đồ có 6 vùng cố định; mỗi tổ thuộc một vùng và một loài, **chỉ tồn tại khi vùng đó đang hiển thị biome của loài**.
- Số tổ mỗi vùng = `perRegion` × (diện tích vùng / `referenceRegionArea` 34,56 triệu u² — một vùng của bản đồ 14 400², kẹp 0,5–4); mỗi tổ giữ
  `pack` con (Wolf 2–3, Deer 1–3...). Bản đồ 20 400²: layout đầu **118 tổ, 189 con** (Verdant + sư tử ở Dunes).
- Vị trí tổ: trọng số vùng ≥ 0,85, đất trống (không nước/dung nham/biên), cách trại ≥ `campSafeRadius` + 120
  (loài aggressive ≥ `aggressiveCampDistance` 1700 + 120), cách bãi cỏ phía đông trại ≥ 650, cách tổ khác ≥ 380.
- Ván mới: mọi tổ đầy ngay. Con chết → tổ đợi `respawn` giây rồi sinh lại **ngoài tầm nhìn** (cách player ≥ 1250 và
  ≥ `spawnMinDistance` 1100). Slot của con chết giữ 3 s (đạn đuổi / mục tiêu pet không nhảy sang con mới).
- **Khi xoay biome** (cuối 6 s chuyển tiếp): tổ của biome đã rời vùng "nghỉ hưu" — con đang đánh nhau đánh nốt rồi mới đi;
  con ngoài tầm nhìn biến mất; con trong tầm nhìn đi xa và mờ dần (Leaving). Tổ của biome mới xuất hiện và sinh dần
  ngoài tầm nhìn trong 2–30 s. Vùng Coast (cố định) giữ tổ của nó. Công cụ dev nhảy layout (`--rotation-index`, F5)
  dựng lại toàn bộ tổ ngay.
- **LOD**: AI đầy đủ trong 2400 quanh player; 2400–4200 nghĩ 3 lần/giây; ngoài 4200 ngủ hẳn (không cập nhật, được hồi
  đầy máu, quên mục tiêu). Đo: AI ~0,02 ms/frame.

## 5. Phần thưởng (số thử, chờ duyệt)

| Loài | Nhóm | HP | DEF | Đòn | Sát thương | EXP | Gold | Elemental Shard | Tổ/vùng × con | Respawn |
|---|---|---|---|---|---|---|---|---|---|---|
| Rabbit | Passive | 40 | 0 | — | — | 15 | 1 | — | 18 × 1–2 | 45 s |
| Deer | Passive | 120 | 2 | — | — | 35 | 2 | — | 12 × 1–3 | 60 s |
| Wild Fox ★ | Passive (cắn khi bị dồn) | 90 | 4 | Bite | 8 | 30 | 2 | — | 5 × 1 | 90 s |
| Wild Boar | Neutral | 220 | 6 | Charge | 14 | 60 | 4 | — | 9 × 1–2 | 75 s |
| Wolf | Aggressive (bầy) | 260 | 5 | Bite | 16 | 90 | 5 | 8% | 3 × 2–3 | 120 s |
| Bear (elite) | Aggressive | 1100 | 14 | Swipe | 30 | 400 | 18 | 35% | 2 × 1 | 180 s |
| Tiger (elite) | Aggressive | 850 | 9 | Pounce | 26 | 360 | 16 | 30% | 2 × 1 | 180 s |
| Lion (elite, Dunes) | Aggressive | 950 | 11 | Bite | 28 | 420 | 20 | 35% | 2 × 1–2 | 180 s |

★ = thuần hoá được ở 4E (Wild Fox → Red Fox). Bảng đủ 24 loài nằm trong `data/wildlife.json`.

Quy tắc EXP (chủ dự án tăng hai lần ngày 2026-11-30; hiện tại: player **200%**, pet kill **250%**, assist **150%**; vẫn không nhận cả hai):

- **Player** nhận EXP của loài cho mọi con mà đội (player hoặc pet) hạ được, cộng Gold, và có thể rơi Elemental Shard.
- **Player**: +200% EXP của con thú cho mọi con đội hạ (`rules.playerKillExp`).
- **Pet** hạ đòn cuối: +250% EXP của con thú ("+X EXP" trên đầu pet), `rules.petKillExp`.
- **Player** hạ đòn cuối, pet có góp sức trong `assistWindow` 10 s (gây sát thương, gây status/khống chế, hoặc đang
  hồi máu/khiên/buff cho player): pet +150% ("+X ASSIST EXP"), `rules.petAssistExp`.
- **Pet hỗ trợ** (hệ Water: Otter, hệ Earth: Pangolin, kể cả dạng Mythical Tidal/Quake; chủ dự án, 2026-12-05):
  assist nhận đủ EXP như hạ đòn cuối (250 %, boss: `petExp` đủ thay vì 60 %). `GameSession::SupportPet()`.
- Không góp sức: pet không nhận gì. Pet đang ngất: không nhận gì.
- Đòn tay/công cụ của player lên thú: sát thương = sát thương công cụ + Attack Bonus theo cấp, đẩy lùi nhẹ.

## 6. Player Death & Respawn (Q3, PHASE_4_PLAN §14.1)

- HP về 0 vì đòn thú hoang → chết. Hình phạt áp **một lần** ngay lúc chết: Player Level 1, EXP 0, toàn bộ Inventory
  (Wood, Stone, Apple, Shard, Boss Core), Gold 0, mất công cụ đã chế tạo; tay không được chọn lại.
- Giữ: pet (level, EXP, skill, Skill Point, máu và trạng thái ngất hiện tại — không hồi máu miễn phí), Apple Crossbow
  (đồ khởi đầu), World Map / biome đã khám phá, timer xoay biome, Settings. (Công trình và Chest giữ lại khi có ở 4C.)
- Thế giới dừng hẳn dưới Death Screen (mô phỏng, timer xoay biome, âm thế giới).
- **Death Screen**: cảnh tối dần + viền đỏ, "YOU DIED", "Defeated by a Wolf", hai cột LOST / KEPT, nút **RESPAWN**
  và **SAVE GAME & RETURN TO MENU** (khoá, tooltip: lưu game có ở Save Foundation 4C — không giả lập lưu).
  Nút chỉ bấm được sau khi panel hiện xong (tránh bấm nhầm khi đang giữ chuột).
- **Respawn**: tại trại, HP đầy, status xoá, pet chạy về cạnh người chơi, 5 s được bảo vệ, mọi con đang săn người chơi
  bỏ cuộc về tổ.

## 7. Âm thanh (tổng hợp nguyên bản, mỗi loài một cao độ `pitch`)

`wild/call` (tiếng gọi khi rảnh, nhỏ, cách nhau 10–26 s), `wild/alert` (giật mình), `wild/growl` (gầm khi lao vào),
`wild/bite`, `wild/charge` (khịt + tiếng móng), `wild/hurt`, `wild/die` (rên nhẹ, không ghê), `wild/hit` (đòn của player
trúng lông), `ui/coin`, `player/death` (âm chết trầm, giảm dần; tên cũ `ui/death`, làm lại 2026-12-17), `pet/death` (chuông pet gục, 2026-12-17), `ui/respawn` (chuông đi lên). Bên triển khai không nghe được âm:
cần chủ dự án nghe duyệt.

## 8. Công cụ dev

- `--spawn-wild rabbit,deer,wild_fox,wild_boar,wolf,bear,tiger,lion` (cùng `--quickstart`): đặt các con này quanh người chơi.
- `--die-at-frame N`: chết ở frame N với một nhân vật mẫu (Lv 8, tài nguyên, 2 công cụ, bị Wolf hạ) để chụp Death Screen.
- Graphics Preview trang 8 "Wildlife (Phase 4B)": đứng, chạy, cận cảnh 2x, chỉ số từng loài.
- Test: `TestWildlife` (47 check: dữ liệu, tổ, LOD, AI từng nhóm, telegraph, leash, trại an toàn, thưởng/assist,
  chết/hồi sinh, xoay biome).

## 10. 4B-2 (2026-11-30): 27 loài ở 6 biome

| Biome | Loài (★ thuần hoá được ở 4E; E = elite) |
|---|---|
| Verdant | Rabbit, Deer, Wild Fox ★, Wild Boar, Wolf, Bear E, Tiger E |
| Frozen Tundra | Snow Owl ★, Reindeer, Snow Wolf, Polar Bear E |
| Shadow Woods | Wild Pangolin ★, Bat, Spider (tơ), Wildcat |
| Golden Dunes | Wild Cobra ★, Wild Cheetah ★, Scorpion, Hyena, Lion E |
| Azure Coast | Wild Otter ★, Crab, Sea Turtle, Crocodile E |
| Inferno Highlands | Salamander (phun than), Magma Beetle E (húc), Cinder Toad (phun than) |

- **Art** (`tools/gen_wildlife2_svg.py`, chạy sau `gen_wildlife_svg.py`): dạng hoang của 5 pet khởi đầu là rig Spirit đã duyệt đổi sang màu tự nhiên
  (bỏ crest nguyên tố của Cheetah và Otter; đuôi rắn hổ mang giữ lưỡi); Reindeer/Snow Wolf/Polar Bear/Hyena/Wildcat lấy từ họ hàng 4B-1 và thêm đặc điểm riêng;
  9 dáng mới (Bat có cánh như rig cú, Spider/Scorpion/Crab/Magma Beetle vẽ chân trong thân, Sea Turtle bơi bằng chân chèo, Crocodile đuôi 6 đốt, Salamander,
  Cinder Toad nhảy). Chân vẽ trong thân không cử động riêng (thân vẫn nhún/thở theo rig).
- **Đòn xa**: `spit` (than hồng, 520 u/s, sát thương đầy đủ) và `web` (tơ, 440 u/s, nửa sát thương + Chill 45% trong 2,5 s). Gồng 0,5 s với vạch ngắm đứt
  đoạn; bắn đón đầu mục tiêu đang chạy; trúng player hoặc pet (con nào chắn trước). Thú bắn xa đứng cách ~70% tầm, chỉ cắn khi bị áp sát.
- **Elite vùng ngoài** (Polar Bear, Crocodile, Magma Beetle) theo độ hiếm của gấu/hổ/sư tử: 1 tổ/vùng chuẩn, respawn 300 s; Magma Beetle thành elite thật
  (HP 900, DEF 30, EXP 380).
- **Tổ thú hung dữ tránh landmark** cuối đường mòn (700, elite 1100) để người chơi đến nơi không bị phục ngay.
- Phase 4H, bản đồ 40 800²: hệ số tổ mỗi vùng kẹp 0,5–12 (cũ 0,5–4) để mật độ giữ nguyên: 1180 tổ / 1991 con. Tổ không đặt trong bãi boss (`kBossArenaClear` + lãnh thổ loài). Thú đang được thuần (đã cho ăn, người chơi trong 120) đứng chờ, không đi lang thang.
- Bản đồ 20 400²: 283 tổ / 474 con trên toàn bản đồ (LOD: chỉ con trong 2400 quanh player chạy AI đầy đủ).

## 9. Câu hỏi mở cho chủ dự án

1. Bảng số §5 (HP, sát thương, EXP, Gold, mật độ, thú lớn) — chơi thử rồi chỉnh.
2. Pet **không** tự đánh trả thú đang tấn công player (giữ nguyên AI pet: chỉ đánh khi được ra lệnh chuột phải).
   Có muốn pet tự bảo vệ player/khỏi bị đánh không?
3. Wolf hạ người chơi Lv 1 tay không khá nhanh (16 sát thương/1,4 s; người chơi 100 HP). Tổ sói ở xa trại ≥ 1700, nhưng
   có muốn giảm thêm không?

## 11. Thú hoang của 24 Base Pet theo biome chủ dự án (2026-12-09)

Chủ dự án giao biome và tính cách cho dạng hoang của 24 Base Pet. Cả 24 đã có rig SVG màu tự nhiên từ trước (`tools/gen_wildlife*_svg.py`,
`tools/gen_base_pets_svg.py`), nên lượt này chỉ đổi dữ liệu `data/wildlife.json`.

| Biome | Loài (H = hung dữ, T = tự vệ, Hi = hiền; E = elite) |
|---|---|
| Golden Dunes | African Wild Dog H, Lion H E, Golden Eagle T, Rhinoceros H E, Elephant T E, Armadillo Hi, Scorpion H |
| Verdant Forest | Bengal Tiger H E, Reindeer Hi, Jaguar H E, Peregrine Falcon T, African Wild Dog H, Komodo Dragon H |
| Frozen Tundra | Arctic Fox (giữ: hiền, cắn khi bị dồn), Polar Bear H E, Snow Leopard T, Reindeer Hi (giữ từ 4B-2) |
| Shadow Woods | Scorpion H, Tarantula H, Poison Dart Frog T, Komodo Dragon H |
| Azure Coast | Sea Turtle Hi, Electric Eel T, Crocodile H E (giữ), Octopus T, Blue Crab T |

- **Nhiều biome:** `"biomes": ["GoldenDunes", "VerdantForest"]` thay cho `"biome"` (phần tử đầu là biome nhà). `WildSpecies::LivesIn(b)`;
  `BuildNests` đặt tổ ở mọi vùng đang hiện một trong các biome đó; khi xoay biome, tổ chỉ bị dời nếu biome mới của vùng không có trong danh sách.
  Bốn loài hai biome: Wild Dog, Scorpion, Komodo (theo chủ dự án), Reindeer (Verdant theo chủ dự án + Tundra có từ 4B-2).
- **Chưa thuần thì không nguyên tố:** Electric Eel, Octopus, Poison Dart Frog bỏ đạn `spit`, Tarantula bỏ `web`; cả bốn cắn.
- **Số theo tự nhiên** (số thử): Elephant 1600 HP / DEF 20 / 34 sát thương / tầm vòi 60; Rhino 1250 HP / DEF 26 / húc 30 / phát hiện 300 (mắt kém);
  Wild Dog 210 HP / 12 sát thương / cắn 1,0 s / bầy 3–4; Golden Eagle 190 HP / vuốt 18; Falcon 90 HP / vuốt 11 / chạy 500;
  Komodo 640 HP / DEF 15 / 23 sát thương; Dart Frog 80 HP / 9; Eel cắn 15; Tarantula cắn 15. Thức ăn thuần: Armadillo `cactus_fruit` hoặc `glow_grub`,
  Reindeer `berries` hoặc `frost_berry`.
- Toàn bản đồ 1573 tổ / 2639 con (cũ 1180 / 1991): thêm do Wild Dog, Scorpion, Komodo, Reindeer có tổ ở hai biome và bầy chó lớn hơn.

## 12. Thú hoang bơi qua hồ và sông (2026-12-17)

Chủ dự án chơi thử thấy Tiger đứng ở bờ hồ Verdant, không bơi theo người chơi và pet. Nguyên nhân: mọi loài thú hoang va chạm và lái hướng
theo `Terrain::MoveFree` (nước sâu chặn, chỉ băng ở Tundra đi được). Yêu cầu: mọi loài đều bơi được, trừ Golden Eagle và Peregrine Falcon bay qua.

- **Va chạm:** thú hoang dùng `CollisionSystem::Mode::Walker` như người chơi (`UnitSystem::Update`): chỉ dung nham và biên bản đồ chặn.
  Lái hướng (`WildlifeSystem::Move`) và điểm dừng cú vồ/húc dùng `Terrain::WalkerFree`.
- **Bơi:** `Terrain::SwimDepth` (0 trên đất, băng, dung nham và mép nước nông; lên 1 qua vạch lội) dùng chung với người chơi và pet
  (`GameSession::FootingAt`). Thú đi `Lerp(1, 0,2, SwimDepth)` tốc độ (`Terrain::kSwimSpeed` = `GameSession::kSwimSpeed` = 0,2), kể cả cú vồ/húc trong nước;
  `Unit::swimming` (SwimDepth ≥ 0,5), `Unit::footSpeed`. Khi vẽ: lớp nước + viền bọt như pet bơi (`WorldRenderer::DrawImmersion` trong `DrawWildUnit`).
- **Bay:** `"flies": true` (`WildSpecies::flies`) ở `golden_eagle` và `peregrine`: qua nước đủ tốc độ, không hiệu ứng bơi; dung nham vẫn chặn.
  Snow Owl và Bat vẫn bơi (chủ dự án chỉ nêu Eagle, Falcon); muốn cho bay thì thêm `"flies": true`.
- **Biển sâu (bên triển khai chọn):** thú không nghẹt thở, nhưng không chủ động ra biển sâu: hướng nào có điểm dò rơi vào biển sâu bị trừ điểm (như trại an toàn),
  cú vồ/húc dừng trước biển sâu. Bị hất ra đó thì bơi về.
- **Giữ nguyên:** dung nham chặn, trại an toàn, leash, quay về tổ; chỗ đặt tổ và đích đi lang thang vẫn trên đất (`MoveFree`), nên thú chỉ xuống nước
  khi đuổi, chạy trốn, về tổ hoặc đích nằm bên kia hồ. Boss, minion, Celestial không đổi.
- **Chấp nhận (ghi lại):** thú bơi chậm nên người chơi đứng trên bờ đánh được; thú bị đánh chạy xuống hồ cũng dễ bị đuổi kịp.
- Không có âm mới (không có tiếng té nước khi thú xuống nước; người chơi và pet vẫn có).
- Test (`tests/test_main.cpp`, sau test sói trên băng): Tiger bị khiêu khích từ bờ bơi ra giữa hồ theo người chơi, tốc độ bơi < 30 % tốc độ chạy;
  Peregrine Falcon qua hồ không bơi, tốc độ trên nước > 60 % tốc độ chạy; dung nham vẫn đẩy thú ra.

## 13. Loài sống dưới nước bơi bằng tốc độ trên cạn (2026-12-19)

Chủ dự án yêu cầu. `"swims": true` (`WildSpecies::swims`): Wild Otter, Crab, Blue Crab, Sea Turtle, Crocodile, Electric Eel, Octopus bơi không chậm (`footSpeed` 1) và không tránh biển sâu. Snow Owl thêm `"flies": true` (bay qua nước như Golden Eagle, Peregrine Falcon). Các loài khác vẫn bơi ×0,2 như §12.

## 14. Thú biển bơi ngoài khơi (2026-12-25)

Chủ dự án yêu cầu: Electric Eel, Crab, Blue Crab, Sea Turtle, Octopus bơi qua lại ngoài biển, từ bờ ra khơi xa, để trận Reefbreaker và Abyssal Kraken không trống trơn.

- `"atSea": N` trong `data/wildlife.json` = số nhóm trên mỗi `referenceRegionArea` (34,56 triệu đơn vị²) mặt biển: Crab 5, Blue Crab 5, Octopus 6, Sea Turtle 7, Electric Eel 7 (số thử). Thú trên bờ giữ nguyên số lượng.
- Mỗi boss biển có thêm một vòng tối đa 16 nhóm ở cách tâm 780–1300. Lõi bãi đấu (640) không có tổ và không là đích bơi, nên thú ở quanh trận chứ không tụ giữa trận.
- Bơi gần như không nghỉ, tầm lang thang rộng gấp 1,6 lần `territory`, đích luôn ở mặt nước hở (`Nest::sea`, `WildlifeSystem::BuildSeaNests`). Biển và Azure Coast không đổi chỗ khi xoay biome nên tổ biển chỉ dựng một lần mỗi thế giới.
- Tính cách, máu, phần thưởng, thuần hoá, hồi sinh như con trên bờ: chỉ đánh lại khi bị đánh. Loài sống dưới nước (`swims`) khi bơi không còn lớp nước phủ và vòng bọt tròn: thay bằng quầng nước sáng dưới thân và vệt rẽ nước hình chữ V, để nhìn rõ trên nền biển sâu.

## 15. Thú elite hung dữ dễ gặp hơn (2026-12-26)

Chủ dự án yêu cầu, để đỡ đi tìm lâu. Chỉ dữ liệu `data/wildlife.json`: biome có nhiều loài elite hung dữ thì `perRegion` 1 → 2 (Bear, Tiger, Jaguar, Lion, Rhinoceros), biome chỉ có một loài thì 1 → 3 (Polar Bear, Crocodile, Magma Beetle); `respawn` 300 → 180 s. Số thử. Các ghi "1 tổ / 300 s" ở §5 và §10 trước đó là lịch sử.

Đo trên bản đồ thật (khoảng cách trung bình từ một điểm bất kỳ trong biome tới tổ elite hung dữ gần nhất):

| Biome | Số tổ | Khoảng cách |
|---|---|---|
| Verdant (Bear, Tiger, Jaguar) | 66 → 129 | 1664 → 1220 |
| Dunes (Lion, Rhinoceros) | 30 → 60 | 2146 → 1713 |
| Tundra (Polar Bear) | 21 → 62 | 2948 → 2017 |
| Coast (Crocodile) | 15 → 43 | 1822 → 1118 |
| Inferno (Magma Beetle) | 17 → 50 | 2996 → 1693 |

Giữ nguyên: máu, sát thương, phần thưởng, tỉ lệ thuần, khoảng cách trại 3000, Elephant (tự vệ). Shadow Woods vẫn không có elite hung dữ. Save cũ có hiệu lực khi Continue (tổ không nằm trong save).

## 16. Thú trong quest NPC dễ tìm hơn (2026-12-26)

Chủ dự án chơi thử: vẫn khó tìm Snow Leopard; yêu cầu tăng mọi loài mà quest NPC cần. Mục tiêu bên triển khai chọn: từ một điểm bất kỳ trong biome, tổ gần nhất của loài cần săn cách trung bình không quá ~1200. Chỉ dữ liệu `data/wildlife.json` (số thử; thay các số của §15 ở những loài trùng).

| Quest cần | `perRegion` | Khoảng cách trung bình |
|---|---|---|
| Snow Leopard | 2 → 8 | 2226 → 1055 |
| Polar Bear E | 3 → 6 | 1925 → 1193 |
| Snow Wolf | 4 → 7 | 1380 → 1154 |
| Wolf | 3 → 6 | 1626 → 1177 |
| Bear, Tiger, Jaguar E | 2 → 3 | 1221 → 993 |
| Bat | 4 → 8 | 1523 → 1127 |
| Spider / Tarantula | 6 → 8 / 3 → 5 | 1034 → 801 |
| Hyena | 3 → 7 | 1766 → 1116 |
| Lion, Rhinoceros / Elephant E | 2 → 3 / 1 → 2 | 1307 → 1061 |
| Crab / Blue Crab | 10 → 12 / 4 → 6 | 465 → 413 |
| Electric Eel | 3 → 6 | 1070 → 790 |
| Cinder Toad | 6 → 9 | 1259 → 959 |
| Salamander | 8 → 10 | 1032 → 882 |
| Magma Beetle E | 3 → 6 | 1863 → 1192 |

- **Hồi sinh:** loài thường trong quest tối đa 90 s (Wolf, Snow Wolf, Hyena 120; Snow Leopard 150; Cinder Toad 110; Tarantula 110; Spider, Electric Eel 100 trước đó); Elephant 300 → 180 s.
- Toàn bản đồ 6591 → 7875 con. Chỉ số, phần thưởng, tính cách, tỉ lệ thuần, vùng an toàn quanh trại giữ nguyên.
- Test `TestNpcQuests`: mỗi quest săn thú phải có ít nhất 60 tổ của loài cần trong biome của NPC và hồi sinh nhanh, nên thêm quest mới với loài hiếm sẽ báo lỗi.
