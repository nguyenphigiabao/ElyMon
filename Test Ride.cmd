@echo off
rem Ride Test (2026-12-19): try the Saddle on a Mythical pet on the Azure Coast (by the sea).
rem   "Test Ride.cmd" [pet]
rem   pet = the Mythical pet you ride (default yeti), one of the 18:
rem         phoenix magma_chimera cerberus  yeti glacial_qilin frost_wyrm  leviathan kraken hippocampus
rem         thunderbird raiju storm_pegasus  behemoth world_turtle gargoyle  hydra basilisk manticore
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
if "%PET%"=="" set PET=yeti
start "" "build\release\ELYMON.exe" --quickstart %PET% --pet-level 40 --view coast --ride-test --monitor laptop
