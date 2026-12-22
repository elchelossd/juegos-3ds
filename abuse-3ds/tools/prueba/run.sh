#!/bin/bash
# run.sh nombre segundos [opciones del juego]; guion en nombre.txt
S=/tmp/claude-0/s/871432339940/scratchpad/ab; N=$1; T=$2; shift 2
cd /home/user/abuse-3ds; D=$S/r/$N; mkdir -p $D/shots $D/saves; rm -f $D/shots/*
export ABUSE_SCRIPT=${SCR:-$S/$N.txt} ABUSE_DATA=${DATA:-$PWD/data/} ABUSE_SAVES=$D/saves/ ABUSE_SHOTS=$D/shots
export ASAN_OPTIONS=detect_leaks=0:alloc_dealloc_mismatch=0
timeout $T ./abuse-host "$@" > $D/out.txt 2> $D/err.txt; R=$?
echo "== $N exit $R: $(grep -aoE 'ERROR: Add.*|frames.*|FATAL.*' $D/err.txt | cut -c1-150)"
grep -aoE "src/[^ ]*: runtime error.*" $D/err.txt | grep -v "member call on null" | cut -c1-170 | sort -u | head -12
