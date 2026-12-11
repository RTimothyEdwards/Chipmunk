#!/bin/sh
#
# codegen-check.sh --
#
#   Verify that source changes did not change the generated code.
#
#   Builds a reference revision (default: HEAD) and the current working
#   tree with identical flags (-O0 -g0 -DNDEBUG), then compares every
#   object file: the contents of all code and data sections, and every
#   relocation (offset, type, target).  Purely cosmetic changes such as
#   reformatting, renaming local variables, or removing union names
#   should produce identical object code.
#
#   Usage:  devtools/codegen-check.sh [-k] [REV]
#       -k  keep the build directories (printed at the end)
#
#   Exit status is 0 if all objects are identical, 1 otherwise.
#
#   CODEGEN_CFLAGS overrides the compiler flags.  For example, removing a
#   local variable that only copies another one changes -O0 code but
#   should not change optimized code, so check such a change with
#       CODEGEN_CFLAGS="-O2 -g0 -DNDEBUG" devtools/codegen-check.sh
#
#   Renaming a function or variable changes only symbol names; that is
#   accepted (and listed) if the renaming is consistent throughout the
#   program.  See devtools/codegen-compare.py for the exact rules.

keep=0
if [ "$1" = "-k" ]; then keep=1; shift; fi
rev=${1:-HEAD}

top=`git rev-parse --show-toplevel` || exit 2
work=`mktemp -d "${TMPDIR:-/tmp}/codegen.XXXXXX"` || exit 2
flags=${CODEGEN_CFLAGS:-"-O0 -g0 -DNDEBUG"}

build() {   # build DIR: configure and compile, objects only
    ( cd "$1" && ./configure CFLAGS="$flags" >config.out 2>&1 &&
      make -j8 >make.out 2>&1 ) || { echo "build failed in $1"; tail -20 "$1/make.out"; exit 2; }
}

mkdir "$work/ref" "$work/new"
git -C "$top" archive "$rev" | tar xf - -C "$work/ref" || exit 2
( cd "$top" && git ls-files -co --exclude-standard | tar cf - -T - ) | tar xf - -C "$work/new"
build "$work/ref"
build "$work/new"

python3 -I "$top/devtools/codegen-compare.py" "$work/ref" "$work/new"
status=$?

if [ $status = 0 ]; then echo "codegen-check: all object files identical to $rev"; fi
if [ $keep = 1 ]; then echo "build directories kept in $work"; else rm -rf "$work"; fi
exit $status
