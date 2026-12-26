#!/bin/sh
# sh test/part.sh six   or   sh test/part.sh "breakin stores": like mod.sh, for the older files. Runs the "six" test, or the one named after it.
# Builds and tests one mod by itself, next to the others' last good build: sh test/mod.sh jobs "Jobs" (its file and its row label). Needs build/base (the .obj files) and build/env.txt (compiler, INCLUDE, LIB).
# At most 4 at once and at low priority, so the PC stays usable.
cd "$(dirname "$0")/.." || exit 1
mkdir -p build/slots; slot=
while [ -z "$slot" ]; do
    for n in a b c d e f; do mkdir build/slots/$n 2>/dev/null && { slot=$n; break; }; done
    [ -n "$slot" ] || { find build/slots -mindepth 1 -maxdepth 1 -mmin +4 -exec rmdir {} + 2>/dev/null; sleep 1; }
done
trap 'rmdir build/slots/$slot 2>/dev/null' EXIT INT TERM
P="$1"; M="${2:-six}"; set -- $(echo "$1" | tr " " _); D=build/m_$1; mkdir -p $D; rm -f $D/test.exe; echo > $D/mod_tests.h; SRC=; SKIP=fake_game.obj; for p in $P; do SRC="$SRC src\\$p.cpp"; SKIP="$SKIP|/$p.obj"; done
CL_EXE=$(cygpath -u "$(sed -n 1p build/env.txt | tr -d '\r')"); export INCLUDE="$(sed -n 's/^INCLUDE=//p' build/env.txt | tr -d '\r')" LIB="$(sed -n 's/^LIB=//p' build/env.txt | tr -d '\r')" MSYS2_ARG_CONV_EXCL='*'
{ timeout 150 nice -n 5 "$CL_EXE" /nologo /std:c++20 /utf-8 /W4 /EHsc /Od /MD /DOVERRIDE_TEST /I$D /Fo$D\\ test\\fake_game.cpp $SRC $(ls build/base/*.obj | grep -vE "$SKIP") /Fe:$D\\test.exe && timeout 90 $D/test.exe $M; timeout 90 $D/test.exe mash $((RANDOM % 90)); } > build/m_$1.txt 2>&1 || echo "stopped with $?" >> build/m_$1.txt
grep -vE '^(ok  |fake_game.cpp|mod_|Generating|Compiling)' build/m_$1.txt | head -40; echo "$(grep -c '^ok' build/m_$1.txt) ok, $(grep -c '^FAIL' build/m_$1.txt) FAIL  (all of it: build/m_$1.txt)"
