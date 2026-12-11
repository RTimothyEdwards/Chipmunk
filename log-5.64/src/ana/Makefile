
#  "LOG", the circuit editing and simulation system, 5.64
#  "DigLOG", the digital simulator for LOG.
#  Copyright (C) 1985, 1990, 1993 David Gillespie.
#  Author's address: daveg@synaptics

#  "AnaLOG", the analog simulator for LOG, 5.64 .
#  Copyright (C) 1985, 1990, 1993 John Lazzaro.
#  Author's address: lazzaro@cs.berkeley.edu;

# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation (any version).

# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.

# You should have received a copy of the GNU General Public License
# along with this program; see the file COPYING.  If not, write to
# the Free Software Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

# Makefile for analog's "ana" directory.  Version 5.64.
# Normally invoked from ../Makefile.

LOCINC = ../../../psys-1.59/include

CC = gcc
CFLAGS = -g -I$(LOCINC)

ANAOBJ = globals.o nsolver.o main.o inter.o $(GATESOBJ)
GATESOBJ = numbers.o mmeter.o iscope.o \
	   vdiff.o vswitch.o idiff.o iswitch1.o iswitch2.o stairs.o \
	   resfloat.o capfloat.o nfet4.o pfet4.o \
	   nfet5.o pfet5.o pfet6.o pspc1.o nspc1.o devtechp.o\
	   nfet7t.o nfet7f.o pfet7t.o pfet7f.o thermal.o physical.o\
	   tc.o moscap.o ganglion.o hres.o runspec.o\
	   npn1.o pnp1.o pnp2.o npn2.o diode1.o pwl.o rtd.o devtechn.o

# Note:  The above list is also present in ../Makefile.

all: grab $(ANAOBJ)

grab: logdef.h

logdef.h: ../logdef.h
	cp ../logdef.h .

clean:
	rm -f *.o logdef.h

.PHONY: all grab clean
