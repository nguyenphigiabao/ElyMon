#!/usr/bin/env bash
# Anti-aliasing benchmark (graphics-quality round): each scenario uncapped for S seconds per AA mode.
#   bash tools/bench_aa.sh "<out dir>" [seconds] [modes]
# Table: PYTHONIOENCODING=utf-8 python tools/bench_table.py "<out dir>" </dev/null
set -u
OUT="${1:?output directory}"
SECS="${2:-8}"
MODES="${3:-msaa fxaa off}"
EXE=./build/release/ELYMON.exe
mkdir -p "$OUT"
run() {  # label args...
    local label="$1"; shift
    for m in $MODES; do
        timeout $((SECS + 90)) "$EXE" --monitor laptop --aa "$m" "$@" --bench-uncapped --bench-seconds "$SECS" \
            --bench-label "${label}_${m}" --bench-out "$OUT/bench.txt" >/dev/null 2>&1 </dev/null
        echo "$label $m rc=$?"
    done
}
run explore   --quickstart red_fox --view spawn --bench-walk
run boss      --quickstart cerberus --pet-level 40 --spawn-boss infernal_dragon --fixed-step
run mythic_r  --vfx-lab storm_pegasus --lab-cast QEFR 60 --lab-every 120
run celestial --celestial-test magma:ancient:40 --quickstart hydra --pet-level 40
