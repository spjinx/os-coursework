#!/usr/bin/env bash
# run_analysis.sh — Parameter sweep for CS4328 Project #1
#
# Produces three CSV files for plotting:
#   results_base.csv   — sweep base quantum
#   results_A.csv      — sweep priority scaling factor A
#   results_B.csv      — sweep age-penalty factor B
#   results_compare.csv — dynamic vs vanilla RR comparison
#
# Usage: bash run_analysis.sh   (or: make analysis)

set -euo pipefail

LAMBDA=12
AVG_SVC=0.06
BIN=./scheduler

if [[ ! -x "$BIN" ]]; then
    echo "Binary '$BIN' not found — running make first."
    make
fi

parse_metrics() {
    # Extract the "METRICS: tat cs rq" line from simulator stdout
    grep "^METRICS:" | awk '{print $2, $3, $4}'
}

echo "=== Sweeping base quantum (A=5, B=0.3) ==="
echo "base,avg_tat,avg_cs,avg_rq" > results_base.csv
for base in 0.005 0.01 0.02 0.03 0.05 0.07 0.10 0.15 0.20; do
    echo -n "  base=$base ... "
    output=$($BIN $LAMBDA $AVG_SVC $base 5 0.3 2>/dev/null)
    read tat cs rq <<< "$(echo "$output" | parse_metrics)"
    echo "$base,$tat,$cs,$rq" >> results_base.csv
    echo "TAT=$tat  CS=$cs  RQ=$rq"
done

echo ""
echo "=== Sweeping A — priority scale (base=0.02, B=0.3) ==="
echo "A,avg_tat,avg_cs,avg_rq" > results_A.csv
for A in 1 2 5 10 25 50 100 1000 1000000000000000000; do
    echo -n "  A=$A ... "
    output=$($BIN $LAMBDA $AVG_SVC 0.02 $A 0.3 2>/dev/null)
    read tat cs rq <<< "$(echo "$output" | parse_metrics)"
    echo "$A,$tat,$cs,$rq" >> results_A.csv
    echo "TAT=$tat  CS=$cs  RQ=$rq"
done

echo ""
echo "=== Sweeping B — age penalty (base=0.02, A=5) ==="
echo "B,avg_tat,avg_cs,avg_rq" > results_B.csv
for B in 0 0.05 0.1 0.2 0.3 0.5 0.75 1.0 2.0; do
    echo -n "  B=$B ... "
    output=$($BIN $LAMBDA $AVG_SVC 0.02 5 $B 2>/dev/null)
    read tat cs rq <<< "$(echo "$output" | parse_metrics)"
    echo "$B,$tat,$cs,$rq" >> results_B.csv
    echo "TAT=$tat  CS=$cs  RQ=$rq"
done

echo ""
echo "=== Recommended config vs Vanilla RR ==="
echo "config,avg_tat,avg_cs,avg_rq" > results_compare.csv

echo -n "  Dynamic RR (base=0.02, A=5, B=0.3) ... "
output=$($BIN $LAMBDA $AVG_SVC 0.02 5 0.3 2>/dev/null)
read tat cs rq <<< "$(echo "$output" | parse_metrics)"
echo "dynamic,$tat,$cs,$rq" >> results_compare.csv
echo "TAT=$tat  CS=$cs  RQ=$rq"

echo -n "  Vanilla RR (base=0.02, A=1e18, B=0) ... "
export SCHED_CSV="process_data_vanilla.csv"
output=$($BIN $LAMBDA $AVG_SVC 0.02 1000000000000000000 0 2>/dev/null)
unset SCHED_CSV
read tat cs rq <<< "$(echo "$output" | parse_metrics)"
echo "vanilla,$tat,$cs,$rq" >> results_compare.csv
echo "TAT=$tat  CS=$cs  RQ=$rq"

echo ""
echo "=== Generate priority-vs-TAT data for recommended config ==="
export SCHED_CSV="process_data_recommended.csv"
$BIN $LAMBDA $AVG_SVC 0.02 5 0.3 > /dev/null 2>&1
unset SCHED_CSV

echo "All sweep CSVs written:"
ls -lh results_*.csv process_data*.csv 2>/dev/null || true
