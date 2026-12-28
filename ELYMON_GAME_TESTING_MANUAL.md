# ELYMON v1.1.0: tài liệu hướng dẫn chơi và kiểm thử

Tài liệu này dành cho người kiểm thử chỉ có file `ELYMON-v1.1.0-Windows-x64.exe`, không có source code. Mọi phím bấm, con số và câu chữ đều đọc từ source code và dữ liệu đã đóng trong file EXE đó.

**Cách đọc**

- Chữ trong game là tiếng Anh. Chữ đặt trong dấu nháy hoặc `khung mã` là chữ đúng như trên màn hình.
- `u` là đơn vị khoảng cách trong game. Trên màn hình, 50 u được ghi là 1 m.
- LMB là chuột trái, RMB là chuột phải. Lv là cấp. SP là Skill Point (điểm kỹ năng của pet).
- **[CÓ]** là tính năng đã có trong bản này. **[KHÔNG CÓ]** là tính năng chưa có. Danh sách tính năng không có nằm ở mục 14.
- Số liệu chi tiết của pet, thú, boss, quest và giá Shop nằm ở phụ lục A đến H.

**Mục lục**

- [0. Chuẩn bị trước khi kiểm thử](#s0)
- [1. Giới thiệu game và mục tiêu](#s1)
- [2. Phím điều khiển và chuột](#s2)
- [3. Di chuyển, tương tác, chiến đấu](#s3)
- [4. Hệ thống pet](#s4)
- [5. Inventory, Shop, Crafting, Equipment, Building](#s5)
- [6. NPC và quest](#s6)
- [7. Sáu biome, Biome Shift, ngày đêm, thời tiết, sự kiện thế giới](#s7)
- [8. Sub-Boss, Main Boss và Celestial](#s8)
- [9. Cấp, EXP, tiến trình và cơ chế mở khoá](#s9)
- [10. Save, Load, Autosave, Settings](#s10)
- [11. Bắt đầu một lượt chơi mới](#s11)
- [12. Tình huống quan trọng cần kiểm thử](#s12)
- [13. Tính năng cần nhiều thời gian chơi](#s13)
- [14. Tính năng không có trong bản này](#s14)
- [Phụ lục A đến H: bảng số liệu](#phuluc)

---

<a id="s0"></a>
## 0. Chuẩn bị trước khi kiểm thử

### 0.1. Không đụng vào save thật của người chơi

Bình thường game ghi save và cài đặt vào `%LOCALAPPDATA%\ELYMON`. Khi kiểm thử, hãy dùng thư mục save riêng:

```powershell
.\ELYMON-v1.1.0-Windows-x64.exe --save-dir "C:\ElymonTest\run1"
```

Với cờ này, cả save (`slot1.json`) lẫn cài đặt (`settings.json`) đều nằm trong thư mục đó. Muốn có save mới tinh thì đổi sang thư mục khác. Discord Rich Presence không chạy khi dùng `--save-dir`.

### 0.2. Các cờ dòng lệnh mà bản phát hành chấp nhận

| Cờ | Tác dụng |
|---|---|
| `--save-dir <thư mục>` | Dùng thư mục save và cài đặt riêng |
| `--continue` | Mở game và nạp luôn save, như bấm Continue |
| `--window <rộng> <cao>` | Kích thước cửa sổ lúc mở (tối thiểu 1024 × 576) |
| `--monitor laptop`, `primary` hoặc số thứ tự | Chọn màn hình để mở cửa sổ |
| `--shot <file.png>` | Tự chụp một ảnh rồi thoát |
| `--shot-frame <n>` | Chụp ở khung hình thứ n (mặc định 90). Ghi `200,400` thì chụp nhiều ảnh |

Bản phát hành từ chối mọi cờ khác. Không có phím gian lận, phím dev hay console trong file EXE này.

### 0.3. Những điều cần biết trước

- Game là cửa sổ đồ hoạ, không có log hay console. Nguồn thông tin duy nhất là hình ảnh trên màn hình.
- **Phím F3** bật bảng thông tin: `Position`, `Facing`, `Frame`, `Window`, v.v. Đây là cách tốt nhất để biết toạ độ. Trại nằm ở khoảng **30600, 30600**, giữa bản đồ 61200 × 61200. X tăng về phía đông, Y tăng về phía **nam**.
- Bản đồ **giống nhau ở mọi lượt chơi mới** (cùng một seed). Vị trí thú, tinh thể và kết quả ngẫu nhiên thì khác nhau.
- Thu nhỏ cửa sổ thì thế giới và âm thanh dừng lại. Chuyển sang cửa sổ khác mà không thu nhỏ thì game vẫn chạy.
- Hướng mặt nhân vật luôn theo con trỏ chuột. Trước khi đánh hoặc bắn phải đưa chuột về phía mục tiêu.
- Lần mở đầu tiên có màn hình "Loading ELYMON..." kèm thanh tiến độ.
- Cấu hình tối thiểu theo README của bản phát hành: Windows 10 hoặc 11 64-bit, card đồ hoạ hỗ trợ OpenGL 3.3, khoảng 2,5 GB RAM trống.
- File EXE bị hỏng thì hiện hộp thoại "ELYMON cannot start" và game thoát.

---

<a id="s1"></a>
## 1. Giới thiệu game và mục tiêu

ELYMON là game sinh tồn nhập vai thế giới mở 2D nhìn từ trên xuống, chơi một mình, không cần mạng. Người chơi điều khiển một nhà thám hiểm và luôn có một pet nguyên tố đi cùng.

**Vòng lặp chơi chính**

1. Đập gỗ, đào đá, chế tạo công cụ.
2. Săn thú để lấy EXP, Gold và nguyên liệu. Pet cũng lên cấp theo.
3. Cộng Skill Point để mở và nâng chiêu của pet.
4. Thuần thú hoang hoặc mua pet mới.
5. Mua giáp và vũ khí trong Shop, xây công trình ở trại.
6. Nhận quest của 12 NPC và khám phá sáu biome.
7. Hạ Sub-Boss để lấy vật phẩm triệu hồi, rồi gọi Main Boss.
8. Đánh thức Celestial để lấy nguyên liệu cuối game.

**Các mốc lớn:** người chơi Lv 50; nuôi Base Pet lên Lv 40 để mở khoá pet Mythical; hạ sáu Sub-Boss và sáu Main Boss; đủ 120 mục Bestiary. Game **không có** cốt truyện dẫn dắt, màn hình chiến thắng hay kết thúc. Người chơi tự chọn mục tiêu.

---

<a id="s2"></a>
## 2. Phím điều khiển và chuột

### 2.1. Phím khi đang chơi (mặc định)

| Phím | Chức năng |
|---|---|
| W A S D | Di chuyển |
| Shift trái hoặc phải (giữ) | Chạy nhanh. Khi đang cưỡi pet thì là phi nước đại |
| LMB | Dùng món đang cầm: đập, đánh, ăn, bắn. Giữ để tụ lực vũ khí Shop hoặc kéo cung |
| RMB | Ra lệnh cho pet: bấm vào kẻ địch để tấn công, bấm vào mặt đất để đi tới đó |
| Space | Gọi pet về |
| Q, E, F | Ba chiêu của pet |
| R | Chiêu cuối (Ultimate) của pet |
| Ctrl + Q, E, F hoặc R | Tiêu một Skill Point để học hoặc nâng chiêu đó |
| Ctrl trái (chạm rồi nhả, không kèm phím khác) | Lên hoặc xuống lưng pet Mythical có đeo Saddle |
| 1 đến 9 | Chọn ô hotbar |
| Tab | Mở, đóng Inventory |
| C | Crafting |
| B | Build (xây dựng) |
| P hoặc phím ` (dưới Esc) | Pet Collection |
| J | Quest Journal |
| L | Bestiary |
| M | World Map |
| G | Tương tác: mở rương, dâng vật phẩm ở bàn thờ boss, cho pet ăn Meat, nói chuyện với NPC |
| E | Khi đứng cạnh NPC: nói chuyện (lúc đó chiêu E của pet không phát) |
| Esc | Đóng bảng đang mở. Không có bảng nào thì mở Pause |
| F11 hoặc Alt + Enter | Bật, tắt toàn màn hình |
| F3 | Bật, tắt bảng thông tin (toạ độ, thời gian khung hình) |

Shop **không có phím tắt**. Mở bằng nút **Shop** cạnh minimap, bên phải màn hình.

### 2.2. Phím trong menu

| Phím | Chức năng |
|---|---|
| W A S D hoặc phím mũi tên | Chuyển lựa chọn |
| Enter, Enter bàn phím số, Space | Xác nhận |
| Esc | Quay lại hoặc đóng |

### 2.3. Chuột trên giao diện

| Vị trí | Thao tác |
|---|---|
| Hotbar | Click để chọn ô |
| Nút "+" trên thanh chiêu | Cộng Skill Point cho chiêu đó |
| Nút Shop, nút Bestiary | Mở màn hình tương ứng |
| Minimap | Lăn chuột hoặc nút + và − để zoom. Click trái đặt waypoint, click phải xoá waypoint |
| World Map | Lăn chuột zoom từ ×1 đến ×8. Click trái đặt waypoint, click phải xoá. Rê chuột lên biểu tượng để xem tên |
| Inventory | Kéo để chuyển đồ, kéo ra ngoài bảng để vứt, Shift + click để chuyển nhanh giữa hotbar và ba lô, click phải để chia đôi hoặc mặc trang bị, lăn chuột để cuộn |

Click lên giao diện không làm nhân vật vung vũ khí.

### 2.4. Thứ tự ưu tiên khi một phím có nhiều việc

- **G hoặc E cạnh NPC** luôn mở hội thoại trước.
- **G** (không có NPC): đóng hoặc mở rương, rồi đến bàn thờ boss, rồi đến cho pet ăn Meat.
- **Esc**: thoát chế độ xây, rồi đóng Shop, rồi đóng Inventory, rồi huỷ ngắm chiêu, cuối cùng mới mở Pause.
- **RMB hoặc Esc** đều thoát chế độ đặt công trình.
- Shop, Inventory và Build không mở cùng lúc.

### 2.5. Màn hình nào làm thế giới dừng lại

| Thế giới vẫn chạy (có thể bị đánh) | Thế giới dừng |
|---|---|
| Inventory, Shop, Build, rương, World Map | Pause, Settings, Crafting, Pet Collection, hội thoại NPC, Quest Journal, Bestiary, Death Screen |

Khi mở World Map, nhân vật chỉ đi và chạy được. Chuột và các phím khác thuộc về bản đồ.

### 2.6. Đổi phím

Vào Settings, chọn "Advanced: Key Bindings". Phím Esc và các phím menu không đổi được. Gán một phím đang được dùng thì hai hành động hoán đổi phím cho nhau. Nút "Reset Defaults" đưa về mặc định.

### 2.7. Bố cục màn hình khi chơi

- **Góc trên trái:** ô người chơi (tên, cấp, thanh HP xanh lá, thanh stamina vàng), bên dưới là ô pet (tên, hệ, cấp, trạng thái, HP, EXP, nhãn "+1 SP" khi còn điểm).
- **Giữa phía trên:** dòng gợi ý phím (10 giây đầu lượt chơi mới), thanh máu boss hoặc thanh sự kiện, rồi đến các thông báo.
- **Góc trên phải:** Wood, Stone, Gold, Elemental Shards, Boss Cores, FPS, tên biome, đồng hồ "Next Biome Shift mm:ss".
- **Bên phải:** nút Shop, nút Bestiary, minimap tròn, dưới minimap là danh sách quest đang làm.
- **Giữa phía dưới:** cấp và thanh EXP của người chơi, hotbar chín ô.
- **Góc dưới phải:** nội tại và bốn chiêu Q, E, F, R của pet. Số "Lv 5" trên ô là cấp pet cần để học.
- Vừa đánh xong thì có thanh hồi đòn hiện dưới con trỏ chuột. Thanh đầy là đánh tiếp được.

---

<a id="s3"></a>
## 3. Di chuyển, tương tác, chiến đấu

### 3.1. Di chuyển và stamina

- Tốc độ đi bộ là 280 u/giây. Chạy nhanh gấp 1,5 lần.
- Stamina tối đa 100. Chạy tốn 24 mỗi giây ở Lv 1, giảm 1,5 % mỗi cấp, thấp nhất còn 40 % mức gốc. Ở Lv 1 chạy liên tục được khoảng 4 giây.
- Ngừng chạy 0,8 giây thì stamina bắt đầu hồi 22 mỗi giây.
- Cạn stamina thì "hụt hơi": thanh chuyển màu cam, không chạy được cho tới khi hồi tới 25.

### 3.2. Nước, biển sâu, băng, dung nham

| Địa hình | Ảnh hưởng |
|---|---|
| Nước nông sát bờ | Lội được, không chậm |
| Hồ, sông, biển | Bơi, tốc độ chỉ còn 20 %. DuckFeed Boots cho đi trên nước với tốc độ bình thường |
| Biển sâu (xanh đậm) | Hiện 10 bong bóng khí, mỗi giây mất một. Hết khí thì hiện "DROWNING!" và mất 8 % HP tối đa mỗi giây, có thể chết |
| Nước đóng băng ở Frozen Tundra | Đi được nhưng rất trơn |
| Dung nham | Chặn đường người chơi. Chỉ qua được khi cưỡi pet đi được trên dung nham hoặc đứng trên mặt đất do pet tạo ra |

### 3.3. Thu thập tài nguyên

1. Chọn công cụ hoặc tay không, đưa chuột về phía cây, khúc gỗ hoặc đá, rồi giữ LMB.
2. Gỗ lấy được bằng tay không. **Đá bắt buộc phải có Pickaxe.**
3. Món thu được vào thẳng Inventory. Ba lô đầy thì đồ rơi thành túi trên đất (thông báo "Inventory full: dropped a bag on the ground.").

| Nguồn | Độ bền | EXP mỗi đơn vị | Gold khi hết | Mọc lại |
|---|---|---|---|---|
| Cây | 10 | 6 | 4 | 45 giây |
| Khúc gỗ | 4 | 6 | 2 | 30 giây |
| Đá | 12 | 10 | 6 | 60 giây |

Sản lượng mỗi nhát theo bậc công cụ:

| Bậc | Cấp người chơi | Axe (Wood) | Pickaxe (Stone) | Sát thương Sword |
|---|---|---|---|---|
| Wooden | 1 | 3 | 2 | 15 |
| Stone | 10 | 5 | 4 | 25 |
| Iron | 20 | 8 | 7 | 40 |
| Golden | 30 | 12 | 10 | 60 |
| Diamond | 50 | 18 | 15 | 100 |

Tay không được 1 Wood mỗi nhát, sát thương 5. Công cụ **tự lên bậc** khi người chơi đủ cấp, không cần chế tạo lại.

Nguồn thức ăn (dùng để thuần thú):

| Thức ăn | Cách kiếm |
|---|---|
| Apple | Chặt cây ở Verdant Forest, 20 % mỗi nhát |
| Berries | Đập bụi quả ở Verdant Forest |
| Frost Berry | Chặt cây hoặc đào đá ở Frozen Tundra, 30 % mỗi nhát |
| Glow Grub | Chặt cây hoặc đào đá ở Shadow Woods, 30 % mỗi nhát |
| Desert Egg | Chặt cây hoặc đào đá ở Golden Dunes, 30 % mỗi nhát |
| Cactus Fruit | Đập cây xương rồng có quả ở Golden Dunes |
| Fish | Chặt cây hoặc đào đá ở Azure Coast, 35 % mỗi nhát |
| Meat | Hạ thú |

Inferno Highlands không cho thức ăn thuần thú. Mọi thức ăn trong bảng đều mua được ở Shop.

### 3.4. Hồi máu

**Người chơi không tự hồi máu theo thời gian.** Các cách hồi:

| Cách | Hồi |
|---|---|
| Apple | 15 HP |
| Meat | 30 HP |
| Healing Salve | 150 HP |
| Berries, Fish, Frost Berry, Glow Grub, Desert Egg, Cactus Fruit | 10 HP |
| Pet hỗ trợ (ví dụ Otter: nội tại, E, F, R) | Theo chiêu |

Cách ăn: chọn ô có thức ăn rồi bấm LMB. Hồi chiêu ăn 1 giây. Đầy máu thì không ăn được. Lên cấp giữ nguyên tỉ lệ máu, không hồi đầy.

### 3.5. Chiến đấu của người chơi

- **Cận chiến:** cầm vũ khí, hướng chuột vào địch, bấm hoặc giữ LMB.
- **Bow:** cần Lv 5 và có Arrow. Giữ LMB 0,6 giây để kéo hết cỡ rồi thả. Sát thương 10 đến 22 cộng Attack, tầm 700 u.
- **Vũ khí Shop:** bấm nhanh LMB là đòn thường. Giữ LMB đến khi đầy lực rồi thả là đòn tụ lực. Chi tiết ở mục 5.4.
- Cây, đá và tinh thể trang trí chặn đạn. Vật bị trúng vỡ ngay, phát sau bay qua được. Vật vỡ kiểu này không cho tài nguyên.
- Sát thương nhận vào = sát thương gốc × 100 / (100 + Defense), nhưng không bao giờ thấp hơn 40 % sát thương gốc. Khiên trừ trước rồi mới đến máu.

### 3.6. Người chơi chết và hồi sinh

1. HP về 0: hiện Death Screen "YOU DIED" với dòng "Defeated by ..." hoặc "Drowned in the deep sea".
2. **Mất:** cấp người chơi về 1, EXP về 0, Gold về 0, toàn bộ Inventory, giáp đang mặc, công cụ và Bow.
3. **Giữ:** mọi pet cùng cấp và chiêu, trang bị của pet, Apple Crossbow, công trình, đồ trong rương, bản đồ đã khám phá, đồng hồ Biome Shift, Settings.
4. Game tự lưu ngay sau khi áp dụng hình phạt. Tắt game không tránh được.
5. Nút "RESPAWN" đưa về trại, đầy máu, có 5 giây không bị đánh. Nút "SAVE GAME & RETURN TO MENU" về menu, lần Continue sau mở lại đúng Death Screen.

Pet giữ nguyên HP và thời gian bất tỉnh, không được hồi miễn phí. **Cất đồ quý vào Storage Chest trước khi đánh boss.**

---

<a id="s4"></a>
## 4. Hệ thống pet

### 4.1. Tổng quan

- Có **30 Base Pet** (6 hệ × 5 loài) và **18 dạng Mythical**. Chỉ số và chiêu của từng pet ở phụ lục A.
- Mỗi lúc chỉ một pet đi cùng. Các pet khác nằm trong Pet Collection.
- Mỗi loài chỉ có một bản ghi: không sở hữu hai con cùng loài.
- Sáu starter: Red Fox (Fire), Snowy Owl (Ice), Otter (Water), Pangolin (Earth), Cheetah (Lightning), Cobra (Poison).
- Pet tối đa Lv 50.

### 4.2. Điều khiển pet

Pet **không tự chọn mục tiêu**. Người chơi phải ra lệnh.

| Lệnh | Cách làm | Kết quả |
|---|---|---|
| Đi theo | Mặc định, hoặc bấm Space | Trạng thái "Following" |
| Tấn công | RMB lên kẻ địch | "Attacking" cho tới khi mục tiêu chết |
| Đến một chỗ | RMB xuống đất | "Moving", rồi đứng giữ ở đó ("Holding position") |
| Gọi về | Space | Pet quay lại cạnh người chơi |

Pet cách người chơi quá 1100 u thì tự quay về. Bị kẹt 3 giây hoặc quá xa thì pet dịch chuyển về cạnh người chơi.

### 4.3. Dùng chiêu

Settings có hai kiểu "Skill Casting":

- **Indicator** (mặc định): giữ phím chiêu để hiện vùng ngắm, đưa chuột tới chỗ muốn, thả phím để tung. RMB hoặc Esc huỷ.
- **Instant**: bấm phím là tung ngay về phía con trỏ.

Thông báo từ chối thường gặp: "... is not learned yet. Spend a Skill Point with Ctrl+Q.", "... is on cooldown.", "No target in range.".

Một số chiêu R có thời gian tụ lực. Pet bị choáng, đóng băng, hoá đá hoặc câm lặng trong lúc tụ thì chiêu bị ngắt ("... Ultimate was interrupted.").

### 4.4. Skill Point và bậc chiêu

- Pet nhận 1 SP ở các cấp: 1, 3, 5, 7, 10, 12, 15, 17, 20, 22, 25, 27, 30, 33, 36, 40, 45, 50. Tổng cộng 18 điểm, vừa đủ nâng tối đa mọi chiêu.
- **Lúc mới chơi, pet Lv 1 có sẵn 1 SP nhưng chưa học chiêu nào.** Việc đầu tiên là bấm Ctrl + Q.

| Chiêu | Bậc 1 | Bậc 2 | Bậc 3 | Bậc 4 | Bậc 5 |
|---|---|---|---|---|---|
| Q | Lv 1 | Lv 10 | Lv 20 | Lv 30 | Lv 40 |
| E | Lv 5 | Lv 12 | Lv 22 | Lv 32 | Lv 42 |
| F | Lv 10 | Lv 15 | Lv 25 | Lv 35 | Lv 45 |
| R | Lv 10 | Lv 25 | Lv 40 | không có | không có |

Không có chức năng hoàn lại điểm đã cộng.

### 4.5. Hồi máu và bất tỉnh

- Pet không tự hồi máu theo thời gian, trừ khi chiêu của nó hồi máu.
- **G cạnh pet** (cách tối đa 150 u, pet không đầy máu, có Meat): tốn 1 Meat, hồi 70 HP. Dòng nhắc "G   Feed Meat to ..." chỉ hiện 5 giây, nhưng phím G vẫn dùng được sau đó.
- **Apple Crossbow** (ô 6, nhãn "Feeder"): chọn ô 6, ngắm pet, LMB. Tốn 1 Apple, hồi 15 HP và cho pet 40 EXP. Tầm 650 u, hồi chiêu 1,5 giây.
- HP về 0 thì pet bất tỉnh 75 giây, sau đó tự tỉnh với đầy máu ("... is ready to fight again!").

### 4.6. Thuần thú hoang [CÓ]

1. Tìm thú có thể thuần (cột "Thuần bằng" ở phụ lục B). Con thú phải đang bình tĩnh và chưa bị người chơi hay pet đánh.
2. Đặt đúng thức ăn vào hotbar và chọn ô đó.
3. Đi bộ lại gần. Trong 260 u hiện trái tim và tên thức ăn trên đầu thú. Phải vào trong **120 u** mới cho ăn được.
4. Khi hiện "Click ... to feed ...", bấm LMB **vào con thú**. Mỗi lần tốn 1 thức ăn.
5. Chờ nó nhai 2 giây rồi cho ăn tiếp. Mỗi con cần từ 1 đến 5 miếng, số này ẩn.
6. Đủ số miếng thì có kết quả:
   - Thành công: "ELEMENTAL BOND!" và "You've just tamed ...!, press P to see the collection". Pet vào bộ sưu tập ở Lv 1.
   - Thất bại: "BOND FAILED", con thú bỏ chạy vài giây. Có thể thử lại với thức ăn mới.

Tỉ lệ thành công: **50 %** với dạng hoang của sáu starter, **20 %** với các loài khác.

Các thông báo từ chối: "Wrong food! ... wants ...", "... is startled or busy!", "Too far away! Move closer to feed ...", "... is still chewing.", "You already own ...". Thú hung dữ thuần được sẽ giữ bình tĩnh trong lúc người chơi cầm đúng thức ăn của nó.

### 4.7. Mua pet [CÓ]

1. Có **bất kỳ pet nào của một hệ đạt Lv 25** thì trang của hệ đó trong Shop > Pets mở vĩnh viễn. Có thông báo "Advanced Pet Shop: ... pets unlocked!".
2. Mua một shard của hệ đó ở Shop > Buy: 50 Gold + 1 Elemental Shard + nguyên liệu (phụ lục E).
3. Mua pet: **850 Gold + 1 shard đúng hệ**. Pet vào bộ sưu tập ở **Lv 25**, Skill Point chưa cộng.
4. Shop bán 24 Base Pet không phải starter. Không mua được loài đã có.

### 4.8. Đổi pet

Bấm P, chọn pet, bấm "Equip Pet" (hoặc Enter). Tab, phím 1 và phím 2 chuyển giữa "Base Pets" và "Mythical Pets".

- Hồi chiêu đổi pet: 15 giây.
- Không đổi được khi pet định chọn đang bất tỉnh, hoặc pet hiện tại đang tung chiêu, tụ lực hay lướt.
- Pet trong bộ sưu tập không nhận EXP. Hồi chiêu và thời gian bất tỉnh của chúng vẫn trôi.

### 4.9. Mở khoá pet Mythical [CÓ]

Luật mới từ bản 1.1.0. Trước đó pet tự biến thành một Mythical cố định.

- Mỗi Base Pet đạt **Lv 40** cho **một lượt chọn** pet Mythical của hệ đó. Loài nào trong hệ cũng được. Hai pet cùng hệ ở Lv 40 thì có hai lượt, tối đa ba lượt mỗi hệ (mỗi hệ có ba Mythical).
- Khi pet đạt Lv 40 có thông báo "Lv 40! Choose a ... Mythical pet: press P, Mythical Pets.".
- Mở khoá: bấm P, chuyển sang tab "Mythical Pets" (tab có chấm vàng khi còn lượt), chọn pet, bấm **Unlock** rồi **Confirm Unlock** (hoặc Enter hai lần). Chọn rồi thì không đổi lại được.
- Pet Mythical là **pet mới**: vào ở Lv 40, mọi chiêu đã đủ bậc, đầy máu, và ra trận ngay, không chờ 15 giây. Nếu pet hiện tại đang tung chiêu thì pet mới vào bộ sưu tập.
- Base Pet **không mất**: vẫn ở trong bộ sưu tập, giữ cấp và chiêu.
- Save của bản cũ có pet đã tiến hoá: giữ pet Mythical (nguyên cấp, EXP, chiêu) và nhận lại Base Pet. Lượt chọn của Base Pet đó coi như đã dùng.

| Hệ của Base Pet | Hệ Mythical | Ba pet Mythical chọn được |
|---|---|---|
| Fire | Magma | Phoenix, Magma Chimera, Cerberus |
| Ice | Glacial | Yeti, Glacial Qilin, Frost Wyrm |
| Water | Tidal | Leviathan, Kraken, Hippocampus |
| Lightning | Thunder | Thunderbird, Raiju, Storm Pegasus |
| Earth | Quake | Behemoth, World Turtle, Gargoyle |
| Poison | Venom | Hydra, Basilisk, Manticore |

### 4.10. Pet trên nước và dung nham

| Nhóm | Trên nước | Trên dung nham |
|---|---|---|
| Snowy Owl, Peregrine Falcon, Golden Eagle, Thunderbird, Storm Pegasus | Bay qua | Bay qua |
| Mythical hệ Magma | Tạo phiến đá dưới chân | Bơi |
| Mythical hệ Glacial | Đóng băng mặt nước | Đóng băng, phiến tan sau 3 giây |
| Mythical hệ Quake | Nâng đất | Nâng đá |
| Mythical hệ Tidal | Bơi nhanh gấp 1,4 lần, không ngạt | Nâng đá cuội |
| Mythical hệ Venom | Bơi chậm hơn (0,6 lần, Hydra 0,85 lần), không ngạt | Bị chặn |
| Base Pet hệ Water, Electric Eel | Bơi đủ tốc độ, không ngạt | Bị chặn |
| Các pet còn lại | Bơi còn 20 % tốc độ, ngạt ở biển sâu | Bị chặn |

Pet Float (trang bị pet) bỏ hẳn phần chậm và ngạt trên nước. Người chơi có thể đứng trên các phiến do pet tạo ra. Phiến trên nước tan sau khoảng 4,5 giây. Khi cưỡi Raiju và giữ Shift, Raiju phi được trên mặt nước.

### 4.11. Cưỡi pet [CÓ]

1. Mua **Saddle** ở Shop > Player Equipments > Pet Equipment (1500 Gold).
2. Cho một pet dạng Mythical đi cùng. Pet thường bị từ chối: "Only a Mythical pet can wear the Saddle.".
3. Tab > Pet Equipments, kéo Saddle vào ô Saddle hoặc click phải vào nó. Đóng Inventory, đứng sát pet, **chạm nhả Ctrl trái**. Thông báo "Riding ...!".
4. Di chuyển bằng WASD hoặc giữ RMB. Giữ Shift để phi nhanh gấp 1,5 lần (thanh stamina chuyển màu xanh dương).
5. Chạm Ctrl trái lần nữa để xuống.

Khi cưỡi, mỗi đòn trúng trừ máu cả hai. Pet bất tỉnh thì người chơi bị hất xuống ("You are thrown off!"). Từ chối thường gặp: "Only a Mythical pet can be ridden.", "Get closer to ... to ride.".

---

<a id="s5"></a>
## 5. Inventory, Shop, Crafting, Equipment, Building

### 5.1. Inventory (Tab) [CÓ]

- 81 ô: 9 ô hotbar và 72 ô ba lô. Lăn chuột để cuộn ba lô.
- Bốn tab: Items, Player Equipments, Pet Equipments, Statistics.
- Bộ lọc: All, Gear, Food, Materials. Nút "Sort" gộp và xếp lại ba lô.
- Số lượng tối đa mỗi ô: Wood, Stone, Apple 999; thức ăn 50; nguyên liệu 99; công cụ, vũ khí, trang bị 1. Guardian Emblem và Crystal Essence 20; vật phẩm triệu hồi boss 10.
- Kéo đồ ra ngoài bảng để vứt thành túi trên đất. Đi vào túi sau khoảng 2 giây để nhặt lại. Túi tồn tại 10 phút.
- Gold không chiếm ô.

### 5.2. Shop [CÓ]

Mở bằng nút Shop cạnh minimap. Thế giới **không dừng**.

| Tab | Nội dung |
|---|---|
| Buy | Thức ăn, Arrow, Wood, Stone, Healing Salve, shard các hệ |
| Sell | Bán vật phẩm và nguyên liệu |
| Pets | Advanced Pet Shop, mỗi hệ một trang (mục 4.7) |
| Player Equipments | Armor, Weapons, Pet Equipment |

Bảng giá đầy đủ ở phụ lục E. Trạng thái trên thẻ trang bị: Available, Locked (thiếu cấp), Owned, Equipped, Need Gold, Need materials, Bag full.

### 5.3. Crafting (C) [CÓ]

| Món | Nguyên liệu | Điều kiện |
|---|---|---|
| Sword | 20 Wood | không |
| Axe | 30 Wood | không |
| Pickaxe | 25 Wood | không |
| Bow | 40 Wood + 15 Stone | Người chơi Lv 5 |
| 10 Arrow | 10 Wood + 2 Stone | không |

Màn hình này cũng mở được từ Pause. Công cụ chỉ chế tạo một lần, sau khi chết phải làm lại.

### 5.4. Vũ khí Shop [CÓ]

Mua ở Shop > Player Equipments > Weapons. Vũ khí vào ba lô, phải tự đưa lên hotbar. Sát thương dưới đây chưa cộng Attack của người chơi.

| Vũ khí | Đòn thường | Nhịp | Đòn tụ lực (giữ LMB, thả khi đầy) |
|---|---|---|---|
| Heavy Crossbow | 190, xuyên tối đa 3 mục tiêu, +25 % lên Elite, boss, Celestial | 1,35 s | Siege Bolt: 320, xuyên 6 |
| Arcane Staff | 70, nổ lan 90 trong 130 u | 1,0 s | Arcane Nova: 220, để lại vùng cháy 2 giây |
| Crystal Launcher | 60, nổ lan 240 trong 170 u, kèm 6 mảnh pha lê | 2,2 s | Crystal Cataclysm: 400 |
| Greatsword | 175, quét rộng phía trước | 1,1 s | Sword Wave: 230 |
| Dual Daggers | 2 nhát × 42, chí mạng 30 % | 0,42 s | Shadow Dash: lướt tới, 5 nhát × 38 lên mọi địch trên đường |
| Warhammer | 260, choáng thú 0,5 s (boss miễn choáng) | 1,8 s | Earthshatter: 340 |
| Spear | 140, đâm xa xuyên hàng | 0,87 s | Lunge: 220 |
| Serpent Fang | 110, mục tiêu hồi máu ít hơn 70 % trong 5 s | 0,5 s | không có |
| Execution Cleaver | 180, mỗi nhát giảm 10 % giáp, tối đa 60 % | 0,91 s | không có |
| ElemenStaff | 85, nổ lan 110 theo nguyên tố | 1,0 s | Elemental Orb: 270 |
| Starfall Glaive | 185, combo 3 đòn, chí mạng 10 % | 0,95 s | Starfall Nova: 600 trong 320 u, hồi chiêu 12 s |

**ElemenStaff**

1. Mua Arcane Staff.
2. Hạ địch bằng Arcane Staff để tích 200 điểm: thú +1, Elite +3, Celestial +3, +5 hoặc +15, Sub-Boss +10, Main Boss +20. Thẻ trong Shop ghi "Evolution x/200".
3. Đủ 200 thì đổi trong Shop: 2000 Gold + Arcane Staff + 20 Elemental Shard.
4. Đang cầm ElemenStaff, bấm lại phím số của ô đó để đổi nguyên tố: Nature, Fire, Ice, Water, Earth, Lightning, Poison.

Đã có ElemenStaff thì Shop không bán lại Arcane Staff.

**Starfall Glaive**

- Cần người chơi Lv 40, 5500 Gold, 20 Celestial Shard, 2 Elemental Core, 1 Crystal Essence.
- Mỗi cú vung trúng địch cho 1 năng lượng. Đủ 5 thì cú vung kế tiếp bắn thêm Astral Wave (160 sát thương, xuyên mọi địch) rồi về 0.

### 5.5. Giáp và trang bị [CÓ]

- Ô của người chơi: Helmet, Chestplate, Pants, Boots, Accessory. Ô của pet: Armor, Collar, Accessory, Saddle.
- Mặc đồ: Tab > Player Equipments, kéo món vào ô hoặc click phải. Click vào món đang mặc để tháo.
- Mua xong, trang bị nằm trong ba lô, **chưa được mặc**.

| Bộ giáp | Cấp | Armor cả bộ | HP cả bộ | Thưởng đủ bộ |
|---|---|---|---|---|
| Leather | 1 | 10 | 60 | không |
| Knight | 17 | 19 | 110 | không |
| Royal Guardian | 25 | 27 | 150 | không |
| Elemental | 32 | 32 | 175 | Giảm 8 % sát thương nguyên tố (đòn của boss và Celestial) |
| Celestial | 40 | 40 | 220 | Dưới 30 % HP: khiên bằng 25 % HP tối đa trong 8 s, 60 s một lần |

- Giáp Leather mua bằng Feather, không tốn Gold.
- **DuckFeed Boots** chiếm ô Boots, nên không mặc cùng giày giáp.
- Trang bị người chơi mất khi chết. Trang bị pet không mất và dùng chung cho pet đang ra trận.
- Accessory của người chơi, Armor và Collar của pet **chưa có món nào**. Rê chuột vào các ô này hiện "Empty slot. More gear will come later.".

### 5.6. Building (B) [CÓ]

1. Bấm B, chọn công trình. Thế giới không dừng.
2. Đưa chuột tới chỗ đặt, cách người chơi tối đa 390 u. Dòng trên màn hình báo "Click to place" hoặc lý do không đặt được.
3. LMB để đặt. Có thể đặt liên tiếp. RMB hoặc Esc để thoát.

| Công trình | Chi phí | Máu | Giới hạn | Tác dụng |
|---|---|---|---|---|
| Spike Block | 20 Wood + 10 Stone | 300 | 30 | Gây 20 sát thương mỗi 0,8 s cho thú và boss chạm vào |
| Wooden Wall | 15 Wood | 400 | 80 | Chặn đường |
| Windmill | 60 Wood + 40 Stone + 20 Gold | 250 | 4 | +6 Gold mỗi phút chơi |
| Storage Chest | 40 Wood + 10 Stone | 200 | 10 | 48 ô chứa đồ |

- Lý do từ chối: "More materials needed", "Building limit reached", "Move closer", "Keep the respawn point clear", "Requires dry land", "Reserved landmark", "Ancient ground", "Space occupied".
- Nút "Remove   /   50% refund" vào chế độ gỡ: click công trình để gỡ, hoàn 50 % nguyên liệu. Đồ trong rương rơi thành túi.
- Dùng rương: đứng cạnh (trong 112 u), bấm G ("G   Open chest"), click vào một chồng đồ để chuyển qua lại.
- Thú hung dữ và boss phá được công trình. Bị phá thì không hoàn nguyên liệu, đồ trong rương rơi ra đất.
- Công trình không mất khi Biome Shift hay khi người chơi chết. Windmill không kiếm Gold lúc tắt game. Không có chức năng sửa chữa.

---

<a id="s6"></a>
## 6. NPC và quest

### 6.1. Tổng quan [CÓ]

- 12 NPC, hai người mỗi biome, tổng cộng **37 quest**. Danh sách đầy đủ ở phụ lục F.
- NPC đứng ở chỗ khác nhau sau mỗi Biome Shift, luôn trong biome gốc của mình. NPC đang giao quest đã nhận thì đứng yên.
- Mỗi NPC có một chuỗi quest làm lần lượt. Quest mở theo **cấp người chơi**. Xong hết chuỗi thì không có quest mới, quest không lặp lại.

| Biểu tượng trên đầu NPC và trên bản đồ | Nghĩa |
|---|---|
| Dấu ! vàng | Có quest nhận được |
| Hình thoi vàng | Đang làm |
| Dấu ? xanh | Xong mục tiêu, quay lại trả quest |

### 6.2. Cách làm một quest

1. Tìm NPC (chú thích "Quest NPC" trên bản đồ), đứng gần tới khi hiện tên và gợi ý nói chuyện.
2. Bấm E hoặc G. Trong hội thoại chọn "Quest Details", rồi "Accept" hoặc "Decline".
3. Theo dõi mục tiêu ở danh sách QUESTS dưới minimap hoặc trong Journal (J).
4. Khi có thông báo "Objective complete! Return to the ...", quay lại NPC và chọn "Turn In".
5. Bỏ quest: "Abandon Quest" trong hội thoại hoặc "Abandon" trong Journal. Tiến độ mất, nhận lại từ đầu.

Bốn loại quest:

| Loại | Cách tính tiến độ |
|---|---|
| Hunting | Số thú đúng loài bị hạ sau khi nhận quest |
| Gathering | Số vật phẩm **đang có trong Inventory**. Trả quest thì bị lấy đi |
| Exploration | Đến trong vòng 520 u quanh điểm đánh dấu. Game tự đặt waypoint |
| Boss Challenge | Hạ Elite, Sub-Boss hoặc Main Boss được nêu tên |

EXP thưởng tính theo phần trăm số EXP cần cho cấp hiện tại, nên con số khác nhau tuỳ cấp.

### 6.3. Quest và Biome Shift

- Còn **ít nhất một quest đã nhận mà chưa trả** thì đồng hồ Biome Shift đứng yên. HUD ghi "Biome Shift held (quest)".
- Trả hoặc bỏ quest cuối cùng thì đồng hồ chạy tiếp từ chỗ dừng ("The Biome Shift timer runs again").
- Trong lúc đất đang chuyển (6 giây) không nhận được quest: "The land is shifting. Wait until it settles.".

---

<a id="s7"></a>
## 7. Sáu biome, Biome Shift, ngày đêm, thời tiết, sự kiện thế giới

### 7.1. Sáu biome [CÓ]

| Biome | Vị trí lúc bắt đầu | Đặc điểm | Sub-Boss, Main Boss |
|---|---|---|---|
| Verdant Forest | Giữa (có trại) | Rừng, hồ, sông có chỗ lội | Brambleback, Ancient Treant |
| Frozen Tundra | Bắc | Tuyết, hồ băng trơn | Rimefang, Frostwing Dragon |
| Shadow Woods | Tây | Rừng tối, đầm lầy | Duskweaver, Mycelium King |
| Golden Dunes | Đông | Cồn cát, ốc đảo | Sandscar Scorpion, Thorn Colossus |
| Azure Coast | Đông nam | Bãi biển, đảo, biển sâu | Reefbreaker, Abyssal Kraken |
| Inferno Highlands | Tây nam | Đá nóng, dung nham | Cindermaw, Infernal Dragon |

- Lần đầu vào một biome có thông báo "Discovered: ...". Trên World Map, biome chưa khám phá ghi "???", và các biểu tượng boss, bàn thờ của biome đó **chưa hiện**.
- Vùng giữa có bán kính khoảng 15700 u. Đi bộ thẳng từ trại ra tới biome khác mất khoảng một phút.
- Quanh trại 900 u không có thú. Tổ thú hung dữ cách trại ít nhất 1700 u, Elite ít nhất 3000 u.
- Từ bản 1.0.2 không còn Training Ground (bãi bia tập phía đông trại). Chỗ đó giờ là bãi cỏ trống, xây công trình được. Muốn thử chiêu thì dùng thú hiền gần trại.

### 7.2. Biome Shift [CÓ]

1. Đồng hồ "Next Biome Shift" đếm từ 12:00.
2. Còn 1:00: thông báo "The world is about to shift!", khung đồng hồ nhấp nháy.
3. Về 0: đất chuyển trong 6 giây ("The world is shifting..."), sau đó hiện "Entering ...".
4. Năm biome đổi chỗ cho nhau. **Azure Coast luôn ở đông nam.** Địa hình, hồ, sông, trại, công trình, landmark không đổi.
5. Thú, cây đá, tinh thể Celestial và NPC (không có quest đang nhận) được rải lại.

Đồng hồ **dừng** khi: đang đánh boss hoặc Celestial, còn quest chưa trả, game đang tạm dừng. Khi còn đúng 1 phút mà có sự kiện thế giới, đồng hồ chờ sự kiện xong.

Thứ tự đổi luôn giống nhau vì mọi lượt chơi dùng chung một seed. Bảng này tính bằng đúng công thức của game, và hai dòng 1, 3 đã được đối chiếu bằng ảnh chụp game:

| Lần đổi | Giữa | Bắc | Tây | Đông | Tây nam |
|---|---|---|---|---|---|
| Lúc bắt đầu | Verdant Forest | Frozen Tundra | Shadow Woods | Golden Dunes | Inferno Highlands |
| 1 | Inferno Highlands | Verdant Forest | Golden Dunes | Frozen Tundra | Shadow Woods |
| 2 | Verdant Forest | Golden Dunes | Inferno Highlands | Shadow Woods | Frozen Tundra |
| 3 | Frozen Tundra | Shadow Woods | Verdant Forest | Golden Dunes | Inferno Highlands |
| 4 | Verdant Forest | Frozen Tundra | Golden Dunes | Inferno Highlands | Shadow Woods |
| 5 | Golden Dunes | Verdant Forest | Shadow Woods | Frozen Tundra | Inferno Highlands |
| 6 | Frozen Tundra | Shadow Woods | Verdant Forest | Inferno Highlands | Golden Dunes |

### 7.3. Ngày và đêm [CÓ]

Một vòng 15 phút: ban ngày 6 phút, hoàng hôn 2 phút, đêm 5 phút, bình minh 2 phút.

- New Game và Continue đều bắt đầu ở **đầu ban ngày**. Giờ trong ngày **không được lưu**.
- Đêm đến sau khoảng 8 phút chơi kể từ lúc vào game.
- Ngày đêm chỉ thay đổi hình ảnh, âm thanh và khả năng có sương. Không đổi chỉ số hay hành vi của thú.
- Tắt "Day & Night Cycle" trong Settings thì luôn là ban ngày.

### 7.4. Thời tiết [CÓ]

Mỗi biome có thời tiết riêng. Một đợt kéo dài 2 đến 4 phút, xen kẽ 1 đến 2 phút trời quang. Mưa và tuyết mạnh dần qua từng mức. Thời tiết không gây sát thương và không làm chậm.

| Biome | Thời tiết có thể gặp |
|---|---|
| Verdant Forest | trời quang, Rain, Fog |
| Frozen Tundra | Snow, Blizzard, Fog |
| Shadow Woods | Fog, Light Rain |
| Golden Dunes | trời quang, Heat Haze |
| Azure Coast | Rain, Heavy Rain, Thunderstorm (có sấm) |
| Inferno Highlands | Ashfall, Heat Haze |

Ban đêm và lúc bình minh, khả năng có sương mù tăng 2,5 lần. Verdant Forest luôn bắt đầu bằng trời quang.

### 7.5. Sự kiện thế giới [CÓ]

- Cần người chơi **Lv 5**. Sự kiện đầu tiên xuất hiện sớm nhất sau 6 phút chơi, các sự kiện sau cách nhau 8 đến 14 phút. Mỗi loại nghỉ ít nhất 25 phút trước khi lặp lại.
- Mỗi lúc chỉ có một sự kiện, xảy ra ở biome người chơi đang đứng, cách 900 đến 1800 u. Game báo trước 30 giây kèm hướng và khoảng cách, ví dụ "Meteor Shower: north-east, 28 m".
- Không bắt đầu khi đang đánh boss, đang chết, hoặc không đủ thời gian trước Biome Shift.
- **Không sự kiện nào gây sát thương.**

| Sự kiện | Thời gian | Việc cần làm | Phần thưởng |
|---|---|---|---|
| Meteor Shower | 2:30 | Nhặt 5 lõi trong 8 thiên thạch rơi xuống | Mỗi lõi 4 Stone, 20 % ra 1 Elemental Shard. Viên thứ tám: 1 Elemental Shard + 25 Gold |
| Ancient Crystal Surge | 3:00 | Đánh thức một trong 4 tinh thể mọc lên và hạ Celestial của nó | Phần thưởng thường của Celestial đó |
| Wild Beast Migration | 3:00 | Đi cùng đàn thú (trong 700 u) đủ 15 giây | 40 Gold + 5 % EXP cần cho cấp hiện tại |
| Elemental Storm | 3:00 | Bắt đủ 8 Storm Mote bay quanh người chơi | 2 Elemental Shard + 25 Gold |

Thanh tiến độ nằm giữa phía trên màn hình (ẩn khi có thanh máu boss). Sự kiện cũng hiện trên minimap, World Map và trang "World Events" trong Bestiary.

---

<a id="s8"></a>
## 8. Sub-Boss, Main Boss và Celestial

Máu, sát thương từng chiêu và phần thưởng ở phụ lục C và D.

### 8.1. Sub-Boss [CÓ]

- Mỗi biome có một con, **tự xuất hiện** ở một chỗ trong biome, cách trại ít nhất 3000 u (1800 u nếu không đủ chỗ). Reefbreaker ở ngoài khơi.
- Tìm bằng biểu tượng đầu lâu đỏ nhỏ ("Mini Boss") trên minimap hoặc World Map. Biểu tượng chỉ hiện khi đã khám phá biome đó.
- Lại gần khoảng 560 đến 600 u thì nó để ý: "... has noticed you!" và thanh máu boss hiện ra. Dưới 40 % máu thì nổi giận ("... is enraged!").
- Kéo nó quá xa hang hoặc chạy xa khoảng 1300 u trong 2,5 giây thì nó bỏ về ("... went back to its lair.").
- Bị hạ thì xuất hiện lại sau **10 phút** ở chỗ khác.
- Luôn rơi **vật phẩm triệu hồi** Main Boss cùng biome và 1 Guardian Emblem.

### 8.2. Main Boss [CÓ]

1. Hạ Sub-Boss của biome để lấy vật phẩm triệu hồi.
2. Tìm bàn thờ của biome đó (biểu tượng "Boss Altar" trên World Map).
3. Đứng trong 260 u, bấm **G** khi hiện "G   Offer ...". Vật phẩm bị trừ 1.
4. Boss trồi lên trong khoảng 3,4 giây, lúc này không nhận sát thương.
5. Boss có 3 giai đoạn, chuyển ở 66 % và 33 % máu (hai vạch trên thanh máu).

| Main Boss | Vật phẩm | Rơi từ | Bàn thờ | Cấp người chơi bắt buộc |
|---|---|---|---|---|
| Ancient Treant | Heartseed | Brambleback | Shrine | không |
| Frostwing Dragon | Rime Crystal | Rimefang | Frost Altar | không |
| Mycelium King | Dusk Spore | Duskweaver | Fungal Ring | không |
| Thorn Colossus | Sunscar Relic | Sandscar Scorpion | Ancient Altar | Lv 40 |
| Abyssal Kraken | Abyssal Conch | Reefbreaker | Tidal Altar | Lv 40 |
| Infernal Dragon | Inferno Heart | Cindermaw | Inferno Altar | Lv 40 |

- Dòng nhắc ghi "Lv 45+" là **cấp của boss**, không phải yêu cầu với người chơi. Với ba boss đầu bảng, bản này không chặn theo cấp.
- Mỗi lúc chỉ có một Main Boss. Đang có một con thì không gọi thêm được.
- Rời bãi đấu (xa tâm hơn 900 u) quá **8 giây** thì boss ngủ lại ("The ... sleeps again."). **Vật phẩm đã dâng không được trả lại.**
- Người chơi chết thì Main Boss cũng biến mất.

### 8.3. Cơ chế riêng của từng boss

| Boss | Cách hạ |
|---|---|
| Brambleback | Húc trượt thì choáng ("DAZED!"), nhận thêm sát thương. Để lại vùng gai làm chậm 50 % |
| Ancient Treant | Có 3 mắt nhựa ("Resin nodes") trên thân, còn mắt nào thì chỉ nhận 45 % sát thương. Phá hết: "HEART EXPOSED" 8 giây, nhận 150 % |
| Rimefang | Chui dưới tuyết rồi vọt lên cắn. Cắn hụt thì mắc kẹt ("STUCK!"), nên đánh lúc này |
| Frostwing Dragon | Lúc bay chỉ nhận 30 %. Đâm xuống đất thì "GROUNDED!", lộ tim băng 4,5 giây, nhận 160 %. Mọi đòn lớn đều đóng băng |
| Duskweaver | Tách ra các bóng giả. Đánh trúng con thật thì "REVEALED!". Có độc |
| Mycelium King | 3 ổ bào tử quanh bãi, còn ổ nào thì chỉ nhận 40 %. Phá hết: "WILTED!" 8 giây, nhận 160 % |
| Sandscar Scorpion | Lặn dưới cát, nhiều đòn gây choáng |
| Thorn Colossus | Mỗi lần chuyển giai đoạn có Amber Armor bằng 12 % máu. Phá vỡ thì loạng choạng. Lõi mặt trời hở 3,2 giây sau một số đòn, nhận 155 %. Execution Cleaver có lợi thế |
| Reefbreaker | Ở biển. Hồi 0,6 % máu mỗi giây. Serpent Fang giảm lượng hồi. Có lúc choáng ("DAZED!") |
| Abyssal Kraken | Ở biển, đứng yên. Dưới nước chỉ nhận 40 %. Chặt đủ 3 xúc tu: "SURFACED!" 7 giây, nhận 160 %. Hồi 0,35 % máu mỗi giây |
| Cindermaw | Để lại dung nham. Sau cú lao thì "OVERHEATED!", nên đánh lúc này |
| Infernal Dragon | Vảy chỉ nhận 65 %. Sau các đòn lớn lộ lõi 3 giây, nhận 160 %. Giai đoạn cuối bay lên thả thiên thạch |

Trạng thái xấu do boss gây ra cho người chơi và pet:

| Trạng thái | Tác dụng |
|---|---|
| Poison | 4 máu mỗi giây mỗi tầng, tối đa 4 tầng, kéo dài 5 giây, bỏ qua Defense và khiên |
| Burn | 4 máu mỗi giây mỗi tầng, tối đa 3 tầng, kéo dài 4 giây, bỏ qua Defense và khiên |
| Frost | Mỗi tầng làm chậm thêm. Đủ 4 tầng thì "FROZEN!" |
| STUNNED! | Không hành động được, có khoảng miễn nhiễm ngắn sau đó |

Trước mỗi đòn lớn có **vùng cảnh báo đỏ** trên đất. Boss biển cần DuckFeed Boots và Pet Float (hoặc pet biết bơi, biết bay).

### 8.4. Celestial và tinh thể [CÓ]

1. Sáu loại tinh thể Celestial, mỗi loại thuộc một biome, có 3 cỡ: Small, Large, Ancient. Chúng được rải lại sau mỗi Biome Shift.
2. Đến gần trong **150 u (Small), 210 u (Large), 280 u (Ancient)**: tinh thể sáng và rung khoảng 0,7 giây.
3. Mỗi tinh thể chỉ quay số **một lần** trong một chu kỳ biome:
   - 70 %: "... awakens from the crystal!", Celestial trồi lên. Lúc trồi lên nó không nhận sát thương.
   - 30 %: "The crystal's light fades. Nothing stirs.", tinh thể tắt hẳn.
4. Hạ Celestial: "... shattered!" và nhận thưởng.

| Cỡ | Cấp | EXP | Vật phẩm rơi |
|---|---|---|---|
| Small | 15 đến 20 | 300 đến 500 | 2 đến 3 Celestial Shard, thỉnh thoảng 1 Elemental Core (25 % lượt quay ra 0 hoặc 1) |
| Large | 25 đến 30 | 800 đến 1200 | 4 đến 6 Celestial Shard, 50 % có 1 đến 2 Elemental Core |
| Ancient (Elite) | 35 đến 40 | 2000 đến 3000 | 10 đến 14 Celestial Shard, 50 % có 3 đến 4 Elemental Core, 30 % có 1 đến 2 Crystal Essence |

- Tối đa 2 Celestial thức trong một cụm và 6 trên cả bản đồ. Đủ rồi thì tinh thể khác tạm không phản ứng.
- Tinh thể không hiện trên bản đồ, phải tự đi tìm. Mỗi vùng có tối đa khoảng 100 đến 140 tinh thể Small đứng riêng, 15 đến 22 Large và 11 đến 16 cụm từ 3 đến 4 tinh thể. **Ancient chỉ có 35 % khả năng xuất hiện ở mỗi vùng mỗi chu kỳ.**
- Đừng nhầm với tinh thể trang trí (Ice, Shadow, Fire Crystal). Loại trang trí bị đánh thì vỡ và không bao giờ thức.
- Chạy xa thì Celestial quay về ("... went back to its crystal."). Biome Shift thì Celestial còn sống tan đi, không có thưởng.
- Celestial hệ băng, nước và một số hệ khác biết tạo khiên hoặc hồi máu.

---

<a id="s9"></a>
## 9. Cấp, EXP, tiến trình và cơ chế mở khoá

### 9.1. EXP

- EXP cần để lên cấp kế tiếp = 100 × (cấp hiện tại)^1,5, làm tròn. Người chơi và pet dùng cùng công thức, cùng tối đa Lv 50.

| Cấp | EXP để lên cấp kế | Tổng EXP từ Lv 1 |
|---|---|---|
| 1 | 100 | 0 |
| 2 | 283 | 100 |
| 5 | 1 118 | 1 703 |
| 10 | 3 162 | 11 106 |
| 15 | 5 809 | 31 998 |
| 20 | 8 944 | 67 135 |
| 25 | 12 500 | 118 809 |
| 30 | 16 432 | 189 029 |
| 35 | 20 706 | 279 605 |
| 40 | 25 298 | 392 197 |
| 45 | 30 187 | 528 350 |
| 50 | tối đa | 689 513 |

- Mỗi cấp người chơi cho +10 HP tối đa, +1 Attack, +1 Defense. Lv 1 có 100 HP, Lv 50 có 590 HP (chưa tính giáp).
- Thú hoang cho EXP theo cột "EXP gốc" ở phụ lục B:

| Người nhận | EXP |
|---|---|
| Người chơi | 200 % EXP gốc, bất kể ai kết liễu |
| Pet kết liễu | 250 % |
| Pet hỗ trợ (có đánh, khống chế hoặc hỗ trợ trong 10 giây gần nhất) | 150 %. Pet hệ Water, Earth, Tidal, Quake được đủ 250 % |

- **Sub-Boss cho 70 %, Main Boss cho 140 %** số EXP cần cho cấp hiện tại, tính riêng cho người chơi và cho pet đang đi cùng. Pet nhận đủ dù có tham gia hay không, kể cả đang bất tỉnh. Ở những cấp đầu, số EXP cố định ở phụ lục C lớn hơn thì lấy số đó. Ví dụ ở Lv 30: Sub-Boss 11 502 EXP, Main Boss 23 004 EXP. EXP của quest hạ boss cộng thêm khi trả quest.
- Celestial cho đúng số EXP ghi ở phụ lục D. Pet kết liễu nhận đủ, hỗ trợ nhận 60 %.
- Đập gỗ và đào đá cho EXP người chơi. Trả quest cho EXP người chơi, đa số quest cho cả EXP pet. Bắn Apple vào pet cho pet 40 EXP mỗi quả.
- Pet bất tỉnh không nhận EXP, trừ EXP hạ boss. Pet nằm trong bộ sưu tập không nhận EXP.

### 9.2. Bảng mở khoá theo cấp

| Mốc | Mở khoá |
|---|---|
| Người chơi Lv 1 | Giáp Leather, mọi vũ khí Shop trừ Starfall Glaive (chỉ cần đủ Gold và nguyên liệu), quest đầu của Forest Ranger và Herbalist |
| Người chơi Lv 5 | Bow, sự kiện thế giới, thêm quest ở Tundra |
| Người chơi Lv 10, 20, 30, 50 | Công cụ lên bậc Stone, Iron, Golden, Diamond |
| Người chơi Lv 17, 25, 32, 40 | Giáp Knight, Royal Guardian, Elemental, Celestial |
| Người chơi Lv 40 | Triệu hồi Thorn Colossus, Abyssal Kraken, Infernal Dragon. Rèn Starfall Glaive. Quest Infernal Dragon |
| Pet Lv 1, 5, 10, 10 | Học được Q, E, F, R |
| Pet Lv 20 | Tên giai đoạn đổi thành "Awakened" |
| Pet Lv 25 | Mở vĩnh viễn trang Shop của hệ đó |
| Mỗi Base Pet Lv 40 | Một lượt mở khoá pet Mythical của hệ đó (mục 4.9). Pet Mythical cưỡi được |

Chết đưa người chơi về Lv 1, nên các mốc theo cấp người chơi phải đạt lại. Trang Shop pet đã mở thì không mất.

### 9.3. Bestiary (L) [CÓ]

- 120 mục: 30 Base Pets, 18 Mythical Pets, 42 Wild Animals, 12 Bosses, 18 Celestials. Trang "World Events" tính riêng.
- Con chưa gặp ghi "???". Nhìn thấy trên màn hình thì mở mục ("New Bestiary entry: ..."). Hạ hoặc thuần được thì hiện thêm đồ rơi và thức ăn thuần.
- Có ô tìm kiếm, chỉ tìm được con đã gặp. Tab chuyển nhóm, phím mũi tên chọn thẻ, lăn chuột để cuộn.

---

<a id="s10"></a>
## 10. Save, Load, Autosave, Settings

### 10.1. Save [CÓ]

- **Một ô save duy nhất.** File: `slot1.json`, bản sao lưu `slot1.json.bak`, trong thư mục save.
- Game lưu khi:
  - mỗi **60 giây** chơi (tự động, không có thông báo khi thành công);
  - bấm Pause > "Save Game" (thông báo "Game saved.");
  - bấm Pause > "Save & Return to Menu";
  - vừa bắt đầu New Game;
  - ngay sau khi chết;
  - đóng cửa sổ khi đang chơi.
- Lỗi khi ghi: "Save failed: ...".

**Được lưu:** tên, cấp, EXP, HP, Gold, vị trí, số lần chết; Inventory, trang bị; mọi pet cùng cấp, chiêu, HP, hồi chiêu; công trình, đồ trong rương, túi đồ dưới đất; bản đồ đã khám phá, waypoint, đồng hồ Biome Shift và bố cục biome; tinh thể Celestial; thời gian Sub-Boss xuất hiện lại, số lần hạ boss; quest; Bestiary; sự kiện đang diễn ra; điểm tiến hoá Arcane Staff, năng lượng Glaive; trang Shop pet đã mở.

**Không được lưu:** giờ trong ngày và thời tiết; vị trí và máu của thú hoang; stamina; cây, đá đã khai thác; trận Main Boss đang dở (khi Continue, boss biến mất và vật phẩm triệu hồi được trả lại vào Inventory).

### 10.2. Load

- Main Menu > Continue. Thành công thì hiện "Welcome back!". Chưa có save thì nút mờ, tooltip "No saved game found.". Trong 5 giây đầu thú hung dữ không để ý người chơi, và quanh đó 1250 u không có con nào cho tới khi người chơi đi xa.
- Save chính hỏng: game tự nạp bản sao lưu, báo "... The last good backup was loaded.", và giữ file hỏng thành `slot1.corrupt.json`.
- Cả hai đều hỏng: báo "The saved game is damaged ...", không vào được lượt chơi.
- Save có mã kiểm tra. Sửa tay file JSON sẽ bị coi là hỏng.
- New Game khi đã có save hiện hộp "Start a New Game?" để xác nhận.

### 10.3. Settings [CÓ]

Mở từ Main Menu hoặc Pause. Thay đổi có hiệu lực ngay và lưu khi đóng Settings.

| Mục | Giá trị | Mặc định |
|---|---|---|
| Display Mode | Windowed, Fullscreen | Windowed |
| Show FPS | On, Off | On |
| Unlock FPS | On, Off | Off (theo màn hình, tối đa 144) |
| Interface Scale | 80 % đến 130 % | 100 % |
| Skill Casting | Indicator, Instant | Indicator |
| Discord Rich Presence | On, Off | On |
| Anti-Aliasing | Off, FXAA, MSAA 4x | MSAA 4x |
| VFX Quality | Low, Medium, High, Ultra | High |
| Screen Shake | On, Off | On |
| Shake Intensity | 0 đến 100 % | 70 % |
| Master Volume | 0 đến 100 % | 80 % |
| SFX Volume | 0 đến 100 % | 100 % |
| Music Volume | 0 đến 100 % | 70 % |

Trang "Lighting & Weather": Graphics Quality (Low đến Ultra, mặc định High) và các công tắc Dynamic Lighting, Bloom, Shadows, Fog Effects, Weather Effects, Environmental Particles, Post-processing, Day & Night Cycle (mặc định đều On).

Trang "Advanced: Key Bindings": xem mục 2.6.

---

<a id="s11"></a>
## 11. Bắt đầu một lượt chơi mới

### 11.1. Từ menu vào game

1. Main Menu có: New Game, Continue, Settings, Exit Game, và nút Credits ở góc dưới phải. Góc màn hình ghi "Version 1.1.0  -  Fully Developed".
2. Chọn New Game. Màn hình "Choose Your Starter Pet" hiện sáu thẻ.
3. Click thẻ hoặc dùng phím mũi tên để chọn pet. Click ô "Explorer Name" để gõ tên (tối đa 16 ký tự ASCII, để trống thì là "Explorer").
4. Bấm "Select ..." hoặc Enter.

Người chơi xuất hiện ở trại giữa Verdant Forest với pet Lv 1 và Apple Crossbow ở ô 6. Ô đang chọn là 4 (tay không).

### 11.2. Mười phút đầu, từng bước

1. Bấm **Ctrl + Q** để học chiêu Q cho pet.
2. Đập các khúc gỗ quanh trại và các cây gần đó bằng tay không (giữ LMB) đến khi có khoảng 75 Wood. Chặt cây còn rơi Apple.
3. Bấm C, chế tạo Axe (30), Pickaxe (25), Sword (20).
4. Bấm 2 để cầm Axe chặt thêm gỗ, bấm 3 để cầm Pickaxe đào đá.
5. Ra khỏi trại tìm một con thỏ, hươu hoặc cáo. Thử RMB lên nó để pet đánh, thử Q.
6. Đi xa trại hơn 900 u để gặp thú. Bắt đầu với Rabbit, Deer (chúng chỉ chạy, không đánh lại).
7. Pet lên cấp thì cộng SP. Lv 5 mở E.
8. Đập bụi quả lấy Berries, tìm Wild Fox và thử thuần (không làm được nếu starter là Red Fox, vì đã sở hữu loài này).
9. Đặt một Storage Chest ở trại (40 Wood + 10 Stone) và cất đồ quý vào.
10. Tìm Forest Ranger hoặc Herbalist trên bản đồ, nhận quest Lv 1.

### 11.3. Hướng phát triển sau đó

- Lv 5: chế tạo Bow. Lv 17 trở lên: mua giáp Knight.
- Bán Hide, Fang, Feather và nguyên liệu thừa để lấy Gold. Dựng 4 Windmill cho 24 Gold mỗi phút.
- Vũ khí Shop 900 Gold tăng sát thương rất nhiều so với Sword.
- Pet Lv 25 mở Shop pet. Mỗi Base Pet Lv 40 mở khoá một pet Mythical của hệ đó.
- Gặp Sub-Boss khi đã có giáp và pet khoảng Lv 25 trở lên.

---

<a id="s12"></a>
## 12. Tình huống quan trọng cần kiểm thử

**Mức ưu tiên:** P0 là hỏng thì không phát hành được. P1 là chức năng chính. P2 là chi tiết.

**Cách ghi kết quả:** mã tình huống, các bước đã làm, kết quả thấy trên màn hình, ảnh chụp, đạt hoặc lỗi. Khi thấy khác với cột "Kết quả đúng", hãy ghi lại nguyên văn chữ trên màn hình.

### 12.1. Khởi động và menu

| Mã | Ưu tiên | Các bước | Kết quả đúng |
|---|---|---|---|
| T-BOOT-01 | P0 | Chép riêng file EXE vào thư mục trống, chạy với `--save-dir` mới | Có thanh tải, sau đó vào Main Menu. Không báo thiếu file. Không sinh file lạ cạnh EXE |
| T-BOOT-02 | P0 | Main Menu khi chưa có save | Continue bị mờ, tooltip "No saved game found." |
| T-BOOT-03 | P1 | Mở Credits rồi đóng bằng Esc | Hiện nội dung giấy phép, đóng được, về Main Menu |
| T-BOOT-04 | P1 | Exit Game, và đóng bằng nút X của cửa sổ | Tiến trình kết thúc hẳn, không treo |
| T-BOOT-05 | P1 | F11 và Alt + Enter nhiều lần, kéo đổi cỡ cửa sổ | Giao diện vẫn đúng tỉ lệ, chuột bấm đúng chỗ |
| T-BOOT-06 | P2 | Thu nhỏ cửa sổ 1 phút rồi mở lại | Đồng hồ Biome Shift không trôi trong lúc thu nhỏ |

### 12.2. Lượt chơi mới, di chuyển, thu thập

| Mã | Ưu tiên | Các bước | Kết quả đúng |
|---|---|---|---|
| T-NEW-01 | P0 | New Game, chọn lần lượt từng starter (sáu lượt) | Vào trại, pet đúng loài, Lv 1, nhãn "+1 SP" |
| T-NEW-02 | P1 | Để trống tên. Lượt khác: gõ quá 16 ký tự | Tên thành "Explorer". Chỉ nhận 16 ký tự |
| T-NEW-03 | P0 | Ctrl + Q, rồi tung Q vào một con thú gần trại | Q được học, tung được, có hồi chiêu |
| T-NEW-04 | P1 | Bấm Q khi chưa học | Thông báo "... is not learned yet. Spend a Skill Point with Ctrl+Q." |
| T-MOVE-01 | P0 | WASD, đi chéo, giữ Shift tới cạn stamina | Đi đúng hướng. Hết stamina thì không chạy được cho tới khi hồi tới 25 |
| T-MOVE-02 | P1 | Bơi qua hồ | Chậm rõ rệt, có hiệu ứng nước, lên bờ thì hết chậm |
| T-MOVE-03 | P1 | Bơi ra biển sâu ở Azure Coast | Bong bóng giảm dần, "DROWNING!", mất máu. Quay vào bờ thì bong bóng hồi |
| T-GATH-01 | P0 | Đập khúc gỗ, chặt cây, đào đá khi chưa có và khi có Pickaxe | Wood tăng. Chưa có Pickaxe thì không lấy được Stone |
| T-GATH-02 | P2 | Chặt hết một cây rồi chờ | Cây mọc lại sau khoảng 45 giây |
| T-CRAFT-01 | P0 | Chế tạo Axe, Pickaxe, Sword, Bow, Arrow | Trừ đúng nguyên liệu. Bow khoá dưới Lv 5. Không chế tạo được công cụ thứ hai cùng loại |

### 12.3. Chiến đấu, pet, chết

| Mã | Ưu tiên | Các bước | Kết quả đúng |
|---|---|---|---|
| T-PET-01 | P0 | RMB lên thú hoang, RMB xuống đất, Space | Pet đánh, pet đi tới rồi đứng lại, pet quay về |
| T-PET-02 | P1 | Skill Casting = Indicator: giữ Q, rồi huỷ bằng RMB. Đổi sang Instant và thử lại | Huỷ thì không mất hồi chiêu. Instant tung ngay |
| T-PET-03 | P1 | Để pet hết máu | Pet bất tỉnh, đếm khoảng 75 giây, tỉnh lại đầy máu |
| T-PET-04 | P1 | Pet mất máu, có Meat, bấm G | +70 HP, trừ 1 Meat. Pet đầy máu thì không trừ |
| T-PET-05 | P1 | Apple Crossbow bắn Apple vào pet | Trừ 1 Apple, pet +15 HP và +40 EXP |
| T-PET-06 | P1 | Đổi pet bằng P rồi đổi lại ngay | Lần hai bị từ chối trong 15 giây. Cấp, chiêu, hồi chiêu của từng pet giữ nguyên |
| T-PET-07 | P0 | Nuôi một Base Pet lên Lv 40, mở khoá một Mythical khác loài gốc (ví dụ Red Fox Lv 40, chọn Cerberus), Save, Continue | Phải bấm hai lần mới mở. Pet mới Lv 40 đủ chiêu, Red Fox vẫn còn, hết lượt chọn, mở lại game vẫn đúng |
| T-TAME-01 | P0 | Thuần thú đúng các bước ở mục 4.6 | Mỗi lần trừ 1 thức ăn. Kết thúc bằng "ELEMENTAL BOND!" hoặc "BOND FAILED" |
| T-TAME-02 | P1 | Sai thức ăn, đứng xa, đánh thú rồi mới cho ăn, loài đã sở hữu | Đúng thông báo từ chối, **không trừ thức ăn** |
| T-CMB-01 | P0 | Đánh Rabbit, Wild Boar, Wolf | Rabbit chỉ chạy. Wild Boar đánh lại khi bị đánh. Wolf tự tấn công theo bầy |
| T-CMB-02 | P1 | Đặt chuột ở tám hướng rồi đánh | Đòn đi đúng hướng con trỏ |
| T-CMB-03 | P1 | Mua từng vũ khí Shop, thử đòn thường và đòn tụ lực | Đúng loại đòn ở mục 5.4. Thả sớm thì không ra đòn tụ lực |
| T-DEAD-01 | P0 | Để người chơi chết khi có đồ, Gold, cấp trên 1, và có đồ trong rương | Đúng phần mất và giữ ở mục 3.6. RESPAWN về trại, đầy máu |
| T-DEAD-02 | P0 | Ở Death Screen, tắt game rồi Continue | Về lại Death Screen, không phục hồi được đồ đã mất, không bị phạt lần hai |

### 12.4. Inventory, Shop, trang bị, xây dựng

| Mã | Ưu tiên | Các bước | Kết quả đúng |
|---|---|---|---|
| T-INV-01 | P0 | Kéo, chia đôi, Shift + click, Sort, vứt ra ngoài rồi nhặt lại | Tổng số lượng không đổi, không nhân đôi, không mất |
| T-INV-02 | P1 | Làm đầy 81 ô rồi thu thập tiếp | Đồ rơi thành túi, có thông báo, nhặt được sau khi dọn chỗ |
| T-SHOP-01 | P0 | Mua khi thiếu Gold, đủ Gold, ba lô đầy | Chỉ trừ Gold khi mua thành công |
| T-SHOP-02 | P1 | Mua rồi bán lại từng loại | Giá bán luôn thấp hơn giá mua (đối chiếu phụ lục E) |
| T-SHOP-03 | P1 | Mở Shop khi thú hung dữ ở gần | Thế giới vẫn chạy, có thể bị đánh |
| T-GEAR-01 | P0 | Mặc đủ một bộ giáp, tháo từng món | Armor và Max HP tăng, giảm đúng. HP hiện tại không vượt Max HP. Hình nhân vật đổi theo |
| T-GEAR-02 | P1 | Mặc rồi tháo giáp nhiều lần khi đang mất máu | Không được hồi máu miễn phí |
| T-BLD-01 | P0 | Đặt đủ bốn loại công trình, gỡ một cái | Trừ đúng nguyên liệu, hoàn 50 % khi gỡ |
| T-BLD-02 | P1 | Đặt trên nước, chồng lên nhau, quá xa | Đúng lý do từ chối ở mục 5.6 |
| T-BLD-03 | P0 | Cất đồ vào rương, lưu, thoát, Continue | Đồ trong rương còn nguyên từng ô |
| T-BLD-04 | P1 | Đứng yên 1 phút khi có Windmill | +6 Gold mỗi cái |

### 12.5. Quest, biome, sự kiện, bản đồ

| Mã | Ưu tiên | Các bước | Kết quả đúng |
|---|---|---|---|
| T-QST-01 | P0 | Làm trọn quest "Collect Forest Herbs" (15 Berries) | Berries bị trừ khi trả. Nhận đúng 200 Gold, EXP và 2 Healing Salve |
| T-QST-02 | P1 | Nhận quest, gom đủ đồ, rồi dùng bớt trước khi trả | Tiến độ giảm theo số đồ còn lại |
| T-QST-03 | P0 | Nhận một quest và nhìn đồng hồ Biome Shift | Đồng hồ đứng yên, ghi "Biome Shift held (quest)". Bỏ quest thì chạy tiếp từ đúng chỗ dừng |
| T-QST-04 | P1 | Lưu, thoát, Continue khi đang có quest | Quest và tiến độ còn nguyên |
| T-BIO-01 | P0 | Không nhận quest, chờ hết 12 phút | Cảnh báo ở 1:00, đất chuyển, biome mới đúng bảng ở mục 7.2, game không treo |
| T-BIO-02 | P0 | Đứng cạnh công trình và rương khi Biome Shift | Công trình, đồ trong rương, vị trí người chơi không đổi, không bị kẹt |
| T-BIO-03 | P1 | Đi tới cả sáu biome | "Discovered: ..." mỗi nơi một lần. Bản đồ hiện tên |
| T-ENV-01 | P1 | Chơi liên tục 15 phút | Hoàng hôn, đêm, bình minh lần lượt xuất hiện, chuyển mượt |
| T-ENV-02 | P2 | Tắt từng công tắc ở "Lighting & Weather" | Hiệu ứng tương ứng biến mất ngay |
| T-EVT-01 | P1 | Lv 5 trở lên, chơi hơn 6 phút ở nơi thoáng | Có báo trước 30 giây, sự kiện diễn ra, trả đúng thưởng |
| T-MAP-01 | P1 | World Map: zoom, đặt và xoá waypoint | Waypoint đúng chỗ bấm ở mọi mức zoom. Mũi tên trên HUD chỉ đúng hướng |

### 12.6. Boss và Celestial

| Mã | Ưu tiên | Các bước | Kết quả đúng |
|---|---|---|---|
| T-BOSS-01 | P0 | Đánh Brambleback tới khi chết | Có thanh máu, cảnh báo đỏ trước đòn, nổi giận dưới 40 %. Rơi Heartseed |
| T-BOSS-02 | P0 | Dâng Heartseed ở bàn thờ Verdant | Trừ 1 Heartseed, Ancient Treant trồi lên, ba giai đoạn, mắt nhựa phá được |
| T-BOSS-03 | P1 | Gọi Main Boss rồi chạy khỏi bãi quá 8 giây | "The ... sleeps again.", vật phẩm không được trả lại |
| T-BOSS-04 | P1 | Bấm G ở bàn thờ khi không có vật phẩm. Bàn thờ đòi Lv 40 khi chưa đủ | Báo cần vật phẩm gì, báo cần Lv 40. Không mất gì |
| T-BOSS-06 | P0 | Ghi cấp và EXP của người chơi và pet, hạ một Sub-Boss rồi một Main Boss | Cả hai được +70 % (Sub-Boss) và +140 % (Main Boss) số EXP cần cho cấp lúc đó, pet không tham gia cũng được |
| T-BOSS-05 | P1 | Đang đánh boss: nhìn đồng hồ Biome Shift và nghe nhạc | Đồng hồ dừng, nhạc đổi sang nhạc boss, xong trận thì về nhạc thường |
| T-CEL-01 | P0 | Lại gần nhiều tinh thể Celestial | Khoảng 7 trên 10 cái thức. Mỗi cái chỉ phản ứng một lần mỗi chu kỳ |
| T-CEL-02 | P1 | Hạ một Celestial | EXP, Gold, Celestial Shard đúng khoảng ở mục 8.4. Chỉ thưởng một lần |
| T-CEL-03 | P1 | Lưu và Continue cạnh một tinh thể đã tắt | Tinh thể vẫn tắt, không quay số lại |

### 12.7. Save và Settings

| Mã | Ưu tiên | Các bước | Kết quả đúng |
|---|---|---|---|
| T-SAVE-01 | P0 | Save Game, thoát, Continue | Vị trí, cấp, EXP, Gold, đồ, pet, công trình giống hệt |
| T-SAVE-02 | P0 | Chơi hơn 60 giây rồi tắt tiến trình bằng Task Manager, mở lại | Mất nhiều nhất khoảng 60 giây chơi |
| T-SAVE-03 | P0 | Đóng cửa sổ bằng nút X khi đang chơi, mở lại | Không mất gì |
| T-SAVE-04 | P0 | Tắt game. Sửa hỏng `slot1.json`, giữ `slot1.json.bak` | Continue nạp bản sao lưu và báo rõ. File hỏng còn lại tên `slot1.corrupt.json` |
| T-SAVE-05 | P1 | Làm hỏng cả hai file | Báo lỗi, không văng game. New Game vẫn chơi được |
| T-SAVE-06 | P1 | New Game khi đã có save, chọn Cancel | Save cũ còn nguyên |
| T-SAVE-07 | P1 | Đổi mọi mục Settings và vài phím, thoát, mở lại | Mọi thay đổi được giữ |
| T-SAVE-08 | P1 | Lưu và thoát khi đang đánh Main Boss, rồi Continue | Trận đấu không tiếp tục. Vật phẩm triệu hồi được trả lại vào Inventory |
| T-SAVE-09 | P1 | Lưu khi pet đang bất tỉnh hoặc chiêu đang hồi | Thời gian còn lại được giữ, không được đặt lại |
| T-SET-01 | P1 | Interface Scale 80 % và 130 %, mở mọi màn hình | Chữ không bị cắt, nút bấm đúng chỗ |
| T-SET-02 | P1 | Kéo ba thanh âm lượng về 0 rồi tăng lại | Nhạc và hiệu ứng tắt, bật đúng nhóm |

### 12.8. Ổn định

| Mã | Ưu tiên | Các bước | Kết quả đúng |
|---|---|---|---|
| T-STA-01 | P0 | Chơi liên tục ít nhất 60 phút, qua ít nhất hai Biome Shift | Không văng, FPS không giảm dần, RAM không tăng mãi |
| T-STA-02 | P1 | Mở và đóng nhanh mọi bảng (Tab, C, P, J, L, M, B, Shop, Esc) nhiều lần | Không kẹt màn hình, không kẹt phím, thế giới chạy lại bình thường |
| T-STA-03 | P1 | Bấm nhiều phím cùng lúc khi đang đánh, cưỡi pet, hoặc đang chết | Không văng, không đi xuyên vật cản |
| T-STA-04 | P1 | Trận đông: nhiều Celestial cùng thức, VFX Quality Ultra | FPS vẫn chơi được |

### 12.9. Những điều trông như lỗi nhưng là thiết kế

- Pet đứng yên cạnh kẻ địch: pet chỉ đánh khi có lệnh hoặc khi tung chiêu.
- Người chơi không tự hồi máu.
- Chết mất hết đồ và cấp.
- Thú hiền không chạy khi thấy người, chỉ chạy khi bị đánh.
- Đồng hồ Biome Shift đứng yên khi có quest hoặc đang đánh boss.
- Tinh thể Celestial sáng lên rồi tắt (30 %).
- Vào lại game thì trời luôn là ban ngày.
- Bàn thờ và boss không hiện trên bản đồ khi chưa khám phá biome.
- Quest Gathering lấy mất vật phẩm khi trả.
- Chưa học chiêu nào ở Lv 1: phải tự cộng SP.
- Dạng "Awakened" ở pet Lv 20 chỉ là tên giai đoạn, hình pet không đổi.

### 12.10. Điểm hiển thị đã biết trong bản này

- Dòng gợi ý phím đầu lượt chơi không ghi J, L, G, P và R.
- NPC Desert Merchant có chức danh "Shop & Quest" nhưng chỉ giao quest, không bán hàng.
- Ô ba lô trống của Accessory, Armor và Collar ghi "More gear will come later".
- Dòng nhắc cho pet ăn Meat có thể đè lên thông báo ở giữa phía trên màn hình.

---

<a id="s13"></a>
## 13. Tính năng cần nhiều thời gian chơi

Bản phát hành không có cờ hay phím để đi tắt. Các mục dưới đây phải chơi thật mới tới. Cột "Điều kiện" lấy từ source. Tài liệu không ghi số giờ, vì chưa có dữ liệu chơi thật để ước lượng.

| Tính năng | Điều kiện | Ghi chú cho người kiểm thử |
|---|---|---|
| Bow, sự kiện thế giới | Người chơi Lv 5 (tổng 1 703 EXP) | Tới sớm bằng cách săn thú và đập gỗ |
| Biome Shift | 12 phút thế giới chạy, không có quest đang nhận | Dừng khi mở Pause, Crafting và các màn hình ở mục 2.5 |
| Ban đêm | Khoảng 8 phút kể từ lúc vào game | Vào lại game thì đếm lại từ đầu |
| Khám phá đủ sáu biome | Đi bộ quãng đường dài | Bản đồ 61200 × 61200 u |
| Chiêu R của pet | Pet Lv 10 (tổng 11 106 EXP) và còn SP | |
| Shop pet | Một pet đạt Lv 25 (tổng 118 809 EXP) | Mỗi hệ mở riêng |
| Pet Mythical | Một Base Pet bất kỳ của hệ đó Lv 40 (tổng 392 197 EXP) | Tự chọn 1 trong 3 loài của hệ, mục 4.9 |
| Cưỡi pet | Pet Mythical + Saddle 1500 Gold | |
| ElemenStaff | 200 điểm tích bằng Arcane Staff + 2000 Gold + 20 Elemental Shard | Chỉ tính khi Arcane Staff kết liễu |
| Giáp Celestial | Người chơi Lv 40, 15 000 Gold, 32 Celestial Shard, 5 Elemental Core, 1 Crystal Essence | Chết là mất |
| Starfall Glaive | Người chơi Lv 40, 5500 Gold, nguyên liệu Celestial | Chết là mất |
| Ba boss Dunes, Coast, Inferno | Người chơi Lv 40 và vật phẩm từ Sub-Boss | Coast cần đồ đi nước |
| Ancient Celestial | 35 % khả năng có ở mỗi vùng mỗi chu kỳ | Không hiện trên bản đồ |
| Quest cuối của Dragon Hunter | Người chơi Lv 40, xong ba quest trước | |
| Công cụ Diamond | Người chơi Lv 50 (tổng 689 513 EXP) | Phải lên Lv 50 mà không chết |
| Đủ 120 mục Bestiary | Gặp hoặc sở hữu mọi con | |

**Cách tiết kiệm thời gian khi kiểm thử**

1. Dùng một thư mục `--save-dir` cho mỗi mốc. **Tắt game** rồi chép nguyên thư mục save để làm điểm quay lại, ví dụ trước khi đánh boss. Save có mã kiểm tra nên không sửa tay được, nhưng chép nguyên file thì dùng bình thường.
2. Cất đồ quý vào Storage Chest trước mỗi trận khó.
3. Dựng sớm 4 Windmill.
4. Để dành điểm lưu có pet gần Lv 25 và gần Lv 40 để thử lại phần mở khoá.
5. Muốn thử Biome Shift nhiều lần thì không nhận quest, và tránh các màn hình làm dừng thế giới.

---

<a id="s14"></a>
## 14. Tính năng không có trong bản này

Những thứ dưới đây đã được tìm trong source và **không thấy phần triển khai**. Đừng báo thiếu chúng là lỗi.

| Nhóm | [KHÔNG CÓ] |
|---|---|
| Điều khiển | Tay cầm (gamepad), màn hình cảm ứng |
| Mạng | Chơi nhiều người, bảng xếp hạng, đồng bộ save lên mạng |
| Ngôn ngữ | Tiếng Việt hoặc ngôn ngữ khác trong game (chỉ có tiếng Anh) |
| Nội dung | Cốt truyện, đoạn phim, màn hình chiến thắng, thành tựu, chọn độ khó, màn hướng dẫn riêng |
| Sinh tồn | Thanh đói, thanh khát, câu cá, trồng trọt |
| Vật phẩm | Độ bền công cụ và vũ khí. Trang bị cho ô Accessory của người chơi, ô Armor và Collar của pet |
| Boss Core, Sub Boss Core | Có rơi ra, nhưng **chưa dùng được vào việc gì**. HUD chỉ đếm Boss Core |
| Pet | Lai tạo, thả pet, đặt lại Skill Point, dạng Mythical cho 12 loài ở mục 4.9, hai pet ra trận cùng lúc |
| Công trình | Sửa chữa, nâng cấp, nhà ở, cửa, bàn chế tạo |
| Save | Nhiều ô save. Lưu giờ trong ngày và thời tiết |
| Thiết kế thời tiết, ngày đêm | Ảnh hưởng tới sát thương, tốc độ hoặc hành vi thú |

---

<a id="phuluc"></a>

## Phụ lục A. Pet và chiêu

Chỉ số tăng đều từ Lv 1 tới Lv 40, sau đó tăng thêm 25 % HP, ATK, DEF tới Lv 50. Hồi chiêu ghi theo thứ tự các bậc. Mô tả chiêu giữ nguyên tiếng Anh như trong game.

### A.1. Bảng chỉ số

Base Pet giữ nguyên dạng ở Lv 40 trở lên. Pet Mythical là pet riêng (mục 4.9), chỉ số ở bảng bên dưới.

| Base Pet | Hệ | Vai trò | HP Lv 1 | ATK Lv 1 | DEF Lv 1 | HP / ATK / DEF ở Lv 40 |
|---|---|---|---|---|---|---|
| Red Fox (starter) | Fire | Damage / Burn | 110 | 18 | 8 | 950 / 145 / 45 |
| Snowy Owl (starter) | Ice | Crowd Control | 100 | 13 | 7 | 900 / 110 / 45 |
| Otter (starter) | Water | Healing / Support | 120 | 8 | 10 | 1200 / 65 / 75 |
| Pangolin (starter) | Earth | Tank / Farming | 200 | 12 | 25 | 1800 / 115 / 145 |
| Cheetah (starter) | Lightning | Mobility / Burst | 100 | 17 | 6 | 850 / 155 / 35 |
| Cobra (starter) | Poison | Damage over Time / Debuff | 100 | 16 | 7 | 950 / 150 / 45 |
| African Wild Dog | Fire | Assassin / Pack Hunter | 131 | 21 | 7 | 1100 / 172 / 46 |
| Bengal Tiger | Fire | Heavy Melee / Bruiser | 212 | 26 | 17 | 1875 / 213 / 108 |
| Lion | Fire | Heavy Melee / Bruiser | 238 | 25 | 19 | 2062 / 201 / 120 |
| Fire Salamander | Fire | Control / DoT (Ranged) | 131 | 17 | 10 | 1150 / 161 / 58 |
| Arctic Fox | Ice | Assassin / Control | 125 | 20 | 8 | 1075 / 167 / 48 |
| Polar Bear | Ice | Heavy Melee / Tank | 275 | 24 | 24 | 2375 / 190 / 144 |
| Snow Leopard | Ice | Assassin | 125 | 22 | 7 | 1050 / 190 / 43 |
| Reindeer | Ice | Support / Tank | 212 | 15 | 22 | 1875 / 126 / 132 |
| Sea Turtle | Water | Tank / Support | 262 | 13 | 29 | 2312 / 115 / 168 |
| Crocodile | Water | Heavy Melee / Bruiser | 238 | 25 | 19 | 2062 / 207 / 120 |
| Octopus | Water | Control (Ranged) | 138 | 16 | 11 | 1200 / 150 / 66 |
| Blue Crab | Water | Tank / Bruiser | 225 | 18 | 26 | 2000 / 161 / 156 |
| Wild Boar | Earth | Bruiser | 219 | 23 | 18 | 1938 / 190 / 114 |
| Rhinoceros | Earth | Heavy Melee / Tank | 288 | 25 | 26 | 2500 / 207 / 162 |
| Elephant | Earth | Heavy Melee / Tank | 312 | 24 | 25 | 2750 / 201 / 156 |
| Armadillo | Earth | Tank / Control | 231 | 16 | 29 | 2062 / 138 / 174 |
| Jaguar | Lightning | Assassin / Bruiser | 188 | 24 | 14 | 1625 / 201 / 90 |
| Golden Eagle | Lightning | DPS (Ranged Diver) | 131 | 21 | 8 | 1125 / 184 / 48 |
| Electric Eel | Lightning | Control / Burst (Ranged) | 138 | 18 | 10 | 1175 / 172 / 58 |
| Peregrine Falcon | Lightning | Assassin | 112 | 22 | 6 | 975 / 190 / 38 |
| Scorpion | Poison | Bruiser | 206 | 22 | 22 | 1812 / 184 / 132 |
| Tarantula | Poison | Control (Ranged) | 138 | 16 | 12 | 1188 / 150 / 72 |
| Poison Dart Frog | Poison | DPS / DoT (Ranged) | 119 | 18 | 7 | 1025 / 172 / 43 |
| Komodo Dragon | Poison | Heavy Melee / Bruiser | 250 | 25 | 20 | 2188 / 207 / 126 |

| Mythical | Hệ | Vai trò | HP Lv 40 | ATK Lv 40 | DEF Lv 40 |
|---|---|---|---|---|---|
| Phoenix | Magma | Mythical Mage / Sustain | 1500 | 235 | 70 |
| Magma Chimera | Magma | Mythical Tank / Bruiser | 2900 | 240 | 175 |
| Cerberus | Magma | Mythical Bruiser / Melee DPS | 2300 | 255 | 110 |
| Yeti | Glacial | Mythical Tank / Crowd Control | 3100 | 230 | 185 |
| Glacial Qilin | Glacial | Mythical Mage / Precision DPS | 1650 | 260 | 80 |
| Frost Wyrm | Glacial | Mythical Artillery / AOE DPS | 1900 | 250 | 95 |
| Leviathan | Tidal | Mythical AOE Controller / Heavy DPS | 2600 | 260 | 140 |
| Kraken | Tidal | Mythical Controller / Multi-target DPS | 2200 | 250 | 120 |
| Hippocampus | Tidal | Mythical Mobility / Burst DPS | 1750 | 275 | 85 |
| Thunderbird | Thunder | Mythical Aerial Artillery / AOE DPS | 1850 | 265 | 90 |
| Raiju | Thunder | Mythical Assassin / Burst DPS | 1700 | 285 | 85 |
| Storm Pegasus | Thunder | Mythical Mobility / Support DPS | 2000 | 255 | 110 |
| Behemoth | Quake | Mythical Heavy Bruiser / Frontline Tank | 3000 | 255 | 170 |
| World Turtle | Quake | Mythical Ultimate Tank / Defensive Support | 3400 | 215 | 210 |
| Gargoyle | Quake | Mythical Aerial Bruiser / Ambush DPS | 2150 | 275 | 120 |
| Hydra | Venom | Mythical Multi-target DPS / Sustained Damage | 2300 | 255 | 120 |
| Basilisk | Venom | Mythical Assassin / Debuff / Control | 1850 | 275 | 95 |
| Manticore | Venom | Mythical Aggressive Assassin / Burst DPS | 1950 | 290 | 100 |

### A.2. Chiêu của 30 Base Pet

#### Red Fox (Fire)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Flame Shot | Shoots a small fireball at the target. |  |
| Nội tại | Burning Touch | Basic attacks set the target on fire. |  |
| Q | Fireball | Hurls a fireball toward the cursor. It bursts on impact and burns nearby enemies. | 6 / 5.5 / 5 / 4.5 / 4 s |
| E | Flame Wave | Breathes a wave of fire in a cone, burning every enemy caught in it. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Blazing Dash | Dashes toward the cursor, scorching enemies in the way and leaving a trail of fire. | 16 / 15 / 14 / 13 / 12 s |
| R | Inferno | Charges a massive fire orb, then launches it straight ahead. It explodes on the first enemy or obstacle, igniting enemies, the ground and nearby obstacles for 7 seconds. | 60 / 52 / 45 s |

#### Snowy Owl (Ice)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Frost Feather | Throws an icy feather at the target. |  |
| Nội tại | Chilling Touch | Basic attacks chill the target, slowing it by 25%. |  |
| Q | Ice Shard | Launches a piercing ice crystal that slows every enemy it passes through. | 5 / 4.75 / 4.5 / 4.25 / 4 s |
| E | Frost Wind | Blows freezing wind in a cone, pushing enemies back and slowing them heavily. | 11 / 10.5 / 10 / 9.5 / 9 s |
| F | Frozen Field | Covers an area in ice that slows and chips at enemies, freezing anyone still inside when it ends. | 16 / 15 / 14 / 13 / 12 s |
| R | Glacial Bloom | Gathers frost for 0.35 seconds, then erupts in a wide crown of ice pillars around the Snowy Owl, damaging and freezing nearby enemies. After the crystals melt, cold mist slows enemies by 40% for 3 seconds. | 21 / 18 / 15 s |

#### Otter (Water)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Water Bubble | Blows a bubble of water at the target. |  |
| Nội tại | Healing Spring | While the Otter is nearby, you slowly regain HP. |  |
| Q | Aqua Shot | Fires a ball of water that knocks the first enemy hit back. | 5 / 4.75 / 4.5 / 4.25 / 4 s |
| E | Healing Wave | Sends out a soothing wave that heals you and the Otter instantly. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Bubble Shield | Heals you and the Otter and wraps both in protective bubbles. | 16 / 15 / 14 / 13 / 12 s |
| R | Tidal Surge | After a brief charge, sends a piercing tidal wave forward and heals you and the Otter. | 55 / 50 / 45 s |

#### Pangolin (Earth)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Stone Toss | Tosses a stone at the target. |  |
| Nội tại | Stone Scales | While the Pangolin is nearby, your Defense is increased. |  |
| Q | Boulder Shot | Rolls a heavy boulder that deals big damage and knocks the target far back. | 6 / 5.5 / 5 / 4.5 / 4 s |
| E | Earth Armor | Shields the Pangolin and nearby player and grants both extra Defense. | 12 / 11.5 / 11 / 10.5 / 10 s |
| F | Seismic Pulse | Slams the ground, damaging and briefly stunning nearby enemies. | 15 / 14.5 / 14 / 13.5 / 13 s |
| R | Earthen Rupture | Slams the ground ahead, cracking the earth and raising jagged rocks that stun enemies in the cone. | 55 / 50 / 45 s |

#### Cheetah (Lightning)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Electric Claw | Slashes the target with crackling claws. |  |
| Nội tại | Lightning Speed | While the Cheetah is nearby, your Movement Speed is increased by 10%. |  |
| Q | Thunder Dash | Dashes to the cursor in a flash, striking every enemy along the way. | 6 / 5.5 / 5 / 4.5 / 4 s |
| E | Chain Lightning | Zaps the enemy nearest the cursor. The bolt jumps to more enemies, getting weaker with each jump. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Overcharge | Supercharges the Cheetah: much faster attacks and movement for a short time. | 16 / 15 / 14 / 13 / 12 s |
| R | Thunderstorm | Calls a five-second storm that repeatedly strikes and stuns all enemies in its area. | 55 / 50 / 45 s |

#### Cobra (Poison)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Venom Shot | Spits a magical glob of venom at the target. |  |
| Nội tại | Toxic Touch | Basic attacks poison the target. Poison stacks up to 3 times. |  |
| Q | Poison Orb | Lobs an orb of venom that bursts into a toxic splash, poisoning everything nearby. | 6 / 5.5 / 5 / 4.5 / 4 s |
| E | Toxic Pool | Creates a bubbling pool that damages and slows enemies standing in it. | 11 / 10.5 / 10 / 9.5 / 9 s |
| F | Venom Curse | Curses the enemy nearest the cursor: its healing and Defense are reduced and it takes a burst of venom damage. | 15 / 14.5 / 14 / 13.5 / 13 s |
| R | Petrifying Venom | Rears up for a moment, then sprays a fan of petrifying venom ahead. Every enemy caught is poisoned and turned to stone for a short time. | 60 / 54 / 48 s |

#### African Wild Dog (Fire)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Searing Bite | Quick, hot bites. |  |
| Nội tại | Relay Hunt | Bites leave a light burn. Burning prey takes 25% more damage from the pack. |  |
| Q | Pack Lunge | Lunges through enemies, biting and burning everything on the way. | 5 / 4.75 / 4.5 / 4.25 / 4 s |
| E | Hamstring | Snaps at a leg: slows the target and cracks its defense. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Rally Howl | A rallying howl: faster bites and faster legs. | 16 / 15 / 14 / 13 / 12 s |
| R | Pack Blitz | Charges, then blitzes from enemy to enemy, biting each in turn and landing beside the last one. | 55 / 50 / 45 s |

#### Bengal Tiger (Fire)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Tiger Rake | Heavy claw rakes that also clip enemies beside the target. |  |
| Nội tại | Striped Fury | Every third rake bursts into flame: +60% ATK damage and a burn. |  |
| Q | Blazing Pounce | Leaps onto a spot and lands with a burning slam that stuns briefly. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Rending Swipe | A wide flaming swipe in front of the tiger. | 9 / 8.5 / 8 / 7.5 / 7 s |
| F | Tiger Roar | A roar that shakes nearby enemies and strips their armor. | 16 / 15 / 14 / 13 / 12 s |
| R | Infernal Maul | Rears up and brings both burning paws down across a huge arc. | 55 / 50 / 45 s |

#### Lion (Fire)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Lion Maul | A crushing paw that also hits enemies beside the target. |  |
| Nội tại | Solar Mane | Mauls burn, and burnt wounds heal 25% less. |  |
| Q | Royal Charge | Charges forward, bowling enemies aside. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Sun Roar | A blazing roar that stuns enemies in front of the lion. | 11 / 10.5 / 10 / 9.5 / 9 s |
| F | Lion's Guard | Stands guard: a shield and armor for the lion, and a shield for you. | 16 / 15 / 14 / 13 / 12 s |
| R | Pride Sunfall | A sun-bright roar: burns everything around the lion, leaves the ground ablaze and shields the lion. | 60 / 54 / 48 s |

#### Fire Salamander (Fire)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Ember Spit | Spits a hot ember. |  |
| Nội tại | Cinder Skin | Embers burn and the burn stacks up to 3 times. |  |
| Q | Magma Glob | Lobs a glob of magma that bursts and leaves a burning pool. | 6 / 5.5 / 5 / 4.5 / 4 s |
| E | Ember Spray | Sprays five embers in a fan; burns stack. | 9 / 8.5 / 8 / 7.5 / 7 s |
| F | Molten Regrowth | Sheds its skin in a flash of heat: shield and healing. | 15 / 14.25 / 13.5 / 12.75 / 12 s |
| R | Firestorm | Calls a firestorm on an area: pillars of flame erupt, then the ground keeps burning and slows. | 55 / 50 / 45 s |

#### Arctic Fox (Ice)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Frost Nip | Fast chilling nips. |  |
| Nội tại | Snowblind | Nips chill. Chilled or frozen prey takes 25% more damage. |  |
| Q | Snow Dive | Dives into the snow and bursts out under a spot, freezing what it lands on. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Blizzard Tail | Sweeps its brush tail and throws a blizzard forward. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Whiteout | Vanishes in a flurry: faster, quicker bites and a frost shield. | 16 / 15 / 14 / 13 / 12 s |
| R | Frostfall Pounce | A huge leap that crashes down in a freezing blast. | 28 / 24 / 20 s |

#### Polar Bear (Ice)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Glacier Swipe | A heavy paw swipe that also hits enemies beside the target. |  |
| Nội tại | Permafrost | Every fourth swipe freezes the target for 0.7 s and hits harder. |  |
| Q | Ice Charge | Charges on frozen ground, slowing and shoving everything it hits. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Maul Slam | Slams both paws down: damage and a stun all around. | 11 / 10.5 / 10 / 9.5 / 9 s |
| F | Frost Bite | A deep freezing bite that heals the bear for part of the damage. | 14 / 13.25 / 12.5 / 11.75 / 11 s |
| R | Glacier Crush | Rears up and crushes the ice: freezes everything around and armors the bear. | 60 / 54 / 48 s |

#### Snow Leopard (Ice)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Snow Claw | Fast, frosty claws. |  |
| Nội tại | Cold Ambush | 35% more damage to enemies under 40% HP. |  |
| Q | Crag Leap | Leaps from rock to rock and lands on the prey, slowing it. | 6 / 5.5 / 5 / 4.5 / 4 s |
| E | Frost Rake | Rakes a narrow arc with frozen claws. | 9 / 8.5 / 8 / 7.5 / 7 s |
| F | Snow Veil | Wraps itself in drifting snow: much faster claws and paws. | 16 / 15 / 14 / 13 / 12 s |
| R | Avalanche Strike | Strikes like an avalanche: slashes from enemy to enemy, freezing each one. | 55 / 50 / 45 s |

#### Reindeer (Ice)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Antler Jab | Jabs with its antlers. |  |
| Nội tại | Frost Coat | Every 9 s the Reindeer's frost coat shields you (and a little itself). |  |
| Q | Antler Charge | Lowers its antlers and charges, throwing enemies aside. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Aurora Glow | A ripple of aurora light heals you and the Reindeer. | 11 / 10.5 / 10 / 9.5 / 9 s |
| F | Winter Coat | Shields you and the Reindeer in packed snow. | 15 / 14.25 / 13.5 / 12.75 / 12 s |
| R | Northern Stampede | Leads a ghostly stampede in a wide lane: tramples, slows and shields you. | 28 / 24 / 20 s |

#### Sea Turtle (Water)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Shell Bash | Bashes with its shell. |  |
| Nội tại | Ancient Shell | Nearby, you gain Defense (more with every level). |  |
| Q | Tide Slam | Slams the water around it: damage, knockback and a slow. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Shell Fortress | Pulls into its shell: big shield and armor, and a shield for you. | 13 / 12.25 / 11.5 / 10.75 / 10 s |
| F | Healing Current | A warm current heals you and the turtle. | 14 / 13.25 / 12.5 / 11.75 / 11 s |
| R | Ancient Tide | Calls the old tide: a wave pushes enemies away while both of you are shielded. | 60 / 54 / 48 s |

#### Crocodile (Water)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Croc Chomp | A crushing chomp. |  |
| Nội tại | Cold Blood | Chomps heal the crocodile for 12% of the damage. |  |
| Q | Ambush Lunge | Lunges from the water and stuns what it bites. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Tail Whip | Swings its heavy tail through a wide arc. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Death Roll | Clamps on and rolls: heavy damage, a long stun and healing. | 15 / 14.25 / 13.5 / 12.75 / 12 s |
| R | River Ambush | Vanishes into a pool and erupts under a spot: drags enemies in, stuns and feeds on them. | 52 / 44.5 / 37 s |

#### Octopus (Water)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Ink Jet | Squirts a jet of inky water. |  |
| Nội tại | Sticky Ink | Ink slows and softens armor for a moment. |  |
| Q | Tentacle Grab | Shoots out an arm, drags the target closer and dazes it. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Ink Cloud | Fills an area with ink that slows and stings. | 11 / 10.5 / 10 / 9.5 / 9 s |
| F | Jet Escape | Jets away in a burst of ink: slows what it passes and leaves an ink trail. | 15 / 14.25 / 13.5 / 12.75 / 12 s |
| R | Kraken Embrace | Spreads all eight arms: pulls every enemy around in and binds them. | 50 / 43 / 36 s |

#### Blue Crab (Water)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Pincer Snip | Snips with its claws. |  |
| Nội tại | Iron Grip | Every fourth snip clamps on: stuns for 0.6 s and hits harder. |  |
| Q | Bubble Barrage | Blows three heavy bubbles that push enemies back. | 6 / 5.5 / 5 / 4.5 / 4 s |
| E | Shell Guard | Raises its shell: a shield and extra armor. | 12 / 11.25 / 10.5 / 9.75 / 9 s |
| F | Sidestep Crush | Scuttles sideways into enemies and crushes them with both claws. | 14 / 13.25 / 12.5 / 11.75 / 11 s |
| R | Tidal Pincers | Slams both giant claws down in a wide arc: stuns and knocks back. | 50 / 43 / 36 s |

#### Wild Boar (Earth)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Tusk Gore | Gores with its tusks. |  |
| Nội tại | Bristle Fury | 30% more damage to stunned or petrified enemies. |  |
| Q | Tusk Charge | Charges with lowered tusks, stunning what it hits. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Mud Wallow | Rolls in mud: a shield, armor and a little healing. | 13 / 12.25 / 11.5 / 10.75 / 10 s |
| F | Trample | Stamps the ground: damage, a slow and a shove all around. | 14 / 13.25 / 12.5 / 11.75 / 11 s |
| R | Stampede Quake | A thundering stampede shakes an area: stuns, then rumbling ground. | 56 / 48 / 40 s |

#### Rhinoceros (Earth)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Horn Thrust | A heavy horn thrust that also hits enemies beside the target. |  |
| Nội tại | Bedrock Hide | The rhino takes 15% less damage. |  |
| Q | Horn Charge | A thundering charge: knocks enemies flying and stuns them. | 8 / 7.5 / 7 / 6.5 / 6 s |
| E | Horn Toss | Hooks its horn under enemies in front and tosses them. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Plated Guard | Braces its plates: a big shield and armor, and a shield for you. | 16 / 15.25 / 14.5 / 13.75 / 13 s |
| R | Earthshaker | An unstoppable charge down a wide lane that ends in a quake. | 55 / 50 / 45 s |

#### Elephant (Earth)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Trunk Slam | A heavy trunk slam that also hits enemies around the target. |  |
| Nội tại | Trunk Sweep | Every fourth slam sweeps the trunk: +60% ATK, knockback and a short stun. |  |
| Q | Tusk Rampage | Charges tusks-first, throwing enemies aside. | 8 / 7.5 / 7 / 6.5 / 6 s |
| E | Earth Stomp | Rears and stomps: the ground cracks and enemies around are stunned. | 12 / 11.5 / 11 / 10.5 / 10 s |
| F | Trumpet Blast | A deafening trumpet that blasts enemies away and slows them. | 15 / 14.25 / 13.5 / 12.75 / 12 s |
| R | Titan Quake | Rears high and brings the earth down: a huge stunning quake and rumbling ground. | 60 / 51.5 / 43 s |

#### Armadillo (Earth)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Claw Dig | Scratches with digging claws. |  |
| Nội tại | Rolled Armor | The armadillo takes 20% less damage. |  |
| Q | Roll Out | Curls into a ball and rolls through enemies, shielded. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Dust Kick | Kicks a cloud of dust and grit that badly slows enemies. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Burrow | Digs in: a thick shield, armor and some healing. | 16 / 15.25 / 14.5 / 13.75 / 13 s |
| R | Burrow Eruption | Tunnels under a spot and erupts: a stunning blast of rock. | 50 / 43 / 36 s |

#### Jaguar (Lightning)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Rosette Rake | Heavy, savage claw rakes. |  |
| Nội tại | Apex Bloodlust | Every hit heals the jaguar for 10% of the damage dealt. Stunned prey takes 30% more damage. |  |
| Q | Skull Crusher | Springs onto the prey and bites straight through the skull with a thunderclap: heavy damage, a long stun and a high critical chance. | 8 / 7.5 / 7 / 6.5 / 6 s |
| E | Rending Claws | A savage double rake in front: torn armor and wounds that barely heal. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Bloodlust Roar | A blood-curdling roar: the jaguar heals, hardens its hide and strikes faster. | 16 / 15 / 14 / 13 / 12 s |
| R | Thunder Ambush | Crouches in the shadows, then pounces from far away: lightning crashes down where it lands, stunning everything with a chance to crit. | 55 / 50 / 45 s |

#### Golden Eagle (Lightning)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Talon Feather | Throws a charged feather. |  |
| Nội tại | Keen Eye | 30% more damage to enemies under 35% HP. |  |
| Q | Storm Dive | Dives onto a spot and strikes with charged talons. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Feather Volley | Spreads its wings and throws five piercing feathers. | 9 / 8.5 / 8 / 7.5 / 7 s |
| F | Updraft | Rides an updraft: faster, quicker and shielded by the wind. | 16 / 15 / 14 / 13 / 12 s |
| R | Tempest Wings | Beats its storm wings once: a thunder gust that stuns and hurls enemies away. | 55 / 50 / 45 s |

#### Electric Eel (Lightning)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Shock Pulse | Fires a pulse of electricity. |  |
| Nội tại | Voltage Build | Every fourth pulse discharges: +50% ATK and a 0.5 s stun. |  |
| Q | Arc Whip | Whips an arc of lightning at a target and stuns it. | 6 / 5.5 / 5 / 4.5 / 4 s |
| E | Discharge | Discharges all around: damage and a slow. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Static Coil | Coils up with static: a shield and faster pulses. | 15 / 14.25 / 13.5 / 12.75 / 12 s |
| R | Megavolt | A massive bolt that jumps through many enemies and stuns each. | 55 / 50 / 45 s |

#### Peregrine Falcon (Lightning)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Talon Strike | Lightning-fast talon strikes. |  |
| Nội tại | Stoop Instinct | 25% more damage to enemies under 50% HP. |  |
| Q | Stoop Dive | A blinding dive through enemies. | 5 / 4.62 / 4.25 / 3.88 / 3.5 s |
| E | Gale Feathers | Flicks three piercing feathers that slow. | 8 / 7.5 / 7 / 6.5 / 6 s |
| F | Tailwind | Catches a tailwind: much faster flight and strikes. | 15 / 14.25 / 13.5 / 12.75 / 12 s |
| R | Thunder Stoop | A long thunder dive down a lane that ends in a stunning crash. | 50 / 45 / 40 s |

#### Scorpion (Poison)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Pincer Sting | Pinches and stings. |  |
| Nội tại | Venom Gland | Stings poison; the poison stacks up to 2 times. |  |
| Q | Stinger Strike | Drives the stinger in: heavy poison and a brief stun. | 6 / 5.5 / 5 / 4.5 / 4 s |
| E | Sand Burrow | Burrows under the sand and bursts out under a spot, slowing enemies. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Pincer Crush | Crushes enemies in front with both pincers and stuns them. | 14 / 13.25 / 12.5 / 11.75 / 11 s |
| R | Venom Eruption | Stabs the ground: venom erupts and pools across an area. | 55 / 50 / 45 s |

#### Tarantula (Poison)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Urticating Hairs | Flicks stinging hairs. |  |
| Nội tại | Barbed Hairs | Hairs slow and poison lightly. |  |
| Q | Web Shot | Shoots a sticky web ball that badly slows. | 6 / 5.5 / 5 / 4.5 / 4 s |
| E | Web Trap | Spins a web on the ground that holds and stings. | 12 / 11.25 / 10.5 / 9.75 / 9 s |
| F | Hair Flick | Flicks a cloud of poisonous hairs forward. | 12 / 11.25 / 10.5 / 9.75 / 9 s |
| R | Silk Cocoon | Throws silk all around: everything nearby is wrapped, stunned and poisoned. | 45 / 38.5 / 32 s |

#### Poison Dart Frog (Poison)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Toxin Dart | Spits a toxic dart. |  |
| Nội tại | Toxic Skin | 30% more damage to poisoned enemies. |  |
| Q | Tongue Lash | Snaps its tongue out, poisons the target and pulls it in. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Toxic Hop | Hops onto a spot and splashes poison where it lands. | 9 / 8.5 / 8 / 7.5 / 7 s |
| F | Skin Secretion | Sweats toxin: poisons everything around and coats itself in slime. | 14 / 13.25 / 12.5 / 11.75 / 11 s |
| R | Toxic Monsoon | Calls a toxic rain over an area: poison and a slow for 5 s. | 55 / 50 / 45 s |

#### Komodo Dragon (Poison)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Komodo Bite | A heavy septic bite that also catches enemies beside the target. |  |
| Nội tại | Septic Saliva | Bites poison (stacking 3 times) and heal the dragon for 8% of the damage. |  |
| Q | Dragon Lunge | Lunges forward biting and poisoning everything on the way. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Tail Lash | Swings its massive tail around in a wide arc. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Venom Tear | Tears into a target: deep poison, much less healing and armor. | 15 / 14.25 / 13.5 / 12.75 / 12 s |
| R | Primal Frenzy | A feeding frenzy: bites everything around, poisons it and feeds on it. | 50 / 43 / 36 s |

### A.3. Chiêu của 18 Mythical

#### Phoenix (Magma)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Magma Feather | Flicks a molten feather that bores into the target and leaves a spot of burning lava. |  |
| Nội tại | Eternal Flame | Feathers leave a deep magma burn that stacks twice. |  |
| Q | Magma Orb | Hurls a sphere of boiling magma. It bursts on impact and leaves a pool of lava that burns everyone standing in it. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Eruption | Splits the ground at a point: a magma eruption hurls enemies, then the vent keeps spilling lava that burns everyone standing in it. | 11 / 10.5 / 10 / 9.5 / 9 s |
| F | Flame Wings | Folds its blazing wings and dives on a spot, exploding on impact and leaving a pool of burning lava. | 10 / 9.5 / 9 / 8.5 / 8 s |
| R | Phoenix Rebirth | Rises in a pillar of fire and spreads its wings: a legendary firestorm scorches everything around, the ground turns to burning lava, the Phoenix heals and its partner is shielded. | 60 / 54 / 48 s |

#### Magma Chimera (Magma)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Molten Maul | Crushing swipes of red-hot claws that also hit enemies beside the target. |  |
| Nội tại | Volcanic Hide | Plates of volcanic rock: the Chimera takes 25% less damage. |  |
| Q | Goat's Hellfire | The goat head bleats and spits three bolts of magma that burst into pools of burning lava. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Serpent Lash | The serpent tail whips a wide arc of lava: enemies are burned and slowed. | 9 / 8.5 / 8 / 7.5 / 7 s |
| F | Molten Pounce | Leaps onto a spot and slams down in a magma shockwave that stuns and leaves burning lava; the armour hardens into a shield. | 11 / 10.5 / 10 / 9.5 / 9 s |
| R | Volcanic Eruption | Roars a volcano out of the ground: it erupts, hurling burning rock over the whole area for four seconds. Everyone standing in the lava burns. | 60 / 54 / 48 s |

#### Cerberus (Magma)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Hellfang | The three heads take turns biting with molten fangs. |  |
| Nội tại | Three Hungers | Every third attack all three heads bite at once: +70% ATK, a burn, and 12% of the damage healed. |  |
| Q | Triple Bite | Lunges onto the prey and the three heads bite one after another; the last bite stuns. | 8 / 7.5 / 7 / 6.5 / 6 s |
| E | Infernal Charge | Lowers its heads and charges, leaving a river of burning lava behind; the end of the charge explodes in magma. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Hellfire Roar | All three heads roar: a ring of magma bursts out of the ground, burning, slowing and cracking armour. | 14 / 13 / 12 / 11 / 10 s |
| R | Gates of Hell | Tears the ground open: magma fissures spread, giant lava pillars erupt across the area, and the lava burns everyone standing in it. Everything inside is stunned; Cerberus feeds on the damage. | 60 / 54 / 48 s |

#### Yeti (Glacial)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Frost Fist | Crushing blows of ice-armoured fists that also hit enemies beside the target. |  |
| Nội tại | Glacier Hide | Plates of glacier ice in the fur: the Yeti takes 25% less damage. |  |
| Q | Frozen Smash | Raises an arm and smashes the ground: the ice shatters in a shockwave, stunning, and the broken ice keeps slowing enemies. | 8 / 7.5 / 7 / 6.5 / 6 s |
| E | Avalanche Charge | Curls up and rolls forward like a giant snowball, knocking enemies aside; the avalanche bursts at the end. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Absolute Frost | A roar that calls a blizzard around the Yeti: every enemy caught is frozen solid for 3 s (bosses 2.5 s), then stays chilled. | 16 / 15 / 14 / 13 / 12 s |
| R | Glacial Cataclysm | Punches the ground: giant blocks of ice burst up one after another, freezing everything inside, then a violent blizzard grinds the area. | 60 / 54 / 48 s |

#### Glacial Qilin (Glacial)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Rime Bolt | Fires a sharp bolt of rime from its horn. |  |
| Nội tại | Frostbite Precision | Every third bolt is a frost lance: +60% ATK and a 30% chill. |  |
| Q | Frost Lance | Forms a giant spear of ice on its horn and hurls it: it pierces every enemy in its path and chills them. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Glacial Dash | Dashes through enemies, slashing them, and leaves a trail of jagged ice that cuts and slows. | 9 / 8.5 / 8 / 7.5 / 7 s |
| F | Crystal Prison | Ice crystals rise around a target and close in: it is frozen solid for 3 s (bosses 2.5 s). | 15 / 14.25 / 13.5 / 12.75 / 12 s |
| R | Eternal Winter | Raises its horn to the sky: a huge ice storm gathers over the area and spears of ice keep falling for four seconds, chilling everything they strike. | 60 / 54 / 48 s |

#### Frost Wyrm (Glacial)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Frost Orb | Spits an orb of freezing energy. |  |
| Nội tại | Rime Scales | The Wyrm's frost clings: every hit chills by 25%. |  |
| Q | Frost Breath | Breathes a wide blast of freezing energy: every enemy in it is frozen for 3 s (bosses 2.5 s). | 12 / 11.5 / 11 / 10.5 / 10 s |
| E | Ice Spikes | A row of great ice spikes bursts out of the ground one after another along a line, tossing and chilling. | 9 / 8.5 / 8 / 7.5 / 7 s |
| F | Blizzard Wings | Beats its great wings: a blizzard of razor ice blows everything away and slows it hard. | 13 / 12.25 / 11.5 / 10.75 / 10 s |
| R | Absolute Zero | Rears up and gathers the cold, then fires a huge beam into the ground: everything in the area freezes for 3 s (bosses 2.5 s) and great ice pillars keep rising for four seconds. | 60 / 54 / 48 s |

#### Leviathan (Tidal)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Abyssal Fang | Crushing bites of the abyssal jaws; the water they drag along hits enemies beside the target. |  |
| Nội tại | Crushing Depths | Every third bite releases the pressure of the deep: +80% ATK and a 30% slow. |  |
| Q | Abyssal Bite | Lunges onto the prey and snaps its jaws shut: the water pressure explodes around the target and stuns. | 8 / 7.5 / 7 / 6.5 / 6 s |
| E | Tidal Surge | Raises a great wave and hurls it forward: everything in front is crushed, swept back and slowed. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Maelstrom | Opens a huge whirlpool: it drags every enemy toward its centre and grinds them, then collapses in a burst of water pressure that stuns. | 14 / 13.25 / 12.5 / 11.75 / 11 s |
| R | Wrath of the Deep | A colossal water column rises around the Leviathan, then collapses into a tsunami that sweeps the whole area, throws enemies back and leaves it flooded. | 60 / 54 / 48 s |

#### Kraken (Tidal)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Abyssal Ink | Spits an orb of dark abyssal water. |  |
| Nội tại | Crushing Grip | Every third attack a tentacle slams the target: +70% ATK and a 35% slow. |  |
| Q | Crushing Tentacles | Tentacles burst from the ground around a spot and slam down one after another, stunning; the churned water keeps grinding and slowing. | 8 / 7.5 / 7 / 6.5 / 6 s |
| E | Abyssal Grasp | A giant tentacle shoots out, coils around the target and drags it to the Kraken, holding it. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Tidal Prison | Tentacles rise in a ring around a whirlpool: enemies inside are ground down, slowed hard and held in. | 15 / 14.25 / 13.5 / 12.75 / 12 s |
| R | Kraken's Wrath | Every giant tentacle rises from the sea and pounds the battlefield again and again for four seconds: shockwaves of water, stuns and slows. | 60 / 54 / 48 s |

#### Hippocampus (Tidal)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Tide Hoof | Quick strikes of sea-armoured hooves, splashing seawater. |  |
| Nội tại | Riptide | Every third strike crashes a wave into the target: +80% ATK and a short knockback. |  |
| Q | Tidal Spear | Hurls a spear of high-pressure water that pierces every enemy in its path. | 6 / 5.62 / 5.25 / 4.88 / 4.5 s |
| E | Oceanic Rush | Charges forward at full gallop wrapped in a whirl of seawater, slamming aside everything in its path. | 8 / 7.5 / 7 / 6.5 / 6 s |
| F | Whirlpool Kick | Rears and spins on its tail: a whirlpool bursts around it and kicks every enemy away. | 11 / 10.25 / 9.5 / 8.75 / 8 s |
| R | Tsunami Breaker | Leaps high and calls a giant wave, then bursts through it at full speed and crashes down in a huge impact of water that throws enemies back. | 60 / 54 / 48 s |

#### Thunderbird (Thunder)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Thunder Quill | Flings a storm feather crackling with lightning. |  |
| Nội tại | Sky's Judgement | Every third feather calls a bolt down from the sky onto the target: +80% ATK and a short stun. |  |
| Q | Thunder Talons | Swoops onto the prey and rakes it with its talons: the lightning they carry explodes around the target. | 8 / 7.5 / 7 / 6.5 / 6 s |
| E | Storm Dive | Climbs into the storm, then plunges like a bolt and explodes in thunder where it lands. | 11 / 10.5 / 10 / 9.5 / 9 s |
| F | Lightning Barrage | Calls a storm cloud over an area: bolt after bolt strikes every enemy beneath it. | 13 / 12.25 / 11.5 / 10.75 / 10 s |
| R | Wrath of the Storm | Spreads its wings and calls a great thunderstorm: giant bolts keep striking the battlefield, and it ends in a thunderclap that stuns everything beneath the storm. | 60 / 54 / 48 s |

#### Raiju (Thunder)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Thunder Rake | Fast rakes of electrified claws. |  |
| Nội tại | Static Charge | Every third rake discharges the charge it builds: +90% ATK and a short stun. |  |
| Q | Lightning Claw | Springs onto the target and tears into it with five lightning-fast claw strikes, each one throwing a spark of lightning; the last stuns. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Flashstep | Becomes a bolt of lightning and flashes straight through its enemies, leaving a charged trail. | 8 / 7.5 / 7 / 6.5 / 6 s |
| F | Chain Thunder | Hurls a bolt of thunder at the enemy nearest the cursor; it leaps on from enemy to enemy. | 10 / 9.5 / 9 / 8.5 / 8 s |
| R | Thunder God Rampage | Charges with lightning and rampages as a bolt from enemy to enemy, tearing through each, then smashes down on the last in a giant thunderclap and shockwave. | 60 / 54 / 48 s |

#### Storm Pegasus (Thunder)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Storm Hoof | Strikes with hooves shod in storm crystal; thunder cracks on every blow. |  |
| Nội tại | Sky Current | The storm at its back carries its partner: +15% move speed nearby. |  |
| Q | Storm Hooves | Rears and stamps both forehooves: a wave of lightning crawls over the ground ahead, stunning and slowing. | 8 / 7.5 / 7 / 6.5 / 6 s |
| E | Tempest Flight | Flies low across the field in a gale, striking all in its path and leaving a charged wind; its partner is shielded by the storm. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Cyclone Wings | Beats its wings into a great cyclone: it drags enemies in, and bolts of lightning lash out of it to jolt the enemies around it. | 14 / 13.25 / 12.5 / 11.75 / 11 s |
| R | Heaven's Thunder | Soars high and calls down a colossal storm, then dives onto the battlefield riding a giant bolt: a thunderous explosion that stuns, chains of blasts and bolts that keep striking round the crater, and its partner is shielded. | 60 / 54 / 48 s |

#### Behemoth (Quake)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Crag Tusks | Heavy blows of stone-capped tusks that also crush enemies beside the target. |  |
| Nội tại | Living Bedrock | Armour of living rock: the Behemoth takes 25% less damage. |  |
| Q | Titan Slam | Rears up on its hind legs and stamps down: a quake tears through the ground around it, stunning and slowing. | 9 / 8.5 / 8 / 7.5 / 7 s |
| E | Mountain Charge | Lowers its tusks and charges like a landslide, smashing through rock and hurling enemies aside; the end of the charge splits the ground. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Stone Fortress | Its stone armour grows into a fortress: a shield and extra Defense for it and a stone shield for its partner, and the jagged rock grinds every enemy close to it. | 15 / 14.25 / 13.5 / 12.75 / 12 s |
| R | Worldbreaker | Drives all its strength into the ground: quake after quake rolls out, giant boulders burst up under its enemies, then everything collapses in one great seismic blast that stuns. | 60 / 54 / 48 s |

#### World Turtle (Quake)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Strata Jaws | Crushing bites of a stone beak that also crack the ground under enemies beside the target. |  |
| Nội tại | Ancient Bulwark | Every 8 seconds the mountain on its back sheds a plate of stone over its partner nearby: a shield (the turtle keeps a smaller one). |  |
| Q | Tectonic Stomp | Stamps down one pillar-like foot: the ground splits in cracks that race ahead, stunning and slowing. | 8 / 7.5 / 7 / 6.5 / 6 s |
| E | Fortress Shell | Withdraws into its shell: a huge shield and Defense while the mountain on its back glows; when it comes out, the stored force bursts out in a shockwave that stuns and throws enemies back. | 14 / 13.25 / 12.5 / 11.75 / 11 s |
| F | Earth Guardian | Raises giant walls of stone in a ring round itself: they burst up through enemies, push them out and keep them out; its partner nearby is shielded. | 16 / 15.25 / 14.5 / 13.75 / 13 s |
| R | Continental Collapse | Pours its strength into the mountain on its back and releases it: giant plates of strata heave up all around, stunning everything, and the battlefield stays broken, grinding and slowing enemies. | 60 / 54 / 48 s |

#### Gargoyle (Quake)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Granite Claw | Rakes of stone talons that chip shards off whatever they hit. |  |
| Nội tại | Statue's Vigil | Every third rake it strikes like a falling statue: +90% ATK and a short stun. |  |
| Q | Stone Talons | Swoops onto the prey and rakes it with both talons; the stone they tear off bursts over the enemies around it. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Ruinous Dive | Beats up into the air, then dives straight down into the ground: a seismic crash and a shock front that throws enemies back. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Earthen Wings | Spreads its stone wings and beats them down: a whirl of dust and sharp stone shards tears at everything around it and lingers. | 13 / 12.25 / 11.5 / 10.75 / 10 s |
| R | Colossus Awakening | Climbs high as seismic power gathers in its stone body, then dives onto the battlefield with colossal force: the ground shatters, a shock front and a storm of rock burst out, and giant stone pillars erupt one after another. | 60 / 54 / 48 s |

#### Hydra (Venom)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Hydra Fangs | The heads take turns to bite on their long necks; the venom splashes onto enemies beside the target. |  |
| Nội tại | Many-Fanged Venom | Every bite injects venom: poison that stacks up to 5 times. |  |
| Q | Venom Bite | One head lunges out on its neck and sinks its fangs in, pumping venom three times: the poison builds up fast and the wound festers, healing 50% less for 5 s. | 8 / 7.5 / 7 / 6.5 / 6 s |
| E | Serpent Barrage | All the heads strike at once in every direction, bite after bite on the enemies around the Hydra. | 10 / 9.5 / 9 / 8.5 / 8 s |
| F | Toxic Spit | The heads spit streams of toxin that splash on the ground into corrosive pools. | 12 / 11.25 / 10.5 / 9.75 / 9 s |
| R | Eternal Venom | All the heads rear up together and spew a flood of venom over a wide area: a toxic storm rages there, corroding everything and piling poison on it, and ends in a burst of venom. | 60 / 54 / 48 s |

#### Basilisk (Venom)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Basilisk Fang | Fast bites of long venomous fangs. |  |
| Nội tại | Baleful Venom | Every third bite carries the full venom of its fangs: +60% ATK, poison and a slow. |  |
| Q | Petrifying Gaze | Fixes its glowing eyes on the target: a beam of toxic power turns it briefly to stone, then leaves it slowed and poisoned. | 9 / 8.5 / 8 / 7.5 / 7 s |
| E | Venom Strike | Darts forward like a striking snake and bites whatever it reaches, leaving a small pool of venom there. | 9 / 8.5 / 8 / 7.5 / 7 s |
| F | Corrosive Tail | Lashes its tail down on the ground: corrosive venom splashes out all around, eats into armour and festers the wounds: healing 50% less for 4 s. | 13 / 12.25 / 11.5 / 10.75 / 10 s |
| R | Death Stare | Unleashes all the power of its eyes over a wide area: everything there is turned to stone, crushed by the stare and soaked in venom, until the venom erupts in a violent burst. | 60 / 54 / 48 s |

#### Manticore (Venom)

| Ô | Tên chiêu | Mô tả trong game | Hồi chiêu |
|---|---|---|---|
| Đòn thường | Manticore Claws | Savage rakes of a lion's claws. |  |
| Nội tại | Scorpion's Sting | Every third blow the scorpion tail stings: +70% ATK and a heavy dose of venom. |  |
| Q | Venom Claw | Pounces on the prey and rakes it three times; venom drips from the wounds and festers them: healing 50% less for 5 s. | 7 / 6.5 / 6 / 5.5 / 5 s |
| E | Scorpion Rush | Rushes in at full speed, pounces and drives the scorpion tail into what it lands on. | 9 / 8.5 / 8 / 7.5 / 7 s |
| F | Toxic Spikes | Flicks a volley of venom spikes from its tail; where they strike the ground small pools of venom spread. | 12 / 11.25 / 10.5 / 9.75 / 9 s |
| R | Plague Execution | Leaps high and rains giant venom spikes down on the battlefield, then dives tail first onto its prey: a devastating explosion of venom, and the plague lingers. | 60 / 54 / 48 s |

## Phụ lục B. 42 loài thú hoang

Hiền: chỉ chạy khi bị đánh. Tự vệ: đánh lại khi bị đánh. Hung dữ: tự tấn công khi thấy người chơi hoặc pet. Thú Elite có tên vàng, sinh lại chậm, và có 8 % rơi Guardian Emblem. EXP gốc nhân theo bảng ở mục 9.1.

| Thú | Biome | Tính nết | HP | Sát thương | EXP gốc | Gold | Rơi Elemental Shard | Thuần bằng → pet | Đồ rơi |
|---|---|---|---|---|---|---|---|---|---|
| Rabbit | Verdant Forest | Hiền | 40 | 0 | 15 | 1 | 0 % | không thuần được | Meat, Hide (30 %) |
| Deer | Verdant Forest | Hiền | 120 | 0 | 35 | 2 | 0 % | không thuần được | Meat, Hide (60 %) |
| Wild Fox | Verdant Forest | Hiền | 90 | 8 | 30 | 2 | 0 % | Berries → Red Fox | Hide (50 %) |
| Wild Boar | Verdant Forest | Tự vệ | 220 | 14 | 60 | 4 | 0 % | Berries → Wild Boar | Meat, Hide (50 %) |
| Wolf | Verdant Forest | Hung dữ | 260 | 16 | 90 | 5 | 8 % | không thuần được | Hide, Fang (60 %) |
| Bear **Elite** | Verdant Forest | Hung dữ | 1100 | 30 | 400 | 18 | 35 % | không thuần được | Meat, Hide, Fang |
| Tiger **Elite** | Verdant Forest | Hung dữ | 850 | 26 | 360 | 16 | 30 % | Meat → Bengal Tiger | Hide, Fang, Meat |
| Lion **Elite** | Golden Dunes | Hung dữ | 950 | 28 | 420 | 20 | 35 % | Meat → Lion | Hide, Fang, Meat |
| Snow Owl | Frozen Tundra | Hiền | 80 | 0 | 30 | 2 | 0 % | Frost Berry → Snowy Owl | Feather |
| Reindeer | Verdant Forest, Frozen Tundra | Hiền | 160 | 0 | 40 | 3 | 0 % | Berries, Frost Berry → Reindeer | Meat, Hide (70 %) |
| Snow Wolf | Frozen Tundra | Hung dữ | 320 | 18 | 120 | 6 | 10 % | không thuần được | Hide, Fang (60 %) |
| Polar Bear **Elite** | Frozen Tundra | Hung dữ | 1150 | 34 | 450 | 20 | 50 % | Fish → Polar Bear | Meat, Hide, Fang |
| Wild Pangolin | Shadow Woods | Hiền | 150 | 0 | 30 | 2 | 0 % | Glow Grub → Pangolin | Chitin (60 %) |
| Bat | Shadow Woods | Hung dữ | 70 | 8 | 40 | 2 | 4 % | không thuần được | Hide (30 %), Fang (30 %) |
| Spider | Shadow Woods | Hung dữ | 200 | 12 | 80 | 4 | 8 % | không thuần được | Silk |
| Wildcat | Shadow Woods | Tự vệ | 180 | 14 | 70 | 4 | 0 % | không thuần được | Hide (60 %), Fang (30 %) |
| Wild Cobra | Golden Dunes | Tự vệ | 110 | 10 | 40 | 3 | 0 % | Desert Egg, Cactus Fruit → Cobra | Fang (50 %) |
| Wild Cheetah | Golden Dunes | Hiền | 120 | 0 | 40 | 3 | 0 % | Meat → Cheetah | Hide (60 %) |
| Scorpion | Golden Dunes, Shadow Woods | Hung dữ | 240 | 15 | 100 | 5 | 8 % | Glow Grub → Scorpion | Chitin |
| Hyena | Golden Dunes | Hung dữ | 230 | 13 | 90 | 5 | 6 % | không thuần được | Hide (60 %), Fang (60 %) |
| Wild Otter | Azure Coast | Hiền | 110 | 0 | 35 | 3 | 0 % | Fish → Otter | Hide (50 %) |
| Crab | Azure Coast | Tự vệ | 160 | 11 | 60 | 4 | 0 % | không thuần được | Shell, Meat (50 %) |
| Sea Turtle | Azure Coast | Hiền | 260 | 0 | 40 | 3 | 0 % | Fish → Sea Turtle | Shell |
| Crocodile **Elite** | Azure Coast | Hung dữ | 1000 | 30 | 400 | 18 | 45 % | Meat, Fish → Crocodile | Hide, Fang, Meat |
| Salamander | Inferno Highlands | Tự vệ | 180 | 12 | 80 | 5 | 6 % | Glow Grub → Fire Salamander | Ember |
| Magma Beetle **Elite** | Inferno Highlands | Hung dữ | 900 | 26 | 380 | 17 | 35 % | không thuần được | Chitin, Ember |
| Cinder Toad | Inferno Highlands | Hung dữ | 260 | 14 | 110 | 6 | 10 % | không thuần được | Ember (80 %) |
| Armadillo | Golden Dunes | Hiền | 170 | 0 | 40 | 3 | 0 % | Cactus Fruit, Glow Grub → Armadillo | Chitin (60 %) |
| Peregrine Falcon | Verdant Forest | Tự vệ | 90 | 11 | 55 | 4 | 0 % | Meat → Peregrine Falcon | Feather |
| Arctic Fox | Frozen Tundra | Hiền | 100 | 8 | 35 | 3 | 0 % | Fish, Frost Berry → Arctic Fox | Hide (60 %) |
| Snow Leopard | Frozen Tundra | Tự vệ | 420 | 20 | 160 | 8 | 12 % | Meat → Snow Leopard | Hide, Fang (70 %) |
| Electric Eel | Azure Coast | Tự vệ | 220 | 15 | 90 | 5 | 8 % | Fish → Electric Eel | Meat (60 %) |
| Jaguar **Elite** | Verdant Forest | Hung dữ | 900 | 28 | 380 | 17 | 32 % | Meat → Jaguar | Hide, Fang, Meat |
| Tarantula | Shadow Woods | Hung dữ | 230 | 15 | 95 | 5 | 8 % | Glow Grub → Tarantula | Silk, Chitin (40 %) |
| Poison Dart Frog | Shadow Woods | Tự vệ | 80 | 9 | 60 | 4 | 5 % | Glow Grub → Poison Dart Frog | Silk (30 %) |
| African Wild Dog | Golden Dunes, Verdant Forest | Hung dữ | 210 | 12 | 85 | 5 | 7 % | Meat → African Wild Dog | Hide (70 %), Fang (50 %) |
| Golden Eagle | Golden Dunes | Tự vệ | 190 | 18 | 90 | 6 | 8 % | Meat → Golden Eagle | Feather |
| Rhinoceros **Elite** | Golden Dunes | Hung dữ | 1250 | 30 | 420 | 19 | 35 % | Berries, Cactus Fruit → Rhinoceros | Hide, Meat |
| Elephant **Elite** | Golden Dunes | Tự vệ | 1600 | 34 | 480 | 22 | 40 % | Berries, Cactus Fruit → Elephant | Hide, Meat |
| Octopus | Azure Coast | Tự vệ | 200 | 12 | 85 | 5 | 6 % | Fish → Octopus | Meat (60 %) |
| Blue Crab | Azure Coast | Tự vệ | 190 | 12 | 70 | 4 | 3 % | Fish → Blue Crab | Shell |
| Komodo Dragon | Verdant Forest, Shadow Woods | Hung dữ | 640 | 23 | 230 | 11 | 15 % | Meat, Desert Egg → Komodo Dragon | Hide, Fang (80 %) |

## Phụ lục C. 12 boss

Tên chiêu lấy từ dữ liệu, không hiện trên màn hình. Số cạnh tên là sát thương gốc, trước khi trừ Defense. Cột EXP là mức **tối thiểu** cho người chơi / pet; bình thường Sub-Boss cho 70 % và Main Boss cho 140 % số EXP cần cho cấp hiện tại (mục 9.1).

| Boss | Loại | Biome | Lv | HP | Defense | EXP | Gold | Vật phẩm rơi |
|---|---|---|---|---|---|---|---|---|
| Brambleback | Sub-Boss | Verdant Forest | 30 | 7 800 | 20 | 800 / 800 | 150 | 3 Elemental Shard, 1 Guardian Emblem, 1 Heartseed, 4 Hide, 2 Fang |
| Ancient Treant | Main Boss | Verdant Forest | 45 | 26 400 | 35 | 3000 / 3000 | 500 | 1 Boss Core, 10 Elemental Shard, 60 Wood |
| Rimefang | Sub-Boss | Frozen Tundra | 30 | 8 300 | 20 | 850 / 850 | 160 | 3 Elemental Shard, 1 Guardian Emblem, 1 Rime Crystal, 4 Hide, 3 Fang |
| Frostwing Dragon | Main Boss | Frozen Tundra | 45 | 28 600 | 35 | 3200 / 3200 | 550 | 1 Boss Core, 10 Elemental Shard, 60 Stone, 6 Chitin |
| Duskweaver | Sub-Boss | Shadow Woods | 30 | 8 100 | 18 | 900 / 900 | 170 | 3 Elemental Shard, 1 Guardian Emblem, 1 Dusk Spore, 3 Hide, 4 Silk |
| Mycelium King | Main Boss | Shadow Woods | 45 | 27 500 | 32 | 3400 / 3400 | 600 | 1 Boss Core, 10 Elemental Shard, 5 Glow Grub, 4 Chitin |
| Sandscar Scorpion | Sub-Boss | Golden Dunes | 30 | 8 800 | 22 | 920 / 920 | 175 | 3 Elemental Shard, 1 Guardian Emblem, 1 Sunscar Relic, 1 Sub Boss Core, 4 Chitin |
| Thorn Colossus | Main Boss | Golden Dunes | 45 | 29 700 | 36 | 3500 / 3500 | 620 | 1 Boss Core, 10 Elemental Shard, 60 Stone, 6 Cactus Fruit |
| Reefbreaker | Sub-Boss | Azure Coast | 30 | 8 600 | 20 | 900 / 900 | 170 | 3 Elemental Shard, 1 Guardian Emblem, 1 Abyssal Conch, 1 Sub Boss Core, 4 Shell |
| Abyssal Kraken | Main Boss | Azure Coast | 45 | 30 800 | 34 | 3600 / 3600 | 640 | 1 Boss Core, 10 Elemental Shard, 8 Fish, 8 Shell |
| Cindermaw | Sub-Boss | Inferno Highlands | 30 | 9 100 | 22 | 950 / 950 | 180 | 3 Elemental Shard, 1 Guardian Emblem, 1 Inferno Heart, 1 Sub Boss Core, 6 Ember |
| Infernal Dragon | Main Boss | Inferno Highlands | 45 | 33 000 | 36 | 3800 / 3800 | 680 | 1 Boss Core, 12 Elemental Shard, 20 Ember, 6 Chitin |

| Boss | Sát thương gốc từng chiêu |
|---|---|
| Brambleback | Charge 90, Gore 65, Thorns 52, Quills 42, Bramble 11 |
| Ancient Treant | Slam 126, Sweep 98, Roots 91, Logs 106, Grasp 55, Ring 101, Fury 70 |
| Rimefang | Burrow 82, Bite 62, Snowball 55, Circle 70, Frost 8 |
| Frostwing Dragon | Claw 120, Tail 134, Breath 28, Pillars 110, Dive 150, Hail 100, Nova 110, Glacier 120, Frost 8, Ice 10 |
| Duskweaver | Rend 58, Web 38, Step 78, Split 65, Gloom 10, Venom 50, Cloud 9 |
| Mycelium King | Lash 106, Spores 72, Ring 96, Shift 108, Swarm 58, Spiral 41, Cloud 12, Rot 84 |
| Sandscar Scorpion | Pincer 62, Surge 75, Burrow 88, Amber Pulse 68, Sting 72 |
| Thorn Colossus | Quake 118, Thorn Bloom 96, Sun Hammer 132, Sandstorm 82, Awakening 108, Rush 115, Leap 144 |
| Reefbreaker | Wing Slam 68, Wave 72, Undertow 90, Breach 100, Spouts 78 |
| Abyssal Kraken | Slam 110, Sweep 101, Ink 65, Whirlpool 115, Geysers 79, Tsunami 125, Ink Pool 10 |
| Cindermaw | Bite 68, Coal Barrage 55, Magma Charge 90, Burning Ground 52, Infernal Roar 75, Lava 10 |
| Infernal Dragon | Claw 110, Breath 24, Wrath 134, Meteors 101, Dominion 79, Cataclysm 96, Lava 10 |

## Phụ lục D. 18 Celestial

HP ghi ở cấp thấp nhất. Mỗi cấp cao hơn thêm 5 % HP, 4 % sát thương, 10 % Gold. Tên chiêu lấy từ dữ liệu.

| Celestial | Biome | Cỡ | Lv | HP | EXP | Gold | Sát thương gốc từng chiêu |
|---|---|---|---|---|---|---|---|
| Verdant Celestial | Verdant Forest | Small | 15 đến 20 | 1 300 | 300 đến 500 | 45 | Crystal Slash 22, Vine Lash 30, Verdant Leap 34, Leaf Volley 18 |
| Verdant Celestial Titan | Verdant Forest | Large | 25 đến 30 | 4 300 | 800 đến 1200 | 130 | Crystal Cleave 48, Thorn March 50, Verdant Leap 60, Bramble Bloom 26, Thorn Ring 58, Bramble 10 |
| Ancient Verdant Celestial | Verdant Forest | Ancient | 35 đến 40 | 16 000 | 2000 đến 3000 | 420 | Crystal Cleave 70, Thorn March 72, Verdant Leap 87, Bramble Bloom 38, Thorn Ring 84, Bramble 14, Overgrowth 116 |
| Glacial Celestial | Frozen Tundra | Small | 15 đến 20 | 1 690 | 300 đến 500 | 45 | Frost Fists 18, Frost Ray 25, Rime Burst 31 |
| Glacial Celestial Titan | Frozen Tundra | Large | 25 đến 30 | 5 590 | 800 đến 1200 | 130 | Glacier Smash 45, Glacier Slam 56, Ice Spikes 47, Frost Rings 50, Frost 7 |
| Ancient Glacial Celestial | Frozen Tundra | Ancient | 35 đến 40 | 20 800 | 2000 đến 3000 | 420 | Glacier Smash 65, Glacier Slam 81, Ice Spikes 68, Frost Rings 73, Frost 10, Absolute Zero 104 |
| Shadow Celestial | Shadow Woods | Small | 15 đến 20 | 1 066 | 300 đến 500 | 45 | Shadow Claws 21, Shadow Step 41, Dagger Fan 18, Shade Rush 39 |
| Shadow Celestial Titan | Shadow Woods | Large | 25 đến 30 | 3 526 | 800 đến 1200 | 130 | Void Rend 53, Shadow Step 67, Void Rifts 55, Gloom Veil 25, Shade Rush 67, Gloom 9 |
| Ancient Shadow Celestial | Shadow Woods | Ancient | 35 đến 40 | 13 120 | 2000 đến 3000 | 420 | Void Rend 77, Shadow Step 97, Void Rifts 80, Gloom Veil 37, Shade Rush 97, Gloom 13, Twin Shadows 133 |
| Solar Celestial | Golden Dunes | Small | 15 đến 20 | 1 235 | 300 đến 500 | 45 | Sun Bolt 18, Sun Ray 26, Solar Flare 28 |
| Solar Celestial Titan | Golden Dunes | Large | 25 đến 30 | 4 085 | 800 đến 1200 | 130 | Sun Hammer 44, Sun Ray 48, Judgement 48, Sunburst 52 |
| Ancient Solar Celestial | Golden Dunes | Ancient | 35 đến 40 | 15 200 | 2000 đến 3000 | 420 | Sun Hammer 64, Sun Ray 69, Judgement 69, Sunburst 75, Solar Crown 107 |
| Tidal Celestial | Azure Coast | Small | 15 đến 20 | 1 118 | 300 đến 500 | 45 | Tide Orb 20, Crashing Wave 26, Bubble Snare 24, Whirlpool 34 |
| Tidal Celestial Titan | Azure Coast | Large | 25 đến 30 | 3 698 | 800 đến 1200 | 130 | Tide Volley 24, Tide Lanes 48, Crashing Wave 46, Whirlpool 58, Geyser Rings 52 |
| Ancient Tidal Celestial | Azure Coast | Ancient | 35 đến 40 | 13 760 | 2000 đến 3000 | 420 | Tide Volley 35, Tide Lanes 70, Crashing Wave 67, Whirlpool 84, Geyser Rings 75, Maelstrom 116 |
| Magma Celestial | Inferno Highlands | Small | 15 đến 20 | 1 534 | 300 đến 500 | 45 | Molten Fists 25, Magma Charge 37, Eruption 34, Magma Burst 41, Lava 10 |
| Magma Celestial Titan | Inferno Highlands | Large | 25 đến 30 | 5 074 | 800 đến 1200 | 130 | Magma Smash 64, Magma Charge 71, Eruption 62, Molten Quake 67, Meteor Fall 80, Lava 14 |
| Ancient Magma Celestial | Inferno Highlands | Ancient | 35 đến 40 | 18 880 | 2000 đến 3000 | 420 | Magma Smash 75, Magma Charge 83, Eruption 72, Molten Quake 77, Meteor Fall 93, Lava 16, Cataclysm 107 |

## Phụ lục E. Bảng giá Shop

### E.1. Buy và Sell

| Vật phẩm | Số lượng mỗi lần | Mua | Bán (Gold) |
|---|---|---|---|
| Berries | 1 | 15 Gold | 5 |
| Fish | 1 | 20 Gold | 7 |
| Frost Berry | 1 | 25 Gold | 8 |
| Glow Grub | 1 | 25 Gold | 8 |
| Desert Egg | 1 | 30 Gold | 10 |
| Cactus Fruit | 1 | 20 Gold | 7 |
| Apple | 1 | 5 Gold | 2 |
| Arrow | 10 | 12 Gold | 4 |
| Wood | 10 | 10 Gold | 3 |
| Stone | 10 | 15 Gold | 5 |
| Meat | 1 | 15 Gold | 5 |
| Healing Salve | 1 | 30 Gold | 10 |
| Feather | 1 | không bán | 1 |
| Hide | 1 | không bán | 2 |
| Shell | 1 | không bán | 2 |
| Fang | 1 | không bán | 3 |
| Silk | 1 | không bán | 3 |
| Chitin | 1 | không bán | 3 |
| Ember | 1 | không bán | 5 |
| Fire Shard | 1 | 50 Gold + 1 Elemental Shard + 3 Ember | 20 |
| Ice Shard | 1 | 50 Gold + 1 Elemental Shard + 3 Frost Berry | 20 |
| Water Shard | 1 | 50 Gold + 1 Elemental Shard + 3 Shell | 20 |
| Earth Shard | 1 | 50 Gold + 1 Elemental Shard + 20 Stone | 20 |
| Lightning Shard | 1 | 50 Gold + 1 Elemental Shard + 3 Feather | 20 |
| Poison Shard | 1 | 50 Gold + 1 Elemental Shard + 3 Silk | 20 |

### E.2. Weapons

| Vũ khí | Cấp cần | Mua | Bán (Gold) |
|---|---|---|---|
| Serpent Fang | không | 1 000 Gold + 50 Fang | 300 |
| Execution Cleaver | không | 1 200 Gold + 40 Chitin | 360 |
| Starfall Glaive | 40 | 5 500 Gold + 20 Celestial Shard + 2 Elemental Core + 1 Crystal Essence | 1000 |
| Heavy Crossbow | không | 900 Gold | 300 |
| Arcane Staff | không | 900 Gold | 300 |
| Crystal Launcher | không | 2 700 Gold | 900 |
| Greatsword | không | 900 Gold | 300 |
| Dual Daggers | không | 900 Gold | 300 |
| Warhammer | không | 900 Gold | 300 |
| Spear | không | 900 Gold | 300 |
| ElemenStaff | không | 2 000 Gold + 1 Arcane Staff + 20 Elemental Shard | 1000 |

### E.3. Armor

| Món | Cấp cần | Mua | Bán (Gold) |
|---|---|---|---|
| Leather Helmet | không | 15 Feather | 5 |
| Leather Chestplate | không | 30 Feather | 5 |
| Leather Pants | không | 20 Feather | 5 |
| Leather Boots | không | 15 Feather | 5 |
| Knight Helmet | 17 | 150 Gold | 50 |
| Knight Chestplate | 17 | 250 Gold | 83 |
| Knight Pants | 17 | 180 Gold | 60 |
| Knight Boots | 17 | 150 Gold | 50 |
| Guardian Helmet | 25 | 300 Gold | 100 |
| Guardian Chestplate | 25 | 600 Gold + 1 Guardian Emblem | 200 |
| Guardian Pants | 25 | 400 Gold | 133 |
| Guardian Boots | 25 | 300 Gold | 100 |
| Elemental Helmet | 32 | 600 Gold + 2 Elemental Shard | 200 |
| Elemental Chestplate | 32 | 1 100 Gold + 5 Elemental Shard | 366 |
| Elemental Pants | 32 | 700 Gold + 3 Elemental Shard | 233 |
| Elemental Boots | 32 | 600 Gold + 2 Elemental Shard | 200 |
| Celestial Helmet | 40 | 3 200 Gold + 6 Celestial Shard + 1 Elemental Core | 1066 |
| Celestial Chestplate | 40 | 5 000 Gold + 12 Celestial Shard + 2 Elemental Core + 1 Crystal Essence | 1666 |
| Celestial Pants | 40 | 3 600 Gold + 8 Celestial Shard + 1 Elemental Core | 1200 |
| Celestial Boots | 40 | 3 200 Gold + 6 Celestial Shard + 1 Elemental Core | 1066 |

### E.4. Pet Equipment

| Món | Mua | Bán (Gold) |
|---|---|---|
| DuckFeed Boots | 150 Gold | 50 |
| Saddle | 1 500 Gold | 450 |
| Pet Float | 200 Gold | 60 |

## Phụ lục F. 12 NPC và 37 quest

Quest xếp theo thứ tự phải làm. EXP là phần trăm số EXP cần cho cấp hiện tại.

### Forest Ranger (Verdant Forest, Red Fox)

| Quest | Loại | Mục tiêu | Lv cần | Gold | EXP người chơi | EXP pet | Vật phẩm |
|---|---|---|---|---|---|---|---|
| Defeat Forest Wolves | Hunting | Defeat Wolves × 8 | 1 | 300 | 15 % | 10 % | không |
| Kings of the Canopy | Boss Challenge | Defeat Elite beasts (Bear, Tiger, Jaguar) × 2 | 18 | 800 | 30 % | 20 % | 1 Guardian Emblem |
| The Thorn-Backed Boar | Boss Challenge | Defeat Brambleback (Sub-Boss) × 1 | 25 | 1500 | 45 % | 30 % | 1 Elemental Core |

### Herbalist (Verdant Forest, Myconid)

| Quest | Loại | Mục tiêu | Lv cần | Gold | EXP người chơi | EXP pet | Vật phẩm |
|---|---|---|---|---|---|---|---|
| Collect Forest Herbs | Gathering | Bring Berries × 15 | 1 | 200 | 10 % | 10 % | 2 Healing Salve |
| The Mossy Ruins | Exploration | Visit the marked ruins | 5 | 250 | 12 % | không | không |
| Spirit Sap | Gathering | Bring Elemental Shards × 2 | 12 | 600 | 20 % | 15 % | 4 Healing Salve |

### Arctic Explorer (Frozen Tundra, Arctic Wolf)

| Quest | Loại | Mục tiêu | Lv cần | Gold | EXP người chơi | EXP pet | Vật phẩm |
|---|---|---|---|---|---|---|---|
| Edge of the Ice | Exploration | Reach the marked landmark | 5 | 300 | 12 % | không | không |
| Pack of the Pale Moon | Hunting | Defeat Snow Wolves × 8 | 10 | 500 | 20 % | 15 % | không |
| Ghosts of the Snow | Hunting | Defeat Snow Leopards × 3 | 18 | 800 | 30 % | 20 % | 1 Guardian Emblem |

### Crystal Researcher (Frozen Tundra, Snowy Owl)

| Quest | Loại | Mục tiêu | Lv cần | Gold | EXP người chơi | EXP pet | Vật phẩm |
|---|---|---|---|---|---|---|---|
| Frostberry Samples | Gathering | Bring Frost Berries × 10 | 5 | 300 | 12 % | 10 % | không |
| A Giant of the Ice | Boss Challenge | Defeat a Polar Bear (Elite) × 1 | 18 | 900 | 30 % | 20 % | 2 Celestial Shard |
| Heart of Rimefang | Boss Challenge | Defeat Rimefang (Sub-Boss) × 1 | 25 | 1500 | 45 % | 30 % | 1 Crystal Essence |

### Shadow Warden (Shadow Woods, Black Lynx)

| Quest | Loại | Mục tiêu | Lv cần | Gold | EXP người chơi | EXP pet | Vật phẩm |
|---|---|---|---|---|---|---|---|
| Silence the Night Wings | Hunting | Defeat Bats × 10 | 8 | 400 | 18 % | 12 % | không |
| Webs in the Dark | Hunting | Defeat Spiders or Tarantulas × 8 | 12 | 600 | 22 % | 15 % | không |
| The Duskweaver | Boss Challenge | Defeat Duskweaver (Sub-Boss) × 1 | 25 | 1500 | 45 % | 30 % | 2 Guardian Emblem |

### Ancient Scholar (Shadow Woods, Spirit Raven)

| Quest | Loại | Mục tiêu | Lv cần | Gold | EXP người chơi | EXP pet | Vật phẩm |
|---|---|---|---|---|---|---|---|
| The Forgotten Ruins | Exploration | Visit the marked ruins | 8 | 400 | 15 % | không | không |
| Lights of the Underwood | Gathering | Bring Glow Grubs × 10 | 10 | 450 | 18 % | 12 % | không |
| Silken Pages | Gathering | Bring Silk × 12 | 14 | 700 | 25 % | 15 % | 1 Celestial Shard |

### Desert Merchant (Golden Dunes, Human)

| Quest | Loại | Mục tiêu | Lv cần | Gold | EXP người chơi | EXP pet | Vật phẩm |
|---|---|---|---|---|---|---|---|
| Lost Caravan Goods | Gathering | Bring Cactus Fruit × 12 | 10 | 450 | 15 % | 10 % | không |
| Caravan Raiders | Hunting | Defeat Hyenas × 8 | 12 | 600 | 22 % | 15 % | không |
| Rare Eggs for a Rare Buyer | Gathering | Bring Desert Eggs × 6 | 15 | 900 | 25 % | 15 % | 5 Healing Salve |

### Treasure Hunter (Golden Dunes, Desert Scarab)

| Quest | Loại | Mục tiêu | Lv cần | Gold | EXP người chơi | EXP pet | Vật phẩm |
|---|---|---|---|---|---|---|---|
| Ruins Beneath the Sand | Exploration | Reach the marked ruins | 10 | 500 | 18 % | không | không |
| Guardians of the Dunes | Boss Challenge | Defeat an Elite beast (Lion, Rhino, Elephant) × 1 | 20 | 1000 | 30 % | 20 % | 1 Guardian Emblem |
| The Sandscar Scorpion | Boss Challenge | Defeat Sandscar Scorpion (Sub-Boss) × 1 | 28 | 1800 | 45 % | 30 % | 1 Elemental Core |

### Sea Explorer (Azure Coast, Sea Otter)

| Quest | Loại | Mục tiêu | Lv cần | Gold | EXP người chơi | EXP pet | Vật phẩm |
|---|---|---|---|---|---|---|---|
| The Old Lighthouse Ruins | Exploration | Reach the marked landmark | 12 | 500 | 18 % | không | không |
| Crab Invasion | Hunting | Defeat Crabs × 10 | 12 | 550 | 20 % | 15 % | không |
| Shocking Waters | Hunting | Defeat Electric Eels × 6 | 18 | 850 | 28 % | 20 % | 1 Celestial Shard |

### Marine Researcher (Azure Coast, Tide Sprite)

| Quest | Loại | Mục tiêu | Lv cần | Gold | EXP người chơi | EXP pet | Vật phẩm |
|---|---|---|---|---|---|---|---|
| Samples from the Shallows | Gathering | Bring Fish × 10 | 12 | 500 | 18 % | 12 % | không |
| Shell Song | Gathering | Bring Shells × 8 | 15 | 650 | 22 % | 15 % | 3 Healing Salve |
| The Reefbreaker | Boss Challenge | Defeat Reefbreaker (Sub-Boss) × 1 | 28 | 1800 | 45 % | 30 % | 1 Crystal Essence |

### Flame Sentinel (Inferno Highlands, Ember Drake)

| Quest | Loại | Mục tiêu | Lv cần | Gold | EXP người chơi | EXP pet | Vật phẩm |
|---|---|---|---|---|---|---|---|
| Cinder Toad Cull | Hunting | Defeat Cinder Toads × 8 | 15 | 700 | 22 % | 15 % | không |
| The Caldera Watch | Exploration | Reach the marked landmark | 15 | 700 | 20 % | không | không |
| Ash and Ember | Hunting | Defeat Salamanders × 10 | 20 | 1000 | 30 % | 20 % | 1 Guardian Emblem |

### Dragon Hunter (Inferno Highlands, Human)

| Quest | Loại | Mục tiêu | Lv cần | Gold | EXP người chơi | EXP pet | Vật phẩm |
|---|---|---|---|---|---|---|---|
| Fuel for the Forge | Gathering | Bring Embers × 10 | 15 | 700 | 20 % | 12 % | không |
| Molten Shells | Boss Challenge | Defeat Magma Beetles (Elite) × 2 | 22 | 1100 | 32 % | 22 % | 1 Guardian Emblem |
| Cindermaw | Boss Challenge | Defeat Cindermaw (Sub-Boss) × 1 | 30 | 2000 | 45 % | 30 % | 1 Elemental Core |
| The Infernal Dragon | Boss Challenge | Defeat the Infernal Dragon (Main Boss) × 1 | 40 | 4000 | 60 % | 40 % | 2 Crystal Essence |

## Phụ lục G. Công thức và hằng số

| Mục | Giá trị |
|---|---|
| EXP lên cấp | 100 × cấp^1,5, làm tròn |
| HP người chơi | 100 + 10 mỗi cấp trên 1 |
| Defense người chơi | 2 + 1 mỗi cấp trên 1, cộng Armor |
| Sát thương người chơi nhận | gốc × lớn hơn của (0,4) và (100 / (100 + Defense)) |
| Sát thương pet nhận | gốc × 100 / (100 + DEF) |
| Tốc độ đi, chạy, bơi | 280, 420, 56 u/giây |
| Bản đồ | 61200 × 61200 u, trại ở 30600, 30600 |
| 1 m trên màn hình | 50 u |
| Biome Shift | 720 giây, báo trước 60, chuyển 6 |
| Tầm cho ăn, tầm hiện gợi ý khi thuần | 120 u, 260 u |
| Tầm nói chuyện NPC | 175 u |
| Tầm mở rương | 112 u |
| Tầm dâng vật phẩm ở bàn thờ | 260 u |
| Tầm đặt công trình | 390 u |
| Pet bất tỉnh | 75 giây |
| Hồi chiêu đổi pet | 15 giây |
| Tự lưu | mỗi 60 giây chơi |
| Bảo vệ sau hồi sinh | 5 giây |

## Phụ lục H. Mẫu báo lỗi

```
Mã tình huống:
Phiên bản: ELYMON v1.1.0 (Windows x64)
Cấu hình máy: Windows, CPU, GPU, RAM, độ phân giải
Cờ đã dùng: --save-dir ...
Trạng thái: cấp người chơi, pet và cấp pet, biome, toạ độ (F3)
Các bước tái hiện:
Kết quả đúng theo tài liệu (ghi số mục):
Kết quả thực tế (chép nguyên văn chữ trên màn hình):
Tần suất: luôn luôn, thỉnh thoảng (x trên y lần), một lần
Ảnh chụp và bản sao thư mục save:
```
