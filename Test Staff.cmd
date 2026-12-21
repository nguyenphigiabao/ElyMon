@echo off
rem Staff Test (2026-12-21): try the ElemenStaff and the fully evolved Arcane Staff in Verdant Forest.
rem   "Test Staff.cmd" [pet]      (default red_fox)
rem You: Lv 50, Celestial armour. Hotbar 1 = ElemenStaff (press 1 again = next element:
rem Nature, Fire, Ice, Water, Earth, Lightning, Poison; hold LMB = Elemental Orb), 2 = Arcane Staff at 200/200, 3 = Crystal Launcher, 4 = Meat.
rem Animals round you (Bear, Tiger, Elephant, Rhino are Elite). N = another ring of animals.
rem Throw-away run: never writes the real save.
cd /d "%~dp0"
if not exist "build\release\ELYMON.exe" (
    echo build\release\ELYMON.exe not found. Build first: cmake --build --preset release
    pause
    exit /b 1
)
set PET=%~1
if "%PET%"=="" set PET=red_fox
start "" "build\release\ELYMON.exe" --quickstart %PET% --pet-level 40 --staff-test --monitor laptop
