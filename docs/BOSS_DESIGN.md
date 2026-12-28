# BOSS_DESIGN.md — Biome Bosses (Phase 4G)

Trạng thái 2026-12-04. Verdant Forest, Frozen Tundra, Shadow Woods và Golden Dunes đã được duyệt. Azure Coast và Inferno Highlands chưa triển khai boss.
Hình dựa trên ảnh lineup chủ dự án gửi. Mọi số liệu trong `data/bosses.json` là số thử.

## Luật chung
- **EXP (chủ dự án, 2026-12-28):** hạ Sub Boss được 70 %, Main Boss 140 % số EXP cần cho cấp hiện tại, tính riêng cho người chơi và cho pet đang đi cùng (`subExpPct`, `mainExpPct` trong `data/bosses.json`). Pet nhận đủ dù không tham gia hay đang gục. Số EXP cố định ghi ở từng boss bên dưới là mức tối thiểu, chỉ lớn hơn ở khoảng mười cấp đầu. EXP quest NPC cộng thêm như cũ.
- Mỗi biome một Sub Boss (Lv 20+, tự xuất hiện) và một Main Boss (Lv 40+, chỉ xuất hiện khi được triệu hồi). Sáu boss đầu dùng cấp đề xuất. Riêng Ancient Altar của Golden Dunes yêu cầu player đạt Lv 40 mới nhận lễ vật.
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
- **Giai đoạn 1:** Claw (vuốt), Tail (quét đuôi khi người chơi ở phía sau), Breath (thở băng hình quạt, 5 nhịp, làm chậm; từ 2026-12-24 xoè ra từ đầu rồng, tầm 620 tính từ đầu, mục tiêu ở sát thân thì rồng lùi lại khi lấy hơi), Pillars (hàng cột băng mọc theo làn).
- **Giai đoạn 2 (66 %):** thêm Dive (bay lên, khoá làn + vòng rơi, bổ nhào 1500, đâm đất) và Hail (bay lơ lửng, mưa băng rơi trong bãi, có vòng báo).
- **Glacial Dominion (từ giai đoạn 2, 2026-12-25):** chiêu tất sát diện rộng, như Lava Dominion của Infernal Dragon nhưng quanh thân rồng. Báo 1,8 s bằng vùng đỏ bán kính 560; rồng giáng xuống, một mảng băng lan ra tới rìa trong 0,7 s, tinh thể băng đâm lên theo ba đợt. Trúng: 120 sát thương, bị đóng băng ngay 1,6 s (mỗi mục tiêu một lần). Mảng băng ở lại 7 s: chậm 45 %, 10 sát thương mỗi 0,6 s, tích băng; thôi gây hại ở 0,9 s cuối khi đang vỡ. Hồi 18 s. Tâm mảng băng được kéo về phía giữa bãi nên lúc nào cũng còn đất trống để thoát. Sau đòn rồng hở 1,5 s. Số liệu là số thử.
- **Giai đoạn 3 (33 %):** thêm Nova (3 vòng băng nở), Breath quét ngang, ra đòn nhanh hơn.

**Ngang tầm Infernal Dragon (chủ dự án yêu cầu 2026-12-25; số thử):**

| Chiêu | Sát thương | Quy mô |
|---|---|---|
| Claw | 110 → 120 | tầm 330 → 390, góc 120° → 130° |
| Tail | 96 → 134 | tầm 410 → 480, góc 170° → 200° |
| Breath | 5 × 31 → 6 × 28 | tầm 620 → 700, góc 70° → 76° |
| Pillars | 94 → 110 | 1 → 3 hàng cột (giai đoạn 3: 5), dài 900 → 1000, rộng 64 → 74 |
| Dive | 134 → 150 | vòng rơi 210 → 250 |
| Hail | 77 → 100 | mỗi viên 92 → 105 |
| Nova | 101 → 110 | vòng băng dày 140 → 160 |

- **Mỗi đòn đánh trúng là đóng băng ngay** 1,6 s (`"frost": 4` = đủ stack trong một đòn), cả người chơi lẫn pet. Sau khi tan băng có 2,5 s (`BossSystem::kFreezeGuard`) chỉ bị chậm chứ không bị đóng băng lại, để không bị khoá đứng im tới chết. Vũng băng trên đất vẫn cộng dồn như cũ. Rimefang không đổi (đủ 4 lần mới đóng băng).

Thưởng: 3200 EXP, 550 Gold, 10 Shard, 60 Stone, 6 Chitin, **1 Boss Core**.

## Duskweaver (Sub, Lv 20, Shadow Woods)
Theo ảnh lineup: sói bóng tối bị tha hoá, lông tím sẫm dựng gai, xoắn ốc tím phát sáng trên vai, sừng cong, mắt tím. 6200 HP, DEF 18, tốc độ 205. Lang thang ở vùng đang là Shadow Woods, luật ổ/sinh lại như Rimefang.

| Đòn | Cảnh báo | Nội dung |
|---|---|---|
| Rend | quạt 0,55 s | Hai vuốt liên tiếp (trái rồi phải, cách 0,32 s), 46 mỗi vuốt, đẩy lùi |
| Web | 5 làn 0,75 s | Phun 5 cục tơ theo hình quạt (dưới 40 %: 7 cục, quạt rộng hơn), 30 sát thương, **trói chân 0,9 s** |
| Shadow Step | vòng 0,9 s | Chìm vào **đốm tối** dưới chân (để lại đốm), đi trong bóng tối (chỉ thấy đốm đen + hai mắt tím, nhận 20 % sát thương), trồi lên từ đốm tối gần con mồi nhất (hoặc mở đốm mới cạnh con mồi), vòng cảnh báo rồi cắn 62. Đốm tối tồn tại 12 s, đứng trong đó bị 8 sát thương/nhịp |
| Shadow Split | mỗi cú vồ 0,7 s | Tách thành Duskweaver thật + **2 bóng** (dưới 40 %: 3) chạy vòng quanh con mồi, rồi lần lượt vồ (52) theo thứ tự ngẫu nhiên. Bóng hơi trong, nhấp nháy và **không có bóng đổ**: đó là dấu để nhận ra con thật. Đánh bóng không mất máu boss. **Đánh trúng con thật → REVEALED!**: mọi bóng tan, boss choáng 2,6 s (2,2 s khi điên), nhận ×1,3 |

**Shadow Split và lửa / độc (2026-12-25, chủ dự án yêu cầu):** lúc bắt đầu tách, mọi hiệu ứng trên người nó (cháy, độc, chậm...) bị xoá, hiện chữ `CLEANSED!`. Trong lúc ẩn giữa các bóng không hiệu ứng nào bám được, vùng lửa / độc / dung nham dưới đất, gai bẫy và đạn dẫn đường bắn từ trước không trúng nó, pet bỏ mục tiêu đang đánh; đèn và chấm trên minimap cũng không chỉ ra con thật. Chỉ đòn đánh trực tiếp trúng con thật mới lộ diện (`Unit::hiddenSince`).

Phản công: cửa sổ REVEALED trong Split, khoảng hồi đòn sau Rend/Web/Step. Khoảng cách không an toàn vì Web và Step đều đuổi được người chơi đứng xa. Dưới 40 % HP: nhanh hơn, thêm tơ, thêm bóng, đi bóng tối nhanh hơn.

Thưởng: 900 EXP, 170 Gold, 3 Shard, 3 Hide, 4 Silk, **1 Dusk Spore**.

## Mycelium King (Main, Lv 40, Shadow Woods)
Theo ảnh lineup: vua nấm khổng lồ, mũ nấm tím phát sáng có đốm và vương miện nấm gai, mặt thú dưới vành mũ (mắt xanh chanh, nanh), xúc tu sợi nấm. 25 000 HP, DEF 32, chậm (70). **Fungal Ring** cố định trong Shadow Woods (vòng nấm quanh bệ đá, minimap ghi chữ tím). Bấm **G** dâng 1 Dusk Spore; vua nấm trồi lên từ vòng nấm. Bãi đấu viền bằng nấm phát sáng; rời bãi thì vua chìm xuống.

- **Điểm yếu:** 3 **ổ bào tử** mọc quanh bãi đấu (vòng 62 % bán kính bãi), nối với vua bằng mạch sáng. Còn ổ thì vua chỉ nhận **40 %** sát thương. Phá cả 3 ổ (1400 HP/ổ) → **WILTED!**: mũ ngửa ra, mang lộ 8 s, nhận ×1,6. Hết cửa sổ thì 3 ổ mới mọc ở chỗ khác.
- **Giai đoạn 1:** Lash (quất xúc tu hình quạt, 88), Spores (ném 3 túi bào tử bay vòng cung, có vòng báo, nổ thành **mây độc**), Ring (vòng nấm mọc quanh con mồi, 80, để lại mây độc; giai đoạn 2+ thêm vòng thứ hai), Shift (chìm xuống, **mạch sáng** chạy dưới đất tới ổ gần con mồi nhất rồi trồi lên ở đó, 90).
- **Sporeling vẽ lại (2026-12-25):** vỏ rễ nhợt dưới chiếc mũ nấm rách có chóp cong, hốc mắt và hàm răng lởm chởm sáng từ bên trong, vuốt rễ. Chạy nhún, mũ lắc theo sau, để lại bóng mờ tím; sắp nổ thì phồng lên, mũ bị ánh sáng đẩy bật lên. Luôn đứng thẳng: đi sang trái thì lật ngang (`DrawSpriteUpright`). Lỗi lộn ngược cũng có ở vòng nấm quanh bãi, cột băng của Frostwing, san hô của Kraken, đá của Infernal Dragon; đã sửa cùng chỗ. Máu, tốc độ, sát thương không đổi.
- **Giai đoạn 2 (66 %):** thêm Swarm: mỗi ổ còn sống nhả một **sporeling** (220 HP) lạch bạch đuổi theo, tới gần thì phồng lên 0,7 s rồi nổ 48 + mây độc. Đánh chết sporeling trước khi nổ thì không sao.
- **Giai đoạn 3 (33 %):** thêm Spiral: đứng yên xoay mũ, phun 2 nhánh xoắn bào tử (giai đoạn 3: 3 nhánh), mỗi viên 34. Mọi đòn ra nhanh hơn.
- **Mây độc** (patch Spores): 10 sát thương/nhịp khi đứng trong, tan sau 6 s; mây gần nhau gộp lại thay vì chồng.

Thưởng: 3400 EXP, 600 Gold, 10 Shard, 5 Glow Grub, 4 Chitin, **1 Boss Core**.

## Save
Format **v5**: khoá tuỳ chọn `bosses` (thời gian sinh lại, số lần hạ, Main Boss đang được triệu hồi). Lưu giữa trận Main Boss rồi Continue thì được trả lại vật phẩm đã dâng (Heartseed, Rime Crystal, Dusk Spore, Sunscar Relic, Abyssal Conch). Đọc v1–v4.

## Hiệu ứng chiêu (2026-12-24, chờ chủ dự án xem)
Hình của mọi chiêu làm lại, xem `docs/VFX_OVERHAUL.md` §2f. Chiêu, số liệu, vùng cảnh báo, âm và rung không đổi. Hình từng đòn ở `src/systems/bosses/*Art.cpp`.

## Code
`data/bosses.json` → `data/BossDatabase`; `systems/BossSystem` (khung) + `systems/VerdantBosses` (AI Verdant, điều phối theo id) + `systems/TundraBosses` (AI Tundra + dáng sói/rồng) + `systems/ShadowBosses` (AI Shadow + dáng sói bóng/vua nấm); `BossVfx`, `BossAudio` (20 + 28 + 27 recipe); `core/BossActions` (nối vào GameSession); `gfx/BossArt` + `render/BossRenderer`; SVG `assets/svg/bosses/`, sinh bằng `tools/gen_boss_verdant_svg.py`, `tools/gen_boss_tundra_svg.py` và `tools/gen_boss_shadow_svg.py`.

Khung boss thêm cho Shadow: **minion** (`BossMinion`: bóng của Duskweaver, sporeling; là `Unit` BossPart không phải điểm yếu, `ownerUnit = -1`, nên đánh chúng không tính là đánh boss), strike gắn minion (`BossStrike::minion`, huỷ khi minion mất), ổ điểm yếu đặt cố định quanh bãi (`nodeRing`), đạn tơ trói chân (`BossShot::root`), patch Gloom/Spores.

Chữ và âm riêng từng boss nằm trong `bosses.json` (`summon`, `shrine`, `openText`, `exposedLabel`, `exposedMessage`, `nodeLabel`, `nodeMessage`, `roarSound`, `hurtSound`, `dieSound`, `airborneTaken`), nên biome sau chỉ thêm dữ liệu + file AI. Save vẫn v5 (dữ liệu boss khoá theo id).

## Thử nhanh
**Boss Test** (2026-12-24: có `Test Bosses.cmd`; người chơi có mọi vũ khí ở phím 1–9 và K, 10 000 Gold, nguyên liệu giáp; P đổi ngay sang bất kỳ pet nào trong 48)**:** chỉ `--spawn-boss <id>` (không `--quickstart`) thì mở màn hình chọn pet có tiêu đề "Boss Test: <tên boss>", chọn xong vào đấu ngay; không ghi save thật; `--pick-at N` tự chọn ở frame N (chụp ảnh). Có `--quickstart <pet>` thì bỏ qua bước chọn. `--spawn-boss brambleback|ancient_treant|rimefang|frostwing_dragon|duskweaver|mycelium_king` (player luôn Lv 50 + đồ mẫu, pet luôn Lv 40 và nâng đủ skill), `--boss-move <id>`, `--boss-hit <frame> <damage>` (-1 = phá điểm yếu), `--view arena0` (đền Verdant), `--view arena1` (Frost Altar), `--view arena2` (Fungal Ring), `--sprint` (giữ chạy nhanh để chụp thanh stamina).

## Golden Dunes

**Sandscar Scorpion** (Sub, Lv 20, 6.800 HP) có giáp sa thạch phân đốt, tám chân, hai càng và đuôi hổ phách. Pincer kẹp theo hình quạt. Sand Surge đẩy một làn cát thẳng. Burrow đánh dấu điểm trồi lên trước khi lặn xuống, để lộ vệt cát chuyển động trên đường tới đó. Amber Pulse đánh một vành khuyên, đứng sát thân hoặc ra ngoài vành đều tránh được. Dưới 40% HP, các chiêu hồi nhanh hơn. Hạ boss nhận 175 Gold, 3 Elemental Shard, 4 Chitin, 1 Sub Boss Core và 1 Sunscar Relic.

**Thorn Colossus** (Main, Lv 40, 27.000 HP) là tượng thần sa thạch với lõi mặt trời, xương rồng trên vai và hai nắm đấm khổng lồ. Bán kính hình 202, va chạm 157. Ancient Quake tạo bốn chấn động lần lượt dọc một đường. Thorn Bloom mọc thành hoa gai quanh mục tiêu, chừa một lối thoát. Sun Hammer đập hình quạt trước mặt. Dưới 66% HP, Sandstorm tạo ba làn bụi song song. Dưới 33%, Awakening phát ba vành sóng từ trong ra ngoài. Sau mỗi ba chiêu, lõi mở 3,2 giây và nhận sát thương ×1,55.

**Hình và chuyển động (2026-12-04).**
- Bọ cạp nằm vùi rồi phá cát chui lên khi trận bắt đầu.
- Mỗi đòn có tư thế chuẩn bị, cảnh báo trên đất khớp vùng sát thương, hiệu ứng va chạm và dư âm.
  - Pincer: càng bập theo quạt.
  - Sand Surge: gờ cát chạy dọc làn.
  - Burrow: lún từng nấc, có ụ cát di chuyển và xoáy báo điểm trồi.
  - Amber Pulse: đuôi cong, vòng sáng khép quanh dải nổ, vạch chỉ chỗ an toàn.
- Colossus trồi lên từ cát.
  - Quake: vết nứt và phiến đá theo thứ tự.
  - Thorn Bloom: gai nhú lên, mũi tên chỉ lối thoát.
  - Sun Hammer: tay giơ, vòng ngắm, sóng đất ở tâm.
  - Sandstorm: hai lớp vệt cát theo hướng làn.
  - Awakening: ánh sáng chạy từ lõi qua mạch, vòng sáng báo lúc từng vành nổ.
- Ba chấm dưới lõi đếm chiêu.
  - Chiêu thứ ba: nắp lõi rung và hé.
  - Lõi mở: hai nắp trượt ra, hơi nóng bốc lên.
- Không đổi số liệu nào. Chi tiết ở `docs/PHASE_4_PLAN.md` §29.

**Triệu hồi và thưởng.** Đạt player Lv 40, mang Sunscar Relic tới Ancient Altar ở Golden Dunes rồi nhấn G. Tốn một Relic khi triệu hồi thành công. Giữa trận đồng hồ xoay biome dừng. Continue từ bản lưu giữa trận trả lại một Relic theo quy tắc save v5. Hạ Colossus nhận 620 Gold, 10 Elemental Shard, 60 Stone, 6 Cactus Fruit và 1 Boss Core loại boss chính. Sub Boss Core là vật phẩm riêng, dành cho tiến hóa về sau. Chưa có hệ thống Guardian Sigil.

## Azure Coast

**Reefbreaker** (Sub, Lv 20, 6.600 HP) là cá đuối biển xanh ngọc, mắt và vân phát sáng cyan. Nằm vùi nửa thân trong cát ướt ở hang ven biển, khi trận bắt đầu thì vùng lên.
- Wing Slam: hai cánh giơ cao rồi đập xuống, quạt 150° trước mặt, đẩy lùi.
- Tidal Wave: bốn dải sóng lần lượt lăn ra trong quạt 110° (tới 760). Dưới 40 % HP có thêm một đợt sóng thứ hai.
- Undertow: vùng nước bán kính 210 hút mục tiêu vào giữa (150/s, chậm hơn tốc độ đi bộ 280), rồi đập ở tâm.
- Breach: nhảy tới điểm đã đánh dấu (tới 900). Trên không chỉ nhận 20 % sát thương. Đáp xuống thì nằm kẹt trên cát **BEACHED!** 2,2 s, nhận ×1,3. Dưới 40 % có thêm vòng sóng lan ra khi đáp.
- Thưởng: 170 Gold, 3 Elemental Shard, 4 Shell, 1 Sub Boss Core, 1 Abyssal Conch.

**Abyssal Kraken** (Main, Lv 40, 28.000 HP) là bạch tuộc biển sâu khổng lồ nằm trong hồ nước ở Tidal Altar. Không di chuyển. Dưới nước chỉ nhận 40 % sát thương.
- Tentacle Slam: hai lỗ nước mở gần mục tiêu (GĐ3: ba). Xúc tu trồi lên, đổ xuống dọc làn dài 440, nằm lại 2,4 s rồi rút. Mỗi xúc tu 560 HP. Cắt khi xúc tu đang trồi thì đòn quật đó bị huỷ.
- Cắt đủ ba xúc tu: **SURFACED!** đầu nổi lên 7 s, choáng, nhận ×1,6.
- Sweep: một xúc tu quét quạt 170° trước hồ.
- Ink: ba cục mực bay vòng cung, rơi xuống thành vũng mực làm chậm 45 % trong 6 s.
- Dưới 66 %: Whirlpool (vùng xoáy 330 hút 135/s, đập ở tâm) và Geysers (mười cột nước theo vòng từ trong ra).
- Dưới 33 %: Tsunami, hai bức tường nước chia lát lần lượt, luôn chừa một lối an toàn có mũi tên chỉ. Các chiêu chuẩn bị nhanh hơn 10 %.
- Triệu hồi: player Lv 40 mang Abyssal Conch tới Tidal Altar rồi nhấn G. Tốn một Conch. Giữa trận đồng hồ xoay biome dừng. Continue từ bản lưu giữa trận trả lại Conch.
- Thưởng: 640 Gold, 10 Elemental Shard, 1 Boss Core, 8 Fish, 8 Shell.

Code `src/systems/CoastBosses.cpp`, `src/systems/CoastVfx.cpp`, `src/render/CoastBossRenderer.cpp`; SVG `tools/gen_boss_coast_svg.py`. Boss Test: `--spawn-boss reefbreaker` hoặc `--spawn-boss abyssal_kraken`, `--boss-move wing_slam|wave|undertow|breach|slam|sweep|ink|whirlpool|geysers|tsunami`. Mọi số là số thử, chờ chơi tay.

## Buff boss + hiệu ứng nguyên tố (2026-12-05, chờ chơi thử)

Chủ dự án thấy boss dễ né vì đã có stamina, chạy nhanh và player Lv 50, nên yêu cầu buff theo từng biome. Mọi số dưới đây là số thử.

**Hiệu ứng nguyên tố.** Mỗi chiêu mang trường riêng trong `data/bosses.json` (`poison`, `stun`, `frost`, `bind`). Đòn trúng player hoặc pet thì `BossSystem::Afflict` áp hiệu ứng. Có hạt, chữ nổi và âm riêng.
- **Độc** (Shadow Woods): mỗi điểm `poison` thêm một stack Poison 5 s, 4 sát thương/s mỗi stack, tối đa 4 stack (16/s). Xuyên khiên. Chữ "Poison xN".
- **Choáng** (Golden Dunes): Shock tối đa 1,2 s. Hết choáng thì miễn choáng thêm 1,4 s để không bị khoá liên tục. Chữ "STUNNED!" và bụi đá quanh người.
- **Băng** (Frozen Tundra): mỗi điểm `frost` là một stack. Mỗi stack làm chậm thêm (Chill 12 % + 12 %/stack). Đủ 4 stack thì **FROZEN!** đóng băng 1,6 s và stack về 0. Stack tự mất sau 6 s không trúng thêm. Chữ "Frost N/4".
- **Trói** (Verdant, Ancient Treant): `bind` = số giây Root bằng dây leo (0,8–1,3 s tuỳ chiêu). Brambleback giữ nguyên.
- **Hồi máu** (Azure Coast): `regen` = phần HP tối đa hồi mỗi giây (Reefbreaker 0,6 %/s, Kraken 0,35 %/s). Thanh máu ghi "Regen".

**Shadow Woods.**
- Duskweaver mọi chiêu gây độc (Step 2 stack). Chiêu mới **Venom Spit**: ngửa đầu, nhỏ dãi độc, phun 3 cục độc theo vòng cung (5 khi nổi giận). Mỗi cục nổ thành vũng và để lại mây độc nhỏ làm chậm 20 %.
- Mycelium King mọi chiêu gây độc (Spores, Swarm 2 stack). Chiêu mới **Rot Bloom**: đập thân xuống, gân thối lan hình sao từ thân, mỗi tia nổ ba lần. Khe giữa các tia an toàn. GĐ2 thêm 1 tia, GĐ3 thêm 2 tia và xoay hình sao.
- **Sửa lỗi:** phá ổ bào tử cuối khi King đang chìm dưới đất (Shift) làm nó kẹt dưới đất, choáng nhưng không nhận sát thương, kể cả ở các lần WILTED! sau. Nay `BreakNode` kéo boss lên mặt đất ngay chỗ đó, có hạt đất và bào tử, rồi mới vào WILTED!. Test tái hiện đúng tình huống.

**Golden Dunes.**
- Sandscar Scorpion mọi chiêu gây choáng. Chiêu mới **Sting Barrage**: đuôi chích ba nhát, nhát đầu vào mục tiêu, hai nhát sau lệch sang hai bên nên né ngang vẫn dính (choáng 0,9 s).
- Thorn Colossus mọi chiêu gây choáng (Solar Hammer 1,1 s). Tốc độ đi 65 → 95, không còn đứng một chỗ tung chiêu.
  - **Rush**: cúi đầu lao theo làn đã đánh dấu (tới 900), cày cát vỡ dọc đường, cuối đường đập đất.
  - **Leap**: nhảy lên (trên không chỉ nhận 30 % sát thương), đáp xuống điểm đã đánh dấu đập vùng bán kính 230, rồi hai vòng sóng hổ phách lan ra.
  - **Amber Armor**: mỗi lần chuyển giai đoạn khoác giáp hổ phách bằng 12 % HP tối đa, giữ tới khi bị phá. Thanh máu đổi màu hổ phách và ghi "AMBER ARMOR". Phá giáp: **ARMOR BROKEN!**, Colossus loạng choạng 2 s.

**Frozen Tundra.** Rimefang và Frostwing Dragon giữ nguyên chiêu và số liệu. Mọi chiêu thêm stack băng (Burrow, Dive, Nova 2 stack). Vũng băng cũng thêm stack.

**Azure Coast.**
- Hai boss giờ ở **ngoài biển** (vùng chủ dự án khoanh). `Terrain::BuildSeaSites` chọn hai chỗ nước sâu ngoài khơi Coast: bàn thờ Tidal Altar của Kraken và hang Reefbreaker (`SeaLair`), cách xa nhau. Boss biển dùng va chạm `Sea`: chỉ bơi trong nước, không lên bờ. Player cần DuckFeed Boots, pet cần Pet Float để ra tới nơi.
- Hai boss hồi máu theo thời gian. Serpent Fang chém trúng gây **Decay**: giảm 70 % hồi máu trong 5 s, thanh máu ghi "Healing -70%".
- Reefbreaker: BEACHED! đổi thành **DAZED!** (đáp xuống nước). Chiêu mới **Spouts**: năm cột nước phun lần lượt dọc một đường xuyên qua mục tiêu; khi nổi giận thêm đường thứ hai cắt chéo.

Code: `src/systems/BossSystem.cpp` (`Afflict`, `UpdateAfflictions`, `Regenerate`, giáp), `ShadowBosses.cpp`, `DunesBosses.cpp`, `CoastBosses.cpp`, `src/systems/ElementBossVfx.cpp` (hạt độc, bụi choáng, băng, hổ phách). Boss Test với boss biển tự mang Boots, Float và Fang (`--water-gear` cho các lượt khác). Chi tiết `docs/PHASE_4_PLAN.md` §31.

## Chỉnh sau chơi thử (2026-12-05, chờ chơi thử)

- **Thorn Colossus Leap (giảm sức mạnh):** chiêu nhảy lên rồi dẫm xuống giờ chỉ dùng **tối đa một lần mỗi giai đoạn**, tức 1–3 lần một trận (`Boss::leaps`). Hồi chiêu 9,5 → 20 s. Sát thương và vùng đập giữ nguyên.
- **Vị trí hai boss Azure Coast:** dời ra ngoài khơi xa theo hai vùng chủ dự án khoanh. `Terrain::BuildSeaSites` chỉ nhận chỗ nước mở toàn bộ xung quanh (không bờ, không đảo, cách mỗi đảo ≥ bán kính + 1200, cách landmark ≥ 2000, cách biên ≥ 800). Kraken (Tidal Altar) ở **mép đông xa nhất** của vùng nước sâu (cách biên ≥ 1200 để đủ chỗ cho Tsunami). Reefbreaker ở **phía tây xa**, lùi ra 1000 so với chỗ tây nhất để không sát bờ Inferno. Biển hẹp thì dùng lại cách chọn cũ.
- **Execution Cleaver** (vũ khí khắc chế Colossus, chi tiết `docs/INVENTORY_DESIGN.md` §8): mỗi đòn chém cộng một stack **Armor Crush**, mỗi stack giảm 10 % giáp (defense) của mục tiêu, tối đa 6 stack = 60 %, mất sau 6 s không trúng thêm. Chém vào khiên mạnh hơn 10 % mỗi stack. Phá vỡ khiên: **SHIELD SHATTERED!**; đủ 6 stack: **ARMOR CRUSHED!**. Trúng bộ phận boss thì thân boss cũng nhận stack. Pet đánh vào mục tiêu đã bị nghiền giáp cũng được lợi. Thanh máu boss ghi "Armor -N%" bên trái.

## Inferno Highlands (2026-12-06, chờ chơi thử)

Luật chung thêm **Bỏng (Burn)**: mỗi chiêu trong `bosses.json` có trường `burn` = số stack thêm khi trúng player/pet (`BossSystem::Afflict`). Mỗi stack 4 sát thương/s trong 4 s, tối đa 3 stack (12/s), bỏ qua giáp. Vũng dung nham (`BossPatch::Look::Lava`) làm chậm và thêm stack mỗi nhịp. Âm `boss/burn_hit`.

**Cindermaw** (Sub, Lv 20, 7.000 HP, giáp 22, tốc độ 185) là kỳ nhông dung nham khổng lồ: da bazan, khe nứt magma phát sáng, hàm đỏ rực, gai lưng. Ngủ nửa thân trong ổ magma ở hang (`Lair`), tới gần thì nó trồi lên. Dưới 40 % HP nổi giận.
- Bite: ngửa đầu rồi đớp, quạt 120° tầm 285.
- Coal Barrage: ngửa cổ, phun 9 cục than bay vòng cung, 3 cục vào mục tiêu, còn lại rải quanh nó. Mỗi cục có vòng cảnh báo riêng.
- Magma Charge: đánh dấu làn (tới 880), cúi đầu lao theo, bụng nóng để lại vệt dung nham ngắn. Nổi giận thì quay lại lao thêm một lượt. Lao xong đứng **OVERHEATED!** 1,8 s (khe nứt trắng, xả hơi), là cửa phản công.
- Burning Ground: đập hai chân trước, đất nứt dưới và quanh mục tiêu, 4 chỗ phun dung nham rồi để lại vũng.
- Infernal Roar: gầm, nổ nhiệt dưới chân rồi các vòng nhiệt lăn ra (2 stack Bỏng).
- Thưởng: 180 Gold, 3 Elemental Shard, 6 Ember, 1 Sub Boss Core, 1 **Inferno Heart**.

**Infernal Dragon** (Main, Lv 40, 30.000 HP, giáp 36, boss lớn nhất: `artRadius` 220) là rồng cổ đại: vảy obsidian có vết nứt magma, cánh lửa (mép sau cháy), sừng, mắt vàng (giai đoạn 3 trắng nóng), lõi magma trong ngực. Cánh, đầu/cổ, thân, chân và ba đốt đuôi chuyển động riêng. Vảy chặn bớt mọi đòn (chỉ nhận 65 %), trên không nhận 25 %.
- Xuất hiện: trèo lên từ khe nứt dưới bàn thờ, giang cánh, gầm.
- **Lõi lộ ra:** sau mỗi đòn lớn (Infernal Breath, Dragon's Wrath, Lava Dominion, Cataclysm) các tấm giáp ngực tách ra, **CORE EXPOSED!** 3 s (Cataclysm ×1,7, giai đoạn 3 ×1,15), nhận ×1,6. Thanh máu ghi "MAGMA CORE EXPOSED".
- GĐ1 (trên 66 %): Claw (cào quạt 130°, tầm 390), Infernal Breath (ngửa cổ, lửa phun từ hàm thành 6 nhịp trong quạt 80°, tầm ~720 tính từ miệng), Dragon's Wrath (đuôi quét phía sau và hai bên rồi cánh đập xuống phía trước), Meteor Fall (7 thiên thạch: viên đầu vào mục tiêu, cứ viên thứ ba rơi quanh mục tiêu chặn lối, còn lại rơi khắp bãi).
- GĐ2 (66–33 %): Breath quét ngang 110°, hố thiên thạch thành vũng dung nham, thêm **Lava Dominion**: hai góc phần tư đối nhau của bãi (một góc dưới chân mục tiêu) ngập dung nham 6,5 s.
- GĐ3 (dưới 33 %): đi nhanh hơn 30 %, thêm **Cataclysm**: bay lên trời giữa bãi, thiên thạch rơi ba đợt (18 viên), rồi lao xuống chỗ mục tiêu (đánh dấu khi bắt đầu lao), đáp xuống nằm lộ lõi.
- Triệu hồi: player Lv 40 mang Inferno Heart tới **Inferno Altar** rồi nhấn G. Tốn một Heart. Chỉ một rồng cùng lúc. Giữa trận đồng hồ xoay biome dừng. Continue từ bản lưu giữa trận trả lại Heart.
- Thưởng: 680 Gold, 12 Elemental Shard, 1 Boss Core, 20 Ember, 6 Chitin.

Code `src/systems/InfernoBosses.cpp`, `src/systems/InfernoVfx.cpp`, `src/systems/InfernoAudio.cpp`, `src/render/InfernoBossRenderer.cpp`; SVG `tools/gen_boss_inferno_svg.py`. Boss Test: `--spawn-boss cindermaw` hoặc `--spawn-boss infernal_dragon`, `--view arena5`, `--boss-move bite|coal_barrage|magma_charge|burning_ground|infernal_roar|claw|breath|wrath|meteors|dominion|cataclysm`. Mọi số là số thử, chờ chơi tay.

## Cân bằng 2026-12-16 (chờ chơi thử)

Theo yêu cầu chủ dự án (người chơi đang mạnh): boss chính Lv 40 → 45, sát thương mọi chiêu ×1,2, máu ×1,1; boss phụ Lv 20 → 30, sát thương ×1,25, máu ×1,3. Chiêu, nội tại, hiệu ứng nguyên tố, giáp, tốc độ, thời gian chuẩn bị không đổi. Cấp boss biome chỉ để hiển thị; người chơi vẫn cần Lv 40 để gọi boss chính.

| Boss | Máu cũ → mới |
|---|---|
| Brambleback / Rimefang / Duskweaver / Sandscar / Reefbreaker / Cindermaw | 6000→7800 / 6400→8300 / 6200→8100 / 6800→8800 / 6600→8600 / 7000→9100 |
| Treant / Frostwing / Mycelium King / Thorn Colossus / Kraken / Infernal Dragon | 24 000→26 400 / 26 000→28 600 / 25 000→27 500 / 27 000→29 700 / 28 000→30 800 / 30 000→33 000 |

