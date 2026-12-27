@echo off
rem World Events Test (2026-12-27): start one world event right in front of you.
rem   "Test Events.cmd" [event] [biome] [pet]      (default meteor verdant red_fox)
rem   event: meteor, surge, herd, storm        biome: verdant, tundra, shadow, dunes, coast, inferno
rem You: Lv 50, Celestial armour, 1 ElemenStaff, 2 Starfall Glaive, 3 Crystal Launcher, pet Lv 40. N = animals. L = Bestiary, World Events page. Throw-away run: never writes the real save.
cd /d "%~dp0"
if not exist "build\release\ELYMON.exe" (
    echo build\release\ELYMON.exe not found. Build first: cmake --build --preset release
    pause
    exit /b 1
)
set EV=meteor_shower
if /i "%~1"=="surge" set EV=crystal_surge
if /i "%~1"=="herd" set EV=beast_migration
if /i "%~1"=="storm" set EV=elemental_storm
set AT=24106,42583
if /i "%~2"=="tundra" set AT=24422,3477
if /i "%~2"=="shadow" set AT=4698,6630
if /i "%~2"=="dunes" set AT=50733,31831
if /i "%~2"=="coast" set AT=48234,40907
if /i "%~2"=="inferno" set AT=10400,57844
set PET=%~3
if "%PET%"=="" set PET=red_fox
start "" "build\release\ELYMON.exe" --quickstart %PET% --pet-level 40 --staff-test --view %AT% --event %EV% --event-near 420 --monitor laptop
