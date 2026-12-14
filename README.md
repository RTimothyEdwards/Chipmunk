# Chipmunk

An update of the Chipmunk tools DigLog and AnaLog from Carver Mead's lab
at Caltech in the 1980s.  Written by David Gillespie and John Lazzaro.

There are two tools in this repository, "diglog" and "analog", and an
auxiliary editing tool for both called "loged".  "diglog" and "analog" are
circuit simulation tools with a schematic entry GUI and their own unique
simulation engine.  "analog" is an analog matrix-solving simulator roughly
comparable to a SPICE simulator like "ngspice".  "diglog" is an event-driven
digital simulator, roughly comparable to the "xspice" event simulator
inside "ngspice".  The GUI is roughly comparable to "xschem".

The unique feature of "diglog" and "analog" compared to other simulators is
that they maintain a live netlist that updates with interactive changes to
the schematic.  A component can be swapped out for another component, or
the circuit can be rewired, and the simulation will keep going with the
new configuration.  This makes "diglog" and "analog" a great learning tool,
because the user can instantly see the effect of changes to a circuit in
real time.

This tool was originally written in Pascal for the HP graphics workstations
at Caltech, part of a software system they called "Chipmunk"
(See https://john-lazzaro.github.io/chipmunk/describe/hp9836.html).
It was ported to C code and X11 graphics in the early 1990s, and updated
to compile in a standard Linux/X11 system by Tim Edwards, last attempt
in 2010.

The current version is being developed using Claude Opus 5.5 to clean up
the mess of code resulting from the original automated Pascal-to-C
conversion, and then continue with various development ideas which were
previously not attempted due to the intractibility of the code base.

![diglog screenshot](./diglog_screenshot.png)

Screenshot of "diglog", the digital simulator.  Here, diglog has been configured
to run in "glow" mode, where wires are colored red (1) to black (0) to show the
state of each net.

![analog screenshot](./analog_screenshot.png)

Screenshot of "analog", the analog simulator.  This is a log-domain bandpass
filter tuned to about 8kHz.

## Building and installing

Requirements: a C compiler (gcc), make, pkg-config, and the X11 client
library and headers (`libX11-devel` on Fedora, `libx11-dev` on Debian or
Ubuntu).

    ./configure
    make
    sudo make install

The programs are built with `-g -O2`.  To build without optimization, for
example to use a debugger, run `./configure CFLAGS=-g`.

This installs, under the prefix (default `/usr/local`):

* `bin/diglog`: the schematic editor with the digital simulator
* `bin/analog`: a link to `diglog`, which starts it with the analog simulator
* `bin/loged`: the gate (symbol) editor
* `bin/fixfet7`: a small script that converts FET7 gates to SPC1 in a schematic
* `share/chipmunk/`: the run-time library (gate libraries, configuration
  files, plot font, lesson circuits, and documentation)

Use `./configure --prefix=DIR` to install somewhere else.  At run time the
environment variable `LOGLIB` overrides the location of the run-time
library; for example, to run from the source tree without installing:

    LOGLIB=$PWD/lib ./diglog

To try it out, run `analog` on one of the lesson circuits:

    analog /usr/local/share/chipmunk/lesson1.lgf

Larger examples are installed next to the lessons (real designs from
2001-2003 by Tim Edwards): `chargepump.lgf` (a 20-stage charge pump) and
`chargepump-hv.lgf` (a high-voltage charge pump with regulation) for
`analog`, and `sar-adc.lgf` (logic of a 10-bit successive-approximation
A/D converter) and `sar-control.lgf` (its pulse-generating state machine)
for `diglog`.

Two windows appear, "mylib" (the editor) and "newcrt" (a text window).
To leave analog or diglog, select Exit from the Misc menu (or type
`:exit`); type `exit` in the newcrt window to leave loged.

If analog or diglog crashes, it saves every page that has changed as
`NAME-crash.lgf`, next to the file that the page came from, and prints the
names in the terminal.  It never overwrites an existing file this way.

### Regenerating the build system

The generated files `configure`, `Makefile.in`, `aclocal.m4`, and the
scripts in `build-aux/` are committed to the repository, so autoconf and
automake are not needed for an ordinary build.  After editing
`configure.ac` or `Makefile.am`, regenerate them with

    ./autogen.sh

(which runs `autoreconf --force --install`), then run `./configure` and
`make` as above.  The full sequence from a clean checkout is therefore

    ./autogen.sh
    ./configure
    make
    sudo make install

`make dist` makes a source tarball, and `make distcheck` additionally
verifies that the tarball builds, installs, and uninstalls cleanly.

### Source layout

* `src/`: the schematic editor, the digital simulator, the netlisters
  and the gate editor
* `src/analog/`: the analog simulator and its device models
* `src/psys/`: the "p-system" Pascal run-time and X11 graphics library
* `lib/`: the run-time library, installed as `share/chipmunk/`

This software is released under the original GPL license held by Caltech,
David Gillespie, and John Lazzaro.  See the LICENSE file for the original
GPL license.
