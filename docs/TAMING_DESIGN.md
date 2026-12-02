# Phase 4E — Thuần hóa và Elemental Bond

Chọn thức ăn trên hotbar, đến gần thú hoang và nhấp chuột trái **vào con thú**. Biểu tượng trái tim xuất hiện khi thú đang bình tĩnh, đúng thức ăn, ở trong tầm 260 và người chơi chưa sở hữu loài đó. Khi hiện **LMB Feed** (tầm 120), mỗi lần cho ăn hợp lệ tốn một món. Thú nhai 2 giây trước khi nhận phần tiếp theo. Nhấp ra đất vẫn dùng vật phẩm theo chức năng thường.

| Pet nhận được | Biome có thú hoang | Thức ăn | Số phần mỗi lượt | Giá Shop mua/bán, Gold mỗi phần |
|---|---|---|---:|---|
| Red Fox | Verdant Forest | Berries | 1–5 | 15/5 |
| Otter | Azure Coast | Fish | 1–5 | 20/7 |
| Snowy Owl | Frozen Tundra | Frost Berry | 1–5 | 25/8 |
| Pangolin | Shadow Woods | Glow Grub | 1–5 | 25/8 |
| Cobra | Golden Dunes | Desert Egg hoặc Cactus Fruit | 1–5 | 30/10 hoặc 20/7 |
| Cheetah | Golden Dunes | Meat | 1–5 | 15/5 |

Các giá mới là số thử để chơi cân bằng. Có thể kiếm toàn bộ thức ăn trong thế giới. Bụi quả cho Berries, xương rồng cho Cactus Fruit, thú săn được có thể rơi Meat. Mỗi lần khai thác thành công một nguồn tài nguyên cảnh quan ở Frozen Tundra, Shadow Woods hoặc Golden Dunes có 30% cơ hội nhận thêm thức ăn của vùng. Ở Azure Coast, cơ hội nhận Fish là 35%.

## Trust và thế giới

- Khi giữ đúng khoảng cách, người chơi thấy trái tim trên đầu thú lớn dần. Mốc 50% và 75% có phản hồi hình và âm. Nhấp sai thức ăn, lúc thú đang nhai hoặc khi thú đang giao chiến đều giữ nguyên đồ.
- Lao thẳng vào con thú ở cự ly gần làm giảm Trust đang tích. Ra ngoài tầm 120, Trust giảm một điểm phần trăm mỗi giây. Sau 60 giây kể từ phần ăn cuối, Trust giảm tám điểm phần trăm mỗi giây kể cả khi người chơi còn đứng gần. Đánh trúng thú sẽ làm mất Trust.
- Khi biome xoay, thú đang được cho ăn trong tầm vẫn ở lại để người chơi hoàn tất. Nếu bỏ đi hoặc Trust cạn, thú thuộc biome cũ sẽ rời vùng theo quy tắc wildlife. Tổ cũ đã đóng nên thuần hóa thành công ở đây không sinh thêm thú của biome cũ.
- Mỗi lượt chọn ngẫu nhiên một ngưỡng từ 1 đến 5 phần, các ngưỡng có cơ hội như nhau. Đủ phần thì tim phồng lên. Sau 0,45 giây, 50% cơ hội xảy ra Elemental Bond, 50% còn lại tim vỡ và thú chạy đi. Khi thú bình tĩnh, có thể bắt đầu lượt mới. Nếu thành công, aura kéo dài 2,7 giây. Vòng sáng mang màu nguyên tố và hình Spirit xuất hiện. Pet mới vào bộ sưu tập ở cấp 1. Starter được tính là đã sở hữu và mỗi loài chỉ có một bản. Khi đã có pet đồng hành, người chơi tiếp tục đi cùng pet hiện tại. Nếu chưa có pet đồng hành, pet vừa thuần hóa đi theo ngay.

## Lưu và chơi thử

Save v3 (nay là v4) giữ pet đồng hành, các loài đã thuần hóa và thức ăn trong túi/rương. Sau khi thoát và Continue, thú hoang sinh lại nên Trust đang dở thuộc về lượt gặp trước. Save v1/v2 khôi phục pet đồng hành cũ làm thành viên đầu tiên. Nhấn P để mở bộ sưu tập và đổi pet đồng hành ([PET_COLLECTION_DESIGN.md](PET_COLLECTION_DESIGN.md)).

Để xem nhanh trong bản phát triển, chạy game với `--quickstart otter --monitor laptop --tame-demo indicator`. Các cảnh còn lại là `trust`, `fail`, `bond`, `spirit` và `foods` (thêm `--open-inventory` để xem trong túi). Có thể chơi trực tiếp bằng cách tìm cáo ở Verdant Forest khi đang dẫn Otter, mang năm Berries cho mỗi lượt và đợi hai giây giữa mỗi lần cho ăn.
