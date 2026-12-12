#!/bin/sh
#
# smoke-test.sh --
#
#   Run diglog, analog and loged on a virtual X display (Xvfb) through a
#   fixed set of scenes and save a screenshot of each, so that two builds
#   can be compared.  loged also saves the gate library, a gate as text
#   and a gate as PostScript (loged-*.gate/.text/.ps in OUTDIR).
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
cc -o "$tmp/sendmouse" "$here/sendmouse.c" -lX11 || exit 2
ln -s "$bindir/diglog" "$tmp/analog"

# a free display number
d=90; while [ -e /tmp/.X$d-lock ]; do d=$((d + 1)); done
Xvfb :$d -screen 0 1280x1024x24 >/dev/null 2>&1 &
xvfb=$!
DISPLAY=:$d; export DISPLAY
LOGLIB=$libdir; export LOGLIB
sleep 2

win() { xwininfo -root -tree | awk -v n="\"$1\":" '$2 == n {print $1}'; }
shot() {    # shot WINDOW NAME: the window is, rarely, not found at first
    for i in 1 2 3 4 5; do
	w=`win $1`; [ -n "$w" ] && break; sleep 1
    done
    if [ -n "$w" ]; then import -window $w "$out/$2.png"
    elif kill -0 $pid 2>/dev/null; then echo "$2: NO WINDOW (program is running)"
    else echo "$2: PROGRAM HAS EXITED"; fi
}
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

# analog: circuit plot, then zoom by dragging out a rectangle
start "$tmp/analog" "$libdir/lesson1.lgf"
keys mylib ':' 1
keys mylib 'plot
' 4
shot mylib analog-plot
"$tmp/sendmouse" `win mylib` 300 150 520 300; sleep 4
shot mylib analog-plot-zoom
stop

# diglog: empty page and its gate menu
start "$bindir/diglog"
shot mylib diglog-empty
stop

# diglog: the same logic as an instance of a compiled definition ("Joe" on
# page 1; 85 inverters, as small ones do not reveal memory errors) and
# drawn flat; both rows of LEDs must show off, off, on
start "$bindir/diglog" "$here/hier-def.lgf" "$here/hier-use.lgf"
sleep 5
shot mylib diglog-hier
stop

# loged: load the default library, list it, draw some gates
start "$bindir/loged"
keys newcrt 'load
' 3
keys newcrt 'lib
' 3
shot newcrt loged-lib
keys newcrt 'q' 1
for g in 7400 and v_or inv; do   # v_or has filled polygons
    keys newcrt "gate $g
" 3
    shot mylib loged-gate-$g
done
# loged writes: the whole library (save), the current gate as text
# (write) and as PostScript (dump); compared byte for byte
keys newcrt 'save smoke.gate
' 3
keys newcrt 'write
' 2
keys newcrt 'dump smoke.ps
' 3
# the definition editor: type three lines, delete the next, recall it
keys newcrt 'def
' 2
keys newcrt '#3 = A
' 2
keys newcrt 'A = #1; B = #2
' 2
ctrl_k=`printf '\013'`; ctrl_y=`printf '\031'`
keys newcrt "$ctrl_k" 2
keys newcrt "$ctrl_y" 2
shot newcrt loged-def
keys newcrt 'exit
' 1
stop
for f in smoke.gate INV.text smoke.ps; do
    [ -f "$tmp/$f" ] && cp "$tmp/$f" "$out/loged-$f"
done

kill $xvfb 2>/dev/null
rm -rf "$tmp"
ls "$out"/*.png | wc -l | sed 's/$/ screenshots/'
# loading and saving the library must reproduce it exactly
if cmp -s "$out/loged-smoke.gate" "$libdir/chipmunk.gate"; then
    echo "loged: saved library is identical to chipmunk.gate"
else
    echo "loged: SAVED LIBRARY DIFFERS FROM chipmunk.gate"
fi
ls "$out"/loged-*.gate "$out"/loged-*.text "$out"/loged-*.ps 2>/dev/null | wc -l | sed 's/$/ files written by loged/'
