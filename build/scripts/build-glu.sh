#!/usr/bin/env bash
set -euxo pipefail

SRC="${SRC:-/src/glu-9.0.3}"
PREFIX="${PREFIX:-/opt}"
mkdir -p "$PREFIX/lib" "$PREFIX/include/GL"

cd "$SRC"
objs=()
for c in src/libtess/*.c src/libutil/*.c; do
  o="$(echo "$c" | tr / _)"; o="${o%.c}.o"
  emcc -O2 -pthread -DNDEBUG -include limits.h -Iinclude -Isrc/include -c "$c" -o "$o"
  objs+=("$o")
done
emar rcs "$PREFIX/lib/libGLU.a" "${objs[@]}"
cp include/GL/glu.h "$PREFIX/include/GL/glu.h"

emnm "$PREFIX/lib/libGLU.a" > /tmp/glu.sym
grep -q ' gluNewTess' /tmp/glu.sym || { echo "FATAL: gluNewTess missing from libGLU.a"; exit 1; }
grep -q ' gluProject' /tmp/glu.sym || { echo "FATAL: gluProject missing from libGLU.a"; exit 1; }
ls -la "$PREFIX/lib/libGLU.a"
