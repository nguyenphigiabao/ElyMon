@echo off
rem Pet Test (2026-12-08): VFX Lab at the Training Ground, pet Lv 40 with every skill, no cooldowns.
rem P (or `) opens the Pet Collection with all 30 pets: Equip swaps at once. [ ] = previous / next pet.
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
