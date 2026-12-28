# PET_COLLECTION_DESIGN.md — Phase 4F: Pet Collection & Swap

Cập nhật 2026-12-02. Trạng thái: chủ dự án đã duyệt ("Duyệt 4F") và yêu cầu commit.

## 1. Cách chơi

- **P** hoặc **`** mở Pet Collection, và cũng đóng nó (hoặc Esc). Màn hình này dừng thế giới. Thông báo khi thuần hóa xong vẫn chỉ tới P.
- Sáu thẻ, theo thứ tự trong `data/pets.json`. Pet đã có hiện chân dung rig, tên, hệ, cấp, thanh HP, nhãn **ACTIVE / RESERVE / KNOCKED OUT** và số Skill Point chưa dùng. Loài chưa có chỉ hiện bóng đen và biome, bảng bên phải thêm gợi ý thức ăn.
- Chọn bằng chuột hoặc phím mũi tên. Bảng bên phải hiện vai trò, nguồn gốc (Starter/Tamed), dạng hiện tại, cấp và EXP, HP, chỉ số, sáu skill với rank và thời gian hồi còn lại.
- **Equip Pet** (hoặc Enter) đổi ngay và trả người chơi về thế giới. Nếu không đổi được, nút mờ đi và dòng phía trên nói lý do. Thanh cooldown hiện số giây còn lại.

## 2. Luật đổi pet

| Tình huống | Kết quả |
|---|---|
| Thành công | Bắt đầu 15 s chờ, kể cả khi đang giao chiến |
| Đang chờ 15 s | Từ chối |
| Pet hiện tại đang tụ R, dùng skill hoặc lướt | Từ chối |
| Loài chưa có / đang đi cùng / đang gục | Từ chối |
| Pet hiện tại gục, 15 s đã hết | Được chọn pet khỏe khác |
| Người chơi đang ở Death Screen | Từ chối |

Lần bị từ chối không đổi trạng thái, không đụng đồng hồ. Đồng hồ 15 s chạy theo thời gian chơi, nên dừng khi ở menu, Pet Collection và Death Screen.

## 3. Một lượt đổi diễn ra thế nào

1. Ghi lại pet cũ vào bộ sưu tập (HP, EXP, rank, cooldown, KO). Chủ dự án yêu cầu bước này đi trước khi khôi phục pet mới.
2. Thu pet cũ: trạng thái tạm thời của nó kết thúc, táo đang bay tới nó được trả về túi.
3. Dựng pet mới từ bản ghi, đặt ở chỗ trống sát người chơi (tránh vật cản, nước sâu, biên).
4. Pet cũ tan thành hạt nguyên tố bay về người chơi. Pet mới hiện từ vòng nguyên tố trong 0,55 s (`Pet::kEmergeSeconds`), trong lúc đó nó đứng yên và chưa dùng skill. Hai âm riêng `pet/recall`, `pet/summon`, cao độ theo hệ.
5. Chân dung, thanh HP/khiên, thanh skill, tooltip và điều khiển chuyển theo ngay.

## 4. Pet dự bị

Không hồi HP, không nhận EXP chiến đấu, không cho nội tại. Cooldown skill và thời gian gục chạy theo thời gian chơi. Hết gục thì đầy HP và vẫn ở dự bị.

## 5. Đòn còn sót của pet cũ

Mỗi đòn, vùng, đạn và trạng thái mang nhãn loài đã tạo ra nó (`PetData::tag`). Đòn cũ vẫn gây sát thương và người chơi vẫn nhận thưởng thường lệ, nhưng pet mới không nhận EXP hạ thú, EXP hỗ trợ hay nội tại từ chúng. Khiên pet cũ để lại vẫn bảo vệ người chơi, nhưng pet mới không được tính là đã hỗ trợ.

## 6. Dữ liệu và save

Mỗi loài một bản ghi (`OwnedPetRecord`): cấp, EXP, HP, rank, Skill Point (tính từ cấp − rank), bốn cooldown, thời gian gục, nguồn gốc và dạng tiến hóa. Dạng hiện có là basic/awakened; Mythical thật thuộc Phase 5. Save v4: xem `SAVE_SYSTEM.md` §2. v1–v3 đọc được, pet trong save v3 xuất hiện đủ và đổi được ngay.

## 7. Mã nguồn

- `src/core/PetCollection.cpp` (luật và đổi pet), `src/core/SessionSave.cpp` (save).
- `ui/PetCollectionScreen`, `src/systems/PetSwapVfx.cpp`, `WorldRenderer::DrawActivePet`.
- Cờ dev: `--open-collection`, `--own-pets a,b` (cấp 6), `--swap-pet id [frame]`. Lượt dùng hai cờ sau không ghi save thật.
- Test: `TestPetSwap` trong `tests/test_main.cpp`.

## 8. Số thử và điểm chờ chơi thử

0,55 s hiện hình, độ to của hai âm, mức hạt khi đổi. Bên triển khai không nghe được âm thanh.

## 9. Tab Base / Mythical (2026-12-09)

> **Đổi ngày 2026-12-28 (bản 1.1.0), theo yêu cầu chủ dự án:** pet gốc không còn biến thành Mythical. Mỗi Base Pet của một hệ
> đạt Lv 40 cho một lượt mở khoá **bất kỳ** pet Mythical nào của hệ đó (hai pet Lv 40 thì hai lượt, tối đa ba). Thẻ còn khoá ghi
> "Any Fire pet at Lv 40" và tiến độ của pet gần nhất; còn lượt thì ghi "Ready to unlock", tab có chấm vàng, nút **Unlock** bấm hai lần. Chi tiết `MYTHICAL_PETS_DESIGN.md` §2.

Pet Collection có hai tab dưới lưới thẻ (theo hình chủ dự án khoanh): **Base Pets** (mở mặc định khi bấm P) và **Mythical Pets**. Tab Mythical liệt kê 3 pet Mythical hiện có (Phoenix, Magma Chimera, Cerberus) bằng thẻ lớn: chưa tiến hoá thì thấy bóng đen, "Evolves from Red Fox at Lv 40" và thanh tiến độ cấp của pet gốc (hoặc "Bond with a ... first" khi chưa có pet gốc); bảng bên phải hiện chỉ số ở Lv 40 và 6 chiêu (chưa có rank), nút "Not Awakened" bị khoá, lý do "Phoenix awakens when Red Fox reaches Lv 40.". Đã tiến hoá thì thẻ sáng, chọn và Equip như pet thường. Đổi tab: bấm vào tab, Tab, hoặc 1 / 2; mỗi tab nhớ pet đang chọn. Trong Pet Test (VFX Lab) tab Base giữ dạng Base của 30 pet, tab Mythical cho chọn cả 3 pet Mythical (đổi ngay). Code: `ui/PetCollectionScreen` (`DrawTabs`, `DrawMythicCard`, `DrawLockedMythic`), `PetSwapBlock::NotEvolved` (equip dạng Mythical khi pet gốc chưa tiến hoá bị từ chối), `GameSession::BuildPet(record, form)`. Chi tiết: `docs/MYTHICAL_PETS_DESIGN.md` §2.
