# SAVE_SYSTEM.md — Hệ thống Save/Load cho bản demo (Phase 4C-3, 2026-12-01)

Bản tối thiểu cho playable demo: **một save slot**. Thực hiện đúng hướng Save Foundation đã chốt ở
`docs/PHASE_4_PLAN.md` §14.2 (định dạng có version, ghi an toàn file tạm → thay thế, giữ `.bak`, file không
tương thích đổi tên chứ không xoá). Trước lượt này dự án chưa có SaveManager nào (chỉ có `saves/settings.json`),
nên `core/SaveManager` là module mới, dùng lại nlohmann JSON và cách ghi tạm của `GameSettings`.

## 1. Vị trí file

- `%LOCALAPPDATA%\ELYMON\slot1.json` (Windows; đọc biến môi trường bằng API Unicode nên tên user có dấu vẫn
  chạy). Không có `LOCALAPPDATA` → `<thư mục game>/saves/`.
- `slot1.json.bak` — save hợp lệ gần nhất trước lần ghi cuối.
- `slot1.corrupt.json` / `slot1.incompatible.json` — file hỏng / của bản mới hơn, được dời sang bên, **không xoá**.
- `settings.json`: từ v1.0.0 nằm cùng thư mục với save (trước là `saves/settings.json` cạnh game). Khi chỗ mới chưa có file, game đọc file ở chỗ cũ; lần lưu tiếp theo (đóng Settings hoặc thoát game) ghi sang chỗ mới, file cũ giữ nguyên. Chạy với `--save-dir` thì settings cũng nằm trong thư mục đó.

## 2. Định dạng

```json
{ "format": "elymon-save", "version": 4, "savedAt": "2026-12-02 11:38:02",
  "checksum": "<FNV-1a 64 của data>", "data": { ... } }
```

`data`:

| Khoá | Nội dung |
|---|---|
| `world` | `seed`, `rotationIndex`, `phase` (calm/warning/shifting), `secondsToShift`, `discovered` (bitmask biome), `explored` (sương mù World Map, run-length) |
| `player` | `name`, `level`, `experience`, `hp`, `x`, `y`, `gold`, `selectedSlot`, `deaths`, `dead` |
| `inventory` | `[ô, "item", số lượng]` cho 81 ô (hotbar 0–8 + ba lô 9–80; trước 2026-12-26 là 33 ô, save cũ mở được, ô mới trống). Công cụ nằm trong túi = trang bị |
| `pet` | `id`, `level`, `experience`, `hp`, `ranks` [Q,E,F,R], `knockedOutFor` (hoặc `null`). Từ v4 thêm `cooldowns` [4], `cooldownTotals` [4], `origin` (`starter`/`tamed`), `evolution` (`basic`/`awakened`) |
| `collection` | Từ v3, mỗi loài đã sở hữu có một bản ghi cùng các thuộc tính của `pet`. Pet đồng hành được đồng bộ khi lưu. Với v1/v2, dùng bản ghi pet đồng hành để khởi tạo bộ sưu tập. |
| `petSwitchCooldown` | Từ v4: số giây còn lại trước khi đổi pet tiếp (0–15, giá trị lớn hơn bị kẹp về 15) |
| `buildings` | `id`, `kind`, `x`, `y`, `hp`; Windmill thêm `millSeconds`; Chest thêm `contents` |
| `bags` | túi đồ trên đất: `x`, `y`, `life`, `items` |
| `death` | chỉ khi `dead`: báo cáo Death Screen (đồ đã mất — chỉ để hiển thị, không bao giờ trả lại) |

Skill Points không lưu riêng: = điểm theo level − rank đã nâng (tính lại khi load).

## 3. Quy tắc

- **Auto-save** mỗi 60 s thời gian chơi (chỉ khi đang ở Playing; Pause, menu, Death Screen dừng đồng hồ). Từ 2026-12-24
  dữ liệu được chụp trên luồng chính, còn ghi file chạy trên luồng nền (`SaveManager::WriteLater`) nên không làm khựng
  khung hình. Mọi lần lưu khác, load, `HasSave` và việc đóng game đều chờ lượt ghi đó xong trước; kết quả (kể cả lỗi) vẫn
  được báo như cũ.
- **Pause Menu**: Resume Game, **Save Game**, Crafting, Settings, **Save & Return to Menu**.
- **Main Menu**: **Continue** bật khi có save hợp lệ (hoặc backup hợp lệ). **New Game** khi đã có save → hộp
  "Start a New Game?" (mặc định chọn Cancel). Vào game mới là ghi save mới ngay (save cũ thành `.bak`).
- **Death Screen**: nút **SAVE GAME & RETURN TO MENU** đã mở. Ngoài ra game **tự lưu ngay sau khi chết** (sau
  hình phạt): tắt game lúc đang ở Death Screen rồi Continue vẫn là Lv 1 / Gold 0 / chỉ còn nỏ táo, Death Screen
  hiện lại, chỉ còn Respawn.
- Đóng cửa sổ khi đang trong một lượt chơi cũng lưu (Continue bắt đầu đúng chỗ đó).
- Load không có thời gian trôi: Windmill giữ đúng tiến độ `millSeconds` (không có thu nhập khi game đóng),
  đồng hồ xoay biome tiếp tục từ thời gian còn lại.
- Lưu giữa lúc đang xoay biome: index đã tăng → load vào bố cục đích, trạng thái calm, đếm lại 12 phút. Lưu trong
  phút cảnh báo: load với thời gian còn lại, cảnh báo bật lại ngay frame đầu (bố cục chuẩn bị lại trên luồng phụ).
- Cooldown skill của pet được lưu từ v4. Khi lưu giữa lúc tụ R, lượt tụ được ghi như bị ngắt.
- Thú hoang, tài nguyên đang cạn, hạt/animation, status không lưu: thú sinh lại mới theo bố cục.
- Lượt dev (`--quickstart`, `--vfx-lab`, `--shot`, `--bench-*`) **không bao giờ ghi save thật**; Save Game bị khoá
  với tooltip "Saving is off in this test run.". Muốn test save trong lượt dev: `--save-dir <thư mục>`.

## 4. An toàn dữ liệu

- Ghi nguyên tử: viết `slot1.json.tmp` → đọc lại so từng byte → file chính hiện tại (nếu còn hợp lệ) chép sang
  `.bak` → `MoveFileExW(REPLACE_EXISTING | WRITE_THROUGH)` thay file chính. Mất điện giữa chừng không bao giờ để
  lại file chính dở dang.
- Kiểm tra khi load: JSON hợp lệ, `format`, `version` (1–4), checksum. Checksum sai (file
  hỏng hoặc bị sửa tay) → dời sang `slot1.corrupt.json`, nạp `.bak` + thông báo trong game. Không có backup hợp lệ
  → thông báo ở Main Menu, Continue khoá.
- Kiểm tra nội dung trước khi áp dụng (`GameSession::RestoreSave`): đọc hết vào biến tạm, chỉ áp dụng khi toàn bộ
  hợp lệ → save lỗi không bao giờ nạp nửa vời. Từ chối: item lạ, stack vượt giới hạn, hai stack chung một ô, id
  công trình lặp, vượt giới hạn số công trình, công trình ngoài bản đồ / đã vỡ, rương có ô ngoài 16, công trình
  không phải rương mà có đồ, pet lạ, level ngoài khoảng, seed khác thế giới. Rank pet được áp lại qua luật nâng
  cấp thường (save không thể chứa rank vượt level). Nếu nội dung file chính hỏng mà vỏ hợp lệ → thử `.bak`.
- Không nhân đôi: load thay **toàn bộ** lượt chơi (StartNewRun sạch rồi mới áp dụng) — load lại nhiều lần không
  làm tăng công trình, item, Gold. Đồ chỉ có ở một nơi: túi, rương, hoặc túi đồ trên đất.
- Seed khác thế giới hiện tại → game dựng lại thế giới theo seed của save rồi mới khôi phục.

## 5. Mã nguồn

- `include/core/SaveManager.h`, `src/core/SaveManager.cpp` — file, version, checksum, ghi nguyên tử, backup,
  dời file lỗi. Không biết gì về gameplay.
- `src/core/SessionSave.cpp` — `GameSession::CaptureSave / RestoreSave / SavedWorldSeed`.
- `Player::RestoreProgress`, `Pet::RestoreProgress` — khôi phục chính xác level/EXP/HP (và rank, KO).
- `src/core/Game.cpp` — `SavingAllowed`, `SaveGameNow`, `ContinueGame`, `ApplyLoadedSave`, `EnterLoadedRun`,
  auto-save, lưu khi chết và khi đóng cửa sổ.
- UI: `ui/PauseMenu` (5 nút), `ui/MainMenu` (hộp xác nhận New Game, dòng thông báo), `ui/DeathScreen` (mở nút lưu).
- Cờ dev: `--save-dir DIR`, `--continue`, `--save-at-frame N`, `--autosave-seconds S`, `--open-pause`,
  `--confirm-new-game`.

## 6. Hạn chế còn tồn tại

- Một slot, không có màn chọn slot / tên save / thời gian chơi.
- Không lưu: trạng thái từng con thú, node tài nguyên đang cạn/hồi, tên đang bay, status,
  thời gian bảo vệ sau hồi sinh. Mỗi lần load thú hoang sinh lại đầy đủ (có thể "farm" tổ bằng cách load lại).
- Lưu tay, lưu khi chết và khi thoát vẫn ghi trên main thread (file ~200 KB, ~25 ms). Chưa đo thời gian Continue; load khi có
  công trình hoặc bố cục ≠ 0 dựng lại sinh thái của bố cục đó (một lần BuildEcology đồng bộ, có thể khựng ngắn).
- 4F ghi v4: các khoá mới đều tùy chọn khi đọc. Thiếu thì cooldown = 0, pet đầu bộ sưu tập là starter, các pet khác là tamed, `petSwitchCooldown` = 0. Bản cũ hơn từ chối v4 và dời file sang bên (không xóa), nên thử migration phải dùng bản sao.
- 4D ghi v2 để bản demo cũ nhận diện save có thể chứa `healing_salve`. Save v1 dùng cùng cấu trúc Gold và ô đồ, đọc trực tiếp.
- 4G ghi v5: khoá `bosses` tùy chọn (thời gian sinh lại, số lần hạ, Main Boss đang được triệu hồi). Thiếu thì Brambleback sẵn sàng. Lưu giữa trận Main Boss: Continue trả lại Heartseed, trận không tiếp tục. Đọc v1–v4.
- Mythical là pet riêng (2026-12-28, bản 1.1.0), vẫn v5: `collection` có bản ghi `phoenix`, `yeti`... bên cạnh pet gốc. Save tới 1.0.2 ghi Mythical bằng `evolution: "mythical"` trên bản ghi pet gốc; khi đọc, bản ghi đó tách thành Mythical và pet gốc (`OldMythicalId` trong `src/core/SessionSave.cpp`).
- Bestiary (2026-12-27), vẫn v5: khoá `bestiary` tùy chọn = `{"wild": {"wolf": 12, "rabbit": 0}, "met": ["brambleback"]}`: loài đã thấy kèm số con đã hạ, và boss / Celestial đã gặp. Pet đã có, đã tiến hoá, số lần hạ boss lấy từ `collection` và `bosses`, không lưu lần hai. Thiếu khoá thì bắt đầu trống; khoá hỏng thì từ chối cả save (thử `.bak`); id lạ được giữ lại nhưng không tính. Bản game cũ mở được save này nhưng lưu lại thì mất khoá.
