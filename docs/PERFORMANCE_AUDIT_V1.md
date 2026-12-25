# PERFORMANCE_AUDIT_V1.md — ELYMON (chuẩn bị v1.0.0)

Đợt kiểm tra hiệu năng và độ ổn định sau khi nâng cấp đồ hoạ và VFX. Bắt đầu 2026-12-23.
**Trạng thái 2026-12-24: chủ dự án duyệt cả 5 nhóm ("Sửa cả 5 nhóm"); đã sửa, đo lại và review xong, commit `484bf66` theo yêu cầu chủ dự án. Kết quả ở mục 7–10; mục 1–6 là bản phân tích trước khi sửa, giữ nguyên để so.**

Mọi con số là số đo thật (dữ liệu trong `outputs/perf/base/`, git-ignored). Chỗ nào là ước tính thì ghi rõ.
Số đo của bản cũ (tháng 11) nằm ở `docs/PERFORMANCE_BENCHMARK.md`.

## 1. Điều kiện đo

| Mục | Giá trị |
|---|---|
| CPU | Intel Core i7-14650HX, 24 luồng |
| GPU | NVIDIA GeForce RTX 5050 Laptop, driver 595.79, OpenGL 3.3 |
| Nguồn | Cắm sạc |
| Độ phân giải | 1920×1200, toàn màn hình không viền (màn hình laptop) |
| Cài đặt | Bản lưu của chủ dự án: VFX Ultra, Graphics High, MSAA 4x, mọi hiệu ứng bật |
| Chế độ | Không giới hạn FPS, 10 giây mỗi lượt, chạy lần lượt |

Brave, Apple Music và VS Code mở trong lúc đo, nên vài lượt bị nhiễu (xem mục 2).

**Bộ đo** (`include/core/Profiler.h`, `src/core/Profiler.cpp`): đo thời gian CPU từng hệ thống, thời gian GPU từng bước vẽ,
số lệnh vẽ, số lần cấp phát, độ vẽ chồng. Chỉ có khi build với `-DELYMON_PROFILER=ON`; build thường không có dòng nào của nó.
Bản có bộ đo chậm hơn bản thường khoảng 8 %. Cờ đo mới: `--bench-cast <phím> <giây>`, `--bench-quality <giây>`.

## 2. Baseline 12 tình huống

FPS trung bình, 1 % thấp nhất, thời gian khung (ms). "update" = logic game; "render CPU" = chuẩn bị lệnh vẽ; "GPU" = card đồ hoạ.

| Tình huống | FPS TB | 1% low | p50 | p95 | p99 | max | >16,7 ms | update | render CPU | GPU | hạt đỉnh | lệnh vẽ |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1. Khám phá Verdant | 519 | 244 | 1,84 | 2,55 | 3,26 | 8,0 | 0 | 0,22 | 1,69 | 1,70 | 25 | 389 |
| 2. Frozen Tundra | 529 | 271 | 1,82 | 2,39 | 3,16 | 4,9 | 0 | 0,20 | 1,67 | 1,60 | 42 | 393 |
| 2. Shadow Woods | 384 | 174 | 2,31 | 4,35 | 5,28 | 7,1 | 0 | 0,25 | 2,33 | 2,28 | 41 | 482 |
| 2. Golden Dunes | 497 | 227 | 1,89 | 2,86 | 3,87 | 6,4 | 0 | 0,22 | 1,77 | 1,81 | 32 | 248 |
| 2. Azure Coast | 310 | 146 | 3,15 | 5,11 | 6,06 | 9,7 | 0 | 0,36 | 2,83 | 2,91 | 57 | 459 |
| 2. Inferno Highlands | 346 | 158 | 2,40 | 4,86 | 5,74 | 7,7 | 0 | 0,22 | 2,64 | 2,54 | 43 | 355 |
| 3. Chiều tối | 508 | 246 | 1,87 | 2,64 | 3,45 | 6,7 | 0 | 0,23 | 1,71 | 1,72 | 25 | 400 |
| 3. Đêm | 521 | 185 | 1,84 | 2,32 | 2,98 | 53,6 | 2 | 0,19 | 1,71 | 1,51 | 25 | 539 |
| 4. Mưa to | 469 | 166 | 2,00 | 2,80 | 4,16 | 26,3 | 2 | 0,20 | 1,91 | 1,82 | 24 | 548 |
| 4. Giông ban đêm | 223 | 140 | 4,46 | 6,00 | 6,74 | 8,2 | 0 | 0,36 | 4,09 | 4,29 | 24 | 581 |
| 4. Bão tuyết | 462 | 219 | 2,04 | 2,98 | 4,02 | 6,7 | 0 | 0,23 | 1,91 | 2,00 | 41 | 526 |
| 4. Mưa tro | 394 | 203 | 2,44 | 3,38 | 4,31 | 7,0 | 0 | 0,22 | 2,30 | 2,03 | 43 | 360 |
| 5. Bengal Tiger, đủ chiêu mỗi 2 s | 547 | 252 | 1,74 | 2,27 | 3,47 | 6,7 | 0 | 0,19 | 1,62 | 1,65 | 408 | 326 |
| 5. Bengal Tiger đánh 8 thú hoang | 497 | 115 | 1,87 | 2,66 | 4,08 | 54,6 | 4 | 0,20 | 1,78 | 1,70 | 352 | 397 |
| 6. Đổi pet liên tục, chiêu mỗi 1 s | 470 | 102 | 1,94 | 3,03 | 3,79 | 38,2 | 8 | 0,30 | 1,80 | 1,79 | 482 | 318 |
| 7. Phoenix | 466 | 263 | 2,08 | 2,57 | 3,15 | 7,6 | 0 | 0,21 | 1,54 | 1,77 | 563 | 333 |
| 7. Cerberus | 445 | 248 | 2,16 | 2,88 | 3,61 | 5,7 | 0 | 0,23 | 1,59 | 1,78 | 202 | 338 |
| 7. Gargoyle | 456 | 252 | 2,15 | 2,66 | 3,38 | 5,7 | 0 | 0,21 | 1,96 | 1,72 | 180 | 325 |
| 7. World Turtle | 260 | 151 | 3,82 | 4,98 | 5,82 | 8,8 | 0 | 0,27 | 3,12 | 2,95 | 666 | 328 |
| 7. Hydra | 451 | 253 | 2,16 | 2,72 | 3,53 | 4,9 | 0 | 0,22 | 1,95 | 1,83 | 1270 | 348 |
| 7. Raiju | 529 | 271 | 1,82 | 2,37 | 3,12 | 5,5 | 0 | 0,20 | 1,66 | 1,65 | 111 | 348 |
| 8. Infernal Dragon | 366 | 226 | 2,70 | 3,26 | 3,98 | 5,7 | 0 | 0,19 | 2,15 | 2,27 | 631 | 494 |
| 8. Abyssal Kraken | 310 | 128 | 2,92 | 5,41 | 7,08 | 9,2 | 0 | 0,21 | 2,20 | 3,11 | 526 | 701 |
| 9. Sáu Ancient Celestial | 361 | 145 | 2,71 | 3,35 | 4,05 | 54,4 | 2 | 0,15 | 2,20 | 2,21 | 2538 | 538 |
| 10. Cerberus, đêm, giông | 405 | 242 | 2,42 | 2,92 | 3,58 | 5,2 | 0 | 0,21 | 1,86 | 2,11 | 273 | 527 |
| 10. Infernal Dragon, đêm, mưa tro | 365 | 217 | 2,68 | 3,27 | 4,05 | 7,2 | 0 | 0,18 | 2,15 | 2,27 | 626 | 507 |
| 11. Đổi biome (76 s, một lần đổi) | 542 | 72 | 1,64 | 2,24 | 10,03 | 39,5 | 72 | 0,30 | 1,53 | 1,54 | 118 | 411 |
| 12. Low | 530 | 300 | 1,84 | 2,28 | 2,85 | 4,7 | 0 | 0,19 | 1,67 | 1,41 | 57 | 336 |
| 12. Medium | 462 | 226 | 2,08 | 2,71 | 3,63 | 9,6 | 0 | 0,22 | 1,54 | 1,70 | 114 | 340 |
| 12. High | 473 | 261 | 2,05 | 2,59 | 3,20 | 5,0 | 0 | 0,21 | 1,52 | 1,73 | 163 | 332 |
| 12. Ultra | 513 | 242 | 1,88 | 2,35 | 3,32 | 20,2 | 1 | 0,20 | 1,72 | 1,68 | 211 | 338 |
| 12. Đổi mức mỗi giây | 538 | 221 | 1,76 | 2,42 | 3,52 | 7,5 | 0 | 0,20 | 1,64 | 1,62 | 24 | 386 |
| Tự lưu mỗi 3 s | 549 | 184 | 1,72 | 2,35 | 3,15 | 40,9 | 5 | 0,22 | 1,59 | 1,61 | 25 | 397 |

**Đọc bảng này:**
- Trong 12 tình huống, chỉ đổi biome và tự lưu làm khung hình giật thật sự.
- Vài khung ~50 ms ở lượt Đêm, Mưa to, Tiger đánh thú và Celestial nằm ở bước đưa hình ra màn hình, lúc GPU gần như rảnh.
  Lượt Đêm và Tiger đo lại trên Release thường (2 lần mỗi cảnh) thì chậm nhất chỉ 3,8–6,2 ms, nên coi là nhiễu từ máy. Mưa to và Celestial chưa đo lại.
- Azure Coast và giông đêm trong bảng cũng bị nhiễu: đo lại trên Release thường được 480 và 498 FPS.
- Tình huống 6: game chỉ có **một** pet hoạt động nên không có cảnh nhiều pet cùng đánh. Thay bằng đổi qua các pet liên tục. Khung 38 ms ở đó là lúc VFX Lab dựng lại sân tập (chỉ có khi phát triển); đổi pet thật trong game chậm nhất 6,8 ms.
- Đổi biome bị ép bằng cờ dev có khung 483 ms vì bỏ qua phút cảnh báo dùng để chuẩn bị. Người chơi không gặp; dùng số "đổi biome tự nhiên".

### Bản Release thường (không có bộ đo)

| Cảnh | FPS TB | p99 | max |
|---|---|---|---|
| Khám phá Verdant | 604 | 3,1 | 7,0 |
| Azure Coast | 480 | 3,4 | 4,8 |
| Giông ban đêm | 498 | 3,3 | 4,7 |
| Đêm (2 lần) | 560 / 581 | 3,3 / 2,7 | 5,4 / 6,2 |
| Bengal Tiger đánh thú (2 lần) | 564 / 561 | 2,7 / 2,4 | 5,9 / 3,8 |

### Thời gian đi đâu trong một khung bình thường (khám phá Verdant, 1,9 ms)

- Logic game: 0,22 ms. AI thú 0,06, đơn vị 0,05, vật thể khai thác 0,04, va chạm 0,03, hạt 0,01.
- Chuẩn bị vẽ: 1,69 ms, trong đó **HUD 0,75 ms**, minimap 0,07, cây cỏ 0,17.
- GPU: 1,70 ms. Mặt đất 0,56, chép hình (MSAA) 0,45, hậu kỳ 0,32, bloom 0,07.
- 389 lệnh vẽ, 72 lần đổi shader, mỗi điểm ảnh bị vẽ khoảng 4 lần.

Tắt hết ánh sáng, bloom, sương, hậu kỳ, thời tiết (Cerberus ban đêm) chỉ giảm GPU từ 1,68 xuống 1,07 ms. Trên máy này đồ hoạ mới không phải chỗ nghẽn.

## 3. Bộ nhớ và tài nguyên

- **Không thấy rò rỉ.** 60 lần đổi biome liên tiếp (chạy không cửa sổ): 223 → 234 MB ở lần thứ 10, rồi đứng quanh 236–239 MB tới lần 60; số thú không tăng.
- Đổi pet và tung chiêu liên tục 2 phút: bộ nhớ đứng yên ở 2105 MB trong 50 giây cuối.
- Hạt: đỉnh 2538 trên bể 3000 chỗ, về 0 khi hết chiêu. Riêng cảnh sáu Ancient Celestial có **609 hạt bị cắt sớm** (vấn đề số 7); mọi cảnh khác là 0.
- Texture, shader, render target: đọc mã thấy mọi chỗ tạo đều có chỗ giải phóng; không tạo gì trong lúc chơi, trừ khi đổi cỡ cửa sổ hoặc mức đồ hoạ. Ngoại lệ là một shader nhỏ của icon chiêu, sống tới khi đóng game (không tăng).
- **RAM lớn:** ~2,1 GB cấp phát, ~0,9 GB thực dùng. Tăng khi nạp: hình ảnh ~980 MB (texture 684 MB), âm thanh ~455 MB, thế giới ~200 MB, renderer ~210 MB. Bộ nhớ GPU lúc chơi cao hơn lúc không chơi khoảng 1,2–1,8 GB (số của cả máy).

## 4. Vấn đề tìm thấy

| # | Mức | Vấn đề | Bằng chứng |
|---|---|---|---|
| 1 | **Cao** | Đổi biome làm chậm mọi khung trong 6 giây | ~10 ms mỗi khung cho riêng `World::UpdateShift` (470 khung); 72 khung > 16,7 ms; đầu chuyển +22 ms, cuối chuyển +37 ms |
| 2 | **Cao** | Cửa sổ "Không phản hồi" lúc mở game | Nạp 16–22 s; Windows báo treo từ khoảng giây thứ 5–7 cho tới khi vào game |
| 3 | **Trung bình** | Tự lưu làm khựng một khung mỗi 60 giây | 26–41 ms mỗi lần; chụp dữ liệu 2,4 ms, ghi và kiểm tra file ~25 ms trên luồng chính |
| 4 | **Trung bình** | HUD là phần CPU lớn nhất của mọi khung | 0,5–0,8 ms, 118 lệnh vẽ, có mặt ở mọi cảnh |
| 5 | **Thấp** | Nguy cơ hỏng khi mở save có seed bản đồ khác | Đọc mã: `Game::ApplyLoadedSave` dựng lại thế giới mà không chờ hai luồng nền còn đọc nó. Seed hiện cố định nên chưa xảy ra |
| 6 | **Thấp** | Đất vỡ của World Turtle tính lại từng mảng mỗi khung | 1,4 ms CPU khi tung R mỗi 2 s trong Lab; chơi thật có hồi chiêu nên nhẹ hơn |
| 7 | **Thấp** | Hạt bị cắt sớm khi rất đông | 609 hạt mất trước khi hết đời ở cảnh sáu Ancient Celestial, dù bể chưa đầy: `EffectsSystem::NextSlot` lấy chỗ kế tiếp mà không xem chỗ đó còn dùng không |

**Nguyên nhân số 1:** mỗi khung, game tính lại tiến độ chuyển của khoảng 420 nghìn vật thể (cũ và mới) trên cả bản đồ, kể cả nơi rất xa.
Thêm vào đó mỗi vật cản mới được so với từng con trong ~6000 con thú (1,5 tỉ phép so trong một lần chuyển).

**Nguyên nhân số 2:** 1648 hình được vẽ lúc mở game (~13 s) trên một luồng, rồi mới tới âm thanh (2,6 s) và thế giới (1,6 s); suốt lúc đó cửa sổ không trả lời Windows.
Chạy exe có cửa sổ dòng lệnh thì chậm thêm ~12 s vì in khoảng 14 nghìn dòng log (bản đóng gói không có cửa sổ này).

**Không phải vấn đề:** hạt, đèn, bloom, sương, AI boss và Celestial, va chạm. Không có lý do để giảm chất lượng hình ảnh.

## 5. Kế hoạch sửa (đã duyệt 2026-12-24)

Không nhóm nào đổi sát thương, hồi chiêu, AI, va chạm, tỉ lệ rơi, định dạng save hay chất lượng hình. Sau mỗi nhóm: build, chạy hết test, đo lại.

| Nhóm | Làm gì | File chính | Tác động dự kiến | Rủi ro |
|---|---|---|---|---|
| **A. Đổi biome** (#1) | Tính sẵn thời điểm chuyển của từng vật thể trên luồng nền; mỗi khung chỉ xử lý những vật đang chuyển. So vật cản với thú ở gần thay vì cả 6000 con. Chuẩn bị lưới trước; chia việc cuối chuyển ra vài khung | `World`, `Terrain`, `GameSession` | ~10 ms → dưới 1 ms mỗi khung; hai cú giật 22 và 37 ms → khoảng 5–10 ms (ước tính) | Trung bình: đụng logic chuyển biome. Thêm test so từng vật thể giữa cách cũ và cách mới |
| **B. Tự lưu** (#3) | Chụp dữ liệu trên luồng chính, ghi file trên luồng nền. Lưu tay, lưu khi chết và khi thoát vẫn chờ ghi xong | `SaveManager`, `Game` | ~27 ms → ~3 ms | Trung bình: phải chắc không mất save. Giữ nguyên cách ghi an toàn và bản `.bak`; test lưu dồn dập và thoát giữa lúc ghi |
| **C. Mở game** (#2) | Trả lời Windows và vẽ thanh tiến độ trong lúc nạp. Ghép, thu nhỏ hình trên nhiều luồng; dựng âm và thế giới song song với hình | `AssetManager`, `SkillIcons`, `SvgLite`, `AudioSystem`, `Game` | Hết "Không phản hồi"; ~19 s → khoảng 10–12 s (ước tính) | Thấp–trung bình: hình phải giống hệt. So từng điểm ảnh của 1648 hình trước và sau |
| **D. HUD** (#4) | Tính sẵn đường tròn, góc bo và vị trí chữ thay vì tính lại mỗi khung; hình vẽ ra như cũ | `ui/UI`, `ui/SkillSlot`, `Minimap` | 0,75 ms → khoảng 0,3–0,4 ms (ước tính) | Thấp: so ảnh chụp trước và sau |
| **E. Hai lỗi nhỏ** (#5, #7) | Chờ hai luồng nền xong rồi mới dựng lại thế giới. Hạt mới tìm chỗ trống trước, chỉ ghi đè khi bể đầy | `Game`, `GameSession`, `EffectsSystem` | Bỏ một nguy cơ hỏng; hạt sống đủ đời | Rất thấp |

Thứ tự: E → A → B → C → D.

**Để lại, không sửa đợt này:** số 6 (chỉ đáng kể trong Lab), RAM 2,1 GB. Giảm RAM mạnh cần hạ độ nét texture hoặc nén âm, tức là đụng chất lượng.

## 6. Chưa đo được

- **Máy yếu, GPU tích hợp:** thử ép game chạy bằng Intel UHD nhưng Windows vẫn dùng card NVIDIA. Chủ dự án có thể thử: Windows Settings > System > Display > Graphics, thêm `ELYMON.exe`, chọn Power saving.
- **Phiên rất dài (hàng giờ) có cửa sổ:** mới chạy tối đa 2,5 phút mỗi lượt có hình, và 60 lần đổi biome không hình.
- **Alt-tab, toàn màn hình, đổi cỡ cửa sổ, lưu và mở save nhiều lần, chết và hồi sinh:** thuộc bước kiểm tra độ ổn định sau khi sửa.
- **Âm thanh:** Bên triển khai không nghe được.

## 7. Đã sửa gì

| Nhóm | Thay đổi | Kiểm chứng riêng |
|---|---|---|
| **E** | Hạt mới lấy chỗ trống, chỉ ghi đè khi bể 3000 chỗ đầy thật. Mở save chờ hai luồng nền xong rồi mới dựng lại thế giới. Minimap bỏ bản vẽ dở khi có bản mới | Test mới cho bể hạt |
| **A** | Mỗi khung chỉ xử lý vật thể mà sóng chuyển biome đang đi qua, thay vì cả ~420 nghìn. Vật cản so với thú theo dải ở gần. Lưới không gian không cấp phát theo từng vật. Việc đầu và cuối chuyển chia ra vài khung | Test mới so từng vật thể với cách cũ qua hai lần chuyển. Ảnh 7 thời điểm trong lúc chuyển giống bản cũ từng điểm ảnh, trừ một: ngay sau khi chuyển xong, thú rời đi và một pha lê mờ dần trễ 1–2 khung |
| **B** | Tự lưu 60 giây ghi file trên luồng nền. Lưu tay, lưu khi chết, thoát, mở save đều chờ lượt ghi trước xong. Vẫn ghi an toàn và giữ `.bak`, định dạng save không đổi | Test mới: lưu dồn dập, thoát giữa lúc ghi, thư mục hỏng |
| **C** | Ghép, thu nhỏ, làm sạch viền hình chạy trên luồng phụ; âm thanh và thế giới dựng song song. Có thanh tiến độ, cửa sổ trả lời Windows suốt lúc nạp. Bớt ~14 nghìn dòng log | 1648 hình và atlas VFX giống bản cũ từng byte |
| **D** | Chữ có viền tính vị trí một lần thay vì 9–17 lần; góc bo dùng bảng sin/cos tính sẵn | 560 trường hợp chữ và 960 trường hợp góc bo so từng điểm ảnh; ảnh chụp HUD và túi đồ giống bản cũ, trừ số FPS |

Nhóm D: với MSAA, 28 trong 960 trường hợp góc bo lệch vài điểm ảnh. Nguyên nhân là raylib lấy mẫu màu lệch ra ngoài ô trắng ở mảnh rất nhỏ;
khi cho cả hai dùng texture trắng thuần thì 960/960 giống hệt.

Quét cooldown trên ô chiêu (có trong phân tích ban đầu) chỉ tốn ~0,03 ms nên để nguyên.

## 8. Trước và sau

Cùng bộ đo, cùng kịch bản, cùng máy. **Đọc FPS cẩn thận:** lượt "trước" có vài cảnh bị ứng dụng khác làm nhiễu (Azure Coast, giông đêm, các khung ~50 ms),
nên phần tăng FPS trong bảng lớn hơn tác dụng thật. Khi chạy bản cũ và bản mới sát nhau cùng lúc, cùng cảnh: khám phá 621 → 723 FPS (+16 %), Red Fox đánh nhau 513 → 584 (+14 %).
Bảng đo trước khi sửa ba điểm nhẹ của phần review (mục 9); ba điểm đó không đụng tới phần chạy mỗi khung.

| Tình huống | FPS TB | 1% low | p99 (ms) | max (ms) | >16,7 ms | HUD (ms) | hạt bị cắt |
|---|---|---|---|---|---|---|---|
| 1. Khám phá Verdant | 519 → 639 | 244 → 292 | 3,3 → 3,0 | 8,0 → 5,0 | 0 → 0 | 0,75 → 0,47 | 0 → 0 |
| 2. Frozen Tundra | 529 → 679 | 271 → 301 | 3,2 → 2,9 | 4,9 → 4,1 | 0 → 0 | 0,73 → 0,45 | 0 → 0 |
| 2. Shadow Woods | 384 → 601 | 174 → 370 | 5,3 → 2,4 | 7,1 → 3,5 | 0 → 0 | 0,79 → 0,45 | 0 → 0 |
| 2. Golden Dunes | 497 → 622 | 227 → 420 | 3,9 → 2,2 | 6,4 → 3,3 | 0 → 0 | 0,76 → 0,44 | 0 → 0 |
| 2. Azure Coast | 310 → 541 | 146 → 358 | 6,1 → 2,6 | 9,7 → 4,0 | 0 → 0 | 0,87 → 0,46 | 0 → 0 |
| 2. Inferno Highlands | 346 → 549 | 158 → 357 | 5,7 → 2,4 | 7,7 → 5,3 | 0 → 0 | 0,75 → 0,45 | 0 → 0 |
| 3. Chiều tối | 508 → 719 | 246 → 462 | 3,5 → 1,9 | 6,7 → 3,4 | 0 → 0 | 0,73 → 0,44 | 0 → 0 |
| 3. Đêm | 521 → 678 | 185 → 463 | 3,0 → 1,9 | 53,6 → 3,2 | 2 → 0 | 0,70 → 0,43 | 0 → 0 |
| 4. Mưa to | 469 → 551 | 166 → 364 | 4,2 → 2,4 | 26,3 → 4,5 | 2 → 0 | 0,71 → 0,47 | 0 → 0 |
| 4. Giông ban đêm | 223 → 551 | 140 → 384 | 6,7 → 2,4 | 8,2 → 4,0 | 0 → 0 | 0,80 → 0,47 | 0 → 0 |
| 4. Bão tuyết | 462 → 525 | 219 → 350 | 4,0 → 2,7 | 6,7 → 5,7 | 0 → 0 | 0,78 → 0,44 | 0 → 0 |
| 4. Mưa tro | 394 → 537 | 203 → 335 | 4,3 → 2,6 | 7,0 → 4,0 | 0 → 0 | 0,76 → 0,44 | 0 → 0 |
| 5. Bengal Tiger, đủ chiêu mỗi 2 s | 547 → 708 | 252 → 451 | 3,5 → 1,9 | 6,7 → 3,6 | 0 → 0 | 0,59 → 0,38 | 0 → 0 |
| 5. Bengal Tiger đánh 8 thú hoang | 497 → 667 | 115 → 436 | 4,1 → 2,0 | 54,6 → 3,1 | 4 → 0 | 0,72 → 0,44 | 0 → 0 |
| 6. Đổi pet liên tục, chiêu mỗi 1 s | 470 → 668 | 102 → 135 | 3,8 → 2,5 | 38,2 → 34,2 | 8 → 11 | 0,63 → 0,39 | 0 → 0 |
| 7. Phoenix | 466 → 587 | 263 → 383 | 3,1 → 2,3 | 7,6 → 3,8 | 0 → 0 | 0,51 → 0,39 | 0 → 0 |
| 7. Cerberus | 445 → 606 | 248 → 375 | 3,6 → 2,5 | 5,7 → 4,2 | 0 → 0 | 0,52 → 0,38 | 0 → 0 |
| 7. Gargoyle | 456 → 614 | 252 → 353 | 3,4 → 2,4 | 5,7 → 4,2 | 0 → 0 | 0,58 → 0,37 | 0 → 0 |
| 7. World Turtle | 260 → 337 | 151 → 200 | 5,8 → 4,5 | 8,8 → 6,9 | 0 → 0 | 0,56 → 0,40 | 0 → 0 |
| 7. Hydra | 451 → 569 | 253 → 358 | 3,5 → 2,4 | 4,9 → 4,6 | 0 → 0 | 0,59 → 0,38 | 0 → 0 |
| 7. Raiju | 529 → 699 | 271 → 456 | 3,1 → 1,9 | 5,5 → 3,6 | 0 → 0 | 0,58 → 0,38 | 0 → 0 |
| 8. Infernal Dragon | 366 → 531 | 226 → 357 | 4,0 → 2,5 | 5,7 → 4,4 | 0 → 0 | 0,71 → 0,45 | 0 → 0 |
| 8. Abyssal Kraken | 310 → 400 | 128 → 294 | 7,1 → 3,1 | 9,2 → 5,0 | 0 → 0 | 0,72 → 0,45 | 0 → 0 |
| 9. Sáu Ancient Celestial | 361 → 469 | 145 → 318 | 4,0 → 2,9 | 54,4 → 4,7 | 2 → 0 | 0,76 → 0,48 | 609 → 0 |
| 10. Cerberus, đêm, giông | 405 → 454 | 242 → 321 | 3,6 → 2,9 | 5,2 → 4,5 | 0 → 0 | 0,51 → 0,36 | 0 → 0 |
| 10. Infernal Dragon, đêm, mưa tro | 365 → 452 | 217 → 290 | 4,0 → 3,1 | 7,2 → 6,3 | 0 → 0 | 0,71 → 0,45 | 0 → 0 |
| 11. Đổi biome (76 s, một lần đổi) | 542 → 699 | 72 → 451 | 10,0 → 1,9 | 39,5 → 9,9 | 72 → 0 | 0,62 → 0,41 | 0 → 0 |
| 12. Low | 530 → 751 | 300 → 478 | 2,9 → 1,9 | 4,7 → 2,7 | 0 → 0 | 0,58 → 0,37 | 0 → 0 |
| 12. Medium | 462 → 644 | 226 → 413 | 3,6 → 2,1 | 9,6 → 4,0 | 0 → 0 | 0,51 → 0,38 | 0 → 0 |
| 12. High | 473 → 630 | 261 → 424 | 3,2 → 2,1 | 5,0 → 4,2 | 0 → 0 | 0,51 → 0,39 | 0 → 0 |
| 12. Ultra | 513 → 618 | 242 → 385 | 3,3 → 2,2 | 20,2 → 4,1 | 1 → 0 | 0,59 → 0,38 | 0 → 0 |
| 12. Đổi mức mỗi giây | 538 → 722 | 221 → 376 | 3,5 → 1,9 | 7,5 → 6,3 | 0 → 0 | 0,73 → 0,44 | 0 → 0 |
| Tự lưu mỗi 3 s | 549 → 726 | 184 → 465 | 3,1 → 1,8 | 40,9 → 4,0 | 5 → 0 | 0,69 → 0,43 | 0 → 0 |

| Việc | Trước | Sau |
|---|---|---|
| Mỗi khung trong 6 s đổi biome (logic) | ~10 ms | 0,4–0,6 ms, cao nhất ~2,5 ms |
| Khung chậm nhất khi đổi biome tự nhiên | 39,5 ms | 9,9 ms |
| Khung chậm nhất khi tự lưu | 40,9 ms | 4,0 ms |
| Nạp game (sau khi cửa sổ mở, log ghi ra file) | 13,2 s | 5,6 s |
| Cửa sổ bị Windows báo treo khi nạp | từ giây 5–7 tới hết | 0 lần trong 57 lần hỏi |
| HUD mỗi khung | 0,5–0,9 ms | 0,36–0,48 ms |
| Hạt bị cắt sớm (sáu Ancient Celestial) | 609 | 0 |
| RAM cấp phát | ~2,1 GB | ~2,3 GB |

**RAM tăng ~200 MB:** driver NVIDIA giữ thêm bộ đệm khi game vẽ màn hình nạp giữa lúc tạo texture. Đã thử tắt từng phần: không vẽ khung nào lúc nạp thì về 2,1 GB,
còn số khung vẽ (3 tới 30 khung/giây) không ảnh hưởng. Đây là một lần lúc mở game, không tăng theo thời gian.

## 9. Kiểm tra độ ổn định

- **Test:** Release và Debug mỗi bản 3148 checks, 0 lỗi (trước đợt này 2790). Chạy lại toàn bộ ở bản có UBSan và kiểm tra chỉ số mảng (`build/qa`): 3148 checks, 0 lỗi. AddressSanitizer không có trên MinGW.
- **Bộ nhớ:** 150 giây chơi có hình, khoảng 8 lần đổi biome, tung chiêu mỗi giây: 2314 MB ở giây thứ 10, 2254 MB ở giây 142. 100 giây đổi pet liên tục: đứng yên 2268–2272 MB. 60 lần đổi biome không cửa sổ: 233,9 MB ở lần thứ 10, 30 và 60; số thú không đổi.
- **Cửa sổ** (đang đánh nhau): thu nhỏ và mở lại 4 lần, F11 6 lần, 25 lần đổi cỡ: không treo, không crash, RAM không tăng dần. Ba trong 6 lần F11 có một khung 52–60 ms (tạo lại các bộ đệm vẽ), các lần đổi cỡ thì không.
- **Trong game:** người chơi chết, Sub-Boss bị hạ, đổi biome giữa trận, tự lưu mỗi 0,5 giây rồi Continue 3 lần (43 lần lưu, 3 lần mở, không lỗi). Save thật và cài đặt không bị đụng.
- **Review độc lập** (chỉ đọc mã): không có lỗi nặng hay trung bình, bốn điểm nhẹ. Đã sửa ba: cờ đo có thể ghi vào cài đặt và save thật; Sub-Boss hoặc bàn thờ có thể hoạt động sớm hai khung trước khi đổi biome xong; đổi hàm ghi log lúc luồng phụ đang chạy. Để lại một: file PNG thay thế đọc được nhưng card đồ hoạ từ chối thì hiện ô báo thiếu hình thay vì hình vẽ sẵn (hiện không có file PNG nào).

## 10. Còn lại

- **Chưa đo được:** máy yếu và GPU tích hợp; phiên chơi nhiều giờ. Âm thanh bên triển khai không nghe được: âm giờ nạp trên luồng phụ, công thức và thứ tự tạo không đổi, nhưng cần người nghe lại.
- **Biết nhưng để nguyên:** RAM 2,3 GB; đất vỡ của World Turtle (337 FPS khi tung R mỗi 2 giây trong Lab); đóng cửa sổ giữa lúc nạp thì game nạp xong mới thoát (tối đa ~5 s).
- **Ép đổi biome bằng cờ dev** vẫn có hai khung chậm: 173 ms lúc bắt đầu (chờ dựng bố cục mới) và 441 ms lúc kết thúc (vẽ lại minimap ngay trên luồng chính). Cờ này bỏ qua phút cảnh báo, là lúc game chuẩn bị sẵn cả hai trên luồng phụ. Theo mã, người chơi chỉ gặp nếu Continue một save lưu đúng khoảng nửa giây cuối trước khi đổi biome.

**Cần chủ dự án thử bằng tay:**
1. Mở game: thanh tiến độ, thời gian nạp trên máy thật, nghe nhạc nền và vài âm chiêu.
2. Chơi qua một lần đổi biome thật (chờ hết 12 phút), nhất là lúc đang đánh nhau hoặc đứng cạnh công trình.
3. Lưu tay, thoát, Continue; chết rồi hồi sinh; Alt-Tab và F11 giữa trận.
4. Mở đóng Shop, túi đồ, bản đồ, Pet Collection, Settings; nhìn chữ và góc bo có gì lạ không.
5. Nếu có máy yếu hơn hoặc máy chỉ có Intel/AMD tích hợp: chơi 10 phút, ghi lại FPS.
6. Một phiên 1–2 giờ, xem RAM trong Task Manager có tăng dần không.

**Đánh giá:** các vấn đề nặng tìm thấy đã hết trên máy này; đủ điều kiện chuyển sang Final Gameplay QA. Điểm chưa chắc lớn nhất là máy yếu, vì chưa đo được.
