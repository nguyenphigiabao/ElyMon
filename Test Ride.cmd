@echo off
rem Ride Test (2026-12-19): try the Saddle on a Mythical pet on the Azure Coast (by the sea).
rem   "Test Ride.cmd" [pet]
rem   pet = the Base Pet whose Mythical form you ride (default polar_bear = Yeti), e.g.
rem         red_fox (Phoenix)  lion (Magma Chimera)  polar_bear (Yeti)  crocodile (Leviathan)  golden_eagle (Thunderbird)
rem         peregrine_falcon (Storm Pegasus)  elephant (Behemoth)  cobra (Hydra) ... any of the 18
rem You: Lv 50, Celestial armour worn, the other four sets + Serpent Fang + Execution Cleaver in the bag (Tab),
rem hotbar 1-7 = the seven Shop weapons, 8 = Meat, 9 = Starfall Glaive. Your pet: Mythical Lv 40, every skill, Saddle on.
rem Left Ctrl near the pet = ride / get off, Shift = gallop. P = Pet Collection, Equip swaps at once.
rem Throw-away run: never writes the real save.
cd /d "%~dp0"
if not exist "build\release\ELYMON.exe" (
    echo build\release\ELYMON.exe not found. Build first: cmake --build --preset release
    pause
    exit /b 1
)
set PET=%~1
if "%PET%"=="" set PET=polar_bear
start "" "build\release\ELYMON.exe" --quickstart %PET% --pet-level 40 --view coast --ride-test --monitor laptop
