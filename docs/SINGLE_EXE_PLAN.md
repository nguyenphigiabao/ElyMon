# Kế hoạch: đóng gói ELYMON v1.0.0 thành một file .exe duy nhất

**Ngày:** 2026-12-27. **Trạng thái:** chủ dự án đã duyệt cùng cả 5 đề xuất ở mục 11 ("Duyệt cả 5"); đã làm xong trong ngày. Cách dùng hiện tại: `docs/RELEASE_PACKAGING.md`. Phần dưới là kế hoạch lúc duyệt, giữ nguyên.

**Độ phức tạp:** trung bình. Phần nhúng tài nguyên đơn giản vì mọi đường dẫn đã đi qua một chỗ (`core/Paths`). Phần cần cẩn thận là
link tĩnh và chỗ lưu settings.

Nhãn: **[BB]** bắt buộc; **[TC]** tuỳ chọn, không làm nếu chủ dự án không yêu cầu; **[SAVE]** đụng save hoặc settings; **[GP]** đụng gameplay.

---

## 0. Tóm tắt

- Làm được. Một file `ELYMON-v1.0.0-Windows-x64.exe`, ước tính **khoảng 37 MB** (chương trình 9,8 MB + nhạc 26,4 MB + hình và số liệu 0,9 MB sau nén).
- Đã thử ngoài dự án: toàn bộ ELYMON link tĩnh được, chỉ còn cần DLL của Windows. Bản đó **chưa chạy thử**.
- Mọi hình và file số liệu nén chung thành một khối trong exe; nhạc nằm nguyên trong exe và phát thẳng từ đó. Không giải nén ra ổ cứng.
- Bản dev vẫn đọc `data/` và `assets/` từ ổ cứng như hiện nay, nên sửa số liệu hay SVG vẫn không cần build lại.
- **Settings phải đổi chỗ lưu.** Hiện chúng nằm ở `saves/settings.json` cạnh game, không phải `%LOCALAPPDATA%` như save.
- Có 5 điểm cần chủ dự án quyết (mục 11).

---

## 1. Kiến trúc tải tài nguyên hiện tại

| Phần | Hiện trạng |
|---|---|
| Thư viện | raylib 6.2, GLFW 3.5.1 (gói MSYS2 UCRT64), GCC 16.2, nlohmann/json 3.11.3 (chỉ header) |
| Tìm thư mục game | `src/core/Paths.cpp:24`: đi từ thư mục exe rồi thư mục hiện hành lên tối đa 5 cấp, tìm `data/balance.json` |
| Đường dẫn | Mọi file dữ liệu và hình đều qua `Paths::Data()` / `Paths::Assets()`. Không có đường dẫn tuyệt đối |
| Texture, spritesheet, animation | **Không có file ảnh nào.** Sprite được vẽ lúc khởi động từ SVG hoặc từ code; animation là các phần SVG cử động bằng code. Có sẵn đường thay bằng PNG (`AssetManager.cpp:150`) nhưng đang không dùng |
| SVG | `svg::Load` (`src/gfx/SvgLite.cpp:495`) là nơi duy nhất đọc file SVG |
| Font | `assets/fonts/` **trống**. Game dùng Segoe UI Bold và Segoe UI Black có sẵn trong Windows (`AssetManager.cpp:263`) |
| Âm thanh | Hiệu ứng do game tự tổng hợp, không có file. Có sẵn đường đọc `assets/audio/sfx/` nhưng thư mục đó không tồn tại |
| Nhạc | 3 file, đọc bằng `LoadWave` và `LoadMusicStream` (`AudioSystem.cpp:206`) |
| Shader | Đã nằm trong code, tất cả dùng `LoadShaderFromMemory`. **Không cần làm gì** |
| Số liệu | 12 file JSON, mở bằng `std::ifstream` ở 11 chỗ |
| Save | `%LOCALAPPDATA%\ELYMON\slot1.json`, có version, checksum và bản `.bak` |
| Settings | `saves/settings.json` cạnh game (`Game.cpp:111` và `:525`) |
| DLL đang kèm | `libraylib.dll`, `glfw3.dll`, `libwinpthread-1.dll` (libstdc++ và libgcc đã link tĩnh) |

**Điểm yếu cần xử lý khi chỉ còn một file:**

1. Thiếu hoặc hỏng JSON thì game **lặng lẽ chạy bằng số mặc định trong code** (`Config.cpp:119`), chỉ ghi một dòng log. Bản phát hành không có cửa sổ log nên sẽ không ai biết.
2. Nếu bản phát hành vẫn tìm `data/` trên ổ cứng, người chơi chỉ cần đặt một thư mục `data` cạnh exe là sửa được số liệu.
3. Không có `data/` thì gốc đường dẫn thành thư mục hiện hành, nên settings sẽ tạo thư mục `saves` ở bất cứ đâu game được mở.

## 2. Tài nguyên cần nhúng

| Loại | Số file | Dung lượng | Trong exe |
|---|---|---|---|
| SVG: thú và pet 823, icon và UI 328, VFX 175, boss 124, Celestial 96, NPC 48, vật phẩm 45 | 1639 | 4,87 MB | nén chung với JSON, còn **0,89 MB** |
| JSON | 12 | 0,28 MB | như trên |
| Nhạc `Boss Battle Music.wav` | 1 | 21,77 MB | để nguyên (nén chỉ bớt 1 %) |
| Nhạc `Battle Theme A.mp3`, `Town Theme RPG.mp3` | 2 | 4,61 MB | để nguyên |
| Icon `branding/icon/elymon.ico` | 1 | 0,17 MB | đã nhúng |
| Văn bản giấy phép thư viện | 6 | nhỏ | xem mục 11, điểm 3 |

Không nhúng: `.gitkeep`, `saves/`, `docs/`, `branding/` ngoài file icon.

**Số liệu gameplay đang nằm ngoài, sẽ vào exe hết:** `balance` (người chơi, EXP, thế giới, tài nguyên), `skills` (288 chiêu), `pets` (48), `wildlife`
(thú, thưởng, tỉ lệ thuần và rơi đồ), `bosses`, `celestials`, `economy` (59 món), `equipment`, `items`, `buildings`, `environment`, `world_events`.
Chỉ số vũ khí Shop và giáp vốn đã nằm trong code (`core/Weapons.cpp`, `core/Armor.cpp`).

## 3. File và hệ thống cần thay đổi

**File mới [BB]**

| File | Việc |
|---|---|
| `include/core/GameFiles.h`, `src/core/GameFiles.cpp` | Embedded Asset Manager (mục 4) |
| `tools/pack_assets.cpp` | Công cụ nhỏ tạo gói tài nguyên lúc build, tự đọc lại và so từng file với bản gốc |
| `cmake/SingleExe.cmake`, `cmake/glfw_imp.c` | Phần build riêng cho bản một file và bảng con trỏ GLFW (mục 6) |

**File sửa [BB]**

| File | Việc |
|---|---|
| `src/core/Paths.cpp` | Bản một file: không tìm trên ổ cứng nữa |
| `Config.cpp` (3 chỗ), `Economy.cpp`, `Inventory.cpp`, `PetDatabase.cpp`, `BossDatabase.cpp`, `WildlifeDatabase.cpp`, `CelestialSystem.cpp`, `EnvironmentSystem.cpp`, `WorldEventSystem.cpp` | `std::ifstream` → `files::ReadText` |
| `SvgLite.cpp` | Như trên, một chỗ cho mọi SVG |
| `BossArt.cpp`, `NpcArt.cpp`, `PetRig.cpp`, `SkillIcons.cpp`, `WeaponArt.cpp`, `AssetManager.cpp`, `AudioSystem.cpp` | `FileExists` → `files::Exists`; PNG, font, wav, nhạc nạp từ bộ nhớ |
| `ProcessStats.{h,cpp}` | Hàm lấy tài nguyên trong exe và hộp thoại báo lỗi (file này đã là nơi tách `windows.h` khỏi raylib) |
| `GameSettings.{h,cpp}`, `Game.cpp` **[SAVE]** | Chỗ lưu settings mới (mục 5) |
| `main.cpp` | Mở gói tài nguyên trước tiên; gói hỏng thì báo và thoát |
| `CMakeLists.txt`, `tools/package_release.sh` | Mục 6 và 8 |
| `tests/test_main.cpp` | Các chỗ kiểm tra file hình bằng `std::filesystem` chuyển sang `files::Exists`; thêm `TestGameFiles` |
| `tools/release/*`, `docs/RELEASE_PACKAGING.md`, `docs/SAVE_SYSTEM.md`, `README.md`, `HANDOFF.md`, `docs/PROGRESS.md` | Cập nhật |

**Không đụng tới:** `data/`, `assets/`, `SessionSave.cpp`, `SaveManager`, công thức gameplay, thiết kế icon.

## 4. Embedded Asset Manager

Một module, dùng chung cho cả hai kiểu build:

```cpp
namespace elymon::files {
struct Bytes { const unsigned char* data; std::size_t size; };   // sống suốt thời gian game chạy

bool Open(std::string* error);                                   // tìm gói, kiểm tra CRC, giải nén khối chữ
bool Exists(const std::string& path);
bool ReadText(const std::string& path, std::string& out);        // JSON, SVG
Bytes View(const std::string& path);                             // nhạc, font, ảnh: trỏ thẳng vào dữ liệu
std::vector<std::string> List(const std::string& folder);        // assets/audio/sfx, khi có file âm
}
```

- **Gói** là một tài nguyên PE kiểu `RCDATA` tên `ELYMON_ASSETS`: phần đầu (dấu nhận dạng, version, kích thước, CRC32) + một khối nén DEFLATE chứa
  danh mục và toàn bộ JSON, SVG + nhạc để nguyên.
- **Lúc chạy:** Windows ánh xạ exe vào bộ nhớ, game lấy con trỏ tới tài nguyên. Khối chữ giải nén vào RAM một lần (5,1 MB); nhạc không sao chép.
- **Chỉ đọc sau khi mở**, nên luồng tạo âm và luồng dựng hình dùng cùng lúc được mà không cần khoá.
- **Bản dev:** cùng các hàm này nhưng đọc từ ổ cứng. Nhạc ở bản dev cũng nạp từ bộ nhớ, để hai bản đi chung một đường.
- **Bản một file:** không bao giờ nhìn ra `data/` hay `assets/` ngoài ổ cứng. File thiếu là lỗi rõ ràng, không tự dùng số mặc định.

**API raylib 6.2 đã đối chiếu** (đọc `raylib.h`, chạy thử với cửa sổ ẩn, tắt tiếng):

| Loại | Hàm | Kết quả thử |
|---|---|---|
| Nhạc WAV, MP3 | `LoadMusicStreamFromMemory` | Mở được từ tài nguyên PE, chạy qua điểm lặp bình thường. **Dữ liệu phải còn đó suốt lúc phát**; tài nguyên trong exe đáp ứng sẵn |
| Giải mã để cắt khoảng lặng | `LoadWaveFromMemory` | Giống bản đọc file từng byte (thử 2 trong 3 bản nhạc) |
| Hiệu ứng âm | `LoadWaveFromMemory` + `LoadSoundFromWave` | raylib **không có** `LoadSoundFromMemory`; hiện chưa có file nào cần |
| Font | `LoadFontFromMemory` | Bảng chữ giống từng byte |
| Ảnh PNG | `LoadImageFromMemory` | Hiện chưa có file nào cần; đường này chưa chạy thử |
| Nén, CRC | `CompressData`, `DecompressData`, `ComputeCRC32` | 5,15 MB → 0,89 MB, giải nén 18–19 ms, CRC 22 ms, dữ liệu khớp |
| Shader | `LoadShaderFromMemory` | Đang dùng sẵn |

**Vì sao không dùng `SetLoadFileDataCallback`:** code hiện đọc JSON và SVG bằng `std::ifstream`, không qua hàm đọc của raylib, nên callback đó không bắt được phần lớn tài nguyên.

**Vì sao nén chung một khối:** nhỏ hơn nén từng file (0,89 so với 1,38 MB) và chỉ giải nén một lần.

**Mức bảo vệ:** người chơi không còn file nào để mở và sửa. Dữ liệu đã nén nên không đọc hay thay được bằng Notepad; sửa thẳng vào gói thì CRC sai và game không
chạy. **Người có công cụ chuyên dụng vẫn trích xuất và sửa được**, và save vẫn là file chữ nằm ngoài. **[TC]** xáo thêm dữ liệu bằng XOR: chỉ làm khó thêm rất ít, tôi không đề xuất.

## 5. Save và settings **[SAVE]**

| | Hiện nay | Sau khi đổi |
|---|---|---|
| Save | `%LOCALAPPDATA%\ELYMON\slot1.json` | **Không đổi gì.** Cùng chỗ, cùng định dạng v5 |
| Settings, âm lượng, phím đã đổi | `saves/settings.json` cạnh game | `%LOCALAPPDATA%\ELYMON\settings.json` |

- Áp dụng cho cả bản dev, để chỉ có một cách lưu.
- Lần chạy đầu, nếu chỗ mới chưa có mà `saves/settings.json` cạnh game có, thì đọc bản cũ rồi ghi sang chỗ mới. File cũ giữ nguyên. Settings của chủ dự án được chuyển tự động khi chạy bản dev.
- **Giới hạn:** người chơi v0.4.0 chỉ giữ được settings nếu đặt exe mới vào thư mục game cũ. Đặt chỗ khác thì settings về mặc định, vì game không biết thư mục cũ ở đâu. Save không bị ảnh hưởng.
- Đường dẫn dùng `std::filesystem::path` lấy từ API Unicode, vì tên người dùng Windows có thể có dấu (`SaveManager` đã làm vậy, `GameSettings` thì chưa).

## 6. Thư viện và DLL

**Kết luận: bỏ được cả 3 DLL.** Còn lại chỉ là thành phần của Windows 10/11: KERNEL32, USER32, GDI32, SHELL32, WINMM và Universal CRT. OpenGL do driver card đồ hoạ cung cấp.

| Thư viện | Cách làm |
|---|---|
| libstdc++, libgcc | Đã link tĩnh |
| winpthread | `-static` chỉ cho bản một file |
| raylib | `libraylib.a` có sẵn trong gói MSYS2; gói CMake của nó chỉ khai báo bản DLL nên phải khai báo riêng |
| GLFW | `libglfw3.a` có sẵn |
| Universal CRT | Không link tĩnh với MinGW UCRT, và không cần: Windows 10/11 có sẵn |

**Vướng mắc đã gặp và đã thử cách giải:** `libraylib.a` của MSYS2 được biên dịch để gọi GLFW **qua DLL**, nên thêm `-static` là lỗi link ở 74 hàm. Có hai cách:

- **A (đề xuất):** một file C 74 dòng trỏ các lời gọi đó sang GLFW tĩnh. Dùng cùng phiên bản raylib và GLFW mà game đang chạy, không cần mạng. Đã thử: link được toàn bộ game. Nếu sau này đổi phiên bản raylib và thiếu hàm, trình link báo lỗi ngay.
- **B (dự phòng):** tải mã nguồn raylib 6.2 rồi tự build. Sạch hơn về lý thuyết, nhưng phải tải mạng, và là một bản biên dịch chưa từng chạy với game.

Chỉ bản một file link tĩnh. Bản dev và test thường ngày giữ nguyên DLL. Không nén exe bằng UPX vì dễ bị phần mềm diệt virus báo nhầm.

Dòng dự phòng trong `CMakeLists.txt` đang tải raylib **5.5** khi máy không có raylib, trong khi game dùng 6.2. **[TC]** sửa thành 6.2.

## 7. Icon

**Đã xong từ lượt trước, chỉ cần kiểm tra lại.** `src/elymon.rc` nhúng `branding/icon/elymon.ico` (7 cỡ, 16–256 px) với tên `GLFW_ICON`; File Explorer, cửa sổ và taskbar
cùng lấy từ đó. GLFW tĩnh cũng tìm icon trong chính exe nên cách này không đổi. Không sửa thiết kế. Icon trên taskbar chưa được nhìn tận mắt.

- Phải commit `branding/icon/elymon.ico` và `src/elymon.rc` (hiện chưa commit), thiếu là build lỗi.
- **[TC]** Thêm thông tin phiên bản vào exe để Properties > Details hiện "ELYMON 1.0.0".

## 8. CMake và quy trình phát hành

Một tuỳ chọn mới `ELYMON_SINGLE_EXE` (mặc định **OFF**). Khi bật: nhúng tài nguyên + link tĩnh. Mọi lệnh build hiện nay không đổi.

```
data/*.json, assets/** ──> pack_assets (tự kiểm tra lại) ──> elymon_assets.bin ──┐
branding/icon/elymon.ico ──> elymon.rc ─────────────────────────────────────────┼─> ELYMON.exe ──> strip ──> kiểm tra ──> dist
src/**/*.cpp + raylib, GLFW, winpthread tĩnh ───────────────────────────────────┘
```

Gói tự làm lại khi có file trong `data/` hoặc `assets/` thay đổi. `tools/package_release.sh` vẫn là một lệnh duy nhất:

1. Build Release với `ELYMON_SINGLE_EXE=ON`, không cửa sổ log.
2. Chạy bộ test ở kiểu nhúng, trong thư mục trống.
3. `strip`, đổi tên, đặt vào `dist/ELYMON-v1.0.0/ELYMON-v1.0.0-Windows-x64.exe`. Thư mục này chỉ có một file.
4. **Dừng với lỗi** nếu exe cần DLL ngoài Windows, thiếu icon, hoặc số file trong gói khác số file nguồn.
5. In kích thước và SHA-256.

Không đụng tới các bản cũ trong `dist/`.

## 9. Rủi ro

| Rủi ro | Mức | Cách xử lý |
|---|---|---|
| Settings mất hoặc về mặc định **[SAVE]** | Trung bình | Chuyển một lần từ chỗ cũ, không xoá file cũ, có test riêng |
| Bản tĩnh chạy khác bản DLL | Thấp | Cùng phiên bản thư viện; so ảnh chụp và chạy lại toàn bộ test |
| Thiếu tài nguyên mà không ai biết | Trung bình | Công cụ đóng gói so từng file; bản một file báo lỗi thay vì dùng mặc định |
| Số liệu gameplay lệch **[GP]** | Thấp | JSON nhúng giống từng byte; cùng một hàm đọc |
| Nhạc lỗi vì dữ liệu bị giải phóng sớm | Thấp | Nhạc trỏ vào exe, tồn tại tới khi game đóng |
| Bộ nhớ | Thấp | Thêm khoảng 5 MB trên ~2,3 GB, không tăng theo thời gian |
| Tốc độ khung hình | Thấp | Tài nguyên chỉ đọc lúc khởi động, không đọc trong lúc chơi; đo lại để chắc |
| Thời gian mở game | Có thể nhanh hơn | Riêng việc đọc 1651 file rời mất ~0,7 s, giải nén một khối ~20 ms; số thật phải đo sau khi làm |
| SmartScreen, diệt virus báo exe lạ | Trung bình | Exe chưa ký số, có từ trước. Kế hoạch này không giải quyết; muốn giảm phải ký số |
| Giấy phép thư viện không còn file đi kèm | Cần quyết | Mục 11, điểm 3 |
| Bản quyền nhạc | **Cần chủ dự án** | Nguồn và giấy phép ba bản nhạc vẫn chưa rõ. Nên có trước khi phát hành chính thức |

## 10. Kiểm thử bản độc lập

**Tự động**
- Bộ test hiện có (3386 checks) chạy hai kiểu: đọc ổ cứng và nhúng. Kiểu nhúng chạy trong thư mục trống.
- `TestGameFiles`: đủ file, nội dung khớp, file thiếu, gói hỏng, gói cụt.
- Settings: chuyển từ chỗ cũ, không ghi đè chỗ mới, đường dẫn có dấu.
- `objdump` xem DLL; so icon trong exe với file gốc.

**Chạy exe thật** (chỉ có exe, thư mục sạch ngoài dự án, `PATH` chỉ còn Windows)
- Mở được; chuyển sang thư mục khác, thư mục tên có dấu, thư mục chỉ đọc.
- Đặt một `data/balance.json` đã sửa cạnh exe: game phải bỏ qua nó.
- Theo dõi file game mở trên ổ cứng: không có file tài nguyên nào, không ghi vào thư mục tạm.
- So ảnh chụp với bản dev: 6 biome, ngày và đêm, thời tiết, pet, boss, Celestial, UI, font.
- Log nạp đủ 3 bản nhạc và mọi âm. Save, Continue, đóng cửa sổ, đổi settings, mở lại.
- RAM và FPS so với bản hiện tại, mỗi lượt vài giây.

**Dùng bản sao save của chủ dự án, không đụng save thật.**

**Bên triển khai không tự làm được:** nghe nhạc và âm; thử trên máy khác, Windows mới cài hoặc card đồ hoạ khác. Hai việc này cần chủ dự án.

## 11. Điểm cần chủ dự án quyết

1. **Font.** Brief muốn font nằm trong exe, nhưng Segoe UI là font của Windows và Microsoft không cho phân phối kèm game.
   **Đề xuất:** tiếp tục dùng Segoe UI của máy người chơi (có sẵn trong Windows 10/11), giao diện không đổi gì. Cách khác: nhúng một font miễn phí, khi đó toàn bộ giao diện đổi kiểu chữ và phải kiểm tra tràn chữ ở mọi màn hình.
2. **Settings** chuyển sang `%LOCALAPPDATA%\ELYMON` như mục 5. **Đề xuất:** đồng ý; giữ chỗ cũ thì exe sẽ tạo thư mục `saves` bên cạnh nó.
3. **Giấy phép thư viện.** Giấy phép MIT buộc kèm thông báo bản quyền, mà bản mới không còn thư mục `LICENSES`.
   **Đề xuất:** thêm một trang Credits trong Main Menu (giấy phép và ghi công nhạc), nội dung nằm trong exe. Cách khác: chỉ đăng ở trang tải game, không cần sửa giao diện nhưng exe được chuyền tay sẽ thiếu thông báo.
4. **Tham số thử nghiệm [GP].** Bản phát hành hiện vẫn nhận các cờ dev. Theo code, `ELYMON.exe --continue --no-cooldown` mở save thật với chiêu không hồi và vẫn lưu được.
   **Đề xuất:** bản phát hành bỏ qua các cờ này, chỉ giữ những cờ cần để kiểm thử exe (chụp ảnh, thư mục save thử). Bản dev và các file `Test *.cmd` không đổi.
5. **Nhạc boss** là WAV 21,8 MB, chiếm hơn nửa exe. **Đề xuất:** giữ nguyên chất lượng, exe khoảng 37 MB. Cách khác: nén có mất dữ liệu, exe còn khoảng 20 MB.

## 12. Lộ trình

| Giai đoạn | Việc | Xong khi |
|---|---|---|
| 0 | Commit phần icon đang dở, để có mốc quay lại (chỉ khi chủ dự án yêu cầu) | Phần icon nằm trong Git |
| 1 **[BB]** | `core/GameFiles`, chuyển mọi chỗ đọc file sang đó, vẫn đọc ổ cứng | Test đạt, hình giống bản cũ |
| 2 **[BB]** | Công cụ đóng gói, nhúng vào exe, chặn đọc ngoài | Test đạt ở kiểu nhúng, trong thư mục trống |
| 3 **[BB][SAVE]** | Settings sang chỗ mới | Test đạt, settings của chủ dự án còn nguyên |
| 4 **[BB]** | Link tĩnh | Exe chỉ cần DLL của Windows và chạy được |
| 5 **[BB]** | Script phát hành; Credits và chặn cờ dev nếu được duyệt | Một lệnh ra đúng một file |
| 6 **[BB]** | Kiểm thử mục 10, review C++, cập nhật tài liệu | Báo cáo và exe để chủ dự án chơi thử |

Sau mỗi giai đoạn bản dev vẫn chạy bình thường.

**Tuỳ chọn, không làm nếu không được yêu cầu:** XOR dữ liệu, thông tin phiên bản trong Properties, sửa bản raylib dự phòng 5.5 → 6.2, tắt phím F12 chụp màn hình có sẵn của raylib (nó ghi ảnh PNG ra ổ cứng), ký số exe.

---

## Phụ lục: những gì đã đo và chưa đo

Thử trong thư mục tạm ngoài dự án, ngày 2026-12-27.

- **Đã làm:** build và link tĩnh toàn bộ ELYMON (9,78 MB sau `strip`; bản hiện tại 7,98 MB cộng 3 DLL); nhúng WAV và MP3 bằng `windres` rồi đọc lại bằng raylib; nạp font từ bộ nhớ; nén và giải nén toàn bộ SVG, JSON.
- **Chưa làm:** chưa chạy bản ELYMON link tĩnh (lúc đó máy đang có cuộc họp nên không mở cửa sổ game); chưa thử ảnh PNG từ bộ nhớ; chưa đo thời gian mở game thật.
- Con số 37 MB là phép cộng (9,78 + 0,89 + 26,38 MB), chưa phải file thật.
