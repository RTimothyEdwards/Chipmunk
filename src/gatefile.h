/* "LOG", the circuit editing and simulation system,
   "DigLOG", the digital simulator for LOG.
   Copyright (C) 1985, 1990 David Gillespie.
   Author's address: daveg@csvax.caltech.edu; 256-80 Caltech/Pasadena CA 91125.

   "AnaLOG", the analog simulator for LOG.
   Copyright (C) 1985, 1990 John Lazzaro.
   Author's address: lazzaro@csvax.caltech.edu; 256-80 Caltech.

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation (any version).

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; see the file COPYING.  If not, write to
the Free Software Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA. */


#ifndef GATEFILE_H
#define GATEFILE_H

#include "logdef.h"

/* GATE file format:

   Records are 256 bytes long.  Bytes are sometimes interpreted as
   short or long integers, always on even or doubly-even boundaries.
   Records are stored in 3 groups:

      Index (8 bytes per gate)
      Descriptors (16 bytes per gate)
      Extra information (divided into 4-byte blocks)

   The first 8 bytes of the first record in the file are:

      0  \
      1  |  Version number:  0
      2  |
      3  /
      4  \  Number of gates in the file, 1..8159
      5  /
      6  >  Number of 256-byte records in index, 1..255
      7       (reserved)

   The remainder of the first record contains 8-character names of
   gates, in alphabetical order.  Unused portions are padded with
   zeros.  In other index records, all 32 slots are used for gate
   names.  If a gate is in one of the groups 1..8, the corresponding
   byte of its name has bit 7 set.  If a gate is in group 0, all
   8 characters of the name are <= #127.

   Descriptors are stored next.  Descriptors are 16 bytes long, and
   the first descriptor is on a record boundary.  Descriptors are
   listed in the same order as the gates in the index.  Note that
   the first gate is stored in index position 1, but descriptor
   position 0.

      0  \  Integer pointer to gate's information block.  0 points to
      1  |     the first integer in the file, 64 points to the first
      2  |     integer in the second record, etc.
      3  /
      4  >  Number of vectors in gate's picture, 0..255
      5  >  Number of pins, 0..255
      6  >  Number of pin numbers, 0..255
      7  >  Total length of attribute labels, in multiples of 4 bytes
      8  >  Gate's simulation type, 0..254
      9  >  Total length of gate definition, in multiples of 4 bytes, 0..255
     10  \  Flags describing special attributes of the gate
     11  /          (NOFLIP etc. in logdef.h; bit 0 is
                      the top bit of byte 10)
     12  >  X1
     13  >  Y1  Dimensions of bounding box, -127..127.
     14  >  X2
     15  >  Y2

   If the "expanded" bit is set for a gate, then bytes 7 and 9 of the
   header (length of labels and legth of definition) are instead
   compressed numbers of the form 16*J+K, where 0<=J<=15 and 0<=K<=15.
   The number represented is 2^J*4*(16+K).  So, the maximum representable
   "expanded" length is 2^15*4*31 = 4 million approx.  If J=K=0, then the
   represented length is zero; the smallest non-zero representable length
   is 2^0*4*(16+1) = 68.

   In "expanded" mode, header byte 6 encodes the length of the
   "annotation" section, compressed in the same way as bytes 7 and 9.
   Header byte 4 is the number of annotations present (not counting
   color-change annotations).  Vectors and pin numbers become a
   special case of annotations.

   The information records contain variable-length blocks of data
   for each gate.  Order is unimportant, since this area is only ever
   accessed using pointers from the gate descriptors.  The information
   block is organized as several fields, each containing zero or more
   4-byte values:

         Vectors or annotations
         Pins
         Pin numbers
         Attribute labels
         Gate definition


   Vectors make up the picture of the gate.  If the gate has no vectors
   or annotations, LOG will draw it as a small dot.  There is no
   explicit vectors section for "expanded" gates; vectors are encoded
   as annotations instead.

      0  >  X1  First endpoint of vector, -127..127.
      1  >  Y1
      2  >  X2  Second endpoint of vector (may be listed in either order).
      3  >  Y2


   Pins contain the positions, simulation types, and connectivities of
   the pins.

      0  >  X   Position relative to center of gate: -125..125, multiple of 5.
      1  >  Y
      2  >  S   Simulation type of the pin (default is gate's simtype).
      3  >  C   Connectivity pointer.

   Connectivity pointers are normally zero.  If the gate is a connection
   gate (e.g. CROSS) this pointer is the pin number of another pin which
   shares this pin's node.  Connectivity pointers must form a circularly-
   linked list of size two pins or more.


   Pin numbers are optional tiny numbers which are intended to be placed
   near the pins for labelling purposes.  They are present only in non-
   "expanded" mode.

      0  >  X   Position of number.  -127..127.
      1  >  Y
      2  \  Pin number.  Arbitrary number in range 0..32767.
      3  /


   Annotations are a generalization of vectors and pin numbers.  They
   are graphical objects to be placed in the gate's picture.  They are
   present only in "expanded" mode.  Annotations are stored as a string
   of bytes; when the gate is drawn, annotations are processed from
   left to right in this string.  The following annotation types are
   currently recognized:

      "1".."7"
            Select color for subsequent drawings.  Color is represented
            by the digit, which is "1" for cyan, "2" for green, "3" for
            yellow, "4" for red, "5" for orange, "6" for black, or "7"
            for white.  Initial current color is cyan.

      "v" <x1> <y1> <x2> <y2>
            A vector from point (x1,y1) to point (x2,y2).

      "F" <x1> <y1> <x2> <y2> <x3> <y3> <x4> <y4>
            A four-sided filled polygon.  The polygon is filled solid
            in the current color.

      "e" <x1> <y1> <x2> <y2>
            An unfilled ellipse with (x1,y1)-(x2,y2) as its bounding
            box.

      "E" <x1> <y1> <x2> <y2>
            A filled ellipse bounded by the box (x1,y1)-(x2,y2).

      "r" <x1> <y1> <x2> <y2> <r>
            A rectangle with rounded corners of radius <r>.  (If the
            height or width is less than 2*<r>, a plain rectangle is
            drawn.)

      "c" <x1> <y1> <x2> <y2> <x3> <y3> <x4> <y4>
            A Bezier curve with the specified control points.

      "p" <n> <x> <y>
            An invisible point marker.  Markers are numbered 1 through
            255, not necessarily contiguously.  Their intended use is
            for gates whose Pascal procedures need to annotate their
            appearances.

      "b" <n> <x1> <y1> <x2> <y2>
            An invisible box marker.  Box markers are also numbered
            1 through 255; box marker numbering is independent of
            point marker numbering.

      "t" <size> <org> <x> <y> <n> <t1> <t2> ... <tn>
            A text object.  Capital letters are optimally <size>*10 units
            high, in the same units as other coordinates in gate
            pictures.  Origin <org> is 3*J+K+1, where K=0 for left, 1 for
            center, 2 for right and J=0 for top, 1 for center, and 2 for
            baseline.  The text consists of the <n> character string
            <t1>...<tn>.  If text is so small that drawing it at the
            optimal size would render it illegible, Log will not draw
            the text.

   The annotation string is terminated by a <0> byte.  Note that <0>
   bytes may not appear as data values within the annotations; any
   coordinate that would be written as <0> is written as <-128> instead.
   An old-fashioned pin-number is represented as a text item with size
   3, origin J=K=1, and color 3 (yellow).


   The "labels" are a zero-terminated list of strings of characters.
   Each string is terminated by a <1> byte.  Up to three additional
   zero bytes may be appended to fill out a multiple of 4 bytes.
   (In "expanded" mode, many padding zeros may be necessary.)

      label1 <1> label2 <1> label3 <1> <0> <fill bytes>

   If the first label begins with a <2> byte, then it describes names
   for the pins of the gate.  E.g., <2> foo <2> <2> bar <3> spam <1>
   says that pin #1 is also named #foo, #2 has no name, and #3 has
   the two names #bar and #spam.  Other pins, if any, are not named.

   If a label contains a colon, then LOG will consider the characters
   before the colon as a value descriptor, so that the label will have
   a changeable value.  Otherwise, the label is for display only.
   If a double colon appears before any single colons, then it is
   converted to a single colon and the label is display-only.

   Value descriptors are of the form:
         <names> <selector> <precision> <type> <default>

   The Names are zero or more names of the form:  [<name>]
   optionally followed by spaces.

   The Selector is the name of a variant that appears in a previous
   type-"V" attribute.  This attribute is displayed only if that
   attribute has this variant as its current value.

   The Type is a letter describing the data type of the value:

      R     Real.  "Precision" is the number of digits after the decimal.
            If zero, free format is used.  Default is one digit.
      U     Real with units.  Example: 2U15pF.
      F     Real with units appended, but no scaling applied.
      I     Integer.  "Precision" is ignored.
      H     Hex integer.  "Precision" is ignored.
      B     Boolean.  Either True or False.  Precision is ignored.
      C     Character string.  Precision is the maximum length of
            the string, default 255.
      A     Dynamically-allocated string.  Functionally the same as
            "C", but the precision is ignored.
      V     Variant.  Followed by a comma-separated list of strings.
            Precision specifies the default variant, where 0 is first.

   The default default value is zero, false, or blank, as appropriate.


   The gate definition is an arbitrary zero-terminated string of bytes
   which defines the simulator behavior of the gate.  If the size-of-
   definition is zero, this field is not present.  Otherwise, the
   string is interpreted by the simulator identified by the gate's
   "simulation type" field.


   Simulation types defined so far:

      0     Inert (ignored by simulation)
      1     Common gate (e.g., GND, +5V, TO, FROM)
      2-15   (reserved)
      16    Digital TTL simulator
      32    Analog standard-cell simulator
      33    (also used by Analog simulator)
      48-   (undefined)

   For simtype 0, the definition string is not used.

   For simtype 1, the string is the signal name of the node.  If the
   gate's "named" flag is set, the signal name is instead entered in
   LOG, and this string becomes the default.  The string may be
   blank, although this is only useful if the gate is "named."
*/

/* A descriptor, unpacked */
typedef struct descrec
{
    long ptr;
    uchar numvects, numpins, numpnums, lblsize, simtype, procsize;
    unsigned short flags; /* NOFLIP etc.; see logdef.h */
    schar xx1, yy1, xx2, yy2;
} descrec;

typedef struct ovectorrec
{
    schar x1, y1, x2, y2;
} ovectorrec;

/* One record of the file, seen as an array of each kind of item */
typedef union filerec
{
    uchar b[256];
    char name[32][8];   /* names of gates; not terminated */
    char text[64][4];   /* attribute labels */
    ovectorrec vec[64]; /* vectors */
    log_pinrec pin[64]; /* pins */
} filerec;

extern boolean readrecord(FILE *f, filerec *rec);
extern void writerecord(FILE *f, filerec *rec);
extern descrec readdesc(uchar *b);
extern void writedesc(uchar *b, descrec *d);
extern log_pnumrec readpnum(uchar *b);
extern void writepnum(uchar *b, int x, int y, int num);
extern long uncompress(long i);
extern long compress(long i);

#endif /* GATEFILE_H */
