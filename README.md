# Chipmunk

An update of the Chipmunk tools Log and AnaLog from Carver Mead's lab at
Caltech in the 1980s.  Written by David Gillespie and John Lazzaro.

There are two tools in this repository, "log" and "analog".  These are
circuit simulation tools with a schematic entry GUI and their own unique
simulation engine.  "analog" is an analog matrix-solving simulator roughly
comparable to a SPICE simulator like "ngspice".  "log" is an event-driven
digital simulator, roughly comparable to the "xspice" event simulator
inside "ngspice".  The GUI is roughly comparable to "xschem".

The unique feature of "log" and "analog" compared to other simulators is
that they maintain a live netlist that updates with interactive changes to
the schematic.  A component can be swapped out for another component, or
the circuit can be rewired, and the simulation will keep going with the
new configuration.  This makes "log" and "analog" a great learning tool,
because the user can instantly see the effect of changes to a circuit in
real time.

This tool was originally written in Pascal for the HP "Chipmunk" graphics
workstations at Caltech.  It was ported to C code and X11 graphics in the
early 1990s, and updated to compile in a standard Linux/X11 system by
Tim Edwards, last attempt in 2010.

The current version is being developed using Claude Opus 5.5 to clean up
the mess of code resulting from the original automated Pascal-to-C
conversion, and then continue with various development ideas which were
previously not attempted due to the intractibility of the code base.

This software is released under the original GPL license held by Caltech,
David Gillespie, and John Lazzaro.  See the LICENSE file for the original
GPL license.
