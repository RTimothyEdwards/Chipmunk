#!/bin/sh
#
# smoke-test.sh --
#
#   Run diglog, analog and loged on a virtual X display (Xvfb) through a
#   fixed set of scenes and save a screenshot of each, so that two builds
#   can be compared.
#
#   Usage:  devtools/smoke-test.sh BINDIR LIBDIR OUTDIR
#       BINDIR  directory containing diglog and loged (a build directory)
#       LIBDIR  run-time library (the source tree's lib/ directory)
#       OUTDIR  where the screenshots (*.png) are written
#
#   Compare two runs with
#       devtools/smoke-compare.sh OUTDIR1 OUTDIR2
#
#   Requires Xvfb, xwininfo and ImageMagick (import).

bindir=`cd "$1" && pwd`; libdir=`cd "$2" && pwd`; out=$3
mkdir -p "$out"; out=`cd "$out" && pwd`
here=`dirname "$0"`; here=`cd "$here" && pwd`
tmp=`mktemp -d "${TMPDIR:-/tmp}/smoke.XXXXXX"`
cc -o "$tmp/sendkeys" "$here/sendkeys.c" -lX11 || exit 2
ln -s "$bindir/diglog" "$tmp/analog"

# a free display number
d=90; while [ -e /tmp/.X$d-lock ]; do d=$((d + 1)); done
Xvfb :$d -screen 0 1280x1024x24 >/dev/null 2>&1 &
xvfb=$!
DISPLAY=:$d; export DISPLAY
LOGLIB=$libdir; export LOGLIB
sleep 2

win() { xwininfo -root -tree | awk -v n="\"$1\":" '$2 == n {print $1}'; }
shot() { import -window `win $1` "$out/$2.png"; }
keys() { "$tmp/sendkeys" `win $1` "$2"; sleep ${3:-2}; }
start() {   # start PROGRAM ARGS...: run in $tmp, wait for its windows
    ( cd "$tmp" && exec "$@" >"$out/$(basename $1).log" 2>&1 ) &
    pid=$!
    for i in 1 2 3 4 5 6 7 8 9 10; do [ -n "`win mylib`" ] && break; sleep 1; done
    sleep 3
}
stop() { kill $pid 2>/dev/null; wait $pid 2>/dev/null; sleep 1; }

# analog: each lesson, after the simulation has had time to settle
for n in 1 2 3 4 5; do
    start "$tmp/analog" "$libdir/lesson$n.lgf"
    sleep 5
    shot mylib analog-lesson$n
    if [ $n = 1 ]; then keys mylib p 3; shot mylib analog-lesson1-plot; fi
    stop
done

# diglog: empty page and its gate menu
start "$bindir/diglog"
shot mylib diglog-empty
stop

# loged: load the default library, list it, draw some gates
start "$bindir/loged"
keys newcrt 'load
' 3
keys newcrt 'lib
' 3
shot newcrt loged-lib
keys newcrt 'q' 1
for g in 7400 and inv; do
    keys newcrt "gate $g
" 3
    shot mylib loged-gate-$g
done
keys newcrt 'exit
' 1
stop

kill $xvfb 2>/dev/null
rm -rf "$tmp"
ls "$out"/*.png | wc -l | sed 's/$/ screenshots/'
