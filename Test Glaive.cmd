@echo off
rem Starfall Glaive Test (2026-12-22): try the Celestial glaive in Verdant Forest.
rem   "Test Glaive.cmd" [pet]      (default red_fox)
rem You: Lv 50, Celestial armour, the glaive in hand, plus ElemenStaff (1) and Crystal Launcher (3) to compare. LMB = 3-hit combo;
rem 5 swings that hit fill the core, the next one releases the Astral Wave. Hold LMB, release when charged = Starfall Nova.
rem N = another ring of animals. Throw-away run: never writes the real save.
cd /d "%~dp0"
if not exist "build\release\ELYMON.exe" (
    echo build\release\ELYMON.exe not found. Build first: cmake --build --preset release
    pause
    exit /b 1
)
set PET=%~1
if "%PET%"=="" set PET=red_fox
start "" "build\release\ELYMON.exe" --quickstart %PET% --pet-level 40 --staff-test --weapon starfall_glaive --monitor laptop
