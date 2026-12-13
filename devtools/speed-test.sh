#!/bin/bash
#
# speed-test.sh --
#
#   Measure how fast a build simulates circuits.  No X display is used.
#   The CPU time is the best of three runs.  The checksum of all node values
#   is the same if two builds calculate exactly the same.
#
#   Usage:  devtools/speed-test.sh PASSES TREE FILE.lgf...
#	TREE must have been built.  If the name of a circuit starts with
#	"sar-" it is run in diglog, otherwise in analog.  The numbers of two
#	trees can only be compared with the same number of PASSES (2000 takes
#	some seconds).

[ $# -ge 3 ] || { sed -n '3,15s/^# \{0,1\}//p' "$0"; exit 2; }
here=$(cd "$(dirname "$0")" && pwd); passes=$1; tree=$(cd "$2" && pwd) || exit 2
shift 2
lib=$here/../lib; lib=$(cd "$lib" && pwd)
tmp=$(mktemp -d /tmp/speed.XXXXXX) || exit 2
trap 'rm -rf "$tmp"' EXIT
flags=$(sed -n 's/^\(SAFE_\|\)CFLAGS = //p' "$tree/Makefile" | tr '\n' ' ')
python3 -I "$here/random-stubs.py" "$tree" "$tmp" || exit 2
${CC:-cc} $flags -w -DQUIET -I"$tree/src/psys" -c -o "$tmp/stubs.o" "$tmp/stubs.c" &&
${CC:-cc} $flags -w -I"$tree/src" -I"$tree/src/psys" -I"$here" \
    -DPROGRAM="\"$tree/src/diglog.c\"" -DLOGLIB="\"$lib\"" \
    -DCHIPLIB="\"$lib\"" -DCHIPMUNK_VERSION='"test"' \
    -o "$tmp/speed-diglog" "$here/speed-diglog.c" "$tmp/stubs.o" \
    "$tmp/xstubs.c" \
    $(ls "$tree"/src/*.o "$tree"/src/analog/*.o |
      grep -vE '/(diglog|loged|simdir)\.o$') \
    -Wl,-z,muldefs "$tree/src/psys/libp2c.a" "$tree/src/psys/libp2c.a" \
    -lX11 -lm || exit 2
for f in "$@"; do
    name=$(basename "$f" .lgf); prog=analog
    case $name in sar-*) prog=diglog;; esac
    cp "$f" "$tmp/$name.lgf"
    printf '%-16s' "$name"
    for i in 1 2 3; do
	(cd "$tmp"; LOGLIB=$lib setarch -R ./speed-diglog $passes $prog $name.lgf 2>&1 </dev/null)
    done | sort | head -1
done
