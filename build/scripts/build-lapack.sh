#!/usr/bin/env bash
set -euxo pipefail

CLAPACK_SRC="${CLAPACK_SRC:-/src/CLAPACK-3.2.1}"
LAPACK_SRC="${LAPACK_SRC:-/src/lapack-3.1.1}"
PREFIX="${PREFIX:-/opt}"
mkdir -p "$PREFIX/lib" "$PREFIX/include"

CW="-Wno-implicit-function-declaration -Wno-implicit-int -Wno-int-conversion"

cd "$CLAPACK_SRC/F2CLIBS/libf2c"
cp signal1.h0 signal1.h
cp sysdep1.h0 sysdep1.h
cc -O2 -DNO_FPINIT arithchk.c -lm -o /tmp/arithchk
/tmp/arithchk > arith.h
test -s arith.h
objs=()
for c in *.c; do
  case "$c" in main.c|arithchk.c) continue ;; esac
  rename=""
  case "$c" in
    s_cat.c)  rename="-Ds_cat=octave_wasm_s_cat_impl" ;;
    s_copy.c) rename="-Ds_copy=octave_wasm_s_copy_impl" ;;
  esac
  emcc -O2 $CW -I. -DNON_UNIX_STDIO -DINTEGER_STAR_8 $rename -c "$c" -o "${c%.c}.o"
  objs+=("${c%.c}.o")
done

cat > f2c-int-wrappers.c <<'EOF'
/* int-returning shims for the libf2c string subroutines — see build-lapack.sh */
typedef long ftnlen;
extern void octave_wasm_s_cat_impl  (char *, char **, ftnlen *, ftnlen *, ftnlen);
extern void octave_wasm_s_copy_impl (char *, char *, ftnlen, ftnlen);
int s_cat  (char *lp, char **rpp, ftnlen *rnp, ftnlen *np, ftnlen ll)
{ octave_wasm_s_cat_impl (lp, rpp, rnp, np, ll); return 0; }
int s_copy (char *a, char *b, ftnlen la, ftnlen lb)
{ octave_wasm_s_copy_impl (a, b, la, lb); return 0; }
EOF
emcc -O2 -c f2c-int-wrappers.c -o f2c-int-wrappers.o
objs+=(f2c-int-wrappers.o)

emar rcs "$PREFIX/lib/libf2c.a" "${objs[@]}"
cp f2c.h "$PREFIX/include/f2c.h"   # emf77 puts this on the include path

SKIP_LIST=" xerbla.f xerbla_array.f cpstf2.f cpstrf.f dpstf2.f dpstrf.f spstf2.f spstrf.f zpstf2.f zpstrf.f "
skipped=0

translate_dir () {   # $1 = directory of .f sources; appends .o paths to $objs
  local d="$1" f
  cd "$d"
  for f in *.f; do
    case "$SKIP_LIST" in *" $f "*) continue ;; esac
    if emf77 -O2 -c "$f" -o "${f%.f}.o"; then
      objs+=("$d/${f%.f}.o")
    else
      echo "WARN: emf77/f2c rejected $d/$f — skipping"
      skipped=$((skipped + 1))
    fi
  done
}

objs=()
translate_dir "$LAPACK_SRC/BLAS/SRC"
emar rcs "$PREFIX/lib/libblas.a" "${objs[@]}"

objs=()
translate_dir "$LAPACK_SRC/SRC"
for f in dlamch slamch; do
  emf77 -O2 -c "$LAPACK_SRC/INSTALL/$f.f" -o "$LAPACK_SRC/INSTALL/$f.o"
  objs+=("$LAPACK_SRC/INSTALL/$f.o")
done
emar rcs "$PREFIX/lib/liblapack.a" "${objs[@]}"

[ "$skipped" -le 20 ] || { echo "FATAL: $skipped Fortran files rejected by f2c — too many"; exit 1; }

emnm "$PREFIX/lib/libblas.a"   > /tmp/blas.sym
emnm "$PREFIX/lib/liblapack.a" > /tmp/lapack.sym
grep -q ' dgemm_'  /tmp/blas.sym   || { echo "FATAL: dgemm_ missing from libblas.a"; exit 1; }
grep -q ' dgesv_'  /tmp/lapack.sym || { echo "FATAL: dgesv_ missing from liblapack.a"; exit 1; }
grep -q ' dlamch_' /tmp/lapack.sym || { echo "FATAL: dlamch_ missing from liblapack.a"; exit 1; }
ls -la "$PREFIX/lib"
