#!/bin/bash
#
# random-test.sh --
#
#   Run diglog, analog and loged with random input: the mouse, the
#   keyboard and commands.  No X display is used; drawing calls are
#   written to a file instead.
#
#   Usage:  devtools/random-test.sh [OPTIONS] TREE
#	    Look for crashes and memory errors in TREE, with clang's
#	    AddressSanitizer.  TREE is copied, and the copy is built.
#
#	    devtools/random-test.sh [OPTIONS] TREE1 TREE2
#	    Compare everything that two versions draw, print and save.  Use
#	    this if a change should make no difference.  Both must have been
#	    built.  To get the version of a branch:
#		mkdir /tmp/old; git archive main | tar xf - -C /tmp/old
#		(cd /tmp/old; ./configure; make)
#
#	    The time is simulated: it goes on a little whenever the program
#	    asks for it.  If one version calls timers_sysclock() more often than
#	    the other, all sessions are different; make the calls equal first.
#
#   Options:
#	-s FIRST    number of the first session (1).  A session with the same
#		    number does the same every time.
#	-n COUNT    number of sessions (40)
#	-e EVENTS   events in a session (20000)
#	-j JOBS     sessions to run at the same time (number of processors)
#	-k	    keep the output even if there is no failure
#
#   The output of a session is in DIR/NUMBER.TREE, where DIR is printed if
#   there is a failure: "out" is what was drawn, with a line "==> ..." for
#   each command, and "err" is the report of a memory error.
#
#   Every third session is loged; the others are diglog and analog, with
#   and without one of the example circuits.

first=1; count=40; events=20000; jobs=`nproc`; keep=
usage() { sed -n '3,38s/^# \{0,1\}//p' "$0"; exit 2; }
while getopts s:n:e:j:k opt; do
    case $opt in
	s) first=$OPTARG;;
	n) count=$OPTARG;;
	e) events=$OPTARG;;
	j) jobs=$OPTARG;;
	k) keep=1;;
	*) usage;;
    esac
done
shift $((OPTIND - 1))
[ $# = 1 -o $# = 2 ] || usage

here=`dirname "$0"`; here=`cd "$here" && pwd`
tree1=`cd "$1" && pwd` || exit 2
tmp=`mktemp -d "${TMPDIR:-/tmp}/random.XXXXXX"` || exit 2
lib=$here/../lib; lib=`cd "$lib" && pwd`

# programs NAME TREE: build random-diglog and random-loged from a tree
programs() {
    local name=$1 tree=$2 dir=$tmp/$1 prog skip flags
    mkdir "$dir"
    [ -f "$tree/src/psys/libp2c.a" ] || { echo "$tree has not been built"; exit 2; }
    python3 -I "$here/random-stubs.py" "$tree" "$dir" || exit 2
    # compile like the rest of the program
    flags=$(sed -n 's/^\(SAFE_\|\)CFLAGS = //p' "$tree/Makefile" | tr '\n' ' ')
    for prog in diglog loged; do
	if [ $prog = diglog ]; then skip='diglog|loged|simdir'
	else skip='diglog|loged|tooldir|proctable|lplot|spc|spice|def|logdef'; fi
	# the first definition of a function is used: ours, not the library's
	${CC:-cc} $flags $CFLAGS -g -w -I"$tree/src" -I"$tree/src/psys" -I"$here" \
	    -DPROGRAM="\"$tree/src/$prog.c\"" -DLOGLIB="\"$lib\"" \
	    -DCHIPLIB="\"$lib\"" -DCHIPMUNK_VERSION='"test"' \
	    -o "$dir/random-$prog" "$here/random-$prog.c" "$dir/stubs.c" \
	    "$dir/xstubs.c" \
	    `ls "$tree"/src/*.o "$tree"/src/analog/*.o |
	     grep -vE "/($skip)\.o$"` \
	    -Wl,-z,muldefs "$tree/src/psys/libp2c.a" "$tree/src/psys/libp2c.a" \
	    -lX11 -lm >"$dir/build.log" 2>&1 ||
	    { cat "$dir/build.log"; echo "Can't build random-$prog"; exit 2; }
    done
}

# session NUMBER NAME: run one session with the programs of a tree
session() {
    local n=$1 dir=$tmp/$1.$2 bin=$tmp/$2 file
    mkdir "$dir"; cd "$dir"
    case $((n % 12)) in
	0|6) set -- random-loged $n $events "$lib/chipmunk.gate";;
	3|9) set -- random-loged $n $events "$lib/chipmunk.text";;
	1) set -- random-diglog $n $events diglog;;
	2) if [ $((n % 24)) = 2 ]; then
	       set -- random-diglog $n $events analog
	   else  # a clock, DTOA, RC and ATOD: both simulators together
	       set -- random-diglog $n $events analog "$here/mixed.lgf"
	   fi;;
	4) set -- random-diglog $n $events analog "$lib/lesson1.lgf";;
	5) set -- random-diglog $n $events diglog "$here/hier-use.lgf";;
	7) set -- random-diglog $n $events analog "$lib/lesson3.lgf";;
	8) set -- random-diglog $n $events diglog "$here/hier-def.lgf";;
	10) set -- random-diglog $n $events analog "$lib/lesson5.lgf";;
	11) set -- random-diglog $n $events analog "$lib/chargepump.lgf";;
    esac
    # fill new memory, and use the same addresses every time
    ulimit -c 0
    {
	LOGLIB=$lib MALLOC_PERTURB_=85 ASAN_OPTIONS=detect_leaks=0:handle_segv=2:handle_sigbus=2:handle_sigfpe=2:handle_abort=2 timeout 200 \
	    setarch -R "$bin/$1" "${@:2}" >out 2>err </dev/null
	echo $? >status
    } 2>/dev/null
    cd "$tmp"
}

# check NUMBER: run a session and report a failure
check() {
    local n=$1 status
    if [ $compare = 1 ]; then
	session $n 1; session $n 2
	# dumpconflicts() prints addresses, which depend on the program
	sed -i 's/Conflict node [0-9]*/Conflict node/' $n.1/out $n.2/out
	if ! diff -rq $n.1 $n.2 >/dev/null; then
	    echo "session $n: DIFFERENT: `diff -rq $n.1 $n.2 | head -3 |
		sed 's/^Files [0-9]*\.1.\(.*\) and .*/\1/' | tr '\n' ' '`"
	    return
	fi
	status=`cat $n.1/status`
	[ $status = 0 ] || echo "session $n: the same, but both end with status $status"
    else
	session $n 1
	status=`cat $n.1/status`
	if [ $status = 124 ]; then echo "session $n: FAILED: does not end"
	elif [ $status != 0 ]; then
	    echo "session $n: FAILED with status $status:" \
		 "`grep -a 'ERROR: ' $n.1/err | head -1 |
		   sed 's/.*Sanitizer: \([^ ]*\).*/\1/'`"
	    grep -aE '^ +#[0-9]+ ' $n.1/err | grep -v ' in __\|interceptor' |
		sed 's/ 0x[0-9a-f]*//; s/ (BuildId.*//; s/[^ ]*\/src\///' | head -6
	fi
    fi
}

if [ $# = 2 ]; then
    compare=1
    tree2=`cd "$2" && pwd` || exit 2
    programs 1 "$tree1"; programs 2 "$tree2"
else
    compare=0
    echo "Building with AddressSanitizer..."
    mkdir "$tmp/tree"
    # leave out what has been built
    tar cf - -C "$tree1" --exclude=.git --exclude='*.o' --exclude='*.a' . |
	tar xf - -C "$tmp/tree"
    CC=clang; CFLAGS="-fsanitize=address -fno-omit-frame-pointer -O1"
    (cd "$tmp/tree"; make distclean >/dev/null 2>&1
     ./configure CC=$CC CFLAGS="$CFLAGS -g -w" LDFLAGS=-fsanitize=address &&
     make -j"$jobs") >"$tmp/tree.log" 2>&1 ||
	{ tail "$tmp/tree.log"; exit 2; }
    programs 1 "$tmp/tree"
fi

cd "$tmp"
export -f session check
export tmp lib here events compare keep
seq $first $((first + count - 1)) |
    xargs -P "$jobs" -I{} bash -c 'check {}' >failures
cat failures
bad=`grep -c '^session.*\(DIFFERENT\|FAILED\)' failures`
cmds=`cat [0-9]*.1/out | grep -ac '^==> '`
echo "$count sessions, $cmds commands: $bad failed"
if [ -s failures ] || [ "$keep" ]; then echo "The output is in $tmp"
else cd /; rm -rf "$tmp"; fi
[ $bad = 0 ]
