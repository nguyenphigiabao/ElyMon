# BASE_PETS_DESIGN.md — Base Pet Expansion: 30 Base Pets (2026-12-06)

Spec của chủ dự án: "ELYMON – BASE PET EXPANSION: 30 UNIQUE ANIMAL PETS". 6 hệ × 5 Base Pet, gồm cả 6 starter (giữ nguyên). Chỉ động vật có thật. Không thêm Mythical, biome hay boss, không viết lại hệ thống pet. Luật Mythical (Phase 5) không đổi.

## 1. Danh sách

24 pet mới, mỗi con có Basic, Passive, Q, E, F, R riêng (144 skill mới, không trùng id hay tên với pet khác). Cột "Thú hoang" là loài trong `data/wildlife.json` thuần ra pet đó.

#### Fire

| Pet | Vai trò | Basic | Passive | Q | E | F | R | Thú hoang |
|---|---|---|---|---|---|---|---|---|
| Red Fox (starter) | Damage / Burn | Flame Shot | Burning Touch | Fireball | Flame Wave | Blazing Dash | Inferno | wild_fox |
| African Wild Dog | Assassin / Pack Hunter | Searing Bite | Relay Hunt | Pack Lunge | Hamstring | Rally Howl | Pack Blitz | wild_painted_dog |
| Bengal Tiger | Heavy Melee / Bruiser | Tiger Rake | Striped Fury | Blazing Pounce | Rending Swipe | Tiger Roar | Infernal Maul | tiger |
| Lion | Heavy Melee / Bruiser | Lion Maul | Solar Mane | Royal Charge | Sun Roar | Lion's Guard | Pride Sunfall | lion |
| Fire Salamander | Control / DoT (Ranged) | Ember Spit | Cinder Skin | Magma Glob | Ember Spray | Molten Regrowth | Firestorm | salamander |

#### Ice

| Pet | Vai trò | Basic | Passive | Q | E | F | R | Thú hoang |
|---|---|---|---|---|---|---|---|---|
| Snowy Owl (starter) | Crowd Control | Frost Feather | Chilling Touch | Ice Shard | Frost Wind | Frozen Field | Glacial Bloom | snow_owl |
| Arctic Fox | Assassin / Control | Frost Nip | Snowblind | Snow Dive | Blizzard Tail | Whiteout | Frostfall Pounce | arctic_fox |
| Polar Bear | Heavy Melee / Tank | Glacier Swipe | Permafrost | Ice Charge | Maul Slam | Frost Bite | Glacier Crush | polar_bear |
| Snow Leopard | Assassin | Snow Claw | Cold Ambush | Crag Leap | Frost Rake | Snow Veil | Avalanche Strike | snow_leopard |
| Reindeer | Support / Tank | Antler Jab | Frost Coat | Antler Charge | Aurora Glow | Winter Coat | Northern Stampede | reindeer |

#### Water

| Pet | Vai trò | Basic | Passive | Q | E | F | R | Thú hoang |
|---|---|---|---|---|---|---|---|---|
| Otter (starter) | Healing / Support | Water Bubble | Healing Spring | Aqua Shot | Healing Wave | Bubble Shield | Tidal Surge | wild_otter |
| Sea Turtle | Tank / Support | Shell Bash | Ancient Shell | Tide Slam | Shell Fortress | Healing Current | Ancient Tide | sea_turtle |
| Crocodile | Heavy Melee / Bruiser | Croc Chomp | Cold Blood | Ambush Lunge | Tail Whip | Death Roll | River Ambush | crocodile |
| Octopus | Control (Ranged) | Ink Jet | Sticky Ink | Tentacle Grab | Ink Cloud | Jet Escape | Kraken Embrace | octopus |
| Blue Crab | Tank / Bruiser | Pincer Snip | Iron Grip | Bubble Barrage | Shell Guard | Sidestep Crush | Tidal Pincers | blue_crab |

#### Earth

| Pet | Vai trò | Basic | Passive | Q | E | F | R | Thú hoang |
|---|---|---|---|---|---|---|---|---|
| Pangolin (starter) | Tank / Farming | Stone Toss | Stone Scales | Boulder Shot | Earth Armor | Seismic Pulse | Earthen Rupture | wild_pangolin |
| Wild Boar | Bruiser | Tusk Gore | Bristle Fury | Tusk Charge | Mud Wallow | Trample | Stampede Quake | wild_boar |
| Rhinoceros | Heavy Melee / Tank | Horn Thrust | Bedrock Hide | Horn Charge | Horn Toss | Plated Guard | Earthshaker | rhino |
| Elephant | Heavy Melee / Tank | Trunk Slam | Trunk Sweep | Tusk Rampage | Earth Stomp | Trumpet Blast | Titan Quake | elephant |
| Armadillo | Tank / Control | Claw Dig | Rolled Armor | Roll Out | Dust Kick | Burrow | Burrow Eruption | armadillo |

#### Lightning

| Pet | Vai trò | Basic | Passive | Q | E | F | R | Thú hoang |
|---|---|---|---|---|---|---|---|---|
| Cheetah (starter) | Mobility / Burst | Electric Claw | Lightning Speed | Thunder Dash | Chain Lightning | Overcharge | Thunderstorm | wild_cheetah |
| Jaguar (thay Gray Wolf, 2026-12-07) | Assassin / Bruiser | Rosette Rake | Apex Bloodlust | Skull Crusher | Rending Claws | Bloodlust Roar | Thunder Ambush | jaguar |
| Golden Eagle | DPS (Ranged Diver) | Talon Feather | Keen Eye | Storm Dive | Feather Volley | Updraft | Tempest Wings | golden_eagle |
| Electric Eel | Control / Burst (Ranged) | Shock Pulse | Voltage Build | Arc Whip | Discharge | Static Coil | Megavolt | electric_eel |
| Peregrine Falcon | Assassin | Talon Strike | Stoop Instinct | Stoop Dive | Gale Feathers | Tailwind | Thunder Stoop | peregrine |

#### Poison

| Pet | Vai trò | Basic | Passive | Q | E | F | R | Thú hoang |
|---|---|---|---|---|---|---|---|---|
| Cobra (starter) | Damage over Time / Debuff | Venom Shot | Toxic Touch | Poison Orb | Toxic Pool | Venom Curse | Petrifying Venom | wild_cobra |
| Scorpion | Bruiser | Pincer Sting | Venom Gland | Stinger Strike | Sand Burrow | Pincer Crush | Venom Eruption | scorpion |
| Tarantula | Control (Ranged) | Urticating Hairs | Barbed Hairs | Web Shot | Web Trap | Hair Flick | Silk Cocoon | tarantula |
| Poison Dart Frog | DPS / DoT (Ranged) | Toxin Dart | Toxic Skin | Tongue Lash | Toxic Hop | Skin Secretion | Toxic Monsoon | dart_frog |
| Komodo Dragon | Heavy Melee / Bruiser | Komodo Bite | Septic Saliva | Dragon Lunge | Tail Lash | Venom Tear | Primal Frenzy | komodo |

Sea Otter trong spec chính là Otter starter.

## 2. Vai trò và số liệu

- Số liệu do `tools/gen_base_pets_data.py` sinh. Sửa ở đó rồi chạy lại `python tools/gen_base_pets_data.py </dev/null`; script chỉ thay các mục do nó sinh (khớp theo id).
- Đây là **lượt cân bằng đầu**, tính theo khung của starter:
  - **Heavy Melee** (Tiger, Lion, Polar Bear, Crocodile, Rhino, Elephant, Komodo) có HP/ATK/DEF cao. Đổi lại họ đánh chậm (0,75–0,9 lần/s), đi chậm và tầm ngắn. Thân to (radius 30–34).
  - **Assassin** (Wild Dog, Arctic Fox, Snow Leopard, Peregrine) có HP thấp, nhanh và dồn sát thương. Mỗi con có một cơ chế riêng: đòn hạ máu thấp, ẩn rồi phục kích, nhân sát thương khi lao.
  - **Tank/Support** (Reindeer, Sea Turtle, Blue Crab, Armadillo) có khiên cho player và pet, hồi máu và giảm sát thương.
  - **Ranged** (Salamander, Octopus, Golden Eagle, Electric Eel, Tarantula, Dart Frog) dùng đạn có `look` riêng: lông vũ, mực, tơ, nọc, than, điện.
- R mở ở Lv 10/25/40 như starter và có tụ lực 0,35 s.
- Mythical: pet mới không có `mythicalId`. Phase 5 vẫn đóng.

**Cơ chế dùng chung.** Skill có `fx` trong `skills.json` chạy qua khung "beast", gồm các khoá: `leap`, `pull`, `knockback`, `executeBelowPct`, `everyNth`, `lifestealPct`, `bonusVsStatus`, `strikes`, `blink`, `trailDps`, `playerShield`, `damageReductionPct`, `defenseReductionPct`, `healingReductionPct`... Khung này gồm:
- `HitPayload`, `CombatSystem::ApplyHit`
- `SkillSystem` (mỗi `behavior` thêm nhánh beast)
- `PetController` (lao/nhảy, đòn thứ N, hút máu)

Các nhánh code của starter giữ nguyên: skill không có `fx` đi đúng đường cũ.

## 3. Hình ảnh và animation

- **Rig.** 24 rig SVG theo phong cách "Spirit series" (mặt nhạt, vân hệ không viền, một điểm phát sáng, mắt khác màu) cộng 14 rig thú hoang màu tự nhiên. Tất cả do `tools/gen_base_pets_svg.py` sinh vào `assets/svg/pets/<id>/a/`, đăng ký trong `src/gfx/PetRig.cpp`.
- **Dáng riêng.** Bờm, sừng, ngà và vòi, mai, 8 xúc tu, càng, đuôi bọ cạp, cánh lớn, thân rắn/lươn uốn.
- **Animation** (`render/PetRenderer.cpp`):
  - Đứng/đi: lò xo tai, đuôi, cánh và độ nảy theo `RigMotion` của từng loài.
  - Đánh và skill: lao tới.
  - Nhảy (`leap`): bay lên, bóng thu nhỏ, chân co.
  - Trúng đòn: giật và ánh đỏ.
  - Gục: nghiêng, xám dần rồi mờ.
- **Icon.** 144 icon skill SVG trên nền theo hệ (`tools/gen_base_pet_icons.py`). Chủ thể chọn theo tên skill trước (bảng `KEYWORDS`), rồi `fx`, rồi loại skill; 6 icon của một pet không bao giờ trùng chủ thể (`--list` in bảng gán). Chủ thể gồm vuốt, hàm, sừng, xúc tu, lông vũ, tia sét, quả cầu năng lượng, roi điện, vụ nổ, xoắn ốc, mắt, khiên tròn, vệt lao, dấu ngắm... Dấu hệ ở góc; R có vầng nổ phía sau, Passive có quầng.
- **VFX.** `systems/BeastVfx.cpp` dùng VFX v2 nên tôn trọng VFX Quality và Screen Shake. Rung màn hình chỉ có ở R và đòn nặng. Đòn đập đất (dậm, húc, vồ...) để lại vết nứt và bụi; đòn năng lượng nổ theo hệ (tia điện toả ra cho Lightning, gợn nước cho Water, vết cháy cho Fire).
- **SFX.** `systems/BeastAudio.cpp` có 32 recipe tổng hợp `beast/*`: gầm, cắn, húc, dậm, rít, tiếng ếch, điện, nước. Chúng đi qua mixer chung nên theo âm lượng trong Settings. **Bên triển khai không nghe được âm: chưa ai nghe.**

## 4. Thuần

- Mỗi pet mới có một loài hoang. 10 loài đã có từ 4B được gắn thêm `tame`/`tameFoods`; thêm 14 loài mới, nên toàn bản đồ có 41 loài (42 từ 2026-12-07: thêm jaguar, sói không thuần được nữa, xem §9).
- `tameChance` (mặc định 0,5) là tỉ lệ thành công khi đủ lượt cho ăn. Mọi loài của pet mới là **0,2**. Loài của starter giữ nguyên.
- **Thất bại:**
  - Chữ "BOND FAILED" và thông báo "<tên> refused the bond and ran off. Try again with more food."
  - Đã ăn bao nhiêu thức ăn thì mất bấy nhiêu.
  - Con thú quay về AI bình thường.
- **Thành công:** như 4E.
- Thú hung dữ đứng yên khi người chơi cầm đúng món nó ăn, nếu người chơi chưa sở hữu pet đó. Nhờ vậy có thể lại gần cho ăn.

## 5. Advanced Pet Shop

- **Mở trang.** Mỗi hệ có một trang. Trang mở **vĩnh viễn** khi bất kỳ pet nào của hệ đó đạt **Lv 25**.
- **Kiểm tra** (`GameSession::CheckPetShopUnlocks`) chạy khi pet lên cấp và khi tải save.
- **Thông báo một lần:**
  - Dòng chữ "Advanced Pet Shop: <Element> pets unlocked! Visit the Shop (Pets tab)."
  - Chữ nổi "<ELEMENT> PETS UNLOCKED".
  - Âm `tame/milestone`.
- **Giá:** **850 Gold + 1 shard đúng hệ** (`pets.json` `shopPrice`, `shopItem`).
- **Shard.** Mua trong Shop (tab Buy), mỗi viên 50 Gold + 1 Elemental Shard + nguyên liệu:

  | Shard | Nguyên liệu |
  |---|---|
  | Fire | 3 Ember |
  | Ice | 3 Frost Berry |
  | Water | 3 Shell |
  | Earth | 20 Stone |
  | Lightning | 3 Feather |
  | Poison | 3 Silk |

  Bán lại 20 Gold. Có 6 vật phẩm mới, mỗi cái có icon pha lê và ký hiệu hệ.
- **Giao diện.** Shop thêm tab **Pets** (`ui/ShopMenu.cpp`) với 6 nút hệ. Mỗi trang có 4 thẻ, mỗi thẻ gồm:
  - ảnh rig thật, hoặc bóng đen khi khoá;
  - tên, hệ, vai trò;
  - giá Gold và shard kèm icon;
  - nút Buy / Owned / Locked.

  Khi thiếu Gold, thiếu shard hay đang khoá, nút xám và hiện lý do.
- **Mua** (`GameSession::BuyPet`, `src/core/PetShop.cpp`):
  - Thứ tự kiểm tra: không bán (starter) → đã sở hữu → khoá → thiếu Gold → thiếu shard.
  - Trừ tiền một lần, sau khi mọi điều kiện đã qua.
  - Pet vào bộ sưu tập ở **Lv 25** (từ 2026-12-22, trước là Lv 1; `kShopPetLevel`), đầy máu, điểm kỹ năng chưa cộng, nguồn "Purchased". Nếu chưa có pet nào thì nó thành pet đang dẫn.
  - Pet đã có (thuần hay mua) không mua lại được.
- **Pet Collection.** 30 thẻ xếp 6 hàng theo hệ, mỗi hàng 5 thẻ. Pet chưa có hiện gợi ý cách thuần và trang Shop.

## 6. Save

Save vẫn **v5**, chỉ thêm khoá tuỳ chọn:
- `petShop`: mảng tên hệ đã mở.
- Origin `"purchased"` trong `collection`. Pet nguồn này dưới Lv 25 (mua trước 2026-12-22) được nâng lên Lv 25 khi tải, hồi đầy máu, giữ chiêu đã học.

Save cũ không có `petShop` thì lúc tải sẽ tự mở những trang mà pet Lv ≥ 25 đã đạt (không thông báo). New Game đóng mọi trang.

## 7. Cờ dev

- `--no-cooldown` (2026-12-07, kèm `--quickstart`): Q/E/F/R không hồi chiêu, để thử lại chiêu liên tục.
- `--quickstart <pet> --pet-level 25` vào game ngay với pet đó ở Lv 25 (1–40), mọi điểm skill đã cộng (Q/E/F/R), máu đầy. Lượt dev, không ghi save thật. Pet Lv 25 mở trang Shop của hệ đó như luật thật.
- `--open-shop [pets [0-5]]` mở Shop, tab Pets, trang hệ thứ N.
- `--unlock-pet-shop all|<mask>` mở trang. Bit 0 Fire … 5 Poison.
- `--own-pets a,b` thêm pet đã thuần (Lv 6).
- `--open-collection` mở bộ sưu tập.
- `--vfx-lab <pet>` chạy được với cả 30 pet, kèm `--lab-cast QEFR N`.
- Gallery trang 9 (`--gallery-page 8`) "Base Pets (30)" là lưới 6×5: hai cột đi, các pet lần lượt đánh.

## 8. Còn mở

- **Số liệu.** Mọi số của 24 pet là số thử, chưa chơi tay để cân bằng. Tỉ lệ 20 % và giá 850 Gold theo spec.
- **Âm.** Chưa nghe.
- **Khởi động chậm hơn.** Thêm ~380 sprite rig và 144 icon (bake trên GPU, không song song được) nên khởi động Release ~4,2 s → **~5,8–7,0 s** (bake sprite ~3,7 s), RAM texture ~337 MB.

## 9. Chỉnh sau review của chủ dự án (2026-12-07)

**Jaguar thay Gray Wolf.** Chủ dự án không thích ngoại hình Gray Wolf và thấy bộ chiêu quá giống Cheetah (nhất là R).
- Dữ liệu và rig của Gray Wolf đã xoá. Sói hoang (`wolf`) vẫn là thú hoang nhưng không thuần được nữa.
- Thú hoang mới `jaguar`: Shadow Woods, hung dữ, elite, đòn vồ, HP 900, thuần ra Jaguar với tỉ lệ 0,2, ăn Meat. Toàn bản đồ có **42 loài**.
- Save cũ có pet `gray_wolf` tải lên thành `jaguar` (giữ cấp, EXP, điểm skill).
- **Ngoại hình** (`tools/gen_base_pets_svg.py` `jaguar()`): thân thấp, chắc; đầu to, hàm rộng; đốm hoa thị (vòng hở + tâm + chấm) trên lưng và hông; mõm và má nhạt; đuôi vừa có khoanh. Dạng Spirit: lông hổ phách, vòng xanh đậm, tâm hoa thị xanh điện, vân sét. Dạng hoang: màu tự nhiên.
- **Bộ chiêu** (khác Cheetah: Cheetah chạy nhanh, nhiều đòn nhỏ; Jaguar phục kích, một đòn nặng):

  | Ô | Skill | Làm gì |
  |---|---|---|
  | Basic | Rosette Rake | Cào vuốt |
  | Passive | Apex Bloodlust | Hút máu 10 %; +30 % sát thương lên mục tiêu đang bị Shock |
  | Q | Skull Crusher | Dịch chuyển tới cạnh mục tiêu (tầm 320), cắn vào sọ: 60–120 + 85 % ATK, sét đánh từ trời xuống, choáng 0,9–1,3 s, chí mạng 35–55 % ×2. Hồi 8 → 6 s |
  | E | Rending Claws | Quạt 110°, tầm 170: giảm giáp 15–30 %, giảm hồi máu 40–60 % trong 5 s |
  | F | Bloodlust Roar | Gầm: hồi máu, khiên, tăng tốc đánh |
  | R | Thunder Ambush | Tụ lực rồi vồ 440–540 xa, nổ 170–210: 130–240 + 100 % ATK, cột sét, choáng 1,0–1,4 s, chí mạng 30–50 % ×2 |

- **Chí mạng** là cơ chế mới (`critPct`, `critMultiplier` trong `skills.json`; mặc định ×1,75). Khi trúng: số sát thương đỏ cam, chữ CRIT!, âm `beast/impact_heavy`. RNG chí mạng riêng trong `CombatSystem`, không dùng RNG của VFX.

**Hiệu ứng đúng hệ.**
- **Golden Eagle** (Basic Talon Feather, E Feather Volley) và **Peregrine Falcon** (E Gale Feathers): trước bắn ra mảnh băng. Nay là lông vũ vàng viền mực, có tia điện xanh/trắng dọc sống lông, vệt sáng phía sau; trúng thì nổ tia điện.
- **Electric Eel** (Basic Shock Pulse): trước là các đốm vàng li ti. Nay là quả cầu plasma xanh/trắng, hai lớp xoay ngược nhau, tia sét nổ lách tách dọc đường bay.
- Đòn đập đất của hệ Lightning: sét đánh từ trời, 7 nhánh tia điện trên đất, vết cháy.
- Sprite mới: `assets/svg/vfx/beast/` (`tools/gen_beast_vfx_svg.py`): `storm_feather`, `plasma`, `silk_wrap`, `frog_drop`, `frog_splat`.

**Tarantula: tơ nhện theo ảnh mẫu.**
- **Q Web Shot:** cục tơ bay, kéo sợi tơ phía sau.
- **E Web Trap và R Silk Cocoon:** mạng nhện thật (`render/BeastRenderer.cpp` `DrawWebZone`): 10–12 nan không đều, vòng xoắn võng vào tâm, khung ngoài căng thẳng, có bóng; nan mọc ra trong 0,22 s rồi vòng xoắn giăng từ ngoài vào. Bỏ lớp độc chung giống Toxic Pool của Cobra. Nọc của Tarantula nay là **giọt nọc xanh chanh viền tím đọng trên tơ** (~30 % sợi).
- **R:** mỗi mục tiêu trong vùng bị bọc kén tơ (sprite `silk_wrap`) trong thời gian choáng.

**Poison Dart Frog R (Toxic Monsoon).** Bỏ vũng độc chung. Nay là mưa giọt độc màu da ếch phi tiêu: giọt **xanh lam chấm đen, ánh vàng** rơi từ trên (có bóng trên đất), chạm đất thành vết loang cùng màu, giữ khói bốc lên mà chủ dự án đã khen. Vòng ngoài là nét đứt xanh lam/đen có chấm vàng; bóng mây tối phía trên. Thời điểm mỗi giọt được tính sẵn (`vfx::FrogRain`), nên simulation (khói, tiếng) và renderer (giọt, vết loang) khớp nhau mà không chung trạng thái.

**Pet cấp cao to và mạnh hơn starter.** Trong `gen_base_pets_data.py`, 24 pet mới:
- bán kính ×1,25 (+1): 32–42, starter giữ 26–30;
- HP ×1,25, DEF ×1,2, ATK ×1,15.

Starter không đổi. Thân to hơn nghĩa là va chạm và hitbox của pet mới cũng to hơn (theo yêu cầu "kích thước phải to hơn").

**Cờ dev.** VFX Lab đặt hình nộm gần hơn cho mọi pet có R quanh mình (trước chỉ Snowy Owl), để thấy R tác động lên mục tiêu.

**Kiểm chứng.**
- Release và Debug: mỗi bản **1653 checks, 0 failures**. Test mới (+9) kiểm:
  - Jaguar thay Gray Wolf; Q Skull Crusher có dịch chuyển, choáng, chí mạng; R Jaguar khác R Cheetah.
  - Sói không thuần được; có thú hoang jaguar.
  - Look mới của Eagle/Falcon/Eel/Tarantula.
  - Pet mới nhỏ nhất vẫn to hơn starter lớn nhất; HP đỉnh ≥ 950.
  - 200 đòn với 50 % chí mạng ra 70–130 lần chí mạng.
  - Save có `gray_wolf` tải thành `jaguar`.
- Ảnh trên màn hình laptop, lưu ở `outputs/basepets2/`: Eagle B/E, Eel B, Falcon E, Tarantula E/R (kén trên hình nộm), Frog R (cận cảnh), Jaguar Q/R (CRIT!), Gallery trang 9.

**Còn mở.**
- Âm mới (sét của Jaguar, tơ, mưa độc) chưa ai nghe.
- Số liệu Jaguar và hệ số tăng cỡ/chỉ số là số thử, chưa chơi tay.
- Khởi động Release ~6,5 s.

## 10. Dấu trúng đòn riêng và pet to thêm (2026-12-07, lượt 2)

Chủ dự án: chùm tia vàng trắng khi trúng đòn chỉ nên có ở rìu Execution Cleaver; mỗi pet cần hiệu ứng cá nhân. Pet cao cấp to thêm một chút.

**Bỏ hiệu ứng chung.** Trong `systems/BeastVfx.cpp`, hàm `Sparks` (tia sáng kéo dài, cộng sáng) và quầng sáng trắng xuất hiện ở đòn thường, cắn, vồ, phóng, khiên, nổ. Hàm đó đã xoá. Đuôi khi nhảy vồ dùng đốm sáng mềm thay cho vệt tia; tia sét của lông vũ Eagle/Falcon chỉ còn nhánh điện, không còn chớp hình sao.

**Dấu riêng** (`vfx::BeastSignatureHit`). `SkillSystem` và `PetController` mở `vfx::BeastSignature` (id pet) quanh mọi lệnh VFX của pet; đạn ghi `Projectile::signature` để dấu hiện cả khi đạn trúng. Chỉ là hình ảnh, không đổi gameplay.

| Pet | Dấu trúng đòn |
|---|---|
| African Wild Dog | Dấu răng màu than hồng, hai dấu chân bầy cháy sém trên đất, tàn lửa |
| Bengal Tiger | Ba vệt vuốt lửa, vệt sọc cháy in xuống đất |
| Lion | Vòng bờm lửa xoăn nở quanh đòn, đốm vàng bay lên |
| Fire Salamander | Giọt magma bắn ra, vết cháy, khói |
| Arctic Fox | Dấu răng trắng băng, sương giá trên đất, bụi tuyết |
| Polar Bear | Dấu chân lớn xanh băng in lên mục tiêu rồi để lại trên đất, cục băng |
| Snow Leopard | Ba vết vuốt mảnh xanh băng, ánh tuyết lấp lánh, mảnh băng |
| Reindeer | Dải cực quang (tím, xanh ngọc) quét ngang, hai dấu móng băng |
| Sea Turtle | Mảng mai lục giác loé lên, gợn nước, giọt nước |
| Crocodile | Hàng răng dài màu đầm lầy, nước bùn bắn |
| Octopus | Bốn giác hút hồng quanh mục tiêu, vết mực |
| Blue Crab | Hai càng xanh kẹp lại từ hai bên, bong bóng |
| Wild Boar | Hai ngà ngà voi xé lên, vết bùn, bụi |
| Rhinoceros | Sừng đá trồi lên dưới mục tiêu, vết nứt theo hướng húc, đá vụn |
| Elephant | Dấu chân tròn màu đất in đè lên mục tiêu rồi để lại trên đất, bụi, lá, đá |
| Armadillo | Vết cào màu đất, cục đất hất lên |
| Jaguar | Ba hoa thị (đốm báo) loé xanh điện, vệt vuốt vàng |
| Golden Eagle | Lông vũ vàng có điện rơi lả tả |
| Electric Eel | Cầu plasma nổ trên mục tiêu, tia điện bò ra |
| Peregrine Falcon | Hai vết móng, luồng gió lao xuyên qua, một chiếc lông |
| Scorpion | Ngòi móc đâm vào, giọt nọc tím trên cát, bụi cát |
| Tarantula | Sợi tơ phủ lên, giọt nọc xanh chanh |
| Poison Dart Frog | Vết loang xanh lam chấm đen, giọt độc bắn ra |
| Komodo Dragon | Dấu răng vàng xanh, nước dãi nhỏ giọt, hơi thối |

- Dấu hiện ở: đòn thường, cắn (Q/E targetDebuff), lao/vồ khi trúng, cú đáp đất (to hơn, ×1,4), nova/R quanh mình, đạn khi trúng hoặc nổ.
- Pet mới mượn đạn của starter (Salamander: tia lửa Red Fox; Tarantula, Frog: nọc Cobra; Octopus: bong bóng) không còn hiệu ứng trúng của starter; dấu riêng thay vào.
- 13 sprite mới (`tools/gen_beast_vfx_svg.py`): `claw_marks`, `bite_marks`, `paw_print`, `hoof_print`, `round_print`, `rosette`, `aurora`, `sucker`, `tusk`, `mane_flare`, `hex_shell`, `pincer`, `stinger`. Sprite trắng được tô màu theo pet; sprite màu (bờm lửa, mai, càng, ngà, ngòi, cực quang) giữ màu riêng, nhóm đặc có viền mực, nhóm năng lượng không viền (ART_DIRECTION §9c).
- Starter không đổi (VFX riêng từ D3–D5).

**To thêm.** `SIZE_X` 1,25 → **1,38**: bán kính 24 pet mới 36–47 (trước 32–42), starter giữ 26–30. Hitbox theo bán kính nên cũng to hơn chút. HP/DEF/ATK không đổi so với lượt 1.

**Cờ dev.** `--no-cooldown` (kèm `--quickstart`): Q/E/F/R không hồi chiêu.

**Kiểm chứng.**
- Release và Debug: mỗi bản **1657 checks, 0 failures** (+4: đủ 24 pet có dấu riêng; starter không có; scope lồng nhau trả lại pet ngoài; không còn sót).
- Ảnh trên màn hình laptop (bản Debug), `outputs/basepets3/`: đòn thường của cả 24 pet (`sheet_0..3`, `csheet_0..1`), cận cảnh Polar Bear/Elephant, Tiger Q, Boar R, Lion R, Elephant R, Jaguar R, Polar Bear E.
- Release build lại đầy đủ sau khi chủ dự án tắt game; ảnh Release Jaguar và Boar (`rel_*.png`) khớp bản Debug.

**Còn mở.**
- Chưa chụp từng Q/E/F/R của cả 24 pet; đã xem đòn thường của tất cả và một số chiêu.
- Âm không đổi ở lượt này.

**Bổ sung 2026-12-08 (chủ dự án báo F Elephant vẫn có chùm tia).** Còn hai nguồn tia `Spark` cộng sáng chưa bỏ:
- Chiêu dạng quạt (`BeastCone`) của mọi pet phóng 26 tia kéo dài: đã bỏ. Riêng Trumpet Blast của Elephant thổi bụi và lá bay theo hướng quạt.
- Sóng âm (gầm, hú, rống, rít, kêu: Lion, Tiger, Wild Dog, Elephant, Frog...) vẽ bằng tia: nay là các vòng cung loang ra, viền tối màu hệ dưới dải sáng. `VfxShockwave` có thêm `arcCenter/arcSpread` để vẽ một cung.
- Lúc tụ lực R: tia hút vào thân đổi thành đốm sáng mềm.
- `Spark` chỉ còn ở tơ nhện (sợi trắng, không cộng sáng) và hạt mặc định của hệ trung tính.
- Release/Debug **1657 checks/bản, 0 failures**. Ảnh Release: `outputs/basepets3/wavesheet.png` (Elephant F ba khung, Lion E, Tiger F, Tiger tụ lực R).

## 11. Hiệu ứng chiêu có hình riêng, bỏ vòng tròn chung (2026-12-08)

Chủ dự án gửi ba ảnh Tiger (E quạt cam có cung, F vòng tròn đồng tâm, R cung vệt) và yêu cầu "design lại sao cho hiệu ứng chiêu thức đặc sắc hơn, đặc biệt là chiêu R của tiger". Các hàm khung `BeastCone`, `BeastPulse`, `BeastNova`, `BeastBuff`, `BeastImpact`, `BeastZoneStart` (`src/systems/BeastVfx.cpp`) không còn vẽ vòng loang (`Wave`), sóng âm đồng tâm (`SoundWaves`, đã xoá) hay cung vệt; mỗi pet dùng hình của chính nó (rẽ nhánh theo `CurrentBeastSignature()`).

**Sprite mới** (`tools/gen_beast_vfx_svg.py`, nướng 256 px: `VfxAtlas` `kBigCell`):
- `tiger_spirit`: mặt hổ lửa nhìn thẳng đang gầm, quầng lửa quanh đầu, sọc trán, mắt trắng nóng, bốn nanh. Vẽ đứng thẳng (không xoay).
- `flame_claw`: ba vết vuốt bằng lửa (viền đỏ sẫm, cam, vàng, lõi trắng) có lưỡi lửa tách ra.
- `stripe_scorch` (128 px): vệt sọc hổ cháy sém trên đất, viền than hồng.

**Bengal Tiger.**
| Chiêu | Hình |
|---|---|
| R Infernal Maul | Tụ lực: mặt hổ lửa hiện trên đầu, lửa bám chân. Tung: hồn hổ lửa lao qua vùng quạt, hai vết vuốt lửa lớn chéo nhau (mỗi vết có rãnh cháy dưới đất), ba vệt sọc cháy + vết cháy lớn, lửa bùng ở 12 điểm trong quạt, tàn lửa, bụi, rung 0,2 |
| E Rending Swipe | Một vết vuốt lửa ngang trước mặt + vệt sọc cháy + tàn lửa |
| F Tiger Roar | Mặt hổ lửa gầm phía trên, 32 lưỡi lửa bắn ra bốn phía tới mép vùng, luồng gió nóng, sọc cháy + vết cháy dưới chân |
| Q Blazing Pounce | Bay để lại vệt lửa; đáp xuống: vết vuốt lửa, sọc cháy, lửa bung, tàn lửa |

**Pet khác.**
- Chiêu quạt: dấu riêng của pet rải ngang vùng quạt (3–4 dấu, to hơn dấu đòn thường) + đất theo hệ. Thêm: đuôi (Arctic Fox, Crocodile, Komodo) quét tuyết/nước/nước dãi ngang quạt; Rhino Horn Toss sừng đá trồi dọc đường húc; Blue Crab Tidal Pincers hai càng lớn kẹp + bọt nước; Scorpion Pincer Crush cát + nọc tím; Armadillo Dust Kick đất + cục đất; Eagle Tempest Wings bão lông vũ vàng + sét; Tarantula Hair Flick lông gai nâu + giọt nọc; Jaguar sét ở hai bên; Lion Sun Roar bờm lửa bay theo tiếng gầm + lưỡi lửa; Elephant Trumpet Blast gió, bụi, lá, sỏi.
- Nổ quanh thân: Polar Bear vương miện gai băng quanh dấu chân, Sea Turtle mai lục giác + 6 ngọn sóng cuộn ra, Boar dấu móng giẫm khắp + bùn, Elephant dấu chân + đất nứt + cột đá, Eel cầu plasma + tia sét tới 6 nút plasma, Frog giọt độc lốm đốm bắn ra + vết loang.
- R dạng nova: Lion bờm như mặt trời + 8 tia nắng giáng xuống, Polar Bear hai vòng gai băng, Sea Turtle mai + 10 ngọn sóng, Octopus tám xúc tu có giác hút + mực, Elephant bốn dấu chân + cột đá, Komodo sáu hàm cắn + khói thối.
- Buff: Wild Dog dấu chân bầy quanh + tàn lửa, Lion bờm lửa sau lưng, Salamander magma nhỏ giọt, Arctic Fox / Snow Leopard bão tuyết + sương băng, Sea Turtle vòm mai, Blue Crab hai càng bắt chéo, Boar vũng bùn, Rhino giáp đá, Armadillo đất, Jaguar hoa thị điện + sét, Eagle / Falcon gió nâng lông vũ, Eel plasma + sét, Reindeer cực quang + dấu móng.
- Cú đáp (dash nhảy) và lúc mở vùng: các khối của hệ bung lên (lửa, cụm băng, nước bắn, cột đá, chớp điện, vũng độc) rải không đều thay cho vòng.
- Đòn thường nặng / đòn cường hoá / cắn: bỏ vòng loang.
- Mặt đất theo hệ không còn hình vòng (gợn nước, sương băng đổi thành vết nước, tuyết, mảnh băng).

**Giữ nguyên:** vòng nhỏ ở hồi máu (`BeastHeal`) và khiên (`BeastShield`); mạng nhện của Tarantula; số liệu, hitbox, âm thanh.

**Kiểm chứng.** Release/Debug **1657 checks/bản, 0 failures**, build không cảnh báo. Ảnh Release trên màn hình laptop: `outputs/basepets4/` (`tigerR.png`, `tigerEFQ.png`, `m_tiger2.png`, `m_a.png`…`m_e.png` 40 chiêu của 23 pet, `r2/m_r2.png`, `r3/m_r3.png` sau chỉnh), Debug `dbg/m_dbg.png` (Tiger R, F).

**Còn mở.** Chưa chụp Q dạng dash/cắn của mọi pet (chỉ chiêu quạt, nổ, nova, buff và Q Tiger). Lion R vẫn là hình bờm tròn (hình mặt trời của bờm). Âm không đổi.

## 12. Chiêu có lực và chiều sâu, băng có sương + hạt (2026-12-08, lượt 2)

Chủ dự án gửi 20 ảnh chụp chiêu (Arctic Fox Q/E/R, Polar Bear Q/E/R, Reindeer E, Sea Turtle Q/R, Crocodile E/R, Boar R, Rhino R, Elephant E/R, Armadillo R, Jaguar R, Golden Eagle R, Electric Eel R, Eagle/Falcon bổ nhào, Scorpion R) và yêu cầu "nhìn lực hơn và chỉn chu hơn"; riêng hệ băng thêm sương băng và nhiều hạt băng; sửa E Reindeer tràn màn hình; buff R Reindeer (mảnh băng mọc trên đường húc, nhiều hạt băng, đâm trúng thì nổ băng); các pet còn lại đẹp hơn, có chiều sâu, nhiều hạt theo hệ.

**Lỗi đã sửa.**
| Lỗi | Nguyên nhân | Sửa |
|---|---|---|
| Reindeer E Aurora Glow tràn màn hình | `SkillSystem` truyền bán kính hồi máu (420) cho `BeastBuff` | Buff dùng `pet.Radius() × 2,2`; `BeastBuff` giới hạn 120 |
| Hạt băng hiện thành tia vàng | `ElementBits` nhánh Ice thiếu `break`, rơi xuống Spark | Viết lại `ElementBits` theo từng hệ |
| Bụi nâu ở mọi hệ | `Dust` dùng màu mặc định | `DustTint(e)` theo hệ |
| Cột đá to trùm Rhino khi đáp | Dấu riêng lấy cỡ theo bán kính vùng | Giới hạn 30–34 |
| Vết nứt đất thành que đen to (Elephant E/R, Boar, Armadillo, cú nện đất) | Một sprite `EarthCracks` phóng theo bán kính 200–310 | `CrackField`: một vết giữa ≤ 90 + 5–8 vết nhỏ rải quanh |
| Vùng nước có vòng gợn tròn | Decal `WaterRipple` | `WetGround`: vài vết nước loang |

**Lớp mới (`src/systems/BeastVfx.cpp`).**
- `FrostMist` (sương băng sát đất, trôi chậm), `IceDust` (hạt băng + bông tuyết lấp lánh), `IceExplosion` (cụm băng giữa, vòng cụm băng, mảnh băng văng, sương, rung, âm `ice/shard_hit` + `ice/fracture_freeze`).
- `Atmos(e)`: lớp không khí theo hệ (lửa: khói + tàn lửa; băng: sương + hạt băng; nước: hơi nước, giọt, bong bóng; đất: bụi, sỏi, đá; sét: tia điện + đốm sáng; độc: khói tím, bong bóng, giọt nọc) thêm vào chiêu quạt, nổ quanh thân, nova, buff, cú đáp.
- `GroundShade`: bóng tối mềm dưới chiêu lớn cho chiều sâu.

**Từng chiêu.**
- Băng (Arctic Fox, Polar Bear, Snow Leopard, Reindeer): mọi chiêu thêm sương + hạt băng; Q/R đáp và chiêu nổ là nổ băng; E Blizzard Tail là luồng gió tuyết quét ngang quạt; Polar Bear E/R vương miện gai băng trong sương.
- **Reindeer R Northern Stampede:** đường húc mọc mảnh băng hai bên (cụm băng), dấu móng, sương, hạt băng; đâm trúng: nổ băng lớn (cỡ 40, lực 1,6).
- Chiêu quạt (E Tail Whip, Blizzard Tail, Tempest Wings…): dấu riêng của pet đặt lên từng mục tiêu trúng (`SkillSystem` cone), không còn rải dấu cố định.
- Electric Eel R Megavolt: mỗi mục tiêu trong chuỗi có cầu plasma + tia sét tách.
- Cú đáp đất (Rhino, Armadillo, Elephant): nứt rải quanh + cột đất trồi + bụi theo màu đất.

**Vùng đất có sự sống** (`GroundZone::style` 3/4/5, `WorldRenderer::DrawBeastZone` trong `src/render/BeastRenderer.cpp`, hạt `vfx::BeastStyleZoneTick`). Nền là cụm vết mềm chồng nhau có mép thở, không vẽ đĩa hay viền tròn.
- 3 Crocodile R River Ambush: nước đục xanh rêu, sóng xoáy chậm, ánh lấp lánh; bong bóng, nước bắn, hàm cá sấu đớp lên (âm `beast/bite` nhỏ), hơi nước.
- 4 Boar R Stampede Quake: đất nâu rung, vết nứt, đá nảy trên mặt đất; bụi, sỏi bắn, cột đất trồi, dấu móng.
- 5 Scorpion R Venom Eruption: vết loang tím, vũng nọc nhỏ, đốm sáng chanh; bong bóng, nọc phun lên, ngòi đâm lên.

**Giữ nguyên:** số liệu, hitbox, hồi chiêu, âm (chỉ thêm gọi âm có sẵn ở nổ băng và hàm cá sấu).

**Kiểm chứng.** Release/Debug **1657 checks/bản, 0 failures**, build không cảnh báo. Ảnh Release trên màn hình laptop: `outputs/basepets5/` (`m_ice.png` băng + Reindeer E/R, `m_we.png` Water/Earth, `m_lp.png` Lightning/Poison, `b/m_b.png` sau chỉnh: Boar, Crocodile R, Rhino, Elephant, Armadillo, Jaguar, Eel, Scorpion, Eagle, Sea Turtle).

**Còn mở.** Âm chưa nghe. Chưa chụp Falcon/Eagle Q bổ nhào sau lượt này. Hình là bản đầu, chờ chủ dự án xem trong game.

## 13. Pet Test: đổi pet bằng P (2026-12-08, lượt 3)

Chủ dự án: "làm phiên bản test pet khi tôi ấn P có thể đổi pet, cứ chạy đi chạy lại lệnh mệt quá".
- Mở: nhấp đúp `Test Pets.cmd` (gốc dự án; tham số tuỳ chọn = id pet đầu, mặc định `red_fox`), hoặc `build/release/ELYMON.exe --pet-test [pet] --monitor laptop`. `--pet-test` là tên khác của `--vfx-lab`.
- Trong lab: đủ 30 pet trong bộ sưu tập (Lv 40, cộng hết điểm kỹ năng). **P** hoặc **`** mở Pet Collection; chọn pet, **Equip Pet** / Enter: lab dựng lại ngay với pet đó, không có 15 s chờ đổi pet. `[` `]` vẫn đổi pet trước/sau.
- Tạm dừng lab: **Backspace** (trước là P; bản đầu dùng O nhưng O sát P, chủ dự án bấm nhầm nên tưởng game bị đóng băng). Khi dừng có biển đỏ "PAUSED - press Backspace to resume"; đổi pet luôn tự bỏ dừng. Bảng VFX LAB ẩn khi bộ sưu tập mở. Ảnh `outputs/pettest/paused.png`, `unpaused_after_swap.png`.
- Code: `Game::SetUpVfxLab` (sở hữu mọi pet: `GameSession::DevOwnPet(id, 40, allRanks)`), lệnh `EquipPet` trong lab gọi `SetUpVfxLab(id)`; `--open-collection`, `--swap-pet id N` chạy được trong lab.
- Không ghi save thật; game thường không đổi (đổi pet ngoài lab vẫn theo luật cũ).
- Kiểm chứng: Release/Debug 1657 checks/bản, 0 failures; ảnh `outputs/pettest/` (bộ sưu tập 30/30, sau khi đổi sang Polar Bear tung Q/E/F/R); đã chạy `Test Pets.cmd jaguar` (mở đúng `--pet-test jaguar --monitor laptop`).
- Mất tiếng (chủ dự án báo sau một lúc chơi): đổi pet 15 lần liên tục (`--lab-cycle 400`, 6000 khung) xong còn 1 kênh âm, không rò; đổi qua bộ sưu tập (`--open-collection --swap-pet id N` giờ bấm đúng nút Equip) rồi tung chiêu: 9–11 kênh đang phát. Không tìm thấy lỗi âm. Trong lab M là tắt tiếng (ngoài game M là bản đồ), trước chỉ báo bằng dòng chữ đổi màu đỏ; giờ có biển đỏ "SOUND MUTED - press M to unmute" (`--lab-mute-at N`, ảnh `outputs/pettest/muted.png`). Nếu vẫn mất tiếng khi không có biển này: xem số "voices" trên bảng VFX LAB và báo lại (có thể do Windows đổi thiết bị âm thanh).

## 14. Komodo R, Dart Frog F, Tarantula F làm lại (2026-12-08, lượt 4)

Chủ dự án (3 ảnh): Komodo R "nhìn qua loa", cần lực hơn, nhiều hiệu ứng và hạt hơn; Frog F "quá qua loa"; Tarantula F "tôi không thích hiệu ứng này".
- **Nhịp hiệu ứng (mới):** `EffectsSystem::SetEmitDelay(t)` / `EmitDelay()`; mọi hạt (`Particle::delay`), dấu trên đất (`VfxDecal::delay`) và `Sound` phát trong lúc trễ > 0 sẽ bắt đầu sau t giây (`SoundLater`, hàng `delayedSounds_`). Renderer bỏ qua phần tử còn trễ. `Shake` và `Bolt` không trễ. Trong `BeastVfx.cpp` dùng `Beat` (RAII, lồng được).
- **Komodo R Primal Frenzy** (`KomodoFrenzy`): đất tối và vết loang ô liu, mây thối cuộn ra sát đất; 9 hàm `komodo_jaw` đớp theo xoắn ốc góc vàng (0,3 → 0,85 bán kính, 0,085 s một cú), mỗi cú: dấu răng, nước dãi, vết loang, bụi, đầu lâu độc ở cú 2/5/8, âm `beast/bite`; 0,9 s: 4 hàm lớn khép vào giữa, 30 giọt nọc, mây thối thứ hai, 6 vết loang, 4 đầu lâu, `impact_heavy`; 1,05 s: 18 đốm sáng chảy về komodo (hút máu). Không còn `Atmos` (khối tím) ở chiêu này.
- **Dart Frog F Skin Secretion** (`FrogSecretion`): da bóng (quầng xanh lam nhẹ, không còn quầng trắng), 12 bọt nhớt; 3 đợt (0 / 0,13 / 0,26 s) giọt `FrogDrop` + giọt nhỏ xanh lam, âm `beast/spit`; 14 vết `FrogSplat` rơi trong 0,22–0,62 s, mỗi vết có khói độc + nước bắn, vài ánh vàng; sương xanh lam lan sát đất. Không còn `Atmos`. Vòng khiên quanh ếch là hiệu ứng khiên có sẵn.
- **Tarantula F Hair Flick** (`HairFlick`): bụi nâu gỉ trôi theo quạt (20 đám), 22 chùm `hair_tuft` xoay lộn (hai nhịp), 30 ánh lông, giọt nọc xanh chanh, 7 chùm lông đọng trên đất 2,2 s. Bỏ: vệt `Spark` nâu, dấu tơ trắng rải trên quạt (dấu riêng của tarantula), `Atmos` độc tím. Mục tiêu trúng: `vfx::HairFlickHit` (chùm lông, bụi, giọt nọc) thay cho `BeastSignatureHit` (`SkillSystem` vòng quạt, khi `fx == "spit"`).
- Sprite mới `assets/svg/vfx/beast/komodo_jaw.svg`, `hair_tuft.svg` (`tools/gen_beast_vfx_svg.py`); `VfxSprite::KomodoJaw` (nướng lớn), `HairTuft`.
- Không đổi số liệu, hitbox, âm (chỉ dùng lại âm có sẵn, phát theo nhịp; chưa nghe).
- Kiểm chứng: Release/Debug 1657 checks/bản, 0 failures; ảnh `outputs/basepets6/` (`m_komodo.png`, `m2.png`, `m3.png`, `dbg_komodo_130.png`).

## 15. R của Eagle, Falcon, Jaguar, Salamander làm lại (2026-12-08, lượt 5)

Chủ dự án (4 ảnh): R của eagle, falcon, jaguar, salamander cần ngầu, lực, nhiều hiệu ứng và hạt theo nguyên tố hơn; eagle thêm sét; jaguar và falcon thêm "bùng nổ"; salamander không làm kiểu chất lỏng như lava (lava là nguyên tố Mythical của Magma).
- **Nhịp:** `LightningBolt::delay` (tia sét tạo trong `Beat` đánh xuống đúng nhịp, renderer bỏ qua khi còn trễ), `EffectsSystem::Shake` trong lúc trễ → `delayedShakes_`. `vfx::BeastSignature(petId, ultimate)` + `CurrentBeastUltimate()`; `SkillSystem::Execute` mở với `s.slot == "R"`, lao giữ cờ trong `Pet::dashUltimate` (PetController).
- **Sprite mới** (`tools/gen_beast_vfx_svg.py`, `assets/svg/vfx/beast/`): `storm_eagle` (đại bàng sải cánh, lông cánh xoè, sét dọc mép cánh; nướng lớn), `falcon_stoop` (chim cắt bằng sét, cánh khép), `jaguar_spirit` (mặt báo đốm bằng ánh bão, hoa thị, vương miện sét; nướng lớn), `salamander_spirit` (kỳ nhông bằng lửa, đốm than; nướng lớn), `fire_whirl` (xoáy lửa).
- **Golden Eagle R Tempest Wings** (`EagleTempest`): bóng tối bão trên quạt, hồn đại bàng lao dọc quạt (0,5 tầm, 0,55 s), 20 luồng gió + 22 lông vũ + 12 lông rơi chậm; 7 `SkyStrike` (tia dày + lõi trắng + nhánh, chớp, plasma, nhánh sét trên đất, vết cháy xanh, tia điện, bụi, âm `lightning/thunder_strike`) dọc đường bay 0,06–0,48 s, nối nhau bằng tia điện; 0,62 s: hai `SkyStrike` lớn ở cuối quạt + 7 nhánh sét + lông vũ, rung 0,16. Bỏ dấu riêng rải trên quạt.
- **Peregrine Falcon R Thunder Stoop:** lúc lao `FalconLaunch` (sét + gió dội ngược); khi bay `FalconTrail` (bóng chim cắt sét cộng sáng, vết cháy xanh, nhánh sét, tia điện, đường bay nổ trễ 0,22–0,36 s); đáp `FalconThunderclap` (3 tia sét, chớp trắng, plasma lớn, 10 nhánh sét, 22 tia điện, 16 lông, 16 mảnh đá, hố cháy + 6 vệt, rung 0,34; 6 vụ nổ phụ nối bằng tia điện 0,08–0,23 s; 5 tia sét dư chấn 0,3–0,66 s). Q Stoop Dive giữ nguyên.
- **Jaguar R Thunder Ambush:** `JaguarTakeoff` (sét + gió + tiếng gầm), `JaguarTrail` (nhánh sét, tia điện, hoa thị xanh trên đất), `JaguarAmbush` (sét đánh, mặt báo đốm 0,42 bán kính bay lên, vuốt xanh + vuốt vàng chéo, hoa thị lớn + vết cháy trên đất, plasma, 9 nhánh sét, đá văng, rung 0,32; vòng 8 `SkyStrike` 0,12–0,37 s; 0,48 s 7 hoa thị loé + nhánh sét dài). Lúc tụ lực: mặt báo đốm nhỏ hiện trên đầu.
- **Fire Salamander R Firestorm** (id vẫn `lava_flood`, chỉ đổi tên và mô tả trong `data/skills.json` + `tools/gen_base_pets_data.py`; icon sinh lại bằng `tools/gen_base_pet_icons.py`, chỉ icon này đổi): `SalamanderFirestorm` (hồn kỳ nhông 0,62 bán kính, quả cầu lửa, 28 lưỡi lửa, 30 tàn lửa, gió nóng, khói; 11 `FirePillar` theo xoắn ốc 0,08–0,63 s, mỗi cột: lưỡi lửa phun thẳng lên, `FireBurst`, tàn lửa, vết cháy; 3 xoáy lửa). Vùng là style 6: `BeastStyleZoneTick` (lửa liếm, tàn lửa, cột lửa nhỏ, xoáy lửa, khói nhạt), `DrawBeastZone` (đất cháy xém, ánh lửa chập chờn, than hồng lấp lánh; không vẽ mặt chất lỏng).
- Không đổi số liệu, hitbox, âm (dùng lại âm có sẵn theo nhịp; chưa nghe).
- Kiểm chứng: Release/Debug 1657 checks/bản, 0 failures; ảnh `outputs/basepets7/` (bản Debug `m2_a.png`, `m2_b.png`, `v3_fire_salamander_170.png`; bản Release `m_rel.png`).

## 16. R của 18 Base Pet còn lại làm lại (2026-12-08, lượt 6)

Chủ dự án hài lòng với lượt 5 và yêu cầu R của các pet còn lại hệ Fire (African Wild Dog, Lion), Ice, Water, Earth, Poison (trừ starter) cũng bùng nổ, đẹp, chỉn chu như vậy; Poison đã đẹp nhưng thêm không khí "chết chóc"; Earth và Ice cần cải thiện nhiều, nhiều hiệu ứng và hạt hơn.
- **Khung chung:** mọi hàm mới nằm trong khối "round 6" của `src/systems/BeastVfx.cpp`, chỉ chạy khi `g_ultimate` (R). Helper: `Upright` (vật đứng trên đất), `LeanFrom`, `IceSpike` / `RockSpike` / `WaterSpout` (mọc lên, giữ, vỡ thành mảnh / sụp thành bọt nước theo `Beat`), `DeathSkullRise`, `Miasma` (khói thối mỏng, alpha 0,28), `Icefall`, `FrostNova` (nổ băng + các vòng gai băng từng nhịp + tuyết), `SpikeWaves` (các vòng gai đá từng nhịp, ánh sáng ấm mỗi đợt), `EarthFallout` (đá tảng, mảnh vụn, bụi cuộn).
- **Sprite mới** (`tools/gen_beast_vfx_svg.py`, đều nướng lớn): `frost_spike`, `stone_spike` (khối đặc: cel + mực), `geyser` (chất lỏng, viền xanh đậm, không mực; từ 2026-12-09 là một chùm tia nước toả rộng hình quạt, xem cuối mục), `death_skull` (đầu lâu tử khí, hốc mắt chanh), `fire_hound` (chó hoang lửa nhìn từ trên, tai tròn lớn: xoay theo hướng chạy mà không lộn ngược), `sun_lion` (mặt sư tử lửa, bờm tia nắng), `ice_bear` (mặt gấu bắc cực bằng băng, vương miện gai băng), `tentacle` (xúc tu bạch tuộc có giác hút, cel + mực). `VfxRenderer` neo `frost_spike`, `stone_spike`, `geyser` (0,94) và `tentacle` (0,95) ở chân.
- **Chuỗi R** (`SkillSystem` ChainLightning): khi `s.slot == "R"` mỗi chặng đặt `SetEmitDelay(0,09 × i)`; sát thương vẫn áp ngay như cũ.
- **Tụ lực R** (`BeastChargeStart`): Lion bờm + ánh vàng; Fire lưỡi lửa; Ice sương + bụi băng + gió; Earth bụi + mảnh vụn + nứt; Water giọt + bong bóng; Poison khói thối + bong bóng.
- **African Wild Dog Pack Blitz** (`PackBlitzBounce`): mỗi chặng một chó lửa chạy (0,17 s) trên vệt cháy có dấu chân, cắn (dấu răng, `FireBurst`, lưỡi lửa, vết cháy); mục tiêu cuối: 6 chó lửa bung ra, 7 `FirePillar`, 30 lưỡi lửa, dấu chân cháy, khói, rung 0,26.
- **Lion Pride Sunfall** (`LionSunfall`): mặt `sun_lion` bay trên đầu, bờm, 12 tia nắng quét đất, 12 tia nắng giáng theo xoắn ốc (0,12–0,67 s) thành `FirePillar`; 0,8 s loé lửa (ánh sáng đã giảm để không trắng xoá).
- **Arctic Fox Frostfall Pounce:** `FoxFrostLaunch`, `FoxFrostTrail` (bụi băng, sương, mảnh băng, gai băng nhỏ mọc dưới đường bay), `FoxFrostfall` (`FrostNova` 2 vòng + 6 `Icefall`).
- **Polar Bear Glacier Crush** (`PolarGlacier`): mặt `ice_bear`, dấu chân lớn, `FrostNova` 3 vòng (6/10/14 gai), 0,75 s gió tuyết + mảnh băng.
- **Snow Leopard Avalanche Strike** (`AvalancheBounce`): mỗi chặng tuyết lở (gió, sương, tuyết), vuốt băng, `IceExplosion`, 2 gai; chặng cuối `FrostNova` 2 vòng + khối băng rơi + 4 `Icefall`.
- **Reindeer Northern Stampede:** `ReindeerAurora` (3 dải cực quang + nổ băng), `ReindeerStampedeStep` (gai băng hai bên, cực quang, dấu móng, sương, bụi băng), `ReindeerFinale` ở cuối đường chạy (`FrostNova` 2 vòng, 4 dải cực quang, 4 `Icefall`).
- **Sea Turtle Ancient Tide** (`TurtleTide`): mai lục giác sáng, 3 đợt sóng (11 ngọn mỗi đợt, lệch góc/tốc độ/thời điểm nên không thành vòng), 10 `WaterSpout`, nền ướt, bong bóng.
- **Crocodile River Ambush** (`CrocAmbush`): nền đục, 12 ngọn sóng xoáy vào, 0,14 s hai hàm (`komodo_jaw` nhuộm xanh rêu) đớp giữa + cột nước lớn + dấu răng, 8 cột nước quanh mép; vùng style 3 thêm cột nước thỉnh thoảng.
- **Octopus Kraken Embrace** (`KrakenEmbrace`): 7 vệt mực trên đất (không còn một đĩa tối), 8 xúc tu ngoi lên lần lượt nghiêng vào trong, 0,62 s cùng quật vào giữa (dải xúc tu + giác hút + nước bắn), rung 0,28.
- **Blue Crab Tidal Pincers** (`CrabTidalPincers`): 12 ngọn sóng tràn quạt, hai càng khổng lồ kẹp vào, 0,22 s va nhau (cột nước, nước bắn, rung 0,26), 5 cột nước dọc mép xa.
- **Wild Boar Stampede Quake** (`BoarQuake`): ngà + nứt đất, `SpikeWaves` 3 đợt (gai 0,46 bán kính), dấu móng theo đợt, đá tảng; vùng style 4 thêm gai đá trồi.
- **Rhinoceros Earthshaker:** `RhinoLaunch`, `RhinoRuptureStep` (gai đá 66–92 hai bên đường húc, nứt, mảnh vụn, bụi), `RhinoEarthshaker` (sừng, nứt lớn, cột đá, `SpikeWaves` 2 đợt, đá tảng, dư chấn 0,5 s).
- **Elephant Titan Quake** (`TitanQuake`): tiếng rống, 4 cú giẫm cách 0,18 s (dấu chân tròn, nứt, bụi, 4 gai mỗi cú), 0,78 s 14 gai lớn trồi quanh + cột đá + đá tảng + lá.
- **Armadillo Burrow Eruption:** khi đào `ArmadilloBurrowStep` (bụi, nứt, cục đất); `ArmadilloEruption` (đất phồng, 0,08 s phun 18 tảng đá + cụm 5 gai giữa, 6 tia gai toả hình sao 0,14–0,28 s, bụi).
- **Poison:** `ScorpionDeath` (vết chết tối dưới vùng, khói thối, 10 ngòi theo xoắn ốc, 5 đầu lâu + đầu lâu lớn, nọc bắn; vùng style 5 thêm đầu lâu + khói thối), `TarantulaDeath` (bóng tối, 2 đợt tơ thêm, giọt nọc, 4 đầu lâu + đầu lâu lớn), `FrogMonsoonDeath` (trời tối, khói xanh lam đậm, 3 đầu lâu xanh lam; `FrogRainTick` ~7 % giọt rơi bốc đầu lâu), `KomodoDeath` (vết thối tối, 3 đầu lâu + đầu lâu lớn ở 0,95 s). Khói thối giữ mỏng (alpha ~0,28) để không thành khối tím.
- Các R này không còn chạy `Atmos` chung (Lion, Polar Bear, Sea Turtle, Octopus, Elephant; vùng Crocodile, Boar, Scorpion): nó tạo đĩa sương trắng/tím che giữa vùng.
- Không đổi số liệu, hitbox, âm (dùng lại âm có sẵn theo nhịp; chưa nghe).
- Kiểm chứng: Release/Debug 1657 checks/bản, 0 failures; ảnh `outputs/basepets8/` (`v2/m_*.png` cả 18 pet, `v3/m1.png`, `v3/m2.png` sau lần chỉnh, `debug/m.png` bản Debug).
- **Sửa 2026-12-09 (cột nước):** chủ dự án thấy cột nước dựng đứng (thân dài + chóp tròn) ở R của Sea Turtle, Crocodile, Blue Crab trông phản cảm. `geyser` vẽ lại thành chùm 11 tia nước toả quạt từ -160° tới -20° trên một vũng bắn tung (tia ngoài dài hơn, uốn ra ngoài ở ngọn, giọt bay khỏi ngọn), ba lớp màu, không còn một thân đứng; khung 160×128 (rộng hơn cao). `WaterSpout` vẽ chùm ở 0,66 chiều cao cột cũ (giữ diện tích chiếm chỗ), vẫn có vết loang và nước bắn. Mọi chỗ gọi `WaterSpout` (Sea Turtle, Crocodile kể cả vùng style 3, Blue Crab) đổi theo. Release/Debug 1657 checks/bản, 0 failures; ảnh `outputs/basepets8/v5/` (Debug).
- **Sửa 2026-12-09 (gai đá, gai băng):** chủ dự án không muốn kiểu một gai dài giữa hai gai ngắn hai bên (cùng lý do với cột nước). `stone_spike` và `frost_spike` vẽ lại thành một cụm 4 phiến đá/băng rộng chân, cao thấp không đều, phiến cao nhất lệch khỏi giữa, đỉnh vỡ vát chéo (không còn mũi nhọn), vết nứt chạy từ đỉnh xuống; khung 140×116 (rộng hơn cao). Đá đổi sang màu đá xám nâu (trước đây màu be nhạt nhìn như cọc gỗ). `RockSpike`/`IceSpike` vẽ cụm ở 0,72 chiều cao cũ, mảnh văng hạ theo. Armadillo phun ở giữa 5 cụm → 3 cụm (cụm rộng hơn nên 5 cụm dính thành một khối). Băng đổi theo vì cùng bố cục. Release/Debug 1657 checks/bản, 0 failures; ảnh `outputs/basepets8/v7/`, `v7w/`, `v7r/` (Debug).

## 17. Hồi chiêu R và R dạng lướt (2026-12-09)

Chủ dự án đưa hồi chiêu R mong muốn ở Lv 40 (bậc 3, đủ 3 điểm) cho 11 pet và yêu cầu Lv 10 không hồi quá nhanh như vậy.
Bậc 3 = số chủ dự án đưa; bậc 1 ≈ 1,4 × bậc 3 (làm tròn); bậc 2 ở giữa. Chỉ đổi `cooldown`.

| Pet | Chiêu R | Cũ (Lv 10/25/40) | Mới (Lv 10/25/40) |
|---|---|---|---|
| Snowy Owl (starter) | Glacial Bloom | 60 / 54 / 48 | 21 / 18 / 15 |
| Arctic Fox | Frostfall Pounce | 55 / 50 / 45 | 28 / 24 / 20 |
| Reindeer | Northern Stampede | 55 / 50 / 45 | 28 / 24 / 20 |
| Crocodile | River Ambush | 55 / 50 / 45 | 52 / 44,5 / 37 |
| Octopus | Kraken Embrace | 55 / 50 / 45 | 50 / 43 / 36 |
| Blue Crab | Tidal Pincers | 55 / 50 / 45 | 50 / 43 / 36 |
| Wild Boar | Stampede Quake | 55 / 50 / 45 | 56 / 48 / 40 |
| Elephant | Titan Quake | 60 / 54 / 48 | 60 / 51,5 / 43 |
| Armadillo | Burrow Eruption | 55 / 50 / 45 | 50 / 43 / 36 |
| Tarantula | Silk Cocoon | 60 / 54 / 48 | 45 / 38,5 / 32 |
| Komodo Dragon | Primal Frenzy | 55 / 50 / 45 | 50 / 43 / 36 |

**R dạng lướt dừng ở mục tiêu** (Arctic Fox, Reindeer, Rhinoceros, Armadillo, Jaguar, Peregrine Falcon). Lỗi cũ: R có tụ lực
(`chargeTime`) luôn lướt hết `dashDistance`, nên khi quái ở gần trước mặt pet lướt qua và đáp sau lưng nó.
`SkillSystem::PlanDash` (dùng chung cho đòn, vạch ngắm và vạch báo lúc tụ lực):
- R: mục tiêu = quái gần con trỏ (trong 160, với tới được); không có thì quái đầu tiên trên làn dọc hướng ngắm
  (rộng max(60, pathWidth/2) + bán kính quái). Lướt thẳng vào vị trí hiện tại của nó (ngắm lại khi hết tụ lực) và dừng:
  chiêu nhảy (`leap`) đáp lên mục tiêu (dừng cách tâm 0,3 × tổng bán kính), chiêu húc dừng khi tông vào (0,7 × tổng bán kính;
  đường húc đã trúng nó). Quãng lướt trong [30, dashDistance].
- Không có quái: lướt tới con trỏ, giới hạn [70 nhảy / 90 húc, dashDistance] (như Q).
- Q và các chiêu lướt khác không đổi. Không đổi sát thương, tầm tối đa, hitbox, vùng nổ khi đáp.

Kiểm chứng: Release/Debug 1661 checks/bản, 0 failures (+4 test, 2 test Snowy Owl hạ ngưỡng hồi chiêu 40 → 15 s);
ảnh `outputs/rdash/` (Debug, lab bắn R vào bia gần: cả 6 pet dừng ở bia, Jaguar có ảnh vạch báo lúc tụ lực).

## 18. Thú hoang của 24 Base Pet theo biome (2026-12-09, lượt 2)

Biome, tính cách (hung dữ / tự vệ / hiền) và chỉ số dạng hoang theo danh sách chủ dự án: xem `docs/WILDLIFE_DESIGN.md` §11.
Không vẽ thêm rig (đã có từ §1–§9). Release/Debug 1668 checks/bản, 0 failures; ảnh `outputs/wild24/`.

## 19. Làm lại VFX của cả 30 pet (2026-12-22, VFX Overhaul giai đoạn 2)

Phần hình của các mục trước (§9–§16) được thay: mỗi pet một hàm trong `src/systems/pets/`, bảng ngôn ngữ từng pet ở
`docs/VFX_OVERHAUL.md` §2. Số liệu, cơ chế, âm không đổi.

**2026-12-23:** chỉ 5 pet hệ Earth và Polar Bear được làm vỡ mặt đất; các pet khác dùng hiệu ứng của nguyên tố mình (`docs/VFX_OVERHAUL.md` §2b).

**2026-12-23 (lượt 3):** bỏ mọi mảng trông như chất lỏng dưới đất của 30 pet, thay bằng vết mềm một tông và vài chi tiết sống của nguyên tố
(`docs/VFX_OVERHAUL.md` §2c).
