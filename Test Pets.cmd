@echo off
rem Pet Test (2026-12-08): VFX Lab beside the practice targets, pet Lv 40 with every skill, no cooldowns.
rem P (or `) opens the Pet Collection: Base Pets (30) and Mythical Pets (18) tabs, Equip swaps at once. [ ] = previous / next pet.
rem Every weapon too (2026-12-23), you are Lv 50: 1 Greatsword, 2 Dual Daggers, 3 Warhammer, 4 Spear, 5 Heavy Crossbow,
rem 6 Arcane Staff, 7 Crystal Launcher, 8 ElemenStaff (8 again = next element), 9 Starfall Glaive. Hold LMB = charged attack.
rem K = the other row: 1 Serpent Fang, 2 Execution Cleaver, 3 Sword, 4 Bow, 5 Apple Crossbow, 6 Axe, 7 Pickaxe (K again = back).
rem Optional first argument = starting pet id, e.g.  "Test Pets.cmd" bengal_tiger
rem Throw-away run: never writes the real save.
cd /d "%~dp0"
set PET=%1
if "%PET%"=="" set PET=red_fox
if not exist "build\release\ELYMON.exe" (
    echo build\release\ELYMON.exe not found. Build first: cmake --build --preset release
    pause
    exit /b 1
)
start "" "build\release\ELYMON.exe" --pet-test %PET% --monitor laptop
