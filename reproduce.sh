#!/usr/bin/env bash
# reproduce.sh: rerun every count in results/ and compare exactly. See README.md.
#
#   ./reproduce.sh          controls, cross-check, L = 30 and L = 34 (about 28 min on 4 CPUs)
#   ./reproduce.sh quick    the same, stopping after L = 30 (about 1.5 min on 4 CPUs)
#
# Needs: a C compiler ($CC, default cc), python3 >= 3.7 (standard library only), coreutils, awk.
# Runs four processes at once. Work files go to $BLC_WORK (default ./work).
set -euo pipefail
cd "$(dirname "$0")"
ROOT=$PWD
WORK=${BLC_WORK:-$ROOT/work}
CC=${CC:-cc}
MODE=${1:-full}
case "$MODE" in full|quick) ;; *) echo "usage: ./reproduce.sh [quick]" >&2; exit 2 ;; esac
mkdir -p "$WORK"
BIN=$WORK/blc_enum

T0=$(date +%s)
step() { printf '\n== [+%ds] %s\n' "$(( $(date +%s) - T0 ))" "$*"; }
die() { echo "FAILED: $*" >&2; exit 1; }
same() { # same <produced> <stored>
  diff "$1" "$2" || die "$(basename "$2") differs from the stored result"
  echo "OK: identical to $2"
}

step "build: $CC -O2 scripts/blc_enum.c"
"$CC" --version 2>&1 | head -1
python3 --version
"$CC" -O2 -o "$BIN" scripts/blc_enum.c
echo "sha256 of scripts/blc_enum.c: $(sha256sum scripts/blc_enum.c | cut -d' ' -f1)"

# enumerate L: all programs of length 1..L, TMAX = 1000, four shards in parallel.
# Writes the number of printed lines (programs that beat the literal) and each shard's counts.
enumerate() {
  local L=$1 out=$2 s e k
  s=$(date +%s)
  for k in 0 1 2 3; do "$BIN" "$L" 1000 "$k" 4 > "$WORK/L${L}_$k.txt" 2> "$WORK/L${L}_$k.err" & done
  wait
  e=$(date +%s)
  {
    echo "lines printed (programs with |p| < |x| + 4): $(cat "$WORK"/L"${L}"_[0-3].txt | wc -l)"
    cat "$WORK"/L"${L}"_[0-3].err
  } > "$out"
  cat "$out"
  awk -v L="$L" '/^shard/ { for (i = 5; i <= NF; i += 2) s += $(i + 1) }
    END { want = 2 ^ (L + 1) - 2; printf "category sum %.0f, 2^%d - 2 = %.0f\n", s, L + 1, want; exit s != want }' "$out" ||
    die "the six categories do not add up to every program of length 1..$L"
  echo "wall time $((e - s)) s"
}

step "control 1: the literal programs (L = 22, filter loosened to |p| <= |x| + 4)"
{
  echo "## blc_enum 22 1000 0 1 4"
  "$BIN" 22 1000 0 1 4 2> "$WORK/c1.err" | awk '{n=($3=="-")?0:length($3); print "overhead", $1-n, "steps", $2}' | sort | uniq -c
  cat "$WORK/c1.err"
  echo "## blc_enum 20 1000 0 1 14: overhead |p| - |x| of every program with |p| <= |x| + 14"
  "$BIN" 20 1000 0 1 14 2> "$WORK/c1b.err" | awk '{n=($3=="-")?0:length($3); print $1-n}' | sort -n | uniq -c
  cat "$WORK/c1b.err"
} > "$WORK/control1.txt"
cat "$WORK/control1.txt"
same "$WORK/control1.txt" results/control1.txt

step "control 2: hand-built programs that beat the literal (scripts/controls.py)"
python3 -I scripts/controls.py "$BIN" | tee "$WORK/controls.txt"
same "$WORK/controls.txt" results/controls.txt

step "control 3: an independent reducer (scripts/crosscheck.py), and a mutant of it that must disagree"
python3 -I scripts/crosscheck.py "$BIN" 3000 1 > "$WORK/crosscheck.txt"
# The mutant drops the shift of the argument in beta: subst(0, arg, body).
sed 's/return shift(-1, 0, subst(0, shift(1, 0, arg), body))/return shift(-1, 0, subst(0, arg, body))/' \
  scripts/crosscheck.py > "$WORK/crosscheck_mutant.py"
cmp -s scripts/crosscheck.py "$WORK/crosscheck_mutant.py" && die "the mutant is identical to crosscheck.py"
echo "## mutant: beta without shifting the argument" >> "$WORK/crosscheck.txt"
python3 -I "$WORK/crosscheck_mutant.py" "$BIN" 3000 1 >> "$WORK/crosscheck.txt"
cat "$WORK/crosscheck.txt"
grep -q '^agree on 3000 mismatches 0 ' "$WORK/crosscheck.txt" || die "crosscheck.py disagrees with blc_enum"
[ "$(grep -c '^MISMATCH' "$WORK/crosscheck.txt")" -gt 0 ] || die "the mutant was not caught"
same "$WORK/crosscheck.txt" results/crosscheck.txt

step "L = 30: every program of 1 to 30 bits"
enumerate 30 "$WORK/L30.txt"
same "$WORK/L30.txt" results/L30.txt

if [ "$MODE" = quick ]; then
  step "QUICK CHECKS PASSED (L = 34 not run; ./reproduce.sh runs it)"
  exit 0
fi

step "L = 34: every program of 1 to 34 bits (the claim)"
enumerate 34 "$WORK/L34.txt"
same "$WORK/L34.txt" results/L34.txt

step "ALL CHECKS PASSED"
