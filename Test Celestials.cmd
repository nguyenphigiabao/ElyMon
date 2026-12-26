@echo off
rem Celestial Test (2026-12-13): a crystal of the chosen kind wakes beside you at once.
rem   "Test Celestials.cmd" <kind> <tier> [level] [pet] [armor]
rem   kind  = verdant glacial shadow solar tidal magma
rem   tier  = small (Lv 15-20)  large (Lv 25-30)  ancient (Elite, Lv 35-40)
rem   level = optional, 1-99 (empty = rolled in the tier's band; below the band the stats stay at the band's floor)
rem   pet   = optional pet id (empty = pick one on the Starter Select)
rem   armor = optional starting armour set: leather knight guardian elemental celestial (needs a pet before it; empty = celestial)
rem You: Lv 50 in Celestial armour; hotbar 1-7 = the Shop weapons (hold LMB to charge), 8 = Meat, 9 = Starfall Glaive. The ElemenStaff is key 6 and
rem starts in hand: press 6 again = next element (Nature, Fire, Ice, Water, Earth, Lightning, Poison). Your pet: Lv 40 with every skill. In game, N = summon another crystal of the same kind.
rem K = next armour set (none, Leather, Knight, Royal Guardian, Elemental, Celestial): all four pieces at once, full HP;
rem the set is put back on after a respawn.
rem All 30 Base Pets and all 18 Mythical forms are owned: P opens the Pet Collection, Equip swaps at once (no wait, full HP).
rem Throw-away run: never writes the real save.
cd /d "%~dp0"
if "%~2"=="" (
    echo Usage:  "Test Celestials.cmd" kind tier [level] [pet] [armor]
    echo   kind  : verdant glacial shadow solar tidal magma
    echo   tier  : small [Lv 15-20]   large [Lv 25-30]   ancient [Elite, Lv 35-40]
    echo   armor : leather knight guardian elemental celestial [empty = celestial]
    echo   e.g.   "Test Celestials.cmd" glacial large 28
    echo          "Test Celestials.cmd" magma ancient 40 red_fox
    echo          "Test Celestials.cmd" magma ancient 40 red_fox knight
    echo   In game: 6 again = next ElemenStaff element, 9 = Starfall Glaive, K = next armour set, N = another crystal, P = swap pet
    pause
    exit /b 1
)
if not exist "build\release\ELYMON.exe" (
    echo build\release\ELYMON.exe not found. Build first: cmake --build --preset release
    pause
    exit /b 1
)
set SPEC=%~1:%~2
if not "%~3"=="" set SPEC=%SPEC%:%~3
set ARMOR=
if not "%~5"=="" set ARMOR=--armor %~5
if "%~4"=="" (
    start "" "build\release\ELYMON.exe" --celestial-test %SPEC% --monitor laptop
) else (
    start "" "build\release\ELYMON.exe" --celestial-test %SPEC% --quickstart %~4 %ARMOR% --monitor laptop
)
