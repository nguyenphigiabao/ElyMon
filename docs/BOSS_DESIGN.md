# BOSS_DESIGN.md — Biome Bosses (Phase 4G)

Trạng thái 2026-12-02: **Verdant Forest xong, chủ dự án đã duyệt (2026-12-03).** Năm biome còn lại chưa làm.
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

## Save
Format **v5**: khoá tuỳ chọn `bosses` (thời gian sinh lại, số lần hạ, Main Boss đang được triệu hồi). Lưu giữa trận Main Boss rồi Continue thì được trả lại Heartseed. Đọc v1–v4.

## Code
`data/bosses.json` → `data/BossDatabase`; `systems/BossSystem` (khung) + `systems/VerdantBosses` (AI hai boss); `BossVfx`, `BossAudio` (20 recipe); `core/BossActions` (nối vào GameSession); `gfx/BossArt` + `render/BossRenderer`; SVG `assets/svg/bosses/`, sinh bằng `tools/gen_boss_verdant_svg.py`.

## Thử nhanh
`--spawn-boss brambleback|ancient_treant`, `--boss-move <id>`, `--boss-hit <frame> <damage>` (-1 = phá điểm yếu), `--view arena0`.
