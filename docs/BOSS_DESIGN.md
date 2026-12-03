# BOSS_DESIGN.md — Biome Bosses (Phase 4G)

Trạng thái 2026-12-03: **Verdant Forest đã duyệt và commit (`ab77472`). Frozen Tundra (Rimefang, Frostwing Dragon) + Stamina đã duyệt và commit (`0e63559`).** Bốn biome còn lại chưa làm.
Hình dựa trên ảnh lineup chủ dự án gửi. Mọi số liệu trong `data/bosses.json` là số thử.

## Luật chung
- Mỗi biome một Sub Boss (Lv 20+, tự xuất hiện) và một Main Boss (Lv 40+, chỉ xuất hiện khi được triệu hồi). Cấp là thông tin hiển thị, không khoá.
- Boss là `Unit` loại `Boss`; điểm yếu là `BossPart`. Skill của pet, cận chiến và mũi tên đều đánh trúng.
- Một đòn chỉ trúng mỗi mục tiêu một lần (`BossStrike::group`).
- Khi đang đánh boss, đồng hồ xoay biome dừng; camera lùi ra (0,86 Sub / 0,74 Main).
- Không xây công trình trên bãi boss ("Ancient ground").
- World Map hiện đền và Sub Boss ở biome đã khám phá.

## Brambleback (Sub, Lv 20)
6000 HP. Lang thang ở Verdant, cách trại ≥ 3000, sinh lại sau 600 s. Bị kéo xa thì về ổ và hồi máu.

| Đòn | Cảnh báo | Nội dung |
|---|---|---|
| Charge | làn đỏ 1,05 s | Lao thẳng, để lại gai chậm. Đâm vào tường, cây lớn hoặc công trình thì DAZED 2,6 s, nhận ×1,3 |
| Gore | quạt 0,62 s | Húc gần |
| Thorns | 7 vòng 0,95 s | Vành gai quanh mục tiêu, chừa một khe thoát |
| Quills | 0,85 s | Bắn 16 gai, chỉ khi dưới 40 % HP |

Thưởng: 800 EXP, 150 Gold, 3 Shard, 4 Hide, 2 Fang, **1 Heartseed**.

## Ancient Treant (Main, Lv 40)
24 000 HP, đền cố định trong vùng Verdant. Đứng cạnh đền, bấm **G** để dâng 1 Heartseed. Vành rễ bán kính 780 đánh dấu bãi đấu; rời bãi 8 s thì Treant ngủ lại.

- **Điểm yếu:** 3 mắt nhựa 1500 HP. Còn mắt thì thân chỉ nhận 45 %. Vỡ cả ba: EXPOSED 8 s, nhận ×1,5, sau đó mắt mọc lại.
- **Ba giai đoạn** (66 %, 33 %): thêm đòn và nhanh dần.
- **Đòn:** slam, sweep, roots (làn rễ), logs (ném khúc gỗ), grasp (trói 1,4 s), ring (vòng nở), fury (ba vòng lá + rễ, giai đoạn cuối).

Thưởng: 3000 EXP, 500 Gold, 10 Shard, 60 Wood, **1 Boss Core**. Pet hỗ trợ nhận 60 % EXP.

## Stamina (chạy nhanh, 2026-12-03)
Chủ dự án thấy đi bộ không né kịp chiêu boss. Giữ **Shift** khi đang di chuyển để chạy ×1,5 tốc độ. Thanh stamina vàng nằm dưới HP người chơi.

- 100 stamina. Hao 24/s ở Lv 1, mỗi cấp hao ít hơn 1,5 %, sàn 40 % (Lv 40 ≈ 10/s): Lv 1 chạy liền ≈ 4 s, Lv 20 ≈ 6 s, Lv 40 ≈ 10 s.
- Ngừng chạy 0,8 s thì hồi 22/s. Cạn sạch thì **hụt hơi**: không chạy được tới khi hồi lại 25.
- Hồi sinh thì đầy stamina. Stamina không ghi vào save (save vẫn v5).
- Số trong `data/balance.json` → `player` (`sprintMultiplier`, `stamina*`), là số thử.

## Rimefang (Sub, Lv 20, Frozen Tundra)
6400 HP, DEF 20, chạy nhanh (215). Lang thang ở vùng đang là Tundra, cách trại ≥ 3000, sinh lại sau 600 s; bị kéo xa thì về ổ và hồi máu.

| Đòn | Cảnh báo | Nội dung |
|---|---|---|
| Snow Burrow | đào 0,8 s, vòng 0,6 s | Chui xuống tuyết, thành **ụ tuyết** có hàng tinh thể băng trên lưng nhô lên như vây cá, đuổi theo con mồi (330/s: nhanh hơn đi bộ 280, chậm hơn chạy 420; quay chậm nên né ngang hoặc dắt vòng quanh cây được) tối đa 2,6 s. Ụ dừng, phồng lên, vòng cảnh báo 0,6 s, rồi phá tuyết vọt lên cắn (66, làm chậm). **Cắn trúng người chơi** thì sói nhảy ra khỏi tuyết, rũ tuyết 0,6 s rồi đánh tiếp (không có cửa phản công). **Cắn hụt** (người chơi đã ra khỏi vòng) thì **kẹt nửa thân trong tuyết (STUCK!) 2,3 s, nhận ×1,3**. Nếu ụ đâm vào cây lớn/đá/nước/công trình thì vọt lên ngay chỗ đó và, nếu hụt, kẹt **3,2 s**. Dưới tuyết chỉ nhận 20 % sát thương. Dưới 40 % HP: ụ nhanh hơn, vòng nổ to hơn, hất 5 cục tuyết ra xung quanh, kẹt 1,9 s |
| Bite | quạt 0,55 s | Cắn gần, trúng thì Chill |
| Snowball | 3 vòng 0,85 s | Ném 3 cục tuyết bay vòng cung, nổ tuyết và làm chậm |
| Circle | vòng 0,9 s (dưới 40 %) | Chạy vòng quanh con mồi bán kính 330, để vệt băng làm chậm trên đường, rồi chui xuống tuyết (Snow Burrow ngắn 1,1 s) |

Chủ dự án thấy cú lao thẳng (Lunge) giống húc của Brambleback, nên ngày 2026-12-03 Lunge được thay bằng Snow Burrow: Brambleback là "làn thẳng + đâm tường", Rimefang là "kẻ săn ngầm dưới tuyết + kẹt khi vọt lên".

Thưởng: 850 EXP, 160 Gold, 3 Shard, 4 Hide, 3 Fang, **1 Rime Crystal**.

## Frostwing Dragon (Main, Lv 40, Frozen Tundra)
26 000 HP, DEF 35, **Frost Altar** cố định trong vùng Tundra (minimap ghi chữ xanh băng). Đứng cạnh đền, bấm **G** để dâng 1 Rime Crystal; rồng lượn từ trời xuống. Bãi đấu viền bằng cọc băng; rời bãi thì rồng bay đi.

- **Điểm yếu / cửa phản công:** khi đang bay rồng chỉ nhận **30 %** sát thương. Sau cú Dive nó **đâm xuống đất (GROUNDED!)**, trái tim băng lộ ra 4,5 s, nhận ×1,6. Sau Claw/Tail/Breath/Pillars cũng có khoảng hồi đòn để đánh.
- **Giai đoạn 1:** Claw (vuốt), Tail (quét đuôi khi người chơi ở phía sau), Breath (thở băng hình quạt, 5 nhịp, làm chậm), Pillars (hàng cột băng mọc theo làn).
- **Giai đoạn 2 (66 %):** thêm Dive (bay lên, khoá làn + vòng rơi, bổ nhào 1500, đâm đất) và Hail (bay lơ lửng, mưa băng rơi trong bãi, có vòng báo).
- **Giai đoạn 3 (33 %):** thêm Nova (3 vòng băng nở), Breath quét ngang, ra đòn nhanh hơn.

Thưởng: 3200 EXP, 550 Gold, 10 Shard, 60 Stone, 6 Chitin, **1 Boss Core**.

## Save
Format **v5**: khoá tuỳ chọn `bosses` (thời gian sinh lại, số lần hạ, Main Boss đang được triệu hồi). Lưu giữa trận Main Boss rồi Continue thì được trả lại Heartseed. Đọc v1–v4.

## Code
`data/bosses.json` → `data/BossDatabase`; `systems/BossSystem` (khung) + `systems/VerdantBosses` (AI Verdant, điều phối theo id) + `systems/TundraBosses` (AI Tundra + dáng sói/rồng); `BossVfx`, `BossAudio` (20 + 28 recipe); `core/BossActions` (nối vào GameSession); `gfx/BossArt` + `render/BossRenderer`; SVG `assets/svg/bosses/`, sinh bằng `tools/gen_boss_verdant_svg.py` và `tools/gen_boss_tundra_svg.py`.

Chữ và âm riêng từng boss nằm trong `bosses.json` (`summon`, `shrine`, `openText`, `exposedLabel`, `exposedMessage`, `nodeLabel`, `nodeMessage`, `roarSound`, `hurtSound`, `dieSound`, `airborneTaken`), nên biome sau chỉ thêm dữ liệu + file AI. Save vẫn v5 (dữ liệu boss khoá theo id).

## Thử nhanh
**Boss Test:** chỉ `--spawn-boss <id>` (không `--quickstart`) thì mở màn hình chọn pet có tiêu đề "Boss Test: <tên boss>", chọn xong vào đấu ngay; không ghi save thật; `--pick-at N` tự chọn ở frame N (chụp ảnh). Có `--quickstart <pet>` thì bỏ qua bước chọn. `--spawn-boss brambleback|ancient_treant|rimefang|frostwing_dragon` (player luôn Lv 50 + đồ mẫu, pet luôn Lv 40 và nâng đủ skill), `--boss-move <id>`, `--boss-hit <frame> <damage>` (-1 = phá điểm yếu), `--view arena0` (đền Verdant), `--view arena1` (Frost Altar), `--sprint` (giữ chạy nhanh để chụp thanh stamina).
