@echo off
rem Boss Test (2026-12-24): pick a boss, pick a pet, fight at once.
rem   "Test Bosses.cmd" [boss id] [pet id]      (nothing = a numbered list; no pet = the Starter Select)
rem You: Lv 50 with every weapon, 10,000 Gold and the materials for every armour set (Shop button next to the minimap).
rem 1-9 = the nine weapons; K = the other row: 1 Serpent Fang, 2 Execution Cleaver, 3 Sword, 4 Bow, 5 Apple Crossbow,
rem 6 Axe, 7 Pickaxe (K again = back).
rem Your pet: Lv 40 with every skill. P opens the Pet Collection: 30 Base Pets and 18 Mythical Pets, Equip swaps at once.
rem Throw-away run: never writes the real save.
setlocal enabledelayedexpansion
cd /d "%~dp0"
if not exist "build\release\ELYMON.exe" (
    echo build\release\ELYMON.exe not found. Build first: cmake --build --preset release
    pause
    exit /b 1
)
set BOSS=%~1
if "%BOSS%"=="" (
    echo  1 Brambleback          2 Ancient Treant
    echo  3 Rimefang             4 Frostwing Dragon
    echo  5 Duskweaver           6 Mycelium King
    echo  7 Sandscar Scorpion    8 Thorn Colossus
    echo  9 Reefbreaker         10 Abyssal Kraken
    echo 11 Cindermaw           12 Infernal Dragon
    set N=4
    set /p "N=Boss number [Enter = 4]: "
    set I=0
    for %%b in (brambleback ancient_treant rimefang frostwing_dragon duskweaver mycelium_king sandscar_scorpion thorn_colossus reefbreaker abyssal_kraken cindermaw infernal_dragon) do (
        set /a I+=1
        if "!I!"=="!N!" set BOSS=%%b
    )
)
if "%BOSS%"=="" (
    echo There is no boss with that number.
    pause
    exit /b 1
)
if "%~2"=="" (
    start "" "build\release\ELYMON.exe" --spawn-boss %BOSS% --monitor laptop
) else (
    start "" "build\release\ELYMON.exe" --spawn-boss %BOSS% --quickstart %~2 --monitor laptop
)
