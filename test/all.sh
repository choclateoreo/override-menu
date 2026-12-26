#!/bin/sh
# Runs every offline test at once. Use after build.bat.
cd "$(dirname "$0")/.."
modes="crawl chaos slow switch real fight tricks six"; [ -f test/extra_test.h ] && modes="$modes look"
for m in $modes; do (timeout 100 ./build/test.exe $m > build/t_$m.txt 2>&1 || echo "FAIL $m stopped with $?" >> build/t_$m.txt) & done
timeout 50 ./build/test.exe screens build/shots > build/t_screens.txt 2>&1 || echo "FAIL screens" >> build/t_screens.txt
wait; grep -hE 'FAIL|failed|pressed ' build/t_*.txt | sort | uniq -c | sort -rn | head -${1:-40}
