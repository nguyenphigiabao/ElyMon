# RELEASE_PACKAGING.md — Đóng gói bản phát hành Windows x64: một file `.exe` duy nhất (từ v1.0.0, 2026-12-27)

Kế hoạch và lý do chọn cách này: `docs/SINGLE_EXE_PLAN.md`. Bản v0.4.0-alpha là thư mục + ZIP kèm DLL, `data/`, `assets/`; cách đó không còn dùng.

## Lệnh

```
bash tools/package_release.sh                 # build, chạy test, kiểm tra, ra file phát hành
bash tools/package_release.sh --suffix beta   # thêm hậu tố, ví dụ bản thử
bash tools/package_release.sh --skip-tests    # bỏ bộ test (chỉ khi thử script)
```

Chạy từ shell có toolchain MSYS2 UCRT64 trên PATH (gcc, cmake, ninja, objdump), như build thường.
Phiên bản lấy từ `project(ELYMON VERSION x.y.z)` trong `CMakeLists.txt` + `ELYMON_VERSION_SUFFIX` (mặc định trống);
chuỗi này hiện ở góc Main Menu. Bản sau: tăng VERSION, sửa số phiên bản trong `tools/release/README.txt`, rồi chạy lại script.

Kết quả: `dist/ELYMON-v<VERSION>/ELYMON-v<VERSION>-Windows-x64.exe`, trong thư mục đó không có gì khác. Các bản cũ trong `dist/` không bị đụng tới.

## Script làm gì

1. Build `build/package`: Release, `ELYMON_SINGLE_EXE=ON`, không cửa sổ console, không phím dev.
2. Chạy toàn bộ test ở kiểu nhúng: mỗi phần trong một thư mục trống, PATH chỉ có Windows.
3. `strip`, rồi kiểm tra file exe. Sai một điều là dừng, không chép ra `dist/`:
   - chỉ cần DLL có sẵn trong Windows 10/11;
   - gói trong exe giống từng byte với gói làm từ `data/` và `assets/` lúc này, đủ số file;
   - có icon (`GLFW_ICON`) và đúng số phiên bản trong Properties > Details (`src/elymon.rc`, số lấy từ CMake);
   - không có đường dẫn của máy build.
4. Chép ra `dist/`, in kích thước và SHA-256.

`tools/release/README.txt` là văn bản tiếng Anh cho trang tải game (cách chơi, phím, save, cấu hình); nó không đi kèm exe.

## `ELYMON_SINGLE_EXE` (mặc định OFF)

| | Build thường | `ELYMON_SINGLE_EXE=ON` |
|---|---|---|
| `data/*.json`, `assets/**` | đọc từ thư mục dự án, sửa là có tác dụng ngay lần mở sau | gói trong exe; không bao giờ đọc từ ổ cứng, kể cả khi có `data/` cạnh exe |
| raylib, GLFW, winpthread | DLL | link tĩnh |
| Cờ dòng lệnh | tất cả | chỉ `--shot`, `--shot-frame`, `--monitor`, `--window`, `--save-dir`, `--continue`; thêm `-DELYMON_DEV_TOOLS=ON` thì nhận tất cả (chỉ để kiểm thử, không phát hành) |
| Gói hỏng hoặc lỗi nặng | ghi log | hộp thoại báo lỗi rồi thoát |

- **Đọc file của game chỉ qua `core/GameFiles`** (`files::ReadText`, `View`, `Exists`, `List`). Code mới mà dùng `std::ifstream`, `FileExists`, `LoadTexture(đường dẫn)`... thì chạy được ở bản dev nhưng thiếu file ở bản phát hành.
- File mới trong `data/` (`.json`) và `assets/` được gói tự động, không cần khai báo.
- Gói (`src/core/GameFiles.cpp`): đầu 24 byte có CRC32, một khối DEFLATE chứa danh mục và mọi json, svg, txt; nhạc để nguyên và phát thẳng từ exe. `tools/pack_assets.cpp` làm gói lúc build rồi mở lại so từng file với bản gốc.
- `cmake/glfw_imp.c`: `libraylib.a` của MSYS2 gọi GLFW qua con trỏ của DLL, file này trỏ chúng sang GLFW tĩnh. Đổi phiên bản raylib mà thiếu hàm thì trình link báo tên; cách tạo lại danh sách ghi ở đầu file.
- **Mức bảo vệ:** người chơi không có file nào để mở ra sửa; sửa thẳng vào gói thì CRC sai và game không chạy. Người có công cụ chuyên dụng vẫn trích xuất và sửa được.

## Giấy phép

Main Menu > Credits (`assets/text/credits.txt`, nằm trong exe) có thông báo bản quyền của raylib và các thư viện bên trong nó, GLFW, nlohmann/json, winpthreads, GCC. File chỉ dùng ký tự ASCII vì font trong game chỉ có chừng đó. Đổi phiên bản thư viện thì xem lại file này.

Font: Segoe UI của máy người chơi, không kèm file font (Microsoft không cho phân phối lại).

**Cần chủ dự án:** nguồn và giấy phép ba bản nhạc; tên nhà phát hành nếu muốn ghi `CompanyName`; chứng chỉ ký số nếu muốn bỏ cảnh báo SmartScreen.

## Save và settings

Đều ở `%LOCALAPPDATA%\ELYMON\` (`docs/SAVE_SYSTEM.md`). Settings của v0.4.0 nằm trong `saves/` cạnh exe cũ: đặt exe mới vào thư mục cũ và mở một lần thì được giữ lại.

## Icon

Nằm trong exe (`src/elymon.rc` → `branding/icon/elymon.ico`). Muốn đổi hình: sửa `tools/gen_game_icon.py`, chạy lại, rồi build.

## Discord Rich Presence

Không cần file hay DLL nào thêm: game nói chuyện với Discord Desktop qua pipe trên máy (`core/DiscordPresence`). Bật sẵn; tắt ở Settings.
