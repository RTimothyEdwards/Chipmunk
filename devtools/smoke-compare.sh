#!/bin/sh
#
# smoke-compare.sh --
#
#   Compare two sets of screenshots and files made by smoke-test.sh.  Reports the
#   number of differing pixels per image (0 = identical), ignoring the
#   areas that show the simulation time and the time of day, which
#   differ from run to run.
#
#   Lessons 2 and 3 simulate time-varying circuits (a sine source and an
#   oscillator), so their voltages depend on exactly when the screenshot
#   was taken; they differ even between two runs of the same build.  They
#   are reported, but do not count as a failure.
#
#   Usage:  devtools/smoke-compare.sh DIR1 DIR2

tmp=`mktemp -d "${TMPDIR:-/tmp}/smokecmp.XXXXXX"`
mask() {   # mask IN OUT: black out the clock areas
    magick "$1" -fill black -draw 'rectangle 370,0 520,75' \
	-draw 'rectangle 820,570 899,599' "$2"
}
status=0
for a in "$1"/*.png; do
    name=`basename $a`
    b="$2/$name"
    [ -f "$b" ] || { echo "missing: $b"; status=1; continue; }
    mask "$a" "$tmp/a.png"; mask "$b" "$tmp/b.png"
    n=`compare -metric AE "$tmp/a.png" "$tmp/b.png" null: 2>&1`
    case $name in
	analog-lesson2.png|analog-lesson3.png)
	    echo "$name: $n (time-dependent; not compared)" ;;
	*)
	    echo "$name: $n"
	    [ "${n%% *}" = 0 ] || status=1 ;;
    esac
done
for a in "$1"/*.gate "$1"/*.text "$1"/*.ps; do
    [ -f "$a" ] || continue
    name=`basename $a`
    case $name in
	*.text)   # starts with "# Created by LOGED on <date>"
	    grep -v '^# Created by LOGED on' "$a" >"$tmp/a.txt"
	    grep -v '^# Created by LOGED on' "$2/$name" >"$tmp/b.txt" 2>/dev/null
	    cmp -s "$tmp/a.txt" "$tmp/b.txt" ;;
	*)
	    cmp -s "$a" "$2/$name" ;;
    esac
    if [ $? = 0 ]; then echo "$name: identical"
    else echo "$name: DIFFERS"; status=1; fi
done
rm -rf "$tmp"
exit $status
