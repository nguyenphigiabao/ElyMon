#!/usr/bin/env bash
# Graphics-quality evidence shots (before/after comparisons). Usage: bash tools/gfx_shots.sh "<out dir>" [extra flags]
set -u
OUT="$1"; shift
EXTRA=("$@")
EXE=./build/release/ELYMON.exe
mkdir -p "$OUT"
shot() {  # name, flags...
    local name="$1"; shift
    "$EXE" --monitor laptop "$@" "${EXTRA[@]}" --shot "$OUT/$name.png" >/dev/null 2>&1
}
shot world      --quickstart red_fox --view spawn --shot-frame 240
shot world_crop --quickstart red_fox --view spawn --shot-frame 240 --shot-crop 700 300 360 260 3
shot tundra     --quickstart polar_bear --view tundra --shot-frame 240
shot boss       --quickstart cerberus --pet-level 40 --spawn-boss frostwing_dragon --fixed-step --shot-frame 1700
shot boss_crop  --quickstart cerberus --pet-level 40 --spawn-boss frostwing_dragon --fixed-step --shot-frame 1700 --shot-crop 600 250 500 380 2
shot vfx        --vfx-lab phoenix --lab-cast R 60 --fixed-step --shot-frame 110
shot vfx_crop   --vfx-lab phoenix --lab-cast R 60 --fixed-step --shot-frame 110 --shot-crop 600 250 500 380 2
shot inventory  --quickstart red_fox --sample-items --open-inventory --shot-frame 120
shot inv_crop   --quickstart red_fox --sample-items --open-inventory --shot-frame 120 --shot-crop 300 150 420 300 3
shot hud_crop   --quickstart red_fox --hud-demo 1 --shot-frame 200 --shot-crop 600 820 560 170 3
shot settings   --open-settings --shot-frame 60
shot menu       --shot-frame 60
