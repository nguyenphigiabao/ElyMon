# ROADMAP.md — ELYMON

Mục lục lộ trình (một trang). Chi tiết và quyết định nằm ở `docs/PHASE_4_PLAN.md`; thiết kế gốc và Design Change Log ở `GAME_DESIGN.md`.
Cập nhật ngày 2026-12-02.

| Phase | Nội dung | Trạng thái |
|---|---|---|
| 1–3 | Core engine, tài nguyên & trang bị, 6 starter pet | Xong |
| 3.5 | Visual overhaul: pet SVG, icon, VFX/SFX + Ultimate, đồng bộ combat, QA D7 | Xong (commit `6f462b9`) |
| **4** | **World Expansion, Survival, Building & Pet Taming** (thay Phase 4/6/7 + phần Save của Phase 8 cũ) | Đang làm |
| 4A | 6 biome, địa hình, World Map; **Dynamic Biome Rotation (nền tảng)** | Xong, duyệt, commit `32adebb` |
| 4B | Wildlife + AI + phần thưởng; wildlife theo biome xoay; **Player Death & Respawn + Death Screen** | Xong, commit `24a36e6` + `2169bf8` (§17–§19) |
| 4C | Túi đồ, hotbar, cung, công trình và Save Foundation | Đã triển khai đến 4C-3 (§20–22), đóng gói demo v0.4.0-alpha. |
| 4D | Gold economy & Shop | Đã triển khai bảng giá được duyệt, Healing Salve và save v2. Chờ chơi thử. |
| 4E | Thuần hóa sáu loài, Elemental Bond, lưu pet, tiếp tục cho ăn khi biome xoay | Đã triển khai, commit `f5403b6`, chờ chơi thử |
| 4F | Pet Collection & Swap (+ save v4) | Xong, chủ dự án đã duyệt và commit (§24, `PET_COLLECTION_DESIGN.md`) |
| 4G | 6 boss biome (+ save; boss encounter khi xoay) | Đang làm: Verdant Forest xong, đã duyệt (§25, `BOSS_DESIGN.md`); 5 biome còn lại chưa làm |
| 4H | Tích hợp, save/load hoàn chỉnh + migration, regression, hiệu năng | Chưa bắt đầu |
| 5 | Mythical Evolution | Không mở khi chưa được yêu cầu |

Quy tắc: mỗi subphase dừng để chủ dự án duyệt; chủ dự án quyết định thứ tự và phạm vi.
