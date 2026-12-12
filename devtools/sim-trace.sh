#!/bin/sh
#
# sim-trace.sh --
#
#   Run analog on circuits for an exact number of solver iterations and
#   write the simulated time and every node voltage (to full precision)
#   to OUTDIR/NAME.trace.  Unlike screenshots, which are taken at slightly
#   different simulated times, the traces of two builds that calculate the
#   same thing are identical:
#
#       devtools/sim-trace.sh BUILD1 lib out1 3000 lib/lesson*.lgf
#       devtools/sim-trace.sh BUILD2 lib out2 3000 lib/lesson*.lgf
#       diff -r out1 out2
#
#   Usage:  devtools/sim-trace.sh BINDIR LIBDIR OUTDIR STEPS FILE.lgf...
#       BINDIR must contain a diglog built with debugging information (-g).
#
#   The trace is empty if the circuit does not reach STEPS iterations
#   within 100 seconds, e.g. because it was saved with the simulation off.
#
#   Requires Xvfb and gdb.

[ $# -ge 5 ] || { sed -n '3,24s/^# \{0,1\}//p' "$0"; exit 2; }
bindir=`cd "$1" && pwd`; libdir=`cd "$2" && pwd`
mkdir -p "$3" && out=`cd "$3" && pwd`; steps=$4; shift 4
tmp=`mktemp -d "${TMPDIR:-/tmp}/simtrace.XXXXXX"` || exit 2
ln -s "$bindir/diglog" "$tmp/analog"
d=70; while [ -e /tmp/.X$d-lock ]; do d=$((d + 1)); done
Xvfb :$d -screen 0 1280x1024x24 >/dev/null 2>&1 &
xvfb=$!
sleep 2
for f in "$@"; do
    name=`basename "$f" .lgf`
    cp "$f" "$tmp/$name.lgf"
    cat >"$tmp/gdb.cmd" <<END
set pagination off
set confirm off
break Solve
ignore 1 $steps
run $name.lgf
printf "T %.17g DT %.17g\n", AnaLogglobals->time, AnaDt
set \$n = AnaLogglobals->nbase
while \$n != 0
if \$n->simtype->simtype == 32
printf "V %.17g\n", ((AnaExt_rec *)\$n->info)->last
end
set \$n = \$n->next
end
kill
quit
END
    ( cd "$tmp" && DISPLAY=:$d LOGLIB=$libdir timeout 100 \
	gdb -batch -x gdb.cmd ./analog 2>/dev/null ) |
	grep -a '^[TV] ' >"$out/$name.trace"
    echo "$name: `wc -l <"$out/$name.trace"` lines"
done
kill $xvfb
rm -rf "${tmp:?}"
