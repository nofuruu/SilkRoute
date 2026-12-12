#!/usr/bin/env bash
# Benchmark runner untuk Silkroute.
# Menjalankan lima benchmark baku (K6) dan menulis benchmark_results.csv
# + tabel ringkas ke stdout.
#
# Pemakaian: bash tools/benchmark.sh [path_ke_silkroute_cli]

set -euo pipefail

CLI="${1:-./build/silkroute_cli}"
OUT_CSV="${2:-benchmark_results.csv}"

if [ ! -x "$CLI" ]; then
    echo "CLI tidak ditemukan atau tidak executable: $CLI" >&2
    exit 1
fi

# Benchmark baku (K6): nama W H NETS SEED LAYERS
# `large` memakai 4 layer karena board 100x70/150 net over-capacity pada 2 layer.
declare -a BENCHMARKS=(
    "small 60 40 40 1 2"
    "mid-a 60 40 60 2 2"
    "mid-b 60 40 60 3 2"
    "mid-c 60 40 60 4 2"
    "large 100 70 150 7 4"
)

TMPDIR=$(mktemp -d)
trap 'rm -rf "$TMPDIR"' EXIT

echo "benchmark,w,h,nets,layers,seed,routed,total,overused,vias,length,iterations,ms,verify" > "$OUT_CSV"

echo "============================================"
echo "Hasil Benchmark Silkroute"
echo "============================================"
printf "%-8s %s\n" "Benchmark" "routed/total overuse via length ms verify"

for bm in "${BENCHMARKS[@]}"; do
    read -r name w h nets seed layers <<< "$bm"
    svg="$TMPDIR/${name}.svg"
    # Jalankan CLI dengan --json agar output terstruktur
    json_out=$("$CLI" --w "$w" --h "$h" --nets "$nets" --layers "$layers" --seed "$seed" --svg "$svg" --json 2>/dev/null || true)

    # Parse JSON dengan python3 (tidak ada dependensi eksternal di luar stdlib)
    parsed=$(python3 -c "
import json, sys
try:
    d = json.loads(sys.stdin.read())
except Exception as e:
    print('PARSE_ERROR', e)
    sys.exit(1)
print(d.get('routed','?'), d.get('total','?'), d.get('overused','?'), d.get('vias','?'),
      d.get('length','?'), d.get('iterations','?'), f\"{d.get('ms',0):.1f}\", d.get('verify','?'))
" <<< "$json_out")

    if echo "$parsed" | grep -q "PARSE_ERROR"; then
        echo "$name: GAGAL parse JSON ($parsed)" >&2
        echo "$name,$w,$h,$nets,$layers,$seed,?,?,?,?,?,?,?,PARSE_ERROR" >> "$OUT_CSV"
        continue
    fi

    read -r routed total overused vias length iterations ms verify <<< "$parsed"

    echo "$name,$w,$h,$nets,$layers,$seed,$routed,$total,$overused,$vias,$length,$iterations,$ms,$verify" >> "$OUT_CSV"

    status="$verify"
    if [ "$verify" = "True" ]; then status="LULUS"; else status="GAGAL"; fi
    printf "%-8s %sL %s/%s overuse=%s via=%s length=%s ms=%s %s\n" \
        "$name" "$layers" "$routed" "$total" "$overused" "$vias" "$length" "$ms" "$status"
done

echo "============================================"
echo "CSV ditulis ke: $OUT_CSV"
