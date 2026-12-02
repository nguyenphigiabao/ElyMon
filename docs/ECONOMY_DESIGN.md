# Kinh tế và Shop — Phase 4D

Trong Pause → Shop, thế giới và đồng hồ cối xay tạm dừng. Chọn Buy hoặc Sell và nhấn giá để giao dịch một lô. “In bag” đếm hotbar và ba lô. Nút Back hoặc Esc quay về Pause.

| Vật phẩm | Lô | Mua (Gold) | Bán (Gold) |
|---|---:|---:|---:|
| Apple | 1 | 5 | 2 |
| Arrow | 10 | 12 | 4 |
| Wood | 10 | 10 | 3 |
| Stone | 10 | 15 | 5 |
| Meat | 1 | 15 | 5 |
| Healing Salve | 1 | 30 | 10 |
| Feather | 1 | — | 1 |
| Hide, Shell | 1 | — | 2 |
| Fang, Silk, Chitin | 1 | — | 3 |
| Ember | 1 | — | 5 |

Giá chơi thử đã duyệt nằm trong `data/economy.json`. Shop kiểm tra đủ tiền, đủ hàng, sức chứa cho cả lô và giới hạn số dư trước khi giao dịch. Chọn Healing Salve trên hotbar rồi nhấn chuột trái để hồi tối đa 60 HP cho player. Thuốc dùng chung hồi chiêu với đồ hồi máu. Khi đầy máu, thuốc vẫn ở trong túi.

Cối xay tiếp tục trả Gold theo thời gian chơi và giữ tiến độ khi xoay biome, lưu hoặc tải lại. Giao dịch dùng cơ chế lưu của 4C-3. Bảng giá sáu thức ăn mới của 4E nằm trong [thiết kế thuần hóa](TAMING_DESIGN.md).

Xem giao diện bằng `--quickstart otter --sample-items --open-shop --monitor laptop`. Thêm `sell` ngay sau `--open-shop` để mở tab bán.

Kiểm chứng ngày 02/12/2026: Release và Debug đạt 1.074 kiểm tra mỗi bản với thư mục tạm riêng. Có kiểm tra thiếu Gold, thiếu chỗ cho cả lô, bán lặp, tràn số dư, sử dụng thuốc từ hotbar, giữ hàng và tiền qua xoay biome rồi Save/Load. Đã mở ảnh hai tab Buy/Sell trên màn hình laptop. Cân bằng giá trong phiên chơi dài chờ chủ dự án chơi thử.
