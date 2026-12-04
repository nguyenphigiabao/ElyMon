# BOSS_DESIGN.md — Biome Bosses (Phase 4G)

Trạng thái 2026-12-04. Verdant Forest, Frozen Tundra, Shadow Woods và Golden Dunes đã được duyệt. Azure Coast và Inferno Highlands chưa triển khai boss.
Hình dựa trên ảnh lineup chủ dự án gửi. Mọi số liệu trong `data/bosses.json` là số thử.

## Luật chung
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
- **Giai đoạn 1:** Claw (vuốt), Tail (quét đuôi khi người chơi ở phía sau), Breath (thở băng hình quạt, 5 nhịp, làm chậm), Pillars (hàng cột băng mọc theo làn).
- **Giai đoạn 2 (66 %):** thêm Dive (bay lên, khoá làn + vòng rơi, bổ nhào 1500, đâm đất) và Hail (bay lơ lửng, mưa băng rơi trong bãi, có vòng báo).
- **Giai đoạn 3 (33 %):** thêm Nova (3 vòng băng nở), Breath quét ngang, ra đòn nhanh hơn.

Thưởng: 3200 EXP, 550 Gold, 10 Shard, 60 Stone, 6 Chitin, **1 Boss Core**.

## Duskweaver (Sub, Lv 20, Shadow Woods)
Theo ảnh lineup: sói bóng tối bị tha hoá, lông tím sẫm dựng gai, xoắn ốc tím phát sáng trên vai, sừng cong, mắt tím. 6200 HP, DEF 18, tốc độ 205. Lang thang ở vùng đang là Shadow Woods, luật ổ/sinh lại như Rimefang.

| Đòn | Cảnh báo | Nội dung |
|---|---|---|
| Rend | quạt 0,55 s | Hai vuốt liên tiếp (trái rồi phải, cách 0,32 s), 46 mỗi vuốt, đẩy lùi |
| Web | 5 làn 0,75 s | Phun 5 cục tơ theo hình quạt (dưới 40 %: 7 cục, quạt rộng hơn), 30 sát thương, **trói chân 0,9 s** |
| Shadow Step | vòng 0,9 s | Chìm vào **đốm tối** dưới chân (để lại đốm), đi trong bóng tối (chỉ thấy đốm đen + hai mắt tím, nhận 20 % sát thương), trồi lên từ đốm tối gần con mồi nhất (hoặc mở đốm mới cạnh con mồi), vòng cảnh báo rồi cắn 62. Đốm tối tồn tại 12 s, đứng trong đó bị 8 sát thương/nhịp |
| Shadow Split | mỗi cú vồ 0,7 s | Tách thành Duskweaver thật + **2 bóng** (dưới 40 %: 3) chạy vòng quanh con mồi, rồi lần lượt vồ (52) theo thứ tự ngẫu nhiên. Bóng hơi trong, nhấp nháy và **không có bóng đổ**: đó là dấu để nhận ra con thật. Đánh bóng không mất máu boss. **Đánh trúng con thật → REVEALED!**: mọi bóng tan, boss choáng 2,6 s (2,2 s khi điên), nhận ×1,3 |

Phản công: cửa sổ REVEALED trong Split, khoảng hồi đòn sau Rend/Web/Step. Khoảng cách không an toàn vì Web và Step đều đuổi được người chơi đứng xa. Dưới 40 % HP: nhanh hơn, thêm tơ, thêm bóng, đi bóng tối nhanh hơn.

Thưởng: 900 EXP, 170 Gold, 3 Shard, 3 Hide, 4 Silk, **1 Dusk Spore**.

## Mycelium King (Main, Lv 40, Shadow Woods)
Theo ảnh lineup: vua nấm khổng lồ, mũ nấm tím phát sáng có đốm và vương miện nấm gai, mặt thú dưới vành mũ (mắt xanh chanh, nanh), xúc tu sợi nấm. 25 000 HP, DEF 32, chậm (70). **Fungal Ring** cố định trong Shadow Woods (vòng nấm quanh bệ đá, minimap ghi chữ tím). Bấm **G** dâng 1 Dusk Spore; vua nấm trồi lên từ vòng nấm. Bãi đấu viền bằng nấm phát sáng; rời bãi thì vua chìm xuống.

- **Điểm yếu:** 3 **ổ bào tử** mọc quanh bãi đấu (vòng 62 % bán kính bãi), nối với vua bằng mạch sáng. Còn ổ thì vua chỉ nhận **40 %** sát thương. Phá cả 3 ổ (1400 HP/ổ) → **WILTED!**: mũ ngửa ra, mang lộ 8 s, nhận ×1,6. Hết cửa sổ thì 3 ổ mới mọc ở chỗ khác.
- **Giai đoạn 1:** Lash (quất xúc tu hình quạt, 88), Spores (ném 3 túi bào tử bay vòng cung, có vòng báo, nổ thành **mây độc**), Ring (vòng nấm mọc quanh con mồi, 80, để lại mây độc; giai đoạn 2+ thêm vòng thứ hai), Shift (chìm xuống, **mạch sáng** chạy dưới đất tới ổ gần con mồi nhất rồi trồi lên ở đó, 90).
- **Giai đoạn 2 (66 %):** thêm Swarm: mỗi ổ còn sống nhả một **sporeling** (220 HP) lạch bạch đuổi theo, tới gần thì phồng lên 0,7 s rồi nổ 48 + mây độc. Đánh chết sporeling trước khi nổ thì không sao.
- **Giai đoạn 3 (33 %):** thêm Spiral: đứng yên xoay mũ, phun 2 nhánh xoắn bào tử (giai đoạn 3: 3 nhánh), mỗi viên 34. Mọi đòn ra nhanh hơn.
- **Mây độc** (patch Spores): 10 sát thương/nhịp khi đứng trong, tan sau 6 s; mây gần nhau gộp lại thay vì chồng.

Thưởng: 3400 EXP, 600 Gold, 10 Shard, 5 Glow Grub, 4 Chitin, **1 Boss Core**.

## Save
Format **v5**: khoá tuỳ chọn `bosses` (thời gian sinh lại, số lần hạ, Main Boss đang được triệu hồi). Lưu giữa trận Main Boss rồi Continue thì được trả lại vật phẩm đã dâng (Heartseed, Rime Crystal, Dusk Spore, Sunscar Relic). Đọc v1–v4.

## Code
`data/bosses.json` → `data/BossDatabase`; `systems/BossSystem` (khung) + `systems/VerdantBosses` (AI Verdant, điều phối theo id) + `systems/TundraBosses` (AI Tundra + dáng sói/rồng) + `systems/ShadowBosses` (AI Shadow + dáng sói bóng/vua nấm); `BossVfx`, `BossAudio` (20 + 28 + 27 recipe); `core/BossActions` (nối vào GameSession); `gfx/BossArt` + `render/BossRenderer`; SVG `assets/svg/bosses/`, sinh bằng `tools/gen_boss_verdant_svg.py`, `tools/gen_boss_tundra_svg.py` và `tools/gen_boss_shadow_svg.py`.

Khung boss thêm cho Shadow: **minion** (`BossMinion`: bóng của Duskweaver, sporeling; là `Unit` BossPart không phải điểm yếu, `ownerUnit = -1`, nên đánh chúng không tính là đánh boss), strike gắn minion (`BossStrike::minion`, huỷ khi minion mất), ổ điểm yếu đặt cố định quanh bãi (`nodeRing`), đạn tơ trói chân (`BossShot::root`), patch Gloom/Spores.

Chữ và âm riêng từng boss nằm trong `bosses.json` (`summon`, `shrine`, `openText`, `exposedLabel`, `exposedMessage`, `nodeLabel`, `nodeMessage`, `roarSound`, `hurtSound`, `dieSound`, `airborneTaken`), nên biome sau chỉ thêm dữ liệu + file AI. Save vẫn v5 (dữ liệu boss khoá theo id).

## Thử nhanh
**Boss Test:** chỉ `--spawn-boss <id>` (không `--quickstart`) thì mở màn hình chọn pet có tiêu đề "Boss Test: <tên boss>", chọn xong vào đấu ngay; không ghi save thật; `--pick-at N` tự chọn ở frame N (chụp ảnh). Có `--quickstart <pet>` thì bỏ qua bước chọn. `--spawn-boss brambleback|ancient_treant|rimefang|frostwing_dragon|duskweaver|mycelium_king` (player luôn Lv 50 + đồ mẫu, pet luôn Lv 40 và nâng đủ skill), `--boss-move <id>`, `--boss-hit <frame> <damage>` (-1 = phá điểm yếu), `--view arena0` (đền Verdant), `--view arena1` (Frost Altar), `--view arena2` (Fungal Ring), `--sprint` (giữ chạy nhanh để chụp thanh stamina).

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
