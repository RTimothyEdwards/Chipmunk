/* Output from p2c, the Pascal-to-C translator */
/* From input file "loged.text" */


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


/* caged_process='newcom $B$M' */
/*



        Logic Simulator      Gate Editor
                 for HP 9836C


             Copyright (c)  1983

               David Gillespie


      Modified 3/18/84 for HP 9836C
      Modified 7/12/88 to bring things up-to-date


*/


#include <unistd.h>


#include <stdint.h>
#include <p2c/p2c.h>
#include "swap.h"


#ifndef LOGDEF_H
#include "def.h"
#endif

#ifndef MYLIB_H
#include <p2c/mylib.h>
#endif

#ifndef NEWCI_H
#include <p2c/newci.h>
#endif

#ifndef NEWKBD_H
#include <p2c/newkbd.h>
#endif

#ifndef NEWASM_H
#include <p2c/newasm.h>
#endif

#ifndef NEWCRT_H
#include <p2c/newcrt.h>
#endif

#ifndef MATH_H
#include <p2c/math.h>
#endif

#include "help.h"

#ifndef FILEPACK_H
#include <p2c/filepack.h>
#endif

#ifndef FS_H
#include <p2c/fs.h>
#endif

#ifndef REGEX_H
#include <p2c/regex.h>
#endif


char *my_strdup(char *);
#undef strdup
#define strdup my_strdup
#define newci_findprocedure2 findprocedure
extern boolean findprocedure(char *name, void (**start)());
extern short getshortsw(char *);


#define debugloged false

#define maxpins 255 /* <= 255*/
#define maxpnums 32 /* <= 255*/
#define maxgrid 50  /* <= 50 */

#define veckindmenu "vCeErcFtpb"

#define torgkindmenu "ulucurclcccrlllclr"

#define helpfile LOGLIB "/chipmunk.doc" /* unused: help_init is a no-op */

#define charheight 8

#define black 0
#define red 1
#define green 2
#define yellow 3
#define red2 4
#define purple2 5
#define cyan 6
#define white 7
#define yellow2 8
#define orange 9
#define gray 10


/* horizontal positions of menu components */
static short msg_name, msg_veckindmenu, msg_veckindname, msg_color, msg_torg,
	msg_end;

/*-32768..32767*/
/*0 .. 255*/
/*-128 .. 127*/

typedef char gatename[8];

typedef char pac4[4];

typedef struct descrec
{
    int32_t ptr;
    uchar numvects, numpins, numpnums, lblsize, simtype, procsize;
    /* log_kflags */ short flag;
    schar xx1, yy1, xx2, yy2;
} descrec;

typedef struct ovectorrec
{
    schar x1, y1, x2, y2;
} ovectorrec;

typedef struct vectorrec
{
    char kind;
    schar col, x1, y1;
    union
    {
	struct
	{
	    schar x2, y2, x3, y3, x4, y4;
	};
	struct
	{
	    uchar ux2, uy2, num;
	};
	struct
	{
	    uchar tsize, torg;
	    char *sp;
	};
    };
} vectorrec;

typedef vectorrec vectorarray[100000L];

typedef struct pinrec
{
    schar x, y, s;
    uchar c;
} pinrec;

typedef struct pnumrec
{
    schar x, y;
    short num;
} pnumrec;

typedef union filerec
{
    uchar b[256];
    schar sb[256];
    uchar c[256];
    short sh[128];
    int32_t i[64];
    gatename ix[32];
    ovectorrec vec[64];
    pinrec pin[64];
    pnumrec pnum[64];
    descrec desc[16];
    pac4 c4[64];
} filerec;

typedef struct _REC_pin
{
    schar x, y;
} _REC_pin;

typedef struct oldrec
{
    uchar proc[256];
    gatename name;
    short code;
    schar xx1, yy1, xx2, yy2;
    short numpins;
    _REC_pin pin[32];
    short numvects;
    ovectorrec vector[64];
    int32_t next;
} oldrec;


typedef char lblarray[log_million];

typedef struct _REC_pin_
{
    schar x, y;
} _REC_pin_;

typedef struct _REC_pinoff
{
    schar x, y;
} _REC_pinoff;

typedef struct krec
{
    char name[9];
    uchar *proc;
    char *lbl;
    long proclen, lbllen;
    schar xx1, yy1, xx2, yy2;
    uchar numpins, numpnums, group, simtype;
    long sizelbl;   /*only load/save*/
    long sizeproc;  /*only load/save*/
    long sizevects; /*only load/save*/
    log_kflags flag;
    _REC_pin_ pin[maxpins];
    _REC_pinoff pinoff[maxpnums];
    uchar pinsim[maxpins];
    uchar pincon[maxpins];
    short pinnum[maxpnums];
    na_strlist *pinnames;
    vectorrec *vector;
    short numvects, allocvects;
    long address; /*only load/save*/
    struct krec *next;
} krec;

typedef union swap2
{
    short ival;
    unsigned char c[2];
} swap2;


typedef union swap4
{
    int32_t ival;
    unsigned char c[4];
} swap4;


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
     11  /          (see log_kflags in LOGDEF)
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


#define nopin 255 /*value of pinsim if pin not defined*/


static short msgwidth = 256;
static short msgheight = 25;
static short numspc = 12;
static short defgridspc = 6;
static short defmargin = 20;
static short numright = 30;
static uchar torgkind = 4;           /* default = center,center */
static boolean show_preview = false; /* toggle: false=grid, true=small */

static m_chpicrec *chair;
static m_tablet_info pen;

static long scrwidth, scrheight, chx, chy, esc, iores;

static long helpdsc;


static short defgridspc, gridspc, gridleft, gridx, gridright, gridy, gridbot;
static short smallx, smally, smallxmin, smallxmax, smallymin, smallymax;
static short msgx, msgy;
static long firstpin, scrpins;
static short gridxmin, gridxmax, gridymin, gridymax, gridmax, gridscale;
static short gridtop, gridlimit;
static long colortrans[7];

static log_action gg;
static krec kind, *kbase, *curkind, *shadowkind;
static long newsimtype;
static char veckind;
static long curcolor, regionstyle;
static char command[256], argument[256], filename[256];
static boolean onescreen, fullcolor; /*updated 7/12/88*/
extern char *GetChipmunkPath(char *ev, char *deft);

/*
 *---------------------------------------------------------------------
 * loglibdir --
 *---------------------------------------------------------------------
 */

/* The Log library directory (where gate files live), with a trailing '/'.
   The LOGLIB environment variable overrides the compiled-in location. */
static char *
loglibdir(void)
{
    static char dir[256];

    sprintf(dir, "%s/", GetChipmunkPath("LOGLIB", LOGLIB));
    return dir;
}

static boolean firsttime, menuflag, refrkind, needrefr, firsthelp, savedflag,
	errorflag, exitflag;
static pnumrec pn;


/*
 *---------------------------------------------------------------------
 * writedesc --
 *---------------------------------------------------------------------
 */

static void
writedesc(char *rec, descrec *d)
{
    swap2 s2;
    swap4 s4;

    s4.ival = intsw(d->ptr);
    rec[0] = s4.c[0];
    rec[1] = s4.c[1];
    rec[2] = s4.c[2];
    rec[3] = s4.c[3];
    rec[4] = d->numvects;
    rec[5] = d->numpins;
    rec[6] = d->numpnums;
    rec[7] = d->lblsize;
    rec[8] = d->simtype;
    rec[9] = d->procsize;

    if (!bigendian)
    {
	/* d->flag.i = reverse(shortsw(d->flag.i)); */
	d->flag = reverse(shortsw(d->flag));
    }

    s2.ival = d->flag;
    rec[10] = s2.c[0];
    rec[11] = s2.c[1];
    rec[12] = d->xx1;
    rec[13] = d->yy1;
    rec[14] = d->xx2;
    rec[15] = d->yy2;
}

/*
 *---------------------------------------------------------------------
 * readdesc --
 *---------------------------------------------------------------------
 */

static descrec *
readdesc(char *rec)
{
    unsigned short i, j1, j2, s1, s2;
    static descrec d;
    d.ptr = getintsw(rec);
    d.numvects = rec[4];
    d.numpins = rec[5];
    d.numpnums = rec[6];
    d.lblsize = rec[7];
    d.simtype = rec[8];
    d.procsize = rec[9];
    d.flag = getshortsw(&(rec[10]));


    if (!bigendian)
    {
	/* d.flag.i = reverse(d.flag.i); */
	d.flag = reverse(d.flag);
    }

    d.xx1 = rec[12];
    d.yy1 = rec[13];
    d.xx2 = rec[14];
    d.yy2 = rec[15];
    return &d;
}

/*
 *---------------------------------------------------------------------
 * readpnum --
 *---------------------------------------------------------------------
 */

static pnumrec
readpnum(char *rec)
{
    static pnumrec p;

    p.x = rec[0];
    p.y = rec[1];
    p.num = getshortsw(&(rec[2]));
    return p;
}


/*
 *---------------------------------------------------------------------
 * docolors --
 *---------------------------------------------------------------------
 */

static void
docolors(long lo, long hi)
{
    m_setcolor((long)black, 0L, 0L, 0L);
    m_setcolor((long)red, hi, 0L, 0L);
    m_setcolor((long)green, 0L, hi, 0L);
    m_setcolor((long)yellow, hi, hi, 0L);
    m_setcolor((long)cyan, 0L, hi, hi);
    m_setcolor((long)white, hi, hi, hi);
    m_setcolor((long)red2, lo, 0L, 0L);
    m_setcolor((long)purple2, lo + 1, 0L, lo + 1);
    if (!fullcolor)
	return;
    m_setcolor((long)yellow2, lo - 2, lo - 2, 0L);
    m_setcolor((long)orange, hi, lo, 0L);
    m_setcolor((long)gray, lo, lo, lo);
}


/*
 *---------------------------------------------------------------------
 * dim --
 *---------------------------------------------------------------------
 */

static void
dim(void)
{
#if 0
  if (onescreen)
    m_choosecolors(0L);
  else
    docolors(7L, 7L);
#endif
}


/*
 *---------------------------------------------------------------------
 * bright --
 *---------------------------------------------------------------------
 */

static void
bright(void)
{
    if (nc_gType() == nc_g300) /*bobcat monitors aren't as bright*/
	docolors(11L, 15L);
    else
	docolors(9L, 15L);
}


/*
 *---------------------------------------------------------------------
 * setscale --
 *---------------------------------------------------------------------
 */

static void
setscale(long sc)
{
    short w, h;
    short stepsiz = m_across / 3L - 40;

    /* pins are down left side */
    scrpins = (m_down - msgheight) / numspc;

    /* msg is along the bottom */
    msgx = 0;
    msgy = m_down - msgheight;
    msg_name = 10;
    msg_veckindmenu = stepsiz;
    msg_veckindname = stepsiz;
    msg_color = stepsiz * 2;
    msg_torg = stepsiz * 2;
    msg_end = m_across - 30;


    /* small is centered between numright and m_across, 0 and msgy */
    smallx = numright + ((m_across - numright) / 2L);
    smallxmin = numright;
    smallxmax = m_across - 1;
    smally = (m_down - msgheight) / 2L;
    smallymin = 1;
    smallymax = (m_down - msgheight) + 1;

    gridscale = sc;
    gridspc = defgridspc - gridscale;

    /* grid is centered between num, msgx, top and bot */
    w = ((m_across - (defmargin + numright + 4 * gridspc)) / (gridspc * 10L)) *
	2L;
    h = ((m_down - (defmargin + msgheight + 4 * gridspc)) / (gridspc * 10L)) *
	2L;
    if (w > maxgrid)
	w = maxgrid;
    if (h > maxgrid)
	h = maxgrid;
    gridx = numright + ((m_across - (defmargin + numright)) / 2L);
    gridy = (m_down - msgheight) / 2L;
    gridxmax = 2 + (w * 5L) / 2L;
    gridymax = 2 + (h * 5L) / 2L;
    gridxmin = -gridxmax;
    gridymin = -gridymax;
    gridmax = gridxmax > gridymax ? gridxmax : gridymax;
    gridleft = gridx - gridxmax * gridspc;
    gridtop = gridy - gridymax * gridspc;
    gridright = gridx + gridxmax * gridspc;
    gridbot = gridy + gridymax * gridspc;
}


/*
 *---------------------------------------------------------------------
 * initscreen --
 *---------------------------------------------------------------------
 */

static void
initscreen(void)
{
    m_init_graphics();
    m_upside_down();
    onescreen = nc_alphashared();
    m_makechar((void **)(&chair), 11L, 11L, -5L, -5L, 0L, 0L);
    m_changechar((void *)chair, 1L, 5L, 0L, 5L, 11L);
    m_changechar((void *)chair, 1L, 0L, 5L, 11L, 5L);
    m_choosecursor(1L);
    m_setlinestyle(1L, 0x8888L);
    m_setlinestyle(2L, 0xaaaaL);
    colortrans[0] = cyan;
    colortrans[1] = green;
    colortrans[2] = yellow;
    colortrans[3] = red;
    colortrans[6] = white;
    fullcolor = (m_maxcolor > 7);
    if (fullcolor)
    {
	regionstyle = 0;
	colortrans[4] = orange;
	colortrans[5] = gray;
    }
    else
    {
	regionstyle = 1;
	colortrans[4] = red2;
	colortrans[5] = purple2;
    }
    dim();
    chx = -10;
    chy = -10;
    scrwidth = nc_curWindow->width;
    scrheight = nc_curWindow->height; /*e.g., 24 or 47*/
    setscale(1L);
}


/*
 *---------------------------------------------------------------------
 * comparestr --
 *---------------------------------------------------------------------
 */

static boolean
comparestr(char *s_, char *t_)
{
    char s[256], t[256];

    strcpy(s, s_);
    strcpy(t, t_);
    if (*t == '\0')
	return true;
    else
	return (re_compare(s, t));
}


/*
 *---------------------------------------------------------------------
 * comparegroup --
 *---------------------------------------------------------------------
 */

static boolean
comparegroup(short gn, char *g)
{
    if (*g == '\0')
	return true;
    else
	return (strposc(g, gn + '0', 1L) != 0);
}


/*
 *---------------------------------------------------------------------
 * wildcards --
 *---------------------------------------------------------------------
 */

static void
wildcards(char *s, char *g, boolean *verify)
{
    long i, gi;
    char STR1[256];

    strupper(s, s);
    *verify = false;
    gi = 0;
    *g = '\0';
    i = 1;
    while (i <= strlen(s))
    {
	if (s[i - 1] == '?' || s[i - 1] == '%')
	    *verify = true;
	if (s[i - 1] == '*' || s[i - 1] == '?')
	    s[i - 1] = '=';
	else if (s[i - 1] == '%')
	    s[i - 1] = '.';
	else if (s[i - 1] == ' ')
	{
	    s[i - 1] = '|';
	    while (i < strlen(s) && s[i] == ' ')
		strcpy(s + i, s + i + 1);
	}
	else if (s[i - 1] == ';')
	{
	    if (i == 1)
	    {
		gi = i + 1;
		s[i - 1] = '*';
	    }
	    else
		gi = i;
	}
	else if (gi != 0)
	    sprintf(g + strlen(g), "%c", s[i - 1]);
	else if (strposc(re_defchars, s[i - 1], 1L) != 0)
	{
	    sprintf(STR1, "\\%s", s + i - 1);
	    strcpy(s + i - 1, STR1);
	    i++;
	}
	i++;
    }
    if (!strcmp(g, "*"))
	*g = '\0';
    if (gi != 0)
    {
	s[gi - 1] = '\0';
	/* p2c: Note: Modification of string length may translate incorrectly */
    }
    if (!strcmp(s, "=") || *s == '\0')
	*s = '\0';
    else
	re_compile(s, s, "");
}


/*
 *---------------------------------------------------------------------
 * readyn --
 *---------------------------------------------------------------------
 */

static char
readyn(char *s)
{
    char ch;

    do
    {
	ch = toupper(nk_getkey());
    } while (strposc(s, ch, 1L) == 0);
    printf("%c\n", ch);
    return ch;
}


/*
 *---------------------------------------------------------------------
 * crosshair --
 *---------------------------------------------------------------------
 */

static void
crosshair(short x, short y)
{
    if (x == chx && y == chy)
	return;
    m_colormode((long)m_xor);
    m_color((long)white);
    m_move(chx, chy);
    m_drawchar((void *)chair);
    chx = x;
    chy = y;
    m_move(chx, chy);
    m_drawchar((void *)chair);
    m_colormode((long)m_normal);
}


/*
 *---------------------------------------------------------------------
 * nocrosshair --
 *---------------------------------------------------------------------
 */

static void
nocrosshair(void)
{
    crosshair(-10, -10);
}


/*
 *---------------------------------------------------------------------
 * drawnum --
 *---------------------------------------------------------------------
 */

static void
drawnum(short x, short y, short n)
{
    char STR1[256];

    sprintf(STR1, "%d", n);
    m_drawstr((long)x, (long)y, NULL, STR1);
}


/*
 *---------------------------------------------------------------------
 * drawnum2 --
 *---------------------------------------------------------------------
 */

static void
drawnum2(short x, short y, short n)
{
    char STR1[256];

    sprintf(STR1, "%2d", n);
    m_drawstr((long)x, (long)y, NULL, STR1);
}


/*
 *---------------------------------------------------------------------
 * drawnum3 --
 *---------------------------------------------------------------------
 */

static void
drawnum3(short x, short y, short n)
{
    char STR1[256];

    sprintf(STR1, "%3d", n);
    m_drawstr((long)x, (long)y, NULL, STR1);
}


/*
 *---------------------------------------------------------------------
 * erase --
 *---------------------------------------------------------------------
 */

static void
erase(short x1, short y1, short x2, short y2)
{
    m_color((long)black);
    m_fillrect((long)x1, (long)y1, (long)x2, (long)y2);
}


/*
 *---------------------------------------------------------------------
 * diamond --
 *---------------------------------------------------------------------
 */

static void
diamond(short x, short y)
{
    m_move(x - 3L, (long)y);
    m_draw((long)x, y - 3L);
    m_draw(x + 3L, (long)y);
    m_draw((long)x, y + 3L);
    m_draw(x - 3L, (long)y);
}


/*$ if debugloged $ $ debug $ $ end $*/


/*
 *---------------------------------------------------------------------
 * growkind --
 *---------------------------------------------------------------------
 */

static void
growkind(krec *k)
{
    long i, FORLIM;
    vectorrec *vec;

    FORLIM = k->numvects;
    for (i = 0; i < FORLIM; i++)
    {
	vec = &k->vector[i];
	switch (vec->kind)
	{
	    case 'v':
	    case 'C':
	    case 'e':
	    case 'E':
	    case 'r':
	    case 'b':
		while (!(P_ibetween((long)gridxmin, (long)vec->x1,
				    (long)gridxmax) &&
			 P_ibetween((long)gridymin, (long)vec->y1,
				    (long)gridymax) &&
			 P_ibetween((long)gridxmin, (long)vec->x2,
				    (long)gridxmax) &&
			 P_ibetween((long)gridymin, (long)vec->y2,
				    (long)gridymax)))
		    setscale(gridscale + 1L);
		break;

	    case 'F':
	    case 'c':
		while (!(P_ibetween((long)gridxmin, (long)vec->x1,
				    (long)gridxmax) &&
			 P_ibetween((long)gridymin, (long)vec->y1,
				    (long)gridymax) &&
			 P_ibetween((long)gridxmin, (long)vec->x2,
				    (long)gridxmax) &&
			 P_ibetween((long)gridymin, (long)vec->y2,
				    (long)gridymax) &&
			 P_ibetween((long)gridxmin, (long)vec->x3,
				    (long)gridxmax) &&
			 P_ibetween((long)gridymin, (long)vec->y3,
				    (long)gridymax) &&
			 P_ibetween((long)gridxmin, (long)vec->x4,
				    (long)gridxmax) &&
			 P_ibetween((long)gridymin, (long)vec->y4,
				    (long)gridymax)))
		    setscale(gridscale + 1L);
		break;

	    case 'p':
		while (!(P_ibetween((long)gridxmin, (long)vec->x1,
				    (long)gridxmax) &&
			 P_ibetween((long)gridymin, (long)vec->y1,
				    (long)gridymax)))
		    setscale(gridscale + 1L);
		break;

	    case 't':
		while (!(P_ibetween((long)gridxmin, (long)vec->x1,
				    (long)gridxmax) &&
			 P_ibetween((long)gridymin, (long)vec->y1,
				    (long)gridymax)))
		    setscale(gridscale + 1L);
		break;
	}
    }
    FORLIM = k->numpins;
    for (i = 0; i < FORLIM; i++)
    {
	if (k->pinsim[i] != nopin)
	{
	    while (!(P_ibetween((long)gridxmin, (long)k->pin[i].x,
				(long)gridxmax) &&
		     P_ibetween((long)gridymin, (long)k->pin[i].y,
				(long)gridymax)))
		setscale(gridscale + 1L);
	}
    }
    while (!(P_ibetween((long)gridxmin, (long)k->xx1, (long)gridxmax) &&
	     P_ibetween((long)gridymin, (long)k->yy1, (long)gridymax) &&
	     P_ibetween((long)gridxmin, (long)k->xx2, (long)gridxmax) &&
	     P_ibetween((long)gridymin, (long)k->yy2, (long)gridymax)))
	setscale(gridscale + 1L);
}


/*
 *---------------------------------------------------------------------
 * autoscale --
 *---------------------------------------------------------------------
 */

static void
autoscale(long sc)
{
    setscale(sc);
    if (curkind != NULL)
	growkind(&kind);
    if (shadowkind != NULL && shadowkind != curkind)
	growkind(shadowkind);
}


/*
 *---------------------------------------------------------------------
 * before --
 *---------------------------------------------------------------------
 */

static boolean
before(char *n1, char *n2)
{
    long i, j;

    if (*n1 == '\0' || *n2 == '\0' || n1[0] < '0' || n1[0] > '9' ||
	n2[0] < '0' || n2[0] > '9')
	return (strcmp(n1, n2) < 0);
    else
    {
	i = 1;
	while (i <= strlen(n1) && isdigit(n1[i - 1]))
	    i++;
	j = 1;
	while (j <= strlen(n2) && isdigit(n2[j - 1]))
	    j++;
	if (i < j)
	    return true;
	else if (i > j)
	    return false;
	else
	    return (strcmp(n1, n2) < 0);
    }
}


/*
 *---------------------------------------------------------------------
 * addkind --
 *---------------------------------------------------------------------
 */

static boolean
addkind(char *n_)
{
    boolean Result;
    char n[9];
    krec *k, *k1;

    strncpy(n, n_, 8);
    n[8] = '\0';
    strupper(n, n);
    k = kbase;
    k1 = NULL;
    while (k != NULL && before(k->name, n))
    {
	k1 = k;
	k = k->next;
    }
    if (k != NULL && !strcmp(k->name, n))
	Result = false;
    else
    {
	k = (krec *)Malloc(sizeof(krec));
	strcpy(k->name, n);
	if (k1 == NULL)
	{
	    k->next = kbase;
	    kbase = k;
	}
	else
	{
	    k->next = k1->next;
	    k1->next = k;
	}
	k->proclen = 0;
	k->lbllen = 0;
	k->allocvects = 0;
	k->pinnames = NULL;
	Result = true;
    }
    curkind = k;
    return Result;
}


/*
 *---------------------------------------------------------------------
 * reallocproc --
 *---------------------------------------------------------------------
 */

static void
reallocproc(krec *k, long len)
{
    long newlen;
    uchar *newproc;

    if (k->proclen == 0)
    {
	k->proclen = 32;
	while (k->proclen < len)
	    k->proclen *= 2;
	k->proc = (uchar *)Malloc(k->proclen);
	return;
    }
    if (k->proclen >= len)
	return;
    newlen = k->proclen;
    while (newlen < len)
	newlen *= 2;
    newproc = (uchar *)Malloc(newlen);
    memmove((void *)newproc, (void *)k->proc, k->proclen);
    Free(k->proc);
    k->proclen = newlen;
    k->proc = newproc;
}


/*
 *---------------------------------------------------------------------
 * realloclbl --
 *---------------------------------------------------------------------
 */

static void
realloclbl(krec *k, long len)
{
    long newlen;
    char *newlbl;

    if (k->lbllen == 0)
    {
	k->lbllen = 32;
	while (k->lbllen < len)
	    k->lbllen *= 2;
	k->lbl = (char *)Malloc(k->lbllen);
	return;
    }
    if (k->lbllen >= len)
	return;
    newlen = k->lbllen;
    while (newlen < len)
	newlen *= 2;
    newlbl = (char *)Malloc(newlen);
    memmove((void *)newlbl, (void *)k->lbl, k->lbllen);
    Free(k->lbl);
    k->lbllen = newlen;
    k->lbl = newlbl;
}


/*
 *---------------------------------------------------------------------
 * reallocvects --
 *---------------------------------------------------------------------
 */

static void
reallocvects(krec *k, long len)
{
    long newlen;
    vectorrec *newvects;

    if (k->allocvects == 0)
    {
	k->allocvects = 32;
	while (k->allocvects < len)
	    k->allocvects *= 2;
	k->vector = (vectorrec *)Malloc(k->allocvects * sizeof(vectorrec));
	return;
    }
    if (k->allocvects >= len)
	return;
    newlen = k->allocvects;
    while (newlen < len)
	newlen *= 2;
    newvects = (vectorrec *)Malloc(newlen * sizeof(vectorrec));
    memmove((void *)newvects, (void *)k->vector,
	    k->allocvects * sizeof(vectorrec));
    Free(k->vector);
    k->allocvects = newlen;
    k->vector = newvects;
}


/*
 *---------------------------------------------------------------------
 * flushcurkind --
 *---------------------------------------------------------------------
 */

static void
flushcurkind(void)
{
    if (curkind != NULL)
    {
	kind.next = curkind->next;
	*curkind = kind;
    }
}


/*
 *---------------------------------------------------------------------
 * makekind --
 *---------------------------------------------------------------------
 */

static void
makekind(char *n)
{
    flushcurkind();
    if (!addkind(n))
    {
	kind = *curkind;
	autoscale(1L);
	return;
    }
    reallocproc(curkind, 1L);
    curkind->proc[0] = '\0';
    realloclbl(curkind, 1L);
    curkind->lbl[0] = '\0';
    curkind->numpins = 0;
    curkind->numpnums = 0;
    curkind->numvects = 0;
    curkind->vector = NULL;
    curkind->pinnames = NULL;
    curkind->group = 0;
    curkind->simtype = newsimtype;
    curkind->flag.i = 0;
    curkind->xx1 = -25;
    curkind->yy1 = -25;
    curkind->xx2 = 25;
    curkind->yy2 = 25;
    savedflag = false;
    kind = *curkind;
}


/*
 *---------------------------------------------------------------------
 * wrmsg --
 *---------------------------------------------------------------------
 */

static void
wrmsg(char *s)
{
    nc_gotoXY(0, (int)(scrheight - 5));
    printf("%s\007", s);
    nc_gotoXY(0, (int)(scrheight - 3));
    errorflag = true;
}


/*
 *---------------------------------------------------------------------
 * compress --
 *---------------------------------------------------------------------
 */

static long
compress(long i)
{
    long j, k;

    if (i == 0)
	return 0;
    else
    {
	if (i < 68)
	    i = 68;
	j = na_log2(i) - 4;
	if (j < 2) /* j = max(2, floor(log_2(i/16))) */
	    j = 2;
	i += na_po2(j) - 1;          /* i' = i + (2^j-1) */
	k = ((unsigned long)i) >> j; /* k = ceil(i / 2^j), in [16..31] */
	/* p2c: Note: Assuming count for NA_LSL is negative */
	return ((j - 2) * 16 + k - 16);
    }
}


/*
 *---------------------------------------------------------------------
 * uncompress --
 *---------------------------------------------------------------------
 */

static long
uncompress(long i)
{
    if (i < 0)
	i += 256;
    if (i == 0)
	return 0;
    else
	return (na_po2(i / 16) * ((i & 15) + 16) * 4);
}


/* Context shared by wshapes() and its nested helper functions */
struct wshapes_ctx
{
    FILE *f;
    short p, r;
    long vsize;
    FILEBUFNC(f, filerec);
};

/*
 *---------------------------------------------------------------------
 * writeint --
 *---------------------------------------------------------------------
 */

static void
writeint(struct wshapes_ctx *ctx)
{
    if (ctx->p != 64)
	return;
    PUT(ctx->f, filerec);
    ctx->r++;
    ctx->p = 0;
}

/*
 *---------------------------------------------------------------------
 * writechar --
 *---------------------------------------------------------------------
 */

static void
writechar(long val, struct wshapes_ctx *ctx)
{
    if (ctx->p == 256)
    {
	PUT(ctx->f, filerec);
	ctx->r++;
	ctx->p = 0;
    }
    if (val == LONG_MAX)
	GETFBUF(ctx->f, filerec).b[ctx->p] = 0;
    else
    {
	val &= 255;
	if (val == 0)
	    GETFBUF(ctx->f, filerec).b[ctx->p] = 128;
	else
	    GETFBUF(ctx->f, filerec).b[ctx->p] = val;
    }
    ctx->p++;
    ctx->vsize++;
}


/*
 *---------------------------------------------------------------------
 * wshapes --
 *---------------------------------------------------------------------
 */

static void
wshapes(char *s_)
{
    struct wshapes_ctx ctx;
    char s[256], s1[256];
    krec *k;
    short ng, ii;
    int i, j;
    na_strlist *l1;
    boolean success;
    short FORLIM;
    vectorrec *vec;
    short FORLIM1;
    char STR1[256];
    char STR3[256];
    descrec *desc;

    strcpy(s, s_);
    ctx.f = NULL;
    do
    {
	TRY(try1);
	    if (*s != '\0' && kbase != NULL)
	    {
		flushcurkind();
		i = strcipos2(s, ".gate", 1L);
		if (i != 0)
		{
		    TRY(try2);
			strcpy(s1, s);
			s1[i] = 'o';
			s1[i + 1] = 'g';
			if (ctx.f != NULL)
			    ctx.f = freopen(s, "r", ctx.f);
			else
			    ctx.f = fopen(s, "r");
			if (ctx.f == NULL)
			{
			    P_escapecode = -10;
			    P_ioresult = FileNotFound;
			    goto _Ltry2;
			}
			RESETBUF(ctx.f, filerec);
			if (ctx.f != NULL)
			    fclose(ctx.f);
			ctx.f = NULL;
			TRY(try3);
			    fp_remove(s1);
			RECOVER(try3);
			    ;
			ENDTRY(try3);
			fp_change(s, s1);
		    RECOVER2(try2, _Ltry2);
			;
		    ENDTRY(try2);
		}
		else
		{
		    TRY(try4);
			fp_remove(s);
		    RECOVER(try4);
			;
		    ENDTRY(try4);
		}
		if (ctx.f != NULL)
		    ctx.f = freopen(s, "r", ctx.f);
		else
		    ctx.f = fopen(s, "r");
		if (ctx.f == NULL)
		    ctx.f = fopen(s, "w+");
		if (ctx.f == NULL)
		{
		    P_escapecode = -10;
		    P_ioresult = FileNotFound;
		    goto _Ltry1;
		}
		SETUPBUF(ctx.f, filerec);
		ng = 0;
		k = kbase;
		while (k != NULL)
		{
		    ng++;
		    k = k->next;
		}
		GETFBUF(ctx.f, filerec).i[0] = 0; /*version num*/
		GETFBUF(ctx.f, filerec).sh[2] = shortsw(ng);
		GETFBUF(ctx.f, filerec).b[6] = ng / 32 + 1;
		GETFBUF(ctx.f, filerec).b[7] = 0; /*reserved*/
		ctx.p = 1;
		k = kbase;
		while (k != NULL)
		{
		    if (ctx.p == 32)
		    {
			PUT(ctx.f, filerec);
			ctx.p = 0;
		    }
		    memcpy(GETFBUF(ctx.f, filerec).ix[ctx.p], "        ",
			   sizeof(gatename));
		    strmove(strlen(k->name), k->name, 1,
			    GETFBUF(ctx.f, filerec).ix[ctx.p], 1);
		    if (k->group != 0)
			GETFBUF(ctx.f, filerec).ix[ctx.p][k->group - 1] += 128;
		    ctx.p++;
		    k = k->next;
		}
		while (ctx.p < 32)
		{
		    GETFBUF(ctx.f, filerec).i[ctx.p * 2] = 0;
		    GETFBUF(ctx.f, filerec).i[ctx.p * 2 + 1] = 0;
		    ctx.p++;
		}
		PUT(ctx.f, filerec);

		ctx.r = ng / 32 + (ng + 15) / 16 + 1;
		fseek(ctx.f, ctx.r * sizeof(filerec), 0);
		SETUPBUF(ctx.f, filerec);
		ctx.p = 0;
		k = kbase;
		while (k != NULL)
		{
		    k->address = ctx.p + ctx.r * 64;
		    i = 1;
		    while (k->lbl[i - 1] != '\0')
			i++;
		    l1 = k->pinnames;
		    j = 0;
		    while (l1 != NULL)
		    {
			if ((long)l1->value > j)
			    i += (long)l1->value - j - 1;
			j = (long)l1->value;
			i += strlen(l1->s) + 1;
			l1 = l1->next;
		    }
		    k->sizelbl = i - (i == 1) + (k->pinnames != NULL);
		    i = 1;
		    while (k->proc[i - 1] != '\0')
			i++;
		    k->sizeproc = i - (i == 1);
		    k->flag.expanded =
			    (k->sizelbl > 1020 || k->sizeproc > 1020);
		    FORLIM = k->numvects;
		    for (i = 0; i < FORLIM; i++)
		    {
			vec = &k->vector[i];
			if (vec->kind != 'v' || vec->col != 1)
			    k->flag.expanded = true;
		    }
		    if (k->flag.expanded)
		    {
			k->sizelbl = uncompress(compress(k->sizelbl));
			k->sizeproc = uncompress(compress(k->sizeproc));
			if (k->numvects > 0)
			{
			    ctx.vsize = 1;
			    ctx.p *= 4;
			    j = 1;
			    FORLIM = k->numvects;
			    for (i = 0; i < FORLIM; i++)
			    {
				vec = &k->vector[i];
				if (vec->col != j &&
				    (vec->kind == 't' || vec->kind == 'c' ||
				     vec->kind == 'r' || vec->kind == 'E' ||
				     vec->kind == 'e' || vec->kind == 'F' ||
				     vec->kind == 'C' || vec->kind == 'v'))
				{
				    writechar(vec->col + 48L, &ctx);
				    j = vec->col;
				}
				writechar((long)vec->kind, &ctx);
				switch (vec->kind)
				{
				    case 'v':
				    case 'C':
				    case 'e':
				    case 'E':
					writechar((long)vec->x1, &ctx);
					writechar((long)vec->y1, &ctx);
					writechar((long)vec->x2, &ctx);
					writechar((long)vec->y2, &ctx);
					break;

				    case 'r':
					writechar((long)vec->x1, &ctx);
					writechar((long)vec->y1, &ctx);
					writechar((long)vec->x2, &ctx);
					writechar((long)vec->y2, &ctx);
					writechar((long)vec->num, &ctx);
					break;

				    case 'F':
				    case 'c':
					writechar((long)vec->x1, &ctx);
					writechar((long)vec->y1, &ctx);
					writechar((long)vec->x2, &ctx);
					writechar((long)vec->y2, &ctx);
					writechar((long)vec->x3, &ctx);
					writechar((long)vec->y3, &ctx);
					writechar((long)vec->x4, &ctx);
					writechar((long)vec->y4, &ctx);
					break;

				    case 'p':
					writechar((long)vec->num, &ctx);
					writechar((long)vec->x1, &ctx);
					writechar((long)vec->y1, &ctx);
					break;

				    case 'b':
					writechar((long)vec->num, &ctx);
					writechar((long)vec->x1, &ctx);
					writechar((long)vec->y1, &ctx);
					writechar((long)vec->x2, &ctx);
					writechar((long)vec->y2, &ctx);
					break;

				    case 't':
					writechar((long)vec->tsize, &ctx);
					writechar(vec->torg + 1L, &ctx);
					writechar((long)vec->x1, &ctx);
					writechar((long)vec->y1, &ctx);
					writechar((long)strlen(vec->sp), &ctx);
					FORLIM1 = strlen(vec->sp);
					for (ii = 0; ii < FORLIM1; ii++)
					    writechar((long)vec->sp[ii], &ctx);
					break;
				}
			    }
			    k->sizevects = uncompress(compress(ctx.vsize));
			    FORLIM = k->sizevects;
			    for (j = ctx.vsize; j <= FORLIM; j++)
				writechar(LONG_MAX, &ctx);
			    ctx.p /= 4;
			}
			else
			    k->sizevects = 0;
		    }
		    else
		    {
			k->sizelbl = (k->sizelbl + 3) / 4 * 4;
			k->sizeproc = (k->sizeproc + 3) / 4 * 4;
			k->sizevects = k->numvects * 4;
			FORLIM = k->numvects;
			for (i = 0; i < FORLIM; i++)
			{
			    writeint(&ctx);
			    GETFBUF(ctx.f, filerec).vec[ctx.p].x1 =
				    k->vector[i].x1;
			    GETFBUF(ctx.f, filerec).vec[ctx.p].y1 =
				    k->vector[i].y1;
			    GETFBUF(ctx.f, filerec).vec[ctx.p].x2 =
				    k->vector[i].x2;
			    GETFBUF(ctx.f, filerec).vec[ctx.p].y2 =
				    k->vector[i].y2;
			    ctx.p++;
			}
		    }
		    FORLIM = k->numpins;
		    for (i = 1; i <= FORLIM; i++)
		    {
			writeint(&ctx);
			if (k->pinsim[i - 1] == nopin)
			{
			    GETFBUF(ctx.f, filerec).pin[ctx.p].x = 0;
			    GETFBUF(ctx.f, filerec).pin[ctx.p].y = 0;
			    GETFBUF(ctx.f, filerec).pin[ctx.p].s = 0;
			    GETFBUF(ctx.f, filerec).pin[ctx.p].c = 0;
			    printf("Warning: missing pin %d of %s\n", i,
				   k->name);
			}
			else
			{
			    GETFBUF(ctx.f, filerec).pin[ctx.p].x =
				    k->pin[i - 1].x;
			    GETFBUF(ctx.f, filerec).pin[ctx.p].y =
				    k->pin[i - 1].y;
			    GETFBUF(ctx.f, filerec).pin[ctx.p].s =
				    k->pinsim[i - 1];
			    GETFBUF(ctx.f, filerec).pin[ctx.p].c =
				    k->pincon[i - 1];
			}
			ctx.p++;
		    }
		    if (!k->flag.expanded)
		    {
			FORLIM = k->numpnums;
			for (i = 0; i < FORLIM; i++)
			{
			    writeint(&ctx);
			    GETFBUF(ctx.f, filerec).pnum[ctx.p].x =
				    k->pinoff[i].x;
			    GETFBUF(ctx.f, filerec).pnum[ctx.p].y =
				    k->pinoff[i].y;
			    GETFBUF(ctx.f, filerec).pnum[ctx.p].num =
				    shortsw(k->pinnum[i]);
			    ctx.p++;
			}
		    }
		    if (k->sizelbl != 0)
		    {
			ctx.vsize = 0;
			ctx.p *= 4;
			i = 0;
			l1 = k->pinnames;
			while (l1 != NULL)
			{
			    if ((long)l1->value == i)
				writechar(3L, &ctx);
			    while ((long)l1->value > i)
			    {
				writechar(2L, &ctx);
				i++;
			    }
			    FORLIM = strlen(l1->s);
			    for (j = 0; j < FORLIM; j++)
				writechar((long)l1->s[j], &ctx);
			    l1 = l1->next;
			}
			if (k->pinnames != NULL)
			    writechar(1L, &ctx);
			i = 1;
			while (k->lbl[i - 1] != '\0')
			{
			    writechar((long)k->lbl[i - 1], &ctx);
			    i++;
			}
			while (ctx.vsize < k->sizelbl)
			    writechar(LONG_MAX, &ctx);
			ctx.p /= 4;
		    }
		    if (k->proc[0] != '\0')
		    {
			writeint(&ctx);
			j = 0;
			i = 0;
			do
			{
			    i++;
			    if (j == 4)
			    {
				ctx.p++;
				writeint(&ctx);
				j = 0;
			    }
			    GETFBUF(ctx.f, filerec).b[ctx.p * 4 + j] =
				    k->proc[i - 1];
			    j++;
			} while (k->proc[i - 1] != '\0');
			while (j < 4)
			{
			    i++;
			    GETFBUF(ctx.f, filerec).b[ctx.p * 4 + j] = 0;
			    j++;
			}
			ctx.p++;
			while (i < k->sizeproc)
			{
			    i += 4;
			    writeint(&ctx);
			    GETFBUF(ctx.f, filerec).i[ctx.p] = 0;
			    ctx.p++;
			}
		    }
		    k = k->next;
		}
		while (ctx.p < 64)
		{
		    GETFBUF(ctx.f, filerec).i[ctx.p] = 0;
		    ctx.p++;
		}
		PUT(ctx.f, filerec);

		fseek(ctx.f, (ng / 32L + 1) * sizeof(filerec), 0);
		SETUPBUF(ctx.f, filerec);
		ctx.p = 0;
		k = kbase;
		while (k != NULL)
		{
		    if (ctx.p == 16)
		    {
			PUT(ctx.f, filerec);
			ctx.p = 0;
		    }
		    desc = (descrec *)malloc(sizeof(descrec));
		    desc->ptr = k->address;
		    desc->numpins = k->numpins;
		    desc->simtype = k->simtype;
		    desc->flag = k->flag.i;
		    if (k->flag.expanded)
		    {
			desc->numvects = k->numvects;
			desc->numpnums = compress(k->sizevects);
			desc->lblsize = compress(k->sizelbl);
			desc->procsize = compress(k->sizeproc);
		    }
		    else
		    {
			desc->numvects = k->numvects;
			desc->numpnums = k->numpnums;
			desc->lblsize = k->sizelbl / 4;
			desc->procsize = k->sizeproc / 4;
		    }
		    desc->xx1 = k->xx1;
		    desc->yy1 = k->yy1;
		    desc->xx2 = k->xx2;
		    desc->yy2 = k->yy2;
		    writedesc((char *)&GETFBUF(ctx.f, filerec)
				      .b[16 * (ctx.p & 15)],
			      desc);
		    ctx.p++;
		    k = k->next;
		}
		while (ctx.p < 16)
		{
		    GETFBUF(ctx.f, filerec).i[ctx.p * 4] = 0;
		    GETFBUF(ctx.f, filerec).i[ctx.p * 4 + 1] = 0;
		    GETFBUF(ctx.f, filerec).i[ctx.p * 4 + 2] = 0;
		    GETFBUF(ctx.f, filerec).i[ctx.p * 4 + 3] = 0;
		    ctx.p++;
		}
		PUT(ctx.f, filerec);
		if (ctx.f != NULL)
		    fclose(ctx.f);
		ctx.f = NULL;
		savedflag = true;
	    }
	    success = true;
	RECOVER2(try1, _Ltry1);
	    j = P_ioresult;
	    nc_gotoXY(0, (int)(scrheight - 5));
	    putchar('\t');
	    if (j == 41)
		printf("\007File %s is in use", s);
	    else
	    {
		sprintf(STR1, "Unable to save file %s", s);
		printf("\007%s", _ShowEscape(STR3, P_escapecode, j, STR1));
	    }
	    printf("; new file name: ");
	    gets(s1);
	    nc_gotoXY(0, (int)(scrheight - 3));
	    putchar('\t');
	    success = false;
	    if (*s1 == '\0')
		success = true;
	    else if (strcmp(s1, "$"))
		strcpy(s, s1);
	ENDTRY(try1);
    } while (!success);
    if (ctx.f != NULL)
	fclose(ctx.f);
}


/*
 *---------------------------------------------------------------------
 * copykind --
 *---------------------------------------------------------------------
 */

static void
copykind(krec *k, oldrec *o)
{
    krec *k1;
    long i, FORLIM;
    vectorrec *vec;

    k1 = k->next;
    reallocproc(k, 256L);
    for (i = 0; i <= 255; i++)
	k->proc[i] = o->proc[i];
    k->xx1 = o->xx1;
    k->yy1 = o->yy1;
    k->xx2 = o->xx2;
    k->yy2 = o->yy2;
    k->numpins = o->numpins;
    FORLIM = o->numpins;
    for (i = 0; i < FORLIM; i++)
    {
	k->pin[i].x = o->pin[i].x;
	k->pin[i].y = o->pin[i].y;
    }
    k->numvects = o->numvects;
    reallocvects(k, (long)k->numvects);
    FORLIM = o->numvects;
    for (i = 0; i < FORLIM; i++)
    {
	vec = &k->vector[i];
	vec->kind = 'v';
	vec->col = 1;
	vec->x1 = o->vector[i].x1;
	vec->y1 = o->vector[i].y1;
	vec->x2 = o->vector[i].x2;
	vec->y2 = o->vector[i].y2;
    }
    k->numpnums = 0;
    k->group = 0;
    realloclbl(k, 1L);
    k->lbl[0] = '\0';
    k->flag.i = 0;
    k->next = k1;
}


/*
 *---------------------------------------------------------------------
 * roshapes --
 *---------------------------------------------------------------------
 */

static void
roshapes(char *s_, char *gname_)
{
    char s[256], gname[256], ggroup[256];
    FILE *f;
    char name[9];
    krec *k1;
    char ch;
    boolean verify, useit;
    char STR1[256];
    char STR3[256];
    char *TEMP;
    FILEBUFNC(f, oldrec);

    strcpy(s, s_);
    strcpy(gname, gname_);
    f = NULL;
    wildcards(gname, ggroup, &verify);
    if (*s != '\0')
    {
	TRY(try5);
	    newci_fixfname(s, "gate", loglibdir());
	    k1 = curkind;
	    TRY(try6);
		if (f != NULL)
		    f = freopen(s, "r", f);
		else
		    f = fopen(s, "r");
		if (f == NULL)
		{
		    P_escapecode = -10;
		    P_ioresult = FileNotFound;
		    goto _Ltry6;
		}
		RESETBUF(f, oldrec);
	    RECOVER2(try6, _Ltry6);
		if (f != NULL)
		{
		    sprintf(STR1, "%s%s", loglibdir(), s);
		    f = freopen(STR1, "r", f);
		}
		else
		{
		    sprintf(STR1, "%s%s", loglibdir(), s);
		    f = fopen(STR1, "r");
		}
		if (f == NULL)
		{
		    P_escapecode = -10;
		    P_ioresult = FileNotFound;
		    goto _Ltry5;
		}
		RESETBUF(f, oldrec);
		nc_gotoXY(0, (int)(scrheight - 5));
		printf("Using file name %s\n", STR1);
		nc_gotoXY(0, (int)(scrheight - 3));
	    ENDTRY(try6);
	    while (!P_eof(f))
	    {
		name[8] = '\0';
		strmove(8, GETFBUF(f, oldrec).name, 1, name, 1);
		strcpy(name, strrtrim(strcpy(STR3, name)));
		useit = false;
		if (comparestr(name, gname))
		{
		    if (verify)
		    {
			printf("Load %s? ", name);
			do
			{
			    ch = nk_getkey();
			} while (ch != ' ' && ch != 'R' && ch != 'r' &&
				 ch != 'N' && ch != 'n' && ch != 'Y' &&
				 ch != 'y');
			if (ch == ' ')
			    ch = 'N';
			if (ch == 'R' || ch == 'r')
			{
			    printf("Rename as: ");
			    fgets(name, 9, stdin);
			    TEMP = (char *)strchr(name, '\n');
			    if (TEMP != NULL)
				*TEMP = 0;
			    /*name := strupper(name);*/
			    if (*name == '\0')
				ch = 'N';
			}
			else
			    printf("%c\n", ch);
			useit = (ch == 'R' || ch == 'r' || ch == 'Y' ||
				 ch == 'y');
			menuflag = true;
		    }
		    else
			useit = true;
		}
		if (useit)
		{
		    if (addkind(name))
		    {
			if (*gname != '\0' && !verify)
			{
			    printf("Loaded: %s\n", name);
			    menuflag = true;
			}
			copykind(curkind, &GETFBUF(f, oldrec));
			strcpy(curkind->name, name);
		    }
		    else if (verify)
		    {
			printf("%s already exists (overwritten)\n", name);
			copykind(curkind, &GETFBUF(f, oldrec));
		    }
		    else
		    {
			printf("%s already exists (not loaded)\n", name);
			menuflag = true;
		    }
		}
		GET(f, oldrec);
	    }
	    if (f != NULL)
		fclose(f);
	    f = NULL;
	    curkind = k1;
	RECOVER2(try5, _Ltry5);
	    if (P_escapecode != -20)
	    {
		sprintf(STR1, "Can't find or load file %s", s);
		wrmsg(STR1);
	    }
	ENDTRY(try5);
    }
    if (f != NULL)
	fclose(f);
}


typedef krec *loadindex[10000];


/* Context shared by rshapes() and its nested helper functions */
struct rshapes_ctx
{
    FILE *f;
    long j, p;
    uchar *vects;
    FILEBUFNC(f, filerec);
};

/*
 *---------------------------------------------------------------------
 * readint --
 *---------------------------------------------------------------------
 */

static void
readint(struct rshapes_ctx *ctx)
{
    if (ctx->p == 64)
    {
	GET(ctx->f, filerec);
	ctx->p = 0;
    }
}

/*
 *---------------------------------------------------------------------
 * readnum --
 *---------------------------------------------------------------------
 */

static long
readnum(struct rshapes_ctx *ctx)
{
    long Result;

    Result = ctx->vects[ctx->j];
    ctx->j++;
    return Result;
}

/*
 *---------------------------------------------------------------------
 * readcoord --
 *---------------------------------------------------------------------
 */

static long
readcoord(struct rshapes_ctx *ctx)
{
    long Result;

    if (ctx->vects[ctx->j] < 128)
    {
	Result = ctx->vects[ctx->j];
    }
    else if (ctx->vects[ctx->j] == 128)
    {
	Result = 0;
    }
    else
	Result = ctx->vects[ctx->j] - 256;
    ctx->j++;
    return Result;
}

/*
 *---------------------------------------------------------------------
 * parsepinnames --
 *---------------------------------------------------------------------
 */

static void
parsepinnames(krec *kind, struct rshapes_ctx *ctx)
{
    long i, j, num;
    na_strlist *l1;
    char buf[256];

    num = 0;
    i = 1;
    while (kind->lbl[i - 1] > '\001')
    {
	if (kind->lbl[i - 1] == '\002')
	    num++;
	i++;
	*buf = '\0';
	while (kind->lbl[i - 1] > '\003')
	{
	    sprintf(buf + strlen(buf), "%c", kind->lbl[i - 1]);
	    i++;
	}
	if (*buf != '\0')
	{
	    l1 = strlist_append(&kind->pinnames, buf);
	    l1->value = (na_long)num;
	}
    }
    if (kind->lbl[i - 1] == '\001')
	i++;
    j = i;
    while (kind->lbl[j - 1] != '\0')
	j++;
    memmove((void *)kind->lbl, (void *)(&kind->lbl[i - 1]), j - i + 1);
}


/*
 *---------------------------------------------------------------------
 * rshapes --
 *---------------------------------------------------------------------
 */

static boolean
rshapes(char *s_, char *gname_)
{
    struct rshapes_ctx ctx;
    boolean Result;
    char s[256], gname[256];
    krec **li;
    char s0[256], s1[256], ggroup[256], tbuf[256];
    char name[9];
    krec *k, *k0, *k1;
    long i, j0, j1, curcol, r, gr;
    short ng;
    char ch;
    boolean verify, useit, loadany, flag;
    char STR1[256];
    char STR2[256];
    char STR3[32];
    long FORLIM;
    char STR4[40];
    char *TEMP;
    descrec *desc;
    vectorrec *vec;
    char STR5[256];

    strcpy(s, s_);
    strcpy(gname, gname_);
    ctx.f = NULL;
    Result = true;
    li = NULL;
    wildcards(gname, ggroup, &verify);
    strcpy(s0, s);
    if (*s != '\0')
    {
	TRY(try7);
	    newci_fixfname(s, "gate", loglibdir());
	    k1 = curkind;
	    strcpy(s1, s);
	    TRY(try8);
		if (ctx.f != NULL)
		    ctx.f = freopen(s1, "rb", ctx.f);
		else
		    ctx.f = fopen(s1, "rb");
		if (ctx.f == NULL)
		{
		    P_escapecode = -10;
		    P_ioresult = FileNotFound;
		    goto _Ltry8;
		}
		RESETBUF(ctx.f, filerec);
	    RECOVER2(try8, _Ltry8);
		sprintf(s1, "%s%s", loglibdir(), s);
		if (ctx.f != NULL)
		    ctx.f = freopen(s1, "rb", ctx.f);
		else
		    ctx.f = fopen(s1, "rb");
		if (ctx.f == NULL)
		{
		    P_escapecode = -10;
		    P_ioresult = FileNotFound;
		    goto _Ltry7;
		}
		RESETBUF(ctx.f, filerec);
		nc_gotoXY(0, (int)(scrheight - 5));
		printf("Using file name %s\n", s1);
		nc_gotoXY(0, (int)(scrheight - 3));
	    ENDTRY(try8);
	    for (i = 1; i <= 4; i++)
	    {
		fread(&ch, 1, 1, ctx.f);
		if (ch == '#')
		{
		    if (ctx.f != NULL)
			fclose(ctx.f);
		    ctx.f = NULL;
		    Result = false; /* It's a textual file */
		    P_escapecode = 0;
		    goto _Ltry7;
		}
		if (ch != '\0')
		{
		    if (ctx.f != NULL)
			fclose(ctx.f);
		    ctx.f = NULL;
		    wrmsg("Wrong version number, or bad file format!");
		    P_escapecode = 0;
		    goto _Ltry7;
		}
	    }
	    flag = false;
	    for (i = 1; i <= 12; i++)
	    {
		fread(&ch, 1, 1, ctx.f);
		if (ch != '\0')
		    flag = true;
	    }
	    if (!flag)
	    {
		if (ctx.f != NULL)
		    fclose(ctx.f);
		ctx.f = NULL;
		Result = false; /* Probably a textual file */
		P_escapecode = 0;
		goto _Ltry7;
	    }
	    if (ctx.f != NULL)
		rewind(ctx.f);
	    else
		ctx.f = tmpfile();
	    if (ctx.f == NULL)
	    {
		P_escapecode = -10;
		P_ioresult = FileNotFound;
		goto _Ltry7;
	    }
	    SETUPBUF(ctx.f, filerec);
	    fseek(ctx.f, 0L, 0);
	    SETUPBUF(ctx.f, filerec);
	    GET(ctx.f, filerec);
	    ng = getshortsw((char *)&GETFBUF(ctx.f, filerec).b[4]);
	    li = (krec **)Malloc(ng * sizeof(krec *));
	    for (i = 0; i < ng; i++)
		li[i] = NULL;
	    loadany = false;
	    ctx.p = 1;
	    r = 0;
	    for (i = 0; i < ng; i++)
	    {
		if (ctx.p >= 32)
		{
		    r += 64;
		    GET(ctx.f, filerec);
		    ctx.p = 0;
		}
		name[8] = '\0';
		strmove(8, GETFBUF(ctx.f, filerec).ix[ctx.p], 1, name, 1);
		gr = 0;
		for (ctx.j = 1; ctx.j <= 8; ctx.j++)
		{
		    if ((name[ctx.j - 1] & (~127)) != 0)
		    {
			gr = ctx.j;
			name[ctx.j - 1] = (char)((uchar)name[ctx.j - 1] - 128);
		    }
		}
		strcpy(name, strrtrim(strcpy(STR2, name)));
		useit = false;
		if (comparestr(name, gname) && comparegroup((int)gr, ggroup))
		{
		    if (verify)
		    {
			printf("Load %s? ", name);
			do
			{
			    ch = nk_getkey();
			} while (ch != ' ' && ch != 'R' && ch != 'r' &&
				 ch != 'N' && ch != 'n' && ch != 'Y' &&
				 ch != 'y');
			if (ch == ' ')
			    ch = 'N';
			if (ch == 'R' || ch == 'r')
			{
			    printf("Rename as: ");
			    fgets(name, 9, stdin);
			    TEMP = (char *)strchr(name, '\n');
			    if (TEMP != NULL)
				*TEMP = 0;
			    /*name := strupper(name);*/
			    if (*name == '\0')
				ch = 'N';
			}
			else
			    printf("%c\n", ch);
			useit = (ch == 'R' || ch == 'r' || ch == 'Y' ||
				 ch == 'y');
			menuflag = true;
		    }
		    else
			useit = true;
		}
		if (useit)
		{
		    if (addkind(name))
		    {
			if (*gname != '\0' && !verify)
			{
			    printf("Loaded: %s\n", name);
			    menuflag = true;
			}
			li[i] = curkind;
			curkind->group = gr;
			loadany = true;
			strcpy(curkind->name, name);
		    }
		    else if (verify)
		    {
			printf("%s already exists (overwritten)\n", name);
			loadany = true;
			li[i] = curkind;
			curkind->group = gr;
		    }
		    else
		    {
			printf("%s already exists (not loaded)\n", name);
			menuflag = true;
		    }
		}
		ctx.p++;
	    }
	    if (!loadany)
	    {
		wrmsg("No gates loaded");
		P_escapecode = 0;
		goto _Ltry7;
	    }
	    k = kbase;
	    while (k != NULL)
	    {
		k->address = 0;
		k = k->next;
	    }
	    GET(ctx.f, filerec);
	    r += 64;
	    ctx.p = 0;
	    for (i = 0; i < ng; i++)
	    {
		if (ctx.p >= 16)
		{
		    GET(ctx.f, filerec);
		    r += 64;
		    ctx.p = 0;
		}
		if (li[i] != NULL)
		{
		    desc = readdesc((char *)&GETFBUF(ctx.f, filerec)
					    .b[16 * ((i) & 15)]);
		    if (desc->numpins > maxpins)
		    {
			sprintf(STR3, "Gate %s has too many pins", li[i]->name);
			wrmsg(STR3);
			P_escapecode = 0;
			goto _Ltry7;
		    }
		    li[i]->flag.i = desc->flag;
		    if (li[i]->flag.expanded)
		    {
			li[i]->sizelbl = uncompress((long)desc->lblsize);
			li[i]->sizeproc = uncompress((long)desc->procsize);
			li[i]->sizevects = uncompress((long)desc->numpnums);
			li[i]->numpnums = 0;
			li[i]->numvects = desc->numvects;
		    }
		    else
		    {
			if (desc->numpnums > maxpnums)
			{
			    sprintf(STR4, "Gate %s has too many pin numbers",
				    li[i]->name);
			    wrmsg(STR4);
			    P_escapecode = 0;
			    goto _Ltry7;
			}
			li[i]->sizelbl = desc->lblsize * 4;
			li[i]->sizeproc = desc->procsize * 4;
			li[i]->numpnums = desc->numpnums;
			li[i]->numvects = desc->numvects;
		    }
		    li[i]->numpins = desc->numpins;
		    realloclbl(li[i], li[i]->sizelbl + (li[i]->sizelbl == 0));
		    li[i]->lbl[0] = '\0';
		    reallocproc(li[i],
				li[i]->sizeproc + (li[i]->sizeproc == 0));
		    li[i]->proc[0] = '\0';
		    reallocvects(li[i], (long)li[i]->numvects);
		    strlist_empty(&li[i]->pinnames);
		    li[i]->simtype = desc->simtype;
		    li[i]->xx1 = desc->xx1;
		    li[i]->yy1 = desc->yy1;
		    li[i]->xx2 = desc->xx2;
		    li[i]->yy2 = desc->yy2;
		    li[i]->address = desc->ptr;
		}
		ctx.p++;
	    }
	    GET(ctx.f, filerec);
	    r += 64;
	    ctx.p = 0;
	    do
	    {
		loadany = false;
		ctx.j = LONG_MAX;
		k0 = kbase;
		while (k0 != NULL && !loadany)
		{
		    if (k0->address > 0 && k0->address < ctx.j)
		    {
			k = k0;
			ctx.j = k0->address;
			loadany = true;
		    }
		    k0 = k0->next;
		}
		if (loadany)
		{
		    if (r != ctx.j)
		    {
			r = ctx.j;
			fseek(ctx.f, r / 64 * sizeof(filerec), 0);
			SETUPBUF(ctx.f, filerec);
			GET(ctx.f, filerec);
			ctx.p = r & 63;
		    }
		    k->address = 0;
		    if (k->flag.expanded)
		    {
			ctx.j = 0;
			ctx.vects = (uchar *)Malloc(k->sizevects);
			FORLIM = k->sizevects / 4;
			for (i = 1; i <= FORLIM; i++)
			{
			    readint(&ctx);
			    for (j0 = 0; j0 <= 3; j0++)
				ctx.vects[ctx.j + j0] =
					GETFBUF(ctx.f, filerec)
						.b[ctx.p * 4 + j0];
			    ctx.j += 4;
			    ctx.p++;
			    r++;
			}
			ctx.j = 0;
			curcol = 1;
			FORLIM = k->numvects;
			for (i = 0; i < FORLIM; i++)
			{
			    vec = &k->vector[i];
			    while (ctx.vects[ctx.j] >= '1' &&
				   ctx.vects[ctx.j] <= '7')
			    {
				curcol = ctx.vects[ctx.j] - '0';
				ctx.j++;
			    }
			    vec->kind = ctx.vects[ctx.j];
			    ctx.j++;
			    vec->col = curcol;
			    switch (vec->kind)
			    {
				case 'v':
				case 'C':
				case 'e':
				case 'E':
				    vec->x1 = readcoord(&ctx);
				    vec->y1 = readcoord(&ctx);
				    vec->x2 = readcoord(&ctx);
				    vec->y2 = readcoord(&ctx);
				    break;

				case 'r':
				    vec->x1 = readcoord(&ctx);
				    vec->y1 = readcoord(&ctx);
				    vec->x2 = readcoord(&ctx);
				    vec->y2 = readcoord(&ctx);
				    vec->num = readcoord(&ctx);
				    break;

				case 'F':
				case 'c':
				    vec->x1 = readcoord(&ctx);
				    vec->y1 = readcoord(&ctx);
				    vec->x2 = readcoord(&ctx);
				    vec->y2 = readcoord(&ctx);
				    vec->x3 = readcoord(&ctx);
				    vec->y3 = readcoord(&ctx);
				    vec->x4 = readcoord(&ctx);
				    vec->y4 = readcoord(&ctx);
				    break;

				case 'p':
				    vec->num = readnum(&ctx);
				    vec->x1 = readcoord(&ctx);
				    vec->y1 = readcoord(&ctx);
				    break;

				case 'b':
				    vec->num = readnum(&ctx);
				    vec->x1 = readcoord(&ctx);
				    vec->y1 = readcoord(&ctx);
				    vec->x2 = readcoord(&ctx);
				    vec->y2 = readcoord(&ctx);
				    break;

				case 't':
				    vec->tsize = readnum(&ctx);
				    vec->torg = readnum(&ctx) - 1;
				    vec->x1 = readcoord(&ctx);
				    vec->y1 = readcoord(&ctx);
				    j1 = readnum(&ctx);
				    tbuf[j1] = '\0';
				    /* p2c: Note: Modification of string length may translate incorrectly */
				    for (j0 = 0; j0 < j1; j0++)
					tbuf[j0] = (char)readnum(&ctx);
				    vec->sp = strdup(tbuf);
				    break;

				default:
				    printf("Error in annotations section\n");
				    k->numvects = 0;
				    break;
			    }
			}
			Free(ctx.vects);
		    }
		    else
		    {
			FORLIM = k->numvects;
			for (i = 0; i < FORLIM; i++)
			{
			    readint(&ctx);
			    k->vector[i].kind = 'v';
			    k->vector[i].col = 1;
			    k->vector[i].x1 =
				    GETFBUF(ctx.f, filerec).vec[ctx.p].x1;
			    k->vector[i].y1 =
				    GETFBUF(ctx.f, filerec).vec[ctx.p].y1;
			    k->vector[i].x2 =
				    GETFBUF(ctx.f, filerec).vec[ctx.p].x2;
			    k->vector[i].y2 =
				    GETFBUF(ctx.f, filerec).vec[ctx.p].y2;
			    ctx.p++;
			    r++;
			}
		    }
		    FORLIM = k->numpins;
		    for (i = 0; i < FORLIM; i++)
		    {
			readint(&ctx);
			k->pin[i].x = GETFBUF(ctx.f, filerec).pin[ctx.p].x;
			k->pin[i].y = GETFBUF(ctx.f, filerec).pin[ctx.p].y;
			k->pinsim[i] = GETFBUF(ctx.f, filerec).pin[ctx.p].s;
			k->pincon[i] = GETFBUF(ctx.f, filerec).pin[ctx.p].c;
			ctx.p++;
			r++;
		    }
		    if (!k->flag.expanded)
		    {
			FORLIM = k->numpnums;
			for (i = 0; i < FORLIM; i++)
			{
			    readint(&ctx);
			    pn = readpnum((char *)&GETFBUF(ctx.f, filerec)
						  .b[4 * ctx.p]);
			    k->pinoff[i].x = pn.x;
			    k->pinoff[i].y = pn.y;
			    k->pinnum[i] = pn.num;
			    ctx.p++;
			    r++;
			}
		    }
		    ctx.j = 1;
		    FORLIM = k->sizelbl / 4;
		    for (i = 1; i <= FORLIM; i++)
		    {
			readint(&ctx);
			memmove((void *)(k->lbl + ctx.j - 1),
				(const void *)GETFBUF(ctx.f, filerec).c4[ctx.p],
				4);
			ctx.j += 4;
			ctx.p++;
			r++;
		    }
		    if (k->lbl[0] == '\002')
			parsepinnames(k, &ctx);
		    ctx.j = 1;
		    FORLIM = k->sizeproc / 4;
		    for (i = 1; i <= FORLIM; i++)
		    {
			readint(&ctx);
			for (j0 = 0; j0 <= 3; j0++)
			    k->proc[ctx.j + j0 - 1] =
				    GETFBUF(ctx.f, filerec).b[ctx.p * 4 + j0];
			ctx.j += 4;
			ctx.p++;
			r++;
		    }
		}
	    } while (loadany);
	    k = kbase;
	    while (k != NULL)
	    {
		if (k->address != 0)
		{
		    wrmsg("Internal error in gates file");
		    /*info blocks not sequential*/
		    P_escapecode = 0;
		    goto _Ltry7;
		}
		k = k->next;
	    }
	    if (ctx.f != NULL)
		fclose(ctx.f);
	    ctx.f = NULL;
	    curkind = k1;
	RECOVER2(try7, _Ltry7);
	    if (P_escapecode < 0 && P_escapecode != -20)
	    {
		sprintf(STR1, "Can't find or load file %s", s0);
		wrmsg(_ShowEscape(STR5, P_escapecode, P_ioresult, STR1));
	    }
	ENDTRY(try7);
    }
    if (li != NULL)
	Free(li);
    if (ctx.f != NULL)
	fclose(ctx.f);
    return Result;
} /*rshapes*/


/*
 *---------------------------------------------------------------------
 * clearalpha --
 *---------------------------------------------------------------------
 */

static void
clearalpha(void)
{
    if (onescreen)
	m_nocursor();
    printf("\f");
    m_alpha_on();
    nc_gotoXY(0, (int)P_imax2(scrheight - 24, 0L));
}


/*
 *---------------------------------------------------------------------
 * crosshairx --
 *---------------------------------------------------------------------
 */

static void
crosshairx(short x, short y)
{
    crosshair(gridx + x * gridspc, gridy + y * gridspc);
}


/*
 *---------------------------------------------------------------------
 * roundrect --
 *---------------------------------------------------------------------
 */

static void
roundrect(long x1, long y1, long x2, long y2, long r, long col, boolean shadow)
{
    if (labs(x2 - x1) < r * 2 || labs(y2 - y1) < r * 2)
    {
	m_color(col);
	m_drawrect(x1, y1, x2, y2);
	return;
    }
    if (!shadow)
    {
	m_color((long)purple2);
	m_drawrect(x1, y1, x2, y2);
    }
    m_color(m_trans);
    m_roundrect(x1, y1, x2, y2, r, r, col);
}


/*
 *---------------------------------------------------------------------
 * grgridvector --
 *---------------------------------------------------------------------
 */

static void
grgridvector(vectorrec *v)
{
    long xarr[4], yarr[4];
    long xx, yy, len;
    char STR1[256];

    switch (v->kind)
    {
	case 'v':
	    m_color(colortrans[v->col - 1]);
	    m_drawline((long)(gridx + v->x1 * gridspc),
		       (long)(gridy + v->y1 * gridspc),
		       (long)(gridx + v->x2 * gridspc),
		       (long)(gridy + v->y2 * gridspc));
	    break;

	case 'C':
	    m_color((long)purple2);
	    m_drawline((long)(gridx + v->x1 * gridspc),
		       (long)(gridy + v->y1 * gridspc),
		       (long)(gridx + v->x2 * gridspc),
		       (long)(gridy + v->y2 * gridspc));
	    m_color(colortrans[v->col - 1]);
	    m_circle(gridx + (v->x1 + v->x2) * gridspc / 2L,
		     gridy + (v->y1 + v->y2) * gridspc / 2L,
		     P_imax2((long)abs(v->x1 - v->x2),
			     (long)abs(v->y1 - v->y2)) *
			     gridspc / 2);
	    break;

	case 'F':
	    m_color(colortrans[v->col - 1]);
	    xarr[0] = gridx + v->x1 * gridspc;
	    xarr[1] = gridx + v->x2 * gridspc;
	    xarr[2] = gridx + v->x3 * gridspc;
	    xarr[3] = gridx + v->x4 * gridspc;
	    yarr[0] = gridy + v->y1 * gridspc;
	    yarr[1] = gridy + v->y2 * gridspc;
	    yarr[2] = gridy + v->y3 * gridspc;
	    yarr[3] = gridy + v->y4 * gridspc;
	    m_fillpoly(4L, (int *)xarr, (int *)yarr);
	    break;

	case 'e':
	    m_color((long)purple2);
	    m_drawline((long)(gridx + v->x1 * gridspc),
		       (long)(gridy + v->y1 * gridspc),
		       (long)(gridx + v->x2 * gridspc),
		       (long)(gridy + v->y2 * gridspc));
	    m_color(m_trans);
	    m_ellipse(gridx + (v->x1 + v->x2) * gridspc / 2L,
		      gridy + (v->y1 + v->y2) * gridspc / 2L,
		      abs(v->x1 - v->x2) * gridspc / 2L,
		      abs(v->y1 - v->y2) * gridspc / 2L,
		      colortrans[v->col - 1]);
	    break;

	case 'E':
	    m_color((long)purple2);
	    m_drawline((long)(gridx + v->x1 * gridspc),
		       (long)(gridy + v->y1 * gridspc),
		       (long)(gridx + v->x2 * gridspc),
		       (long)(gridy + v->y2 * gridspc));
	    m_color(colortrans[v->col - 1]);
	    m_ellipse(gridx + (v->x1 + v->x2) * gridspc / 2L,
		      gridy + (v->y1 + v->y2) * gridspc / 2L,
		      abs(v->x1 - v->x2) * gridspc / 2L,
		      abs(v->y1 - v->y2) * gridspc / 2L,
		      colortrans[v->col - 1]);
	    break;

	case 'r':
	    roundrect((long)(gridx + v->x1 * gridspc),
		      (long)(gridy + v->y1 * gridspc),
		      (long)(gridx + v->x2 * gridspc),
		      (long)(gridy + v->y2 * gridspc), (long)(v->num * gridspc),
		      colortrans[v->col - 1], false);
	    break;

	case 'c':
	    m_color((long)purple2);
	    m_move((long)(gridx + v->x1 * gridspc),
		   (long)(gridy + v->y1 * gridspc));
	    m_draw((long)(gridx + v->x2 * gridspc),
		   (long)(gridy + v->y2 * gridspc));
	    m_draw((long)(gridx + v->x3 * gridspc),
		   (long)(gridy + v->y3 * gridspc));
	    m_draw((long)(gridx + v->x4 * gridspc),
		   (long)(gridy + v->y4 * gridspc));
	    m_color(colortrans[v->col - 1]);
	    m_bezier((long)(gridx + v->x1 * gridspc),
		     (long)(gridy + v->y1 * gridspc),
		     (long)(gridx + v->x2 * gridspc),
		     (long)(gridy + v->y2 * gridspc),
		     (long)(gridx + v->x3 * gridspc),
		     (long)(gridy + v->y3 * gridspc),
		     (long)(gridx + v->x4 * gridspc),
		     (long)(gridy + v->y4 * gridspc));
	    break;

	case 'p':
	    if (fullcolor)
		m_color((long)yellow2);
	    else
		m_color((long)yellow);
	    xx = gridx + v->x1 * gridspc;
	    yy = gridy + v->y1 * gridspc;
	    m_drawline(xx - 2, yy - 2, xx + 2, yy + 2);
	    m_drawline(xx + 2, yy - 2, xx - 2, yy + 2);
	    if (fullcolor)
		m_color((long)gray);
	    else
		m_color((long)white);
	    sprintf(STR1, "%d", v->num);
	    m_drawstr(xx + 8, yy - 3, NULL, STR1);
	    break;

	case 'b':
	    if (fullcolor)
		m_color((long)yellow2);
	    else
		m_color((long)yellow);
	    m_linestyle(2L);
	    m_drawrect((long)(gridx + v->x1 * gridspc),
		       (long)(gridy + v->y1 * gridspc),
		       (long)(gridx + v->x2 * gridspc),
		       (long)(gridy + v->y2 * gridspc));
	    m_linestyle(0L);
	    if (fullcolor)
		m_color((long)gray);
	    else
		m_color((long)white);
	    sprintf(STR1, "%d", v->num);
	    m_centerstr(gridx + (v->x1 + v->x2) * gridspc / 2L,
			gridy + (v->y1 + v->y2) * gridspc / 2L - 3, NULL, STR1);
	    break;

	case 't':
	    m_color(colortrans[v->col - 1]);
	    switch (v->torg / 3)
	    {
		case 0:
		    yy = gridy + v->y1 * gridspc;
		    break;

		case 1:
		    yy = gridy + v->y1 * gridspc - 3;
		    break;

		case 2:
		    yy = gridy + v->y1 * gridspc - 6;
		    break;
	    }
	    len = m_strwidth(NULL, v->sp);
	    switch (v->torg % 3)
	    {
		case 0:
		    xx = gridx + v->x1 * gridspc;
		    break;

		case 1:
		    xx = gridx + v->x1 * gridspc - len / 2;
		    break;

		case 2:
		    xx = gridx + v->x1 * gridspc - len;
		    break;
	    }
	    m_drawstr(xx, yy, NULL, v->sp);
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * grsmallvector --
 *---------------------------------------------------------------------
 */

/* draw vector in the small picture */
static void
grsmallvector(vectorrec *v)
{
    long xarr[4], yarr[4];
    long xx, yy, len;
    char STR1[256];

    switch (v->kind)
    {
	case 'v':
	    m_color(colortrans[v->col - 1]);
	    m_drawline((long)(smallx + v->x1), (long)(smally + v->y1),
		       (long)(smallx + v->x2), (long)(smally + v->y2));
	    break;

	case 'C':
	    m_color(colortrans[v->col - 1]);
	    m_circle(smallx + (v->x1 + v->x2) / 2L,
		     smally + (v->y1 + v->y2) / 2L,
		     P_imax2((long)abs(v->x1 - v->x2),
			     (long)abs(v->y1 - v->y2)) /
			     2);
	    break;

	case 'F':
	    m_color(colortrans[v->col - 1]);
	    xarr[0] = smallx + v->x1;
	    xarr[1] = smallx + v->x2;
	    xarr[2] = smallx + v->x3;
	    xarr[3] = smallx + v->x4;
	    yarr[0] = smally + v->y1;
	    yarr[1] = smally + v->y2;
	    yarr[2] = smally + v->y3;
	    yarr[3] = smally + v->y4;
	    m_fillpoly(4L, (int *)xarr, (int *)yarr);
	    break;

	case 'e':
	    m_ellipse(smallx + (v->x1 + v->x2) / 2L,
		      smally + (v->y1 + v->y2) / 2L, abs(v->x1 - v->x2) / 2L,
		      abs(v->y1 - v->y2) / 2L, colortrans[v->col - 1]);
	    break;

	case 'E':
	    m_ellipse(smallx + (v->x1 + v->x2) / 2L,
		      smally + (v->y1 + v->y2) / 2L, abs(v->x1 - v->x2) / 2L,
		      abs(v->y1 - v->y2) / 2L, colortrans[v->col - 1]);
	    break;

	case 'r':
	    roundrect((long)(smallx + v->x1), (long)(smally + v->y1),
		      (long)(smallx + v->x2), (long)(smally + v->y2),
		      (long)v->num, colortrans[v->col - 1], true);
	    break;

	case 'c':
	    m_color(colortrans[v->col - 1]);
	    m_bezier((long)(smallx + v->x1), (long)(smally + v->y1),
		     (long)(smallx + v->x2), (long)(smally + v->y2),
		     (long)(smallx + v->x3), (long)(smally + v->y3),
		     (long)(smallx + v->x4), (long)(smally + v->y4));
	    break;

	case 'p':
	    break;

	case 'b':
	    break;

	case 't':
	    m_color(colortrans[v->col - 1]);
	    switch (v->torg / 3)
	    {
		case 0:
		    yy = smally + v->y1;
		    break;

		case 1:
		    yy = smally + v->y1 - v->tsize / 20;
		    break;

		case 2:
		    yy = smally + v->y1 - v->tsize / 10;
		    break;
	    }
	    len = m_strwidth(NULL, v->sp) * v->tsize / 70;
	    switch (v->torg % 3)
	    {
		case 0:
		    xx = smallx + v->x1;
		    break;

		case 1:
		    xx = smallx + v->x1 - len / 2;
		    break;

		case 2:
		    xx = smallx + v->x1 - len;
		    break;
	    }
	    m_drawrect(xx, yy, xx + len, yy + v->tsize / 10);
	    break;
    }
}

/*
 *---------------------------------------------------------------------
 * grvector --
 *---------------------------------------------------------------------
 */

static void
grvector(vectorrec *v)
{
    if (show_preview)
	grsmallvector(v);
    else
	grgridvector(v);
}


/*
 *---------------------------------------------------------------------
 * grregion --
 *---------------------------------------------------------------------
 */

static void
grregion(short x1, short y1, short x2, short y2)
{
    if (fullcolor)
	m_color((long)yellow2);
    else
	m_color((long)yellow);
    m_linestyle(regionstyle);
    m_drawrect(gridx + x1 * gridspc + 1L, gridy + y1 * gridspc + 1L,
	       gridx + x2 * gridspc - 1L, gridy + y2 * gridspc - 1L);
    m_linestyle(0L);
}


/*
 *---------------------------------------------------------------------
 * grpinz --
 *---------------------------------------------------------------------
 */

static void
grpinz(short x, short y, short n)
{
    m_color((long)red);
    diamond(x, y);
    m_color((long)white);
    drawnum(x + 8, y - 3, n);
}


/*
 *---------------------------------------------------------------------
 * getpinname --
 *---------------------------------------------------------------------
 */

static char *
getpinname(char *Result, long num)
{
    na_strlist *l1;
    char name[256];

    sprintf(name, "%ld", num);
    l1 = kind.pinnames;
    while (l1 != NULL)
    {
	if ((long)l1->value == num)
	    sprintf(name + strlen(name), " \"%s\"", l1->s);
	l1 = l1->next;
    }
    return strcpy(Result, name);
}


/* drpin() functions as both grpin() and erpin(), using the 'visible' arg. */
/*
 *---------------------------------------------------------------------
 * drpin --
 *---------------------------------------------------------------------
 */

/* it can place the pin number north or south in addition to east or west. */
static void
drpin(short x, short y, short n, boolean visible)
{
    typedef enum
    {
	inside,
	north,
	east,
	south,
	west
    } placement;
    placement p = inside;
    char STR1[256];
    long hw = m_strwidth(NULL, getpinname(STR1, (long)n)) / 2;

    /* use the grab rectangle to determine which edge this pin is attached to. */
    if (x < kind.xx1)
	p = west;
    else if (x > kind.xx2)
	p = east;
    else if (y < kind.yy1)
	p = north;
    else if (y > kind.yy2)
	p = south;

    x = gridx + x * gridspc;
    y = gridy + y * gridspc;

    m_color((long)(visible ? red : black));
    diamond(x, y);

    /* if it's not visible, it has just been set to black. */
    if (visible)
	m_color((long)white);

    if (p == west)
	m_rightstr(x - 8L, P_imax2(y - 3L, 1L), NULL, STR1);
    else if (p == east)
	m_drawstr(x + 8L, P_imax2(y - 3L, 1L), NULL, STR1);
    else if (p == north && y >= 15)
	m_drawstr(x - hw, P_imax2(y - 15L, 1L), NULL, STR1);
    else if (p == south)
	m_drawstr(x - hw, P_imax2(y + 8L, 1L), NULL, STR1);
    else if (x < gridx)
	m_rightstr(x - 8L, P_imax2(y - 3L, 1L), NULL, STR1);
    else
	m_drawstr(x + 8L, P_imax2(y - 3L, 1L), NULL, STR1);
}

/*
 *---------------------------------------------------------------------
 * grpin --
 *---------------------------------------------------------------------
 */

static void
grpin(short x, short y, short n)
{
    char STR1[256];

    x = gridx + x * gridspc;
    y = gridy + y * gridspc;
    m_color((long)red);
    diamond(x, y);
    m_color((long)white);
    if (x < gridx)
	m_rightstr(x - 8L, P_imax2(y - 3L, 1L), NULL,
		   getpinname(STR1, (long)n));
    else
	m_drawstr(x + 8L, P_imax2(y - 3L, 1L), NULL, getpinname(STR1, (long)n));
}


/*
 *---------------------------------------------------------------------
 * erpin --
 *---------------------------------------------------------------------
 */

static void
erpin(short x, short y, short n)
{
    char STR1[256];

    x = gridx + x * gridspc;
    y = gridy + y * gridspc;
    m_color((long)black);
    diamond(x, y);
    m_color((long)black);
    if (x < gridx)
	m_rightstr(x - 8L, P_imax2(y - 3L, 1L), NULL,
		   getpinname(STR1, (long)n));
    else
	m_drawstr(x + 8L, P_imax2(y - 3L, 1L), NULL, getpinname(STR1, (long)n));
}


/*
 *---------------------------------------------------------------------
 * grpinnum --
 *---------------------------------------------------------------------
 */

static void
grpinnum(short x, short y, short n)
{
    m_color((long)yellow);
    drawnum(gridx + x * gridspc - 8, gridy + y * gridspc - 3, n);
    m_color((long)white);
    m_drawpoint((long)(gridx + x * gridspc), (long)(gridy + y * gridspc));
}


/*
 *---------------------------------------------------------------------
 * erpinnum --
 *---------------------------------------------------------------------
 */

static void
erpinnum(short x, short y, short n)
{
    m_color((long)black);
    drawnum(gridx + x * gridspc - 8, gridy + y * gridspc - 3, n);
    m_drawpoint((long)(gridx + x * gridspc), (long)(gridy + y * gridspc));
}


/*
 *---------------------------------------------------------------------
 * grrefr --
 *---------------------------------------------------------------------
 */

static void
grrefr(void)
{
    if (show_preview)
	return;
    m_color((long)red2);
    m_grid((long)gridleft, (long)gridtop, (long)gridright, (long)gridbot,
	   (long)gridspc, (long)gridspc, (long)gridleft, (long)gridtop);
    m_color((long)purple2);
    /* horizontal lines */
    m_grid((long)gridleft, (long)gridtop + 2 * gridspc, (long)gridright,
	   (long)gridbot - 2 * gridspc, (long)gridspc, gridspc * 5L,
	   (long)gridleft, (long)gridtop + 2 * gridspc);
    /* vertical lines */
    m_grid((long)gridleft + 2 * gridspc, (long)gridtop,
	   (long)gridright - 2 * gridspc, (long)gridbot, gridspc * 5L,
	   (long)gridspc, (long)gridleft + 2 * gridspc, (long)gridtop);
    m_color((long)yellow);
    m_drawpoint((long)gridx, (long)gridy);
}


/*
 *---------------------------------------------------------------------
 * refrpinnums --
 *---------------------------------------------------------------------
 */

static void
refrpinnums(void)
{
    long i, FORLIM;

    erase(0, 0, 20, (int)msgy);
    m_color((long)green);
    FORLIM = P_imin2(firstpin + scrpins - 1, (long)maxpins);
    for (i = firstpin; i <= FORLIM; i++)
	drawnum3(0, (int)((i - firstpin) * numspc), (int)i);
    /* p2c: Note: Evaluating FOR loop limit before initial value */
}


/*
 *---------------------------------------------------------------------
 * refrname --
 *---------------------------------------------------------------------
 */

static void
refrname(void)
{
    char *sp;

    erase((long)msg_name, msgy + 5, msg_veckindmenu, msgy + msgheight);
    m_color((long)green);
    m_drawstr((long)msg_name, msgy + 5, NULL, "GATE");
    if (curkind != NULL)
    {
	m_color((long)yellow);
	m_drawstr((long)msg_name + 30, msgy + 5, NULL, kind.name);
    }
    m_color((long)green);
    m_drawstr((long)msg_name, msgy + 15, NULL, savedflag ? "LIB" : "LIB*");
    if (*filename != '\0')
    {
	if ((sp = strrchr(filename, '/')) != NULL)
	    sp++;
	else
	    sp = filename;
	m_color((long)yellow);
	m_drawstr((long)msg_name + 30, msgy + 15, NULL, sp);
    }
}

/*
 *---------------------------------------------------------------------
 * refrtorgmenu --
 *---------------------------------------------------------------------
 */

static void
refrtorgmenu(void)
{
    long i, FORLIM;
    char STR1[256], STR2[256];
    long lx, ly;

    FORLIM = strlen(torgkindmenu);
    for (i = 1; i <= FORLIM; i += 2)
    {
	if (torgkind == (i - 1) / 2)
	    m_color((long)yellow);
	else
	    m_color((long)green);
	m_drawstr(msg_torg + (i - 1) * 7, (long)msgy + 15, NULL,
		  strupper(STR1, strsub(STR2, torgkindmenu, (int)i, 2)));
    }
}


/*
 *---------------------------------------------------------------------
 * refrveckindmenu --
 *---------------------------------------------------------------------
 */

static void
refrveckindmenu(void)
{
    long i, FORLIM;
    char STR1[256], STR2[256];

    FORLIM = strlen(veckindmenu);
    for (i = 1; i <= FORLIM; i++)
    {
	if (veckind == veckindmenu[i - 1])
	    m_color((long)yellow);
	else
	    m_color((long)green);
	m_drawstr((long)msg_veckindmenu + (i - 1) * 8 + 1, (long)msgy + 5, NULL,
		  strupper(STR1, strsub(STR2, veckindmenu, (int)i, 1)));
    }
    m_color((long)yellow);
    switch (veckind)
    {
	case 'v':
	    m_drawstr((long)msg_veckindmenu, (long)msgy + 15, NULL, "Vectors");
	    break;

	case 'C':
	    m_drawstr((long)msg_veckindmenu, (long)msgy + 15, NULL, "Circles");
	    break;

	case 'F':
	    m_drawstr((long)msg_veckindmenu, (long)msgy + 15, NULL,
		      "Filled Polygons");
	    break;

	case 'e':
	    m_drawstr((long)msg_veckindmenu, (long)msgy + 15, NULL, "Ellipses");
	    break;

	case 'E':
	    m_drawstr((long)msg_veckindmenu, (long)msgy + 15, NULL,
		      "Filled Ellipses");
	    break;

	case 'r':
	    m_drawstr((long)msg_veckindmenu, (long)msgy + 15, NULL,
		      "Rounded Boxes");
	    break;

	case 'c':
	    m_drawstr((long)msg_veckindmenu, (long)msgy + 15, NULL, "Curves");
	    break;

	case 'p':
	    m_drawstr((long)msg_veckindmenu, (long)msgy + 15, NULL,
		      "Point-markers");
	    break;

	case 'b':
	    m_drawstr((long)msg_veckindmenu, (long)msgy + 15, NULL,
		      "Box-markers");
	    break;

	case 't':
	    m_drawstr((long)msg_veckindmenu, (long)msgy + 15, NULL, "Text");
	    refrtorgmenu();
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * refrcolormenu --
 *---------------------------------------------------------------------
 */

static void
refrcolormenu(void)
{
    m_color(colortrans[curcolor - 1]);
    switch (curcolor)
    {
	case 1:
	    m_drawstr((long)msg_color, (long)msgy + 5, NULL, "Cyan");
	    break;

	case 2:
	    m_drawstr((long)msg_color, (long)msgy + 5, NULL, "Green");
	    break;

	case 3:
	    m_drawstr((long)msg_color, (long)msgy + 5, NULL, "Yellow");
	    break;

	case 4:
	    m_drawstr((long)msg_color, (long)msgy + 5, NULL, "Red");
	    break;

	case 5:
	    m_drawstr((long)msg_color, (long)msgy + 5, NULL, "Orange");
	    break;

	case 6:
	    m_drawstr((long)msg_color, (long)msgy + 5, NULL, "Black");
	    break;

	case 7:
	    m_drawstr((long)msg_color, (long)msgy + 5, NULL, "White");
	    break;
    }
}

/*
 *---------------------------------------------------------------------
 * refrmenus --
 *---------------------------------------------------------------------
 */

static void
refrmenus(void)
{
    refrname();
    refrveckindmenu();
    refrcolormenu();
}


/*
 *---------------------------------------------------------------------
 * grid --
 *---------------------------------------------------------------------
 */

static void
grid(void)
{
    m_nocursor();
    m_linestyle(0L);
    m_colormode((long)m_normal);
    m_noclip();
    m_clear();
    grrefr();
    refrpinnums();
    m_color((long)green);
    refrmenus();
    m_color((long)green);
    m_drawstr((long)msg_end, (long)msgy + 5, NULL, "END");
}


/*
 *---------------------------------------------------------------------
 * refresh1 --
 *---------------------------------------------------------------------
 */

static void
refresh1(void)
{
    short i;
    krec *krec2;
    short FORLIM;
    vectorrec *vec;

    needrefr = false;
    nocrosshair();
    m_nocursor();
    if (show_preview)
    {
	FORLIM = kind.numvects;
	for (i = 0; i < FORLIM; i++)
	    grvector(&kind.vector[i]);
	refrname();
	return;
    }
    if (shadowkind != NULL && shadowkind != curkind)
    {
	krec2 = shadowkind;
	m_color((long)red2);
	FORLIM = krec2->numpins;
	for (i = 0; i < FORLIM; i++)
	{
	    if (krec2->pinsim[i] != nopin)
		diamond(gridx + krec2->pin[i].x * gridspc,
			gridy + krec2->pin[i].y * gridspc);
	}
	FORLIM = krec2->numvects;
	for (i = 0; i < FORLIM; i++)
	{
	    vec = &krec2->vector[i];
	    switch (vec->kind)
	    {
		case 'v':
		    m_drawline((long)(gridx + vec->x1 * gridspc),
			       (long)(gridy + vec->y1 * gridspc),
			       (long)(gridx + vec->x2 * gridspc),
			       (long)(gridy + vec->y2 * gridspc));
		    break;

		case 'C':
		    m_circle(gridx + (vec->x1 + vec->x2) * gridspc / 2L,
			     gridy + (vec->y1 + vec->y2) * gridspc / 2L,
			     P_imax2((long)abs(vec->x1 - vec->x2),
				     (long)abs(vec->y1 - vec->y2)) *
				     gridspc / 2);
		    m_color((long)red2);
		    break;

		case 'F':
		    m_move((long)(gridx + vec->x1 * gridspc),
			   (long)(gridy + vec->y1 * gridspc));
		    m_draw((long)(gridx + vec->x2 * gridspc),
			   (long)(gridy + vec->y2 * gridspc));
		    m_draw((long)(gridx + vec->x3 * gridspc),
			   (long)(gridy + vec->y3 * gridspc));
		    m_draw((long)(gridx + vec->x4 * gridspc),
			   (long)(gridy + vec->y4 * gridspc));
		    m_draw((long)(gridx + vec->x1 * gridspc),
			   (long)(gridy + vec->y1 * gridspc));
		    break;

		case 'e':
		case 'E':
		    m_color(m_trans);
		    m_ellipse(gridx + (vec->x1 + vec->x2) * gridspc / 2L,
			      gridy + (vec->y1 + vec->y2) * gridspc / 2L,
			      abs(vec->x1 - vec->x2) * gridspc / 2L,
			      abs(vec->y1 - vec->y2) * gridspc / 2L,
			      (long)red2);
		    m_color((long)red2);
		    break;

		case 'r':
		    roundrect((long)(gridx + vec->x1 * gridspc),
			      (long)(gridy + vec->y1 * gridspc),
			      (long)(gridx + vec->x2 * gridspc),
			      (long)(gridy + vec->y2 * gridspc),
			      (long)(vec->num * gridspc), (long)red2, true);
		    break;

		case 'c':
		    m_bezier((long)(gridx + vec->x1 * gridspc),
			     (long)(gridy + vec->y1 * gridspc),
			     (long)(gridx + vec->x2 * gridspc),
			     (long)(gridy + vec->y2 * gridspc),
			     (long)(gridx + vec->x3 * gridspc),
			     (long)(gridy + vec->y3 * gridspc),
			     (long)(gridx + vec->x4 * gridspc),
			     (long)(gridy + vec->y4 * gridspc));
		    break;
	    }
	}
    }
    FORLIM = kind.numpins;
    for (i = 1; i <= FORLIM; i++)
    {
	if (kind.pinsim[i - 1] != nopin)
	    drpin(kind.pin[i - 1].x, kind.pin[i - 1].y, i, true);
    }
    FORLIM = kind.numpnums;
    for (i = 0; i < FORLIM; i++)
	grpinnum(kind.pinoff[i].x, kind.pinoff[i].y, kind.pinnum[i]);
    FORLIM = kind.numvects;
    for (i = 0; i < FORLIM; i++)
	grvector(&kind.vector[i]);
    grregion(kind.xx1, kind.yy1, kind.xx2, kind.yy2);
    refrname();
}


/*
 *---------------------------------------------------------------------
 * refresh --
 *---------------------------------------------------------------------
 */

static void
refresh(void)
{
    if (nc_gType() != nc_g300)
    {
	nocrosshair();
	m_nocursor();
	if (show_preview)
	    erase(smallxmin, smallymin, smallxmax, smallymax);
	else
	    erase(gridleft - gridspc * 2 - 1, gridtop,
		  gridright + gridspc * 2 + 1, gridbot + gridspc);
	grrefr();
    }
    else
	grid();
    refresh1();
}


/*$ if debugloged $ $ debug $ $ end $*/


/*
 *---------------------------------------------------------------------
 * gatecmd --
 *---------------------------------------------------------------------
 */

static void
gatecmd(void)
{
    if (*argument != '\0')
    {
	makekind(argument);
	refrkind = true;
    }
    needrefr = true;
}


/*
 *---------------------------------------------------------------------
 * nextcmd --
 *---------------------------------------------------------------------
 */

static void
nextcmd(boolean indraw)
{
    char arg[256], ggroup[256];
    krec *k;
    short count;
    boolean flag;

    if (indraw || *argument == '\0')
	*arg = '\0';
    else
	strcpy(arg, argument);
    wildcards(arg, ggroup, &flag);
    flushcurkind();
    if (kbase == NULL)
    {
	wrmsg("No gates in memory!");
	return;
    }
    count = 0;
    k = curkind;
    do
    {
	if (k != NULL)
	    k = k->next;
	if (k == NULL)
	{
	    k = kbase;
	    count++;
	}
    } while (!(k == curkind || count >= 2 ||
	       comparestr(k->name, arg) && comparegroup(k->group, ggroup)));
    if (k == curkind || count >= 2)
    {
	if (!indraw)
	    wrmsg("Gate not found!");
	return;
    }
    curkind = k;
    kind = *curkind;
    refrkind = true;
    autoscale(1L);
    needrefr = true;
}


/*
 *---------------------------------------------------------------------
 * prevcmd --
 *---------------------------------------------------------------------
 */

static void
prevcmd(boolean indraw)
{
    char arg[256], ggroup[256];
    krec *k, *k1;
    boolean flag;

    if (indraw || *argument == '\0')
	*arg = '\0';
    else
	strcpy(arg, argument);
    wildcards(arg, ggroup, &flag);
    flushcurkind();
    if (kbase == NULL)
    {
	wrmsg("No gates in memory!");
	return;
    }
    k1 = NULL;
    k = kbase;
    while (k != NULL && k != curkind)
    {
	if (comparestr(k->name, arg) && comparegroup(k->group, ggroup))
	    k1 = k;
	k = k->next;
    }
    if (k1 == NULL)
    {
	if (k != NULL)
	    k = k->next;
	while (k != NULL)
	{
	    if (comparestr(k->name, arg) && comparegroup(k->group, ggroup))
		k1 = k;
	    k = k->next;
	}
    }
    if (k1 == NULL)
    {
	if (!indraw)
	    wrmsg("Gate not found!");
	return;
    }
    curkind = k1;
    kind = *curkind;
    refrkind = true;
    autoscale(1L);
    needrefr = true;
}


static void editcmd(char *argument);


/*
 *---------------------------------------------------------------------
 * fixnumpins --
 *---------------------------------------------------------------------
 */

static void
fixnumpins(long num)
{
    long i;

    if (num > kind.numpins)
    {
	for (i = kind.numpins; i <= num - 2; i++)
	{
	    kind.pinsim[i] = nopin;
	    kind.pincon[i] = 0;
	}
	kind.pinsim[num - 1] = kind.simtype;
	kind.pincon[num - 1] = 0;
	kind.numpins = num;
    }
    while (kind.numpins > 0 && kind.pinsim[kind.numpins - 1] == nopin)
	kind.numpins--;
}


/*
 *---------------------------------------------------------------------
 * deletepin --
 *---------------------------------------------------------------------
 */

static void
deletepin(long num)
{
    long i, j;
    na_strlist *l1;

    if (num <= kind.numpins && kind.pinsim[num - 1] != nopin)
    {
	if (kind.pincon[num - 1] != 0)
	{
	    i = num;
	    do
	    {
		j = kind.pincon[i - 1];
		kind.pincon[i - 1] = 0;
		i = j;
	    } while (i != num);
	}
	do
	{
	    l1 = kind.pinnames;
	    while (l1 != NULL && (long)l1->value != num)
		l1 = l1->next;
	    if (l1 != NULL)
		strlist_delete(&kind.pinnames, l1);
	} while (l1 != NULL);
	kind.pinsim[num - 1] = nopin;
	fixnumpins(num);
    }
    savedflag = false;
}


/*
 *---------------------------------------------------------------------
 * findkind --
 *---------------------------------------------------------------------
 */

static krec *
findkind(char *n)
{
    krec *k;

    k = kbase;
    while (k != NULL && strcmp(k->name, n))
	k = k->next;
    return k;
}


/*
 *---------------------------------------------------------------------
 * cpyfunc --
 *---------------------------------------------------------------------
 */

static void
cpyfunc(void)
{
    krec *k;
    char n[9];
    long i;
    char STR1[256];
    char *TEMP;
    long FORLIM;

    m_nocursor();
    clearalpha();
    dim();
    printf("Enter name of gate to copy:  ");
    fgets(n, 9, stdin);
    TEMP = (char *)strchr(n, '\n');
    if (TEMP != NULL)
	*TEMP = 0;
    k = findkind(strupper(STR1, n));
    if (k != NULL)
    {
	kind.xx1 = k->xx1;
	kind.yy1 = k->yy1;
	kind.xx2 = k->xx2;
	kind.yy2 = k->yy2;
	kind.numpins = k->numpins;
	memcpy(kind.pin, k->pin, maxpins * sizeof(_REC_pin_));
	memcpy(kind.pinsim, k->pinsim, maxpins * sizeof(uchar));
	FORLIM = kind.numpins;
	for (i = 0; i < FORLIM; i++)
	{
	    if (kind.pinsim[i] == k->simtype)
		kind.pinsim[i] = kind.simtype;
	}
	memcpy(kind.pincon, k->pincon, maxpins * sizeof(uchar));
	kind.numpnums = k->numpnums;
	memcpy(kind.pinoff, k->pinoff, maxpnums * sizeof(_REC_pinoff));
	memcpy(kind.pinnum, k->pinnum, maxpnums * sizeof(short));
	strlist_copy(&kind.pinnames, k->pinnames);
	kind.numvects = k->numvects;
	kind.allocvects = k->allocvects;
	kind.vector = (vectorrec *)Malloc(k->allocvects * sizeof(vectorrec));
	memmove((void *)kind.vector, (void *)k->vector,
		k->allocvects * sizeof(vectorrec));
	bright();
	needrefr = true;
	savedflag = false;
    }
    else
	bright();
    clearalpha();
    if (onescreen || needrefr)
    {
	autoscale(1L);
	grid();
	refresh1();
    }
}


/*
 *---------------------------------------------------------------------
 * shadowfunc --
 *---------------------------------------------------------------------
 */

static void
shadowfunc(void)
{
    char n[9];
    char STR1[256];
    char *TEMP;

    m_nocursor();
    clearalpha();
    dim();
    printf("Enter name of gate to shadow:  ");
    fgets(n, 9, stdin);
    TEMP = (char *)strchr(n, '\n');
    if (TEMP != NULL)
	*TEMP = 0;
    shadowkind = findkind(strupper(STR1, n));
    autoscale(1L);
    clearalpha();
    bright();
    grid();
    refresh1();
}


/*
 *---------------------------------------------------------------------
 * delfunc --
 *---------------------------------------------------------------------
 */

static void
delfunc(short *x, short *y)
{
    short i, j, FORLIM;

    if (*x != -1000)
    {
	i = 1;
	while (i <= kind.numvects)
	{
	    if (kind.vector[i - 1].kind != 'v' ||
		kind.vector[i - 1].x1 == *x && kind.vector[i - 1].y1 == *y ||
		(kind.vector[i - 1].x2 == *x && kind.vector[i - 1].y2 == *y))
	    {
		FORLIM = kind.numvects;
		for (j = i; j < FORLIM; j++)
		    kind.vector[j - 1] = kind.vector[j];
		kind.numvects--;
	    }
	    else
		i++;
	}
	i = 1;
	while (i <= kind.numpins)
	{
	    if (kind.pinsim[i - 1] != nopin && kind.pin[i - 1].x == *x &&
		kind.pin[i - 1].y == *y)
		deletepin((long)i);
	    i++;
	}
	i = 1;
	j = 0;
	while (i <= kind.numpnums)
	{
	    if (kind.pinnum[i - 1] != -1 && kind.pinoff[i - 1].x == *x &&
		kind.pinoff[i - 1].y == *y)
		kind.pinnum[i - 1] = -1;
	    else
		j = i;
	    i++;
	}
	kind.numpnums = j;
    }
    grid();
    refresh1();
    *x = -1000;
}


typedef short shortarray[1000000L];


/* Context shared by drawcmd() and its nested helper functions */
struct drawcmd_ctx
{
    long x, y;
    short *nearvec;
    boolean anyvec;
    boolean nearpins[maxpins];
    long nearpin, nearregion;
};

/*
 *---------------------------------------------------------------------
 * fixscale --
 *---------------------------------------------------------------------
 */

static void
fixscale(struct drawcmd_ctx *ctx)
{
    long savescale;

    savescale = gridscale;
    autoscale((long)gridscale);
    if (gridscale != savescale)
	grid();
}

/*
 *---------------------------------------------------------------------
 * checktap --
 *---------------------------------------------------------------------
 */

static boolean
checktap(struct drawcmd_ctx *ctx)
{
    long t, x0, y0;

    x0 = pen.x;
    y0 = pen.y;
    t = timers_sysclock();
    do
    {
	m_waitpen(&pen);
    } while (labs(pen.x - x0) + labs(pen.y - y0) <= 4 &&
	     timers_sysclock() <= t + 35 && pen.depressed);
    return (!pen.depressed);
}

/*
 *---------------------------------------------------------------------
 * getgrid --
 *---------------------------------------------------------------------
 */

static void
getgrid(long px, long py, long *x, long *y, struct drawcmd_ctx *ctx)
{
    if (P_ibetweenm((long)gridleft, px, (long)gridright, 2L) &&
	P_ibetweenm((long)gridtop, py, (long)gridbot, 2L))
    {
	*x = (px - gridleft + gridspc / 2) / gridspc + gridxmin;
	*y = (py - gridtop + gridspc / 2) / gridspc + gridymin;
    }
    else
    {
	*x = -1000;
	*y = -1000;
    }
}

/*
 *---------------------------------------------------------------------
 * addvector --
 *---------------------------------------------------------------------
 */

static void
addvector(char knd, struct drawcmd_ctx *ctx)
{
    vectorrec *vec;

    kind.numvects++;
    reallocvects(&kind, (long)kind.numvects);
    vec = &kind.vector[kind.numvects - 1];
    vec->kind = knd;
    vec->col = curcolor;
    savedflag = false;
}

/*
 *---------------------------------------------------------------------
 * flipX --
 *---------------------------------------------------------------------
 */

static void
flipX(vectorrec *v, struct drawcmd_ctx *ctx)
{
    schar t;

    t = v->x1;
    v->x1 = v->x2;
    v->x2 = t;
}

/*
 *---------------------------------------------------------------------
 * checknear --
 *---------------------------------------------------------------------
 */

static boolean
checknear(long px, long py, struct drawcmd_ctx *ctx)
{
    long i, x, y, FORLIM;
    vectorrec *vec;

    getgrid(px, py, &x, &y, ctx);
    ctx->anyvec = false;
    FORLIM = kind.numvects;
    for (i = 0; i < FORLIM; i++)
    {
	vec = &kind.vector[i];
	ctx->nearvec[i] = 0;
	if (vec->x1 == x && vec->y1 == y)
	{
	    ctx->anyvec = true;
	    ctx->nearvec[i] = 1;
	}
	if (vec->kind == 'b' || vec->kind == 'c' || vec->kind == 'r' ||
	    vec->kind == 'E' || vec->kind == 'e' || vec->kind == 'F' ||
	    vec->kind == 'C' || vec->kind == 'v')
	{
	    if (vec->x2 == x && vec->y2 == y)
	    {
		ctx->anyvec = true;
		ctx->nearvec[i] += 2;
	    }
	    if ((vec->kind == 'b' || vec->kind == 'r') && ctx->nearvec[i] == 0)
	    {
		if (vec->x2 == x && vec->y1 == y)
		{
		    flipX(&kind.vector[i], ctx);
		    ctx->anyvec = true;
		    ctx->nearvec[i] = 1;
		}
		else if (vec->x1 == x && vec->y2 == y)
		{
		    flipX(&kind.vector[i], ctx);
		    ctx->anyvec = true;
		    ctx->nearvec[i] = 2;
		}
	    }
	    else if (vec->kind == 'c' || vec->kind == 'F')
	    {
		if (vec->x3 == x && vec->y3 == y)
		{
		    ctx->anyvec = true;
		    ctx->nearvec[i] += 4;
		}
		if (vec->x4 == x && vec->y4 == y)
		{
		    ctx->anyvec = true;
		    ctx->nearvec[i] += 8;
		}
	    }
	}
    }
    ctx->nearpin = kind.numpins;
    while (ctx->nearpin > 0 && (kind.pinsim[ctx->nearpin - 1] == nopin ||
				kind.pin[ctx->nearpin - 1].x != x ||
				kind.pin[ctx->nearpin - 1].y != y))
	ctx->nearpin--;
    FORLIM = kind.numpins;
    for (i = 1; i <= FORLIM; i++)
	ctx->nearpins[i - 1] = (i == ctx->nearpin);
    ctx->nearregion = 0;
    if (ctx->anyvec || ctx->nearpin > 0)
	return true;
    else
    {
	if (P_ibetween((long)kind.xx1, x, (long)kind.xx2) &&
	    P_ibetween((long)kind.yy1, y, (long)kind.yy2))
	    ctx->nearregion = (x == kind.xx1) + (y == kind.yy1) * 2 +
			      (x == kind.xx2) * 4 + (y == kind.yy2) * 8;
	if (ctx->nearregion > 0)
	    return true;
	else
	{
	    ctx->anyvec = false;
	    m_clip(px - 4, py - 4, px + 4, py + 4);
	    m_colormode(m_hitdet);
	    FORLIM = kind.numvects;
	    for (i = 0; i < FORLIM; i++)
	    {
		m_hitcount = 0;
		grvector(&kind.vector[i]);
		if (m_hitcount > 0)
		{
		    ctx->anyvec = true;
		    ctx->nearvec[i] = (kind.vector[i].kind == 'b' ||
				       kind.vector[i].kind == 'c' ||
				       kind.vector[i].kind == 'r' ||
				       kind.vector[i].kind == 'E' ||
				       kind.vector[i].kind == 'e' ||
				       kind.vector[i].kind == 'F' ||
				       kind.vector[i].kind == 'C' ||
				       kind.vector[i].kind == 'v') *
					      2 +
				      (kind.vector[i].kind == 'c' ||
				       kind.vector[i].kind == 'F') *
					      12 +
				      1;
		}
	    }
	    FORLIM = kind.numvects;
	    for (i = 0; i < FORLIM; i++)
	    {
		if (kind.pinsim[i] != nopin)
		{
		    m_hitcount = 0;
		    drpin(kind.pin[i].x, kind.pin[i].y, (int)(i + 1), true);
		    if (m_hitcount > 0)
		    {
			ctx->anyvec = true;
			ctx->nearpins[i] = true;
		    }
		}
	    }
	    m_noclip();
	    m_colormode((long)m_normal);
	    return ctx->anyvec;
	}
    }
}

/*
 *---------------------------------------------------------------------
 * checkoverpin --
 *---------------------------------------------------------------------
 */

static void
checkoverpin(long num, struct drawcmd_ctx *ctx)
{
    long i, FORLIM;

    FORLIM = kind.numpins;
    for (i = 1; i <= FORLIM; i++)
    {
	if (kind.pinsim[i - 1] != nopin && i != num &&
	    kind.pin[i - 1].x == kind.pin[num - 1].x &&
	    kind.pin[i - 1].y == kind.pin[num - 1].y)
	    deletepin(i);
    }
}

/*
 *---------------------------------------------------------------------
 * purgeoutside --
 *---------------------------------------------------------------------
 */

static void
purgeoutside(struct drawcmd_ctx *ctx)
{
    long i, j, FORLIM;
    vectorrec *vec;

    j = 0;
    FORLIM = kind.numvects;
    for (i = 0; i < FORLIM; i++)
    {
	vec = &kind.vector[i];
	if (P_ibetween((long)gridxmin, (long)vec->x1, (long)gridxmax) &&
	    P_ibetween((long)gridymin, (long)vec->y1, (long)gridymax) &&
	    ((vec->kind != 'b' && vec->kind != 'c' && vec->kind != 'r' &&
	      vec->kind != 'E' && vec->kind != 'e' && vec->kind != 'F' &&
	      vec->kind != 'C' && vec->kind != 'v') ||
	     (P_ibetween((long)gridxmin, (long)vec->x2, (long)gridxmax) &&
	      P_ibetween((long)gridymin, (long)vec->y2, (long)gridymax) &&
	      (vec->kind != 'c' && vec->kind != 'F' ||
	       (P_ibetween((long)gridxmin, (long)vec->x3, (long)gridxmax) &&
		P_ibetween((long)gridymin, (long)vec->y3, (long)gridymax) &&
		P_ibetween((long)gridxmin, (long)vec->x4, (long)gridxmax) &&
		P_ibetween((long)gridymin, (long)vec->y4, (long)gridymax))))))
	{
	    j++;
	    if (j != i + 1)
	    {
		kind.vector[j - 1] = kind.vector[i];
		if (ctx->nearvec != NULL)
		    ctx->nearvec[j - 1] = ctx->nearvec[i];
	    }
	}
    }
    kind.numvects = j;
    FORLIM = kind.numpins;
    for (i = 1; i <= FORLIM; i++)
    {
	if (ctx->nearpins[i - 1])
	{
	    if (!(P_ibetween((long)gridxmin, (long)kind.pin[i - 1].x,
			     (long)gridxmax) &&
		  P_ibetween((long)gridymin, (long)kind.pin[i - 1].y,
			     (long)gridymax)))
	    {
		deletepin(i);
		ctx->nearpins[i - 1] = false;
	    }
	    else
		checkoverpin(i, ctx);
	}
    }
}

/*
 *---------------------------------------------------------------------
 * fixpin --
 *---------------------------------------------------------------------
 */

static void
fixpin(long i, struct drawcmd_ctx *ctx)
{
    _REC_pin_ *pin;

    pin = &kind.pin[i - 1];
    if (kind.pinsim[i - 1] == nopin)
	return;
    pin->x = (pin->x + 1002) / 5 * 5 - 1000;
    pin->y = (pin->y + 1002) / 5 * 5 - 1000;
    if (!(P_ibetween((long)gridxmin, (long)pin->x, (long)gridxmax) &&
	  P_ibetween((long)gridymin, (long)pin->y, (long)gridymax)))
	deletepin(i);
}

/* Context shared by movepoint() and its nested helper functions */
struct movepoint_ctx
{
    struct drawcmd_ctx *outer;
    boolean waitdn;
    long x1, y1, initx, inity;
    boolean done;
};

/*
 *---------------------------------------------------------------------
 * drawthem --
 *---------------------------------------------------------------------
 */

static void
drawthem(struct movepoint_ctx *ctx)
{
    long i, FORLIM;

    m_nocursor();
    FORLIM = kind.numvects;
    for (i = 0; i < FORLIM; i++)
    {
	if (ctx->outer->nearvec[i] != 0)
	    grvector(&kind.vector[i]);
    }
    FORLIM = kind.numpins;
    for (i = 1; i <= FORLIM; i++)
    {
	if (ctx->outer->nearpins[i - 1])
	    drpin(kind.pin[i - 1].x, kind.pin[i - 1].y, (int)i, true);
    }
    if (ctx->outer->nearregion != 0)
	grregion(kind.xx1, kind.yy1, kind.xx2, kind.yy2);
}

/*
 *---------------------------------------------------------------------
 * checkdone --
 *---------------------------------------------------------------------
 */

static void
checkdone(struct movepoint_ctx *ctx)
{
    if (!ctx->waitdn)
    {
	ctx->done = !pen.depressed;
	return;
    }
    ctx->done = (pen.dn || !pen.near_);
    if (!pen.near_)
    {
	ctx->x1 = ctx->initx;
	ctx->y1 = ctx->inity;
    }
}


/*
 *---------------------------------------------------------------------
 * movepoint --
 *---------------------------------------------------------------------
 */

static void
movepoint(boolean waitdn_, struct drawcmd_ctx *outer)
{
    struct movepoint_ctx ctx;
    long i, dx, dy, homexx1, homeyy1, homexx2, homeyy2, FORLIM;
    vectorrec *vec;

    ctx.outer = outer;
    ctx.waitdn = waitdn_;
    homexx1 = kind.xx1 - outer->x;
    homeyy1 = kind.yy1 - outer->y;
    homexx2 = kind.xx2 - outer->x;
    homeyy2 = kind.yy2 - outer->y;
    ctx.initx = outer->x;
    ctx.inity = outer->y;
    m_colormode(m_erase);
    drawthem(&ctx);
    do
    {
	m_colormode((long)m_xor);
	drawthem(&ctx);
	do
	{
	    m_waitpen(&pen);
	    getgrid(pen.x, pen.y, &ctx.x1, &ctx.y1, outer);
	    checkdone(&ctx);
	} while (!(ctx.x1 != outer->x || ctx.y1 != outer->y || ctx.done));
	drawthem(&ctx);
	m_colormode((long)m_normal);
	while (ctx.x1 == -1000 && !ctx.done)
	{
	    m_waitpen(&pen);
	    getgrid(pen.x, pen.y, &ctx.x1, &ctx.y1, outer);
	    checkdone(&ctx);
	}
	dx = ctx.x1 - outer->x;
	dy = ctx.y1 - outer->y;
	outer->x = ctx.x1;
	outer->y = ctx.y1;
	if (ctx.waitdn || pen.depressed)
	{
	    if ((dx != 0 || dy != 0) && outer->x != -1000)
	    {
		FORLIM = kind.numvects;
		for (i = 0; i < FORLIM; i++)
		{
		    vec = &kind.vector[i];
		    if ((1 & outer->nearvec[i]) != 0)
		    {
			vec->x1 = P_ibound(-127L, vec->x1 + dx, 127L);
			vec->y1 = P_ibound(-127L, vec->y1 + dy, 127L);
		    }
		    if ((2 & outer->nearvec[i]) != 0)
		    {
			vec->x2 = P_ibound(-127L, vec->x2 + dx, 127L);
			vec->y2 = P_ibound(-127L, vec->y2 + dy, 127L);
		    }
		    if ((4 & outer->nearvec[i]) != 0)
		    {
			vec->x3 = P_ibound(-127L, vec->x3 + dx, 127L);
			vec->y3 = P_ibound(-127L, vec->y3 + dy, 127L);
		    }
		    if ((8 & outer->nearvec[i]) != 0)
		    {
			vec->x4 = P_ibound(-127L, vec->x4 + dx, 127L);
			vec->y4 = P_ibound(-127L, vec->y4 + dy, 127L);
		    }
		}
		FORLIM = kind.numpins;
		for (i = 0; i < FORLIM; i++)
		{
		    if (outer->nearpins[i])
		    {
			kind.pin[i].x =
				P_ibound(-127L, kind.pin[i].x + dx, 127L);
			kind.pin[i].y =
				P_ibound(-127L, kind.pin[i].y + dy, 127L);
		    }
		}
		if ((1 & outer->nearregion) != 0)
		{
		    kind.xx1 = P_ibound((long)gridxmin, homexx1 + outer->x,
					gridxmax - 1L);
		    if ((4 & outer->nearregion) == 0)
			kind.xx2 = P_imax2((long)kind.xx2, kind.xx1 + 1L);
		}
		if ((4 & outer->nearregion) != 0)
		{
		    kind.xx2 = P_ibound(gridxmin + 1L, homexx2 + outer->x,
					(long)gridxmax);
		    if ((1 & outer->nearregion) == 0)
			kind.xx1 = P_imin2((long)kind.xx1, kind.xx2 - 1L);
		}
		if ((2 & outer->nearregion) != 0)
		{
		    kind.yy1 = P_ibound((long)gridymin, homeyy1 + outer->y,
					gridymax - 1L);
		    if ((8 & outer->nearregion) == 0)
			kind.yy2 = P_imax2((long)kind.yy2, kind.yy1 + 1L);
		}
		if ((8 & outer->nearregion) != 0)
		{
		    kind.yy2 = P_ibound(gridymin + 1L, homeyy2 + outer->y,
					(long)gridymax);
		    if ((2 & outer->nearregion) == 0)
			kind.yy1 = P_imin2((long)kind.yy1, kind.yy2 - 1L);
		}
		kind.xx1 = P_ibound((long)gridxmin, (long)kind.xx1,
				    (long)kind.xx2);
		kind.xx2 = P_ibound((long)kind.xx1, (long)kind.xx2,
				    (long)gridxmax);
		kind.yy1 = P_ibound((long)gridymin, (long)kind.yy1,
				    (long)kind.yy2);
		kind.yy2 = P_ibound((long)kind.yy1, (long)kind.yy2,
				    (long)gridymax);
	    }
	}
    } while (!ctx.done);
    if (outer->x == -1000)
    {
	FORLIM = kind.numvects;
	for (i = 0; i < FORLIM; i++)
	{
	    if (outer->nearvec[i] != 0)
		kind.vector[i].x1 = -128;
	}
	FORLIM = kind.numpins;
	for (i = 0; i < FORLIM; i++)
	{
	    if (outer->nearpins[i])
		kind.pin[i].x = -128;
	}
	kind.xx1 = homexx1 + ctx.initx;
	kind.yy1 = homeyy1 + ctx.inity;
	kind.xx2 = homexx2 + ctx.initx;
	kind.yy2 = homeyy2 + ctx.inity;
    }
    purgeoutside(outer);
    FORLIM = kind.numpins;
    for (i = 1; i <= FORLIM; i++)
	fixpin(i, outer);
    if (outer->x != ctx.initx || outer->y != ctx.inity)
	savedflag = false;
    needrefr = true;
}


/*
 *---------------------------------------------------------------------
 * movesel --
 *---------------------------------------------------------------------
 */

static void
movesel(struct drawcmd_ctx *ctx)
{
    long x1, y1, x2, y2, i;
    boolean any;
    long FORLIM;

    m_colormode((long)m_xor);
    m_color((long)white);
    do
    {
	getgrid(pen.x, pen.y, &x1, &y1, ctx);
	if (x1 != -1000)
	    m_drawrect(gridx + ctx->x * gridspc, gridy + ctx->y * gridspc,
		       gridx + x1 * gridspc, gridy + y1 * gridspc);
	do
	{
	    m_waitpen(&pen);
	    getgrid(pen.x, pen.y, &x2, &y2, ctx);
	} while (x1 == x2 && y1 == y2 && pen.depressed);
	if (x1 != -1000)
	    m_drawrect(gridx + ctx->x * gridspc, gridy + ctx->y * gridspc,
		       gridx + x1 * gridspc, gridy + y1 * gridspc);
    } while (pen.depressed);
    m_colormode((long)m_normal);
    if (x1 == -1000 || x1 == ctx->x || y1 == ctx->y)
	return;
    any = false;
    FORLIM = kind.numvects;
    for (i = 0; i < FORLIM; i++)
    {
	ctx->nearvec[i] = 0;
	if (P_ibetween(ctx->x, (long)kind.vector[i].x1, x1) &&
	    P_ibetween(ctx->y, (long)kind.vector[i].y1, y1))
	    ctx->nearvec[i] = 1;
	if (kind.vector[i].kind == 'b' || kind.vector[i].kind == 'c' ||
	    kind.vector[i].kind == 'r' || kind.vector[i].kind == 'E' ||
	    kind.vector[i].kind == 'e' || kind.vector[i].kind == 'F' ||
	    kind.vector[i].kind == 'C' || kind.vector[i].kind == 'v')
	{
	    if (P_ibetween(ctx->x, (long)kind.vector[i].x2, x1) &&
		P_ibetween(ctx->y, (long)kind.vector[i].y2, y1))
		ctx->nearvec[i] += 2;
	    if (kind.vector[i].kind == 'c' || kind.vector[i].kind == 'F')
	    {
		if (P_ibetween(ctx->x, (long)kind.vector[i].x3, x1) &&
		    P_ibetween(ctx->y, (long)kind.vector[i].y3, y1))
		    ctx->nearvec[i] += 4;
		if (P_ibetween(ctx->x, (long)kind.vector[i].x4, x1) &&
		    P_ibetween(ctx->y, (long)kind.vector[i].y4, y1))
		    ctx->nearvec[i] += 8;
	    }
	}
	if (ctx->nearvec[i] != 0)
	    any = true;
    }
    FORLIM = kind.numpins;
    for (i = 0; i < FORLIM; i++)
    {
	ctx->nearpins[i] = (kind.pinsim[i] != nopin &&
			    P_ibetween(ctx->x, (long)kind.pin[i].x, x1) &&
			    P_ibetween(ctx->y, (long)kind.pin[i].y, y1));
	if (ctx->nearpins[i])
	    any = true;
    }
    ctx->nearregion = P_ibetween(ctx->x, (long)kind.xx1, x1) +
		      P_ibetween(ctx->y, (long)kind.yy1, y1) * 2 +
		      P_ibetween(ctx->x, (long)kind.xx2, x1) * 4 +
		      P_ibetween(ctx->y, (long)kind.yy2, y1) * 8;
    if ((ctx->nearregion & 5) == 0 || (ctx->nearregion & 10) == 0)
	/*don't move region unless a corner is enclosed*/
	ctx->nearregion = 0;
    if (!(any || ctx->nearregion != 0))
	return;
    ctx->x = x1;
    ctx->y = y1;
    movepoint(true, ctx);
}


/*
 *---------------------------------------------------------------------
 * addobject --
 *---------------------------------------------------------------------
 */

static void
addobject(struct drawcmd_ctx *ctx)
{
    long x1, y1, x2, y2, x3, y3, x4, y4, num;
    boolean good;
    char buf[256];

    m_color(colortrans[curcolor - 1]);
    switch (veckind)
    {
	case 'v':
	case 'C':
	case 'e':
	case 'E':
	case 'r':
	    do
	    {
		addvector(veckind, ctx);
		kind.vector[kind.numvects - 1].x1 = ctx->x;
		kind.vector[kind.numvects - 1].y1 = ctx->y;
		if (veckind == 'r')
		    kind.vector[kind.numvects - 1].num = 4;
		m_colormode((long)m_xor);
		do
		{
		    getgrid(pen.x, pen.y, &x1, &y1, ctx);
		    if (x1 != -1000)
		    {
			kind.vector[kind.numvects - 1].x2 = x1;
			kind.vector[kind.numvects - 1].y2 = y1;
			grvector(&kind.vector[kind.numvects - 1]);
		    }
		    do
		    {
			m_waitpen(&pen);
			getgrid(pen.x, pen.y, &x2, &y2, ctx);
		    } while (!(x1 != x2 || y1 != y2 || pen.dn) && pen.near_);
		    if (x1 != -1000)
			grvector(&kind.vector[kind.numvects - 1]);
		} while (!pen.dn && pen.near_);
		m_colormode((long)m_normal);
		if (!pen.near_ || x1 == -1000)
		    kind.numvects--;
		else
		    grvector(&kind.vector[kind.numvects - 1]);
		ctx->x = x1;
		ctx->y = y1;
	    } while (pen.near_ && ctx->x != -1000 && veckind == 'v');
	    break;

	case 'c':
	case 'F':
	    if (veckind == 'c')
		m_color((long)purple2);
	    good = false;
	    m_colormode((long)m_xor);
	    do
	    {
		getgrid(pen.x, pen.y, &x1, &y1, ctx);
		if (x1 != -1000)
		    m_drawline(gridx + ctx->x * gridspc,
			       gridy + ctx->y * gridspc, gridx + x1 * gridspc,
			       gridy + y1 * gridspc);
		do
		{
		    m_waitpen(&pen);
		    getgrid(pen.x, pen.y, &x4, &y4, ctx);
		} while (!(x1 != x4 || y1 != y4 || pen.dn) && pen.near_);
		if (x1 != -1000 && !pen.dn && pen.near_)
		    m_drawline(gridx + ctx->x * gridspc,
			       gridy + ctx->y * gridspc, gridx + x1 * gridspc,
			       gridy + y1 * gridspc);
	    } while (!pen.dn && pen.near_);
	    if (pen.near_ && x1 != -1000)
	    {
		do
		{
		    getgrid(pen.x, pen.y, &x2, &y2, ctx);
		    if (x2 != -1000)
			m_drawline(gridx + x1 * gridspc, gridy + y1 * gridspc,
				   gridx + x2 * gridspc, gridy + y2 * gridspc);
		    do
		    {
			m_waitpen(&pen);
			getgrid(pen.x, pen.y, &x4, &y4, ctx);
		    } while (!(x2 != x4 || y2 != y4 || pen.dn) && pen.near_);
		    if (x2 != -1000 && !pen.dn && pen.near_)
			m_drawline(gridx + x1 * gridspc, gridy + y1 * gridspc,
				   gridx + x2 * gridspc, gridy + y2 * gridspc);
		} while (!pen.dn && pen.near_);
		if (pen.near_ && x2 != -1000)
		{
		    do
		    {
			getgrid(pen.x, pen.y, &x3, &y3, ctx);
			if (x3 != -1000)
			    m_drawline(
				    gridx + x2 * gridspc, gridy + y2 * gridspc,
				    gridx + x3 * gridspc, gridy + y3 * gridspc);
			do
			{
			    m_waitpen(&pen);
			    getgrid(pen.x, pen.y, &x4, &y4, ctx);
			} while (!(x3 != x4 || y3 != y4 || pen.dn) &&
				 pen.near_);
			if (x3 != -1000)
			    m_drawline(
				    gridx + x2 * gridspc, gridy + y2 * gridspc,
				    gridx + x3 * gridspc, gridy + y3 * gridspc);
		    } while (!pen.dn && pen.near_);
		    if (pen.near_ && x3 != -1000)
		    {
			addvector(veckind, ctx);
			kind.vector[kind.numvects - 1].x1 = ctx->x;
			kind.vector[kind.numvects - 1].y1 = ctx->y;
			kind.vector[kind.numvects - 1].x2 = x1;
			kind.vector[kind.numvects - 1].y2 = y1;
			kind.vector[kind.numvects - 1].x3 = x2;
			kind.vector[kind.numvects - 1].y3 = y2;
			kind.vector[kind.numvects - 1].x4 = x3;
			kind.vector[kind.numvects - 1].y4 = y3;
			good = true;
		    }
		}
		if (x2 != -1000)
		    m_drawline(gridx + x1 * gridspc, gridy + y1 * gridspc,
			       gridx + x2 * gridspc, gridy + y2 * gridspc);
	    }
	    if (x1 != -1000)
		m_drawline(gridx + ctx->x * gridspc, gridy + ctx->y * gridspc,
			   gridx + x1 * gridspc, gridy + y1 * gridspc);
	    if (good)
		grvector(&kind.vector[kind.numvects - 1]);
	    break;

	case 'b':
	case 'p':
	    if (veckind == 'b')
	    {
		if (fullcolor)
		    m_color((long)yellow2);
		else
		    m_color((long)yellow);
		m_colormode((long)m_xor);
		do
		{
		    getgrid(pen.x, pen.y, &x1, &y1, ctx);
		    if (x1 != -1000)
			m_drawrect(gridx + ctx->x * gridspc,
				   gridy + ctx->y * gridspc,
				   gridx + x1 * gridspc, gridy + y1 * gridspc);
		    do
		    {
			m_waitpen(&pen);
			getgrid(pen.x, pen.y, &x2, &y2, ctx);
		    } while (!(x1 != x2 || y1 != y2 || pen.dn) && pen.near_);
		    if (x1 != -1000)
			m_drawrect(gridx + ctx->x * gridspc,
				   gridy + ctx->y * gridspc,
				   gridx + x1 * gridspc, gridy + y1 * gridspc);
		} while (!pen.dn && pen.near_);
		m_colormode((long)m_normal);
		good = (pen.near_ && x1 != -1000);
	    }
	    else
		good = true;
	    if (good)
	    {
		m_nocursor();
		clearalpha();
		dim();
		printf("Enter number of marker: ");
		gets(buf);
		bright();
		if (onescreen)
		{
		    grid();
		    refresh1();
		}
		if (*buf != '\0' && strsubset(buf, "0123456789"))
		{
		    num = strtol(buf, NULL, 0);
		    if (P_ibetween(1L, num, 255L))
		    {
			addvector(veckind, ctx);
			kind.vector[kind.numvects - 1].x1 = ctx->x;
			kind.vector[kind.numvects - 1].y1 = ctx->y;
			if (veckind == 'b')
			{
			    kind.vector[kind.numvects - 1].x2 = x1;
			    kind.vector[kind.numvects - 1].y2 = y1;
			}
			kind.vector[kind.numvects - 1].num = num;
			grvector(&kind.vector[kind.numvects - 1]);
		    }
		}
	    }
	    break;

	case 't':
	    m_nocursor();
	    clearalpha();
	    dim();
	    printf("Enter text to display: ");
	    gets(buf);
	    bright();
	    if (onescreen)
	    {
		grid();
		refresh1();
	    }
	    if (*buf != '\0')
	    {
		addvector(veckind, ctx);
		kind.vector[kind.numvects - 1].x1 = ctx->x;
		kind.vector[kind.numvects - 1].y1 = ctx->y;
		kind.vector[kind.numvects - 1].tsize = 50;
		kind.vector[kind.numvects - 1].torg = torgkind;
		kind.vector[kind.numvects - 1].sp = strdup(buf);
		grvector(&kind.vector[kind.numvects - 1]);
	    }
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * setmodes --
 *---------------------------------------------------------------------
 */

static void
setmodes(char vk, long col, struct drawcmd_ctx *ctx)
{
    m_colormode(m_erase);
    refrmenus();
    veckind = vk;
    curcolor = col;
    m_colormode((long)m_normal);
    refrmenus();
}


/*
 *---------------------------------------------------------------------
 * instructions --
 *---------------------------------------------------------------------
 */

static void
instructions(struct drawcmd_ctx *ctx)
{
    clearalpha();
    dim();
    printf("Hit space bar to refresh and rescale.\n\n");
    printf("Press [ or ] to advance pin number menu.\n");
    printf("Press < or > to change scale.\n");
    printf("Press N or P to switch to next/previous gate.\n\n");
    printf("Press C to copy another gate's picture.\n");
    printf("Press S to set up a \"shadow\" gate.\n");
    printf("Press E to edit the gate's picture textually.\n");
    nc_gotoXY(0, (int)(scrheight - 2));
    printf("Press any key to continue... ");
    m_inkey();
    clearalpha();
    bright();
    if (onescreen)
    {
	grid();
	refresh1();
    }
}


/*
 *---------------------------------------------------------------------
 * drawcmd --
 *---------------------------------------------------------------------
 */

static void
drawcmd(void)
{
    struct drawcmd_ctx ctx;
    boolean exitflag;
    uchar cmd;
    long x1, y1, x2, y2, px, py;


    if (*argument != '\0')
    {
	makekind(argument);
	grid();
    }
    if (curkind == NULL)
    {
	wrmsg("No current gate");
	return;
    }
    fixscale(&ctx);
    bright();
    autoscale(1L);
    clearalpha();
    m_graphics_on();
    needrefr = m_autoraise ? true : false;
    do
    {
	if (onescreen || needrefr)
	{
	    grid();
	    refresh1();
	}
	exitflag = false;
	ctx.nearvec = NULL;
	do
	{
	    do
	    {
		m_waitpen(&pen);
	    } while (!(pen.dn || m_pollkbd()));
	    if (m_pollkbd())
	    {
		cmd = toupper(m_inkey());
		switch (cmd)
		{
		    case 250:
			needrefr = true;
			break;

		    case 251: /* X ConfigureNotify (resize) event */
			autoscale(1L);
			break;

		    case ' ':
		    case '5':
			autoscale(1L);
			needrefr = true;
			break;

		    case '?':
			instructions(&ctx);
			break;

		    case ']':
			if (firstpin + scrpins <= maxpins)
			    firstpin += scrpins;
			refrpinnums();
			break;

		    case '[':
			firstpin = P_imax2(1L, firstpin - scrpins);
			refrpinnums();
			break;

		    case '<':
			if (gridscale < 4)
			{
			    autoscale(gridscale + 1L);
			    needrefr = true;
			}
			break;

		    case '>':
			if (gridscale > 1)
			{
			    autoscale(gridscale - 1L);
			    needrefr = true;
			}
			break;

		    case 'C':
			cpyfunc();
			break;

		    case 'S':
			shadowfunc();
			break;

		    case 'X': /*destroy (obsolete) pin-number annotations*/
			kind.numpnums = 0;
			needrefr = true;
			break;

		    case 'L':
			show_preview = show_preview ? false : true;
			needrefr = true;
			break;

		    case '\003':
		    case '\004':
		    case '\015':
		    case 'Q':
		    case 'N':
		    case 'P':
		    case '+':
		    case '-':
		    case '!':
		    case 'E':
			exitflag = true;
			break;
		}
	    }
	    else
	    {
		if (pen.x < numright - 2 && pen.y < msgy)
		{ /*grabbing a pin number*/
		    if (!show_preview)
		    {
			ctx.nearpin = pen.y / numspc + firstpin;
			if (P_ibetween(1L, ctx.nearpin, (long)maxpins) &&
			    pen.x < 22)
			{
			    if (ctx.nearpin <= kind.numpins &&
				kind.pinsim[ctx.nearpin - 1] != nopin)
			    {
				drpin(kind.pin[ctx.nearpin - 1].x,
				      kind.pin[ctx.nearpin - 1].y,
				      (int)ctx.nearpin, false);
				deletepin(ctx.nearpin);
			    }
			    m_colormode((long)m_xor);
			    do
			    {
				x1 = pen.x;
				y1 = pen.y;
				grpinz((int)x1, (int)y1, (int)ctx.nearpin);
				do
				{
				    m_waitpen(&pen);
				} while (!pen.moving);
				grpinz((int)x1, (int)y1, (int)ctx.nearpin);
				getgrid(pen.x, pen.y, &x1, &y1, &ctx);
			    } while (x1 == -1000 && pen.depressed);
			    m_colormode((long)m_normal);
			    if (pen.depressed)
			    {
				m_colormode((long)m_xor);
				do
				{
				    getgrid(pen.x, pen.y, &x1, &y1, &ctx);
				    if (x1 != -1000)
					drpin((int)x1, (int)y1,
					      (int)ctx.nearpin, true);
				    do
				    {
					m_waitpen(&pen);
					getgrid(pen.x, pen.y, &x2, &y2, &ctx);
				    } while (x2 == x1 && y2 == y1 &&
					     pen.depressed);
				    if (x1 != -1000)
					drpin((int)x1, (int)y1,
					      (int)ctx.nearpin, true);
				} while (pen.depressed);
				m_colormode((long)m_normal);
				if (x1 != -1000)
				{
				    kind.pin[ctx.nearpin - 1].x = x1;
				    kind.pin[ctx.nearpin - 1].y = y1;
				    kind.pinsim[ctx.nearpin - 1] = kind.simtype;
				    kind.pincon[ctx.nearpin - 1] = 0;
				    fixpin(ctx.nearpin, &ctx);
				    fixnumpins(ctx.nearpin);
				    checkoverpin(ctx.nearpin, &ctx);
				    drpin(kind.pin[ctx.nearpin - 1].x,
					  kind.pin[ctx.nearpin - 1].y,
					  ctx.nearpin, true);
				    savedflag = false;
				}
			    }
			}
		    }
		}
		else if (pen.y < msgy)
		{
		    if (!show_preview)
		    {
			if (pen.x <= gridright + 2)
			{ /*in main drawing area*/
			    px = pen.x;
			    py = pen.y;
			    getgrid(px, py, &ctx.x, &ctx.y, &ctx);
			    if (checktap(&ctx))
			    {
				if (ctx.x != -1000)
				    addobject(&ctx);
			    }
			    else
			    {
				ctx.nearvec = (short *)Malloc(kind.numvects *
							      sizeof(short));
				if (checknear(px, py, &ctx))
				    movepoint(false, &ctx);
				else
				    movesel(&ctx);
				Free(ctx.nearvec);
				ctx.nearvec = NULL;
			    }
			}
		    }
		}
		else if (pen.y >= msgy && pen.y <= msgy + msgheight)
		{
		    if (pen.x >= msg_end)
		    {
			cmd = 'Q';
			exitflag = true;
		    }
		    else if (pen.x > msg_torg && pen.y > msgy + 15)
		    {
			if (veckind == 't')
			{
			    torgkind = (pen.x - msg_torg) / (7 * 2);
			    refrtorgmenu();
			}
		    }
		    else if (pen.x > msg_color &&
			     pen.x < msg_color + strlen("yellow") * 8)
		    {
			setmodes(veckind, curcolor % 7 + 1, &ctx);
		    }
		    else if (pen.x > msg_veckindname && pen.y > msgy + 15)
		    {
			switch (veckind)
			{
			    case 'v':
				setmodes('C', curcolor, &ctx);
				break;

			    case 'C':
				setmodes('e', curcolor, &ctx);
				break;

			    case 'e':
				setmodes('E', curcolor, &ctx);
				break;

			    case 'E':
				setmodes('r', curcolor, &ctx);
				break;

			    case 'r':
				setmodes('c', curcolor, &ctx);
				break;

			    case 'c':
				setmodes('F', curcolor, &ctx);
				break;

			    case 'F':
				setmodes('t', curcolor, &ctx);
				break;

			    case 't':
				setmodes('p', curcolor, &ctx);
				break;

			    case 'p':
				setmodes('b', curcolor, &ctx);
				break;

			    case 'b':
				setmodes('v', curcolor, &ctx);
				break;
			}
		    }
		    else if (pen.x >= msg_veckindmenu &&
			     pen.x < msg_veckindmenu + strlen(veckindmenu) * 8)
		    {
			setmodes(veckindmenu[(pen.x - msg_veckindmenu) / 8L],
				 curcolor, &ctx);
		    }
		}
	    }
	    m_alpha_off();
	    m_graphics_on();
	    if (onescreen || needrefr)
	    {
		grid();
		refresh1();
	    }
	} while (!exitflag);
	exitflag = false;
	switch (cmd)
	{
	    case 'N':
	    case '+':
		nextcmd(true);
		break;

	    case 'P':
	    case '-':
		prevcmd(true);
		break;

	    case '!':
		dim();
		printf("\f");
		m_alpha_on();
		newci_shellescape("");
		initscreen();
		bright();
		clearalpha();
		needrefr = true;
		break;

	    case 'E':
		dim();
		printf("\f");
		m_alpha_on();
		editcmd("");
		bright();
		clearalpha();
		needrefr = true;
		break;

	    default:
		exitflag = true;
		break;
	}
    } while (!exitflag);
    m_nocursor();
    menuflag = true;

    /* right of drawing area, do nothing */
}


/*
 *---------------------------------------------------------------------
 * libcmd --
 *---------------------------------------------------------------------
 */

static void
libcmd(void)
{
    krec *k;
    char ggroup[256];
    short i, j, pg;
    boolean flag;
    char ch;

    flushcurkind();
    wildcards(argument, ggroup, &flag);
    clearalpha();
    k = kbase;
    pg = 1;
    i = 2;
    j = 2;
    ch = ' ';
    while (k != NULL && ch == ' ')
    {
	if (comparestr(k->name, argument) && comparegroup(k->group, ggroup))
	{
	    if (i == 2 && j == 2)
	    {
		clearalpha();
		nc_gotoXY(0, 0);
		printf("Listing of gates%55cPage%3d\n", ' ', pg);
		pg++;
	    }
	    nc_gotoXY(i, j);
	    fputs(k->name, stdout);
	    j++;
	    if (j > scrheight - 4)
	    {
		j = 2;
		i += 10;
		if (i > scrwidth - 10 && k != NULL)
		{
		    nc_gotoXY(0, (int)(scrheight - 2));
		    printf("Press SPACE to continue, any letter to quit.  ");
		    ch = nk_getkey();
		    i = 2;
		}
	    }
	}
	k = k->next;
    }
    nc_gotoXY(0, (int)(scrheight - 2));
    printf("Press SPACE to continue, any letter to quit.  ");
    ch = nk_getkey();
    menuflag = true;
}


/*
 *---------------------------------------------------------------------
 * defcmd --
 *---------------------------------------------------------------------
 */

static void
defcmd(void)
{
    void (*proc)(log_action *act);
    char name[256];
    char STR1[256];

    if (*argument != '\0')
    {
	makekind(argument);
	if (!onescreen)
	    refresh();
    }
    if (curkind == NULL)
    {
	wrmsg("No current gate");
	return;
    }
    if (kind.simtype == 0)
    {
	wrmsg("Gate has simulation type 0");
	return;
    }
    sprintf(name, "LOG_%d_PROC", kind.simtype);
    if (!newci_findprocedure2(name, (void (**)(void))(&proc)))
    {
	sprintf(STR1, "Simulator for type %d not loaded", kind.simtype);
	wrmsg(STR1);
	return;
    }
    m_nocursor();
    printf("\f");
    gg.action = act_edit;
    gg.acttool = NULL;
    reallocproc(&kind, 100L);
    gg.actproc = kind.proc;
    gg.actx = kind.proclen;
    gg.acty = 0;
    strcpy(gg.actstr, kind.name);
    (*proc)(&gg);
    kind.proc = gg.actproc;
    kind.proclen = gg.actx;
    menuflag = true;
    savedflag = false;
}


/*
 *---------------------------------------------------------------------
 * simtypecmd --
 *---------------------------------------------------------------------
 */

static void
simtypecmd(void)
{
    long i, j, k;
    boolean flag;
    char *STR1;
    long FORLIM;

    if (curkind != NULL)
    {
	TRY(try9);
	    if (*argument != '\0')
	    {
		savedflag = false;
		i = strtol(argument, &STR1, 10);
		j = STR1 - argument + 1;
		if (i > 254)
		    i = 254;
		else if (i < 0)
		    i = 0;
		if (j <= strlen(argument))
		{
		    k = strtol(argument + j - 1, &STR1, 10);
		    j = STR1 - argument + 1;
		    if (k >= 1 && k <= kind.numpins &&
			kind.pinsim[k - 1] != nopin)
			kind.pinsim[k - 1] = i;
		    else
			wrmsg("Pin number out of range");
		}
		else
		{
		    FORLIM = kind.numpins;
		    for (j = 0; j < FORLIM; j++)
		    {
			if (kind.pinsim[j] == kind.simtype)
			    kind.pinsim[j] = i;
		    }
		    kind.simtype = i;
		    newsimtype = i;
		}
	    }
	    nc_gotoXY(0, (int)(scrheight - 5));
	    flag = false;
	    FORLIM = kind.numpins;
	    for (i = 1; i <= FORLIM; i++)
	    {
		if (kind.pinsim[i - 1] != nopin &&
		    kind.pinsim[i - 1] != kind.simtype)
		{
		    if (!flag)
			printf("Main type is %d", kind.simtype);
		    printf(", pin %ld is %d", i, kind.pinsim[i - 1]);
		    flag = true;
		}
	    }
	    if (!flag)
		printf("This gate has simulation type %d", kind.simtype);
	    printf(".\n");
	RECOVER(try9);
	    wrmsg("Bad number format!");
	ENDTRY(try9);
	return;
    }
    if (*argument == '\0')
    {
	wrmsg("No current gate!");
	return;
    }
    i = strtol(argument, &STR1, 10);
    j = STR1 - argument + 1;
    if (i > 254)
	i = 254;
    else if (i < 0)
	i = 0;
    newsimtype = i;
}


/*
 *---------------------------------------------------------------------
 * connectcmd --
 *---------------------------------------------------------------------
 */

static void
connectcmd(void)
{
    long i, j, k, n, n0;
    long st[log_maxpins / 32 + 2];
    char *STR1;
    long SET[257];
    long FORLIM;

    if (curkind == NULL)
    {
	wrmsg("No current gate!");
	return;
    }
    /* try */
    if (*argument != '\0')
    {
	i = strtol(argument, &STR1, 10);
	j = STR1 - argument + 1;
	if (j <= strlen(argument))
	{
	    while (j <= strlen(argument))
	    {
		k = strtol(argument + j - 1, &STR1, 10);
		j = STR1 - argument + 1;
		if (i == k || i < 1 || i > kind.numpins || k < 1 ||
		    k > kind.numpins || kind.pinsim[i - 1] == nopin ||
		    kind.pinsim[k - 1] == nopin)
		    continue;
		n = i;
		if (kind.pincon[n - 1] != 0)
		{
		    do
		    {
			n = kind.pincon[n - 1];
		    } while (n != i && n != k);
		}
		if (n == k)
		    continue;
		savedflag = false;
		n = kind.pincon[k - 1];
		if (kind.pincon[i - 1] == 0)
		    kind.pincon[k - 1] = i;
		else
		    kind.pincon[k - 1] = kind.pincon[i - 1];
		if (n == 0)
		    kind.pincon[i - 1] = k;
		else
		    kind.pincon[i - 1] = n;
	    }
	}
	else
	{
	    if (i >= 1 && i <= kind.numpins && kind.pinsim[i - 1] != nopin &&
		kind.pincon[i - 1] != 0)
	    {
		savedflag = false;
		n = i;
		do
		{
		    n0 = n;
		    n = kind.pincon[n - 1];
		} while (n != i);
		if (kind.pincon[n - 1] == n0)
		    kind.pincon[n0 - 1] = 0;
		else
		    kind.pincon[n0 - 1] = kind.pincon[n - 1];
		kind.pincon[n - 1] = 0;
	    }
	}
    }
    nc_gotoXY(0, (int)(scrheight - 5));
    printf("Connectivity: ");
    P_expset(st, 0L);
    FORLIM = kind.numpins;
    for (i = 1; i <= FORLIM; i++)
    {
	if (kind.pinsim[i - 1] != nopin && kind.pincon[i - 1] != 0 &&
	    !P_inset((int)i, st))
	{
	    if (*st != 0L)
		printf("; ");
	    printf("%ld", i);
	    n = i;
	    do
	    {
		n = kind.pincon[n - 1];
		if (n != i)
		    printf(",%ld", n);
		P_addset(st, (int)n);
	    } while (n != i);
	}
    }
    if (*st == 0L)
	printf("None");
    printf(".\n");
    /*  recover
       wrmsg('Bad number format!'); */
}


/*
 *---------------------------------------------------------------------
 * labelcmd --
 *---------------------------------------------------------------------
 */

static void
labelcmd(void)
{
    short i, i1, p, x, y, xx, yy, len;
    char snail[5];
    boolean refr;
    nk_keytransinfo *keytrans, *keytrans2;
    char ch;

    if (*argument != '\0')
    {
	makekind(argument);
	if (!onescreen)
	    refresh();
    }
    if (curkind == NULL)
	wrmsg("No current gate");
    else
    {
	TRY(try10);
	    nk_settransarray(nk_ktstandard, &keytrans2);
	    keytrans = (nk_keytransinfo *)Malloc(sizeof(nk_keytransinfo));
	    *keytrans = *keytrans2;
	    nk_settransarray(nk_ktsupplied, &keytrans);
	    keytrans->matrix[40 - nk_keylow][-nk_keymodlow].c = 1; /*ins ln*/
	    keytrans->matrix[41 - nk_keylow][-nk_keymodlow].c = 2; /*del ln*/
	    keytrans->matrix[42 - nk_keylow][-nk_keymodlow].c = 4;
	    /*recall not implemented*/
	    keytrans->matrix[43 - nk_keylow][-nk_keymodlow].c = 0; /*ins char*/
	    keytrans->matrix[44 - nk_keylow][-nk_keymodlow].c = 5; /*del char*/
	    keytrans->matrix[45 - nk_keylow][-nk_keymodlow].c = 6; /*clr end*/
	    keytrans->matrix[46 - nk_keylow][-nk_keymodlow].c =
		    7; /*back space*/
	    keytrans->matrix[40 - nk_keylow][-nk_keymodlow].k = nk_kknormal;
	    keytrans->matrix[41 - nk_keylow][-nk_keymodlow].k = nk_kknormal;
	    keytrans->matrix[42 - nk_keylow][-nk_keymodlow].k = nk_kknormal;
	    keytrans->matrix[43 - nk_keylow][-nk_keymodlow].k = nk_kknone;
	    keytrans->matrix[44 - nk_keylow][-nk_keymodlow].k = nk_kknormal;
	    keytrans->matrix[45 - nk_keylow][-nk_keymodlow].k = nk_kknormal;
	    keytrans->matrix[46 - nk_keylow][-nk_keymodlow].k = nk_kknormal;
	    len = 1;
	    while (kind.lbl[len - 1] != '\0')
		len++;
	    clearalpha();
	    p = 1;
	    refr = true;
	    do
	    {
		if (refr)
		{
		    i = 1;
		    x = 0;
		    y = 0;
		    while (kind.lbl[i - 1] != '\0' && y < scrheight)
		    {
			if (i == p)
			{
			    xx = x;
			    yy = y;
			}
			if (kind.lbl[i - 1] == '\001')
			{
			    if (x < scrwidth)
			    {
				nc_putChar(x, y, 170);
				nc_clearXY(x + 1, y, (int)(scrwidth - x - 1),
					   1);
			    }
			    x = 0;
			    y++;
			    i++;
			    continue;
			}
			i1 = i;
			while (kind.lbl[i - 1] > '\001')
			    i++;
			nc_putChars(x, y,
				    (int)P_imin2((long)(i - i1), scrwidth - x),
				    &kind.lbl[i1 - 1]);
			if (i1 < p && p < i)
			{
			    xx = x + p - i1;
			    yy = y;
			}
			x += i - i1;
		    }
		    if (i == p)
		    {
			xx = x;
			yy = y;
		    }
		    if (y < scrheight)
			nc_clearXY(x, y, (int)(scrwidth - x), 1);
		    if (y + 1 < scrheight)
			nc_clearXY(0, y + 1, (int)scrwidth,
				   (int)(scrheight - y - 1));
		    nc_gotoXY(xx, yy);
		    refr = false;
		}
		ch = m_inkey();
		if (ch == '\007' && p > 1)
		{ /*BACKSP*/
		    p--;
		    ch = '\005';
		}
		if (ch == '\b' && p > 1)
		{ /*left*/
		    p--;
		    if (kind.lbl[p - 1] != '\001')
			putchar(ch);
		    else
			refr = true;
		}
		else if (ch == '\034' && p < len)
		{
		    if (kind.lbl[p - 1] != '\001')
			putchar(ch);
		    else
			refr = true;
		    p++;
		}
		else if (ch == '\037' && p > 1)
		{
		    p--;
		    do
		    {
			p--;
		    } while (p != 0 && kind.lbl[p - 1] != '\001');
		    p++;
		    refr = true;
		}
		else if (ch == '\n' && p < len)
		{
		    while (kind.lbl[p - 1] > '\001')
			p++;
		    if (p < len)
			p++;
		    refr = true;
		}
		else if ((uchar)ch < 32 && ((1L << ch) & 0x44) != 0 && len > p)
		{
		    if (ch == '\002')
		    { /*DELLN*/
			do
			{
			    p--;
			} while (p != 0 && kind.lbl[p - 1] != '\001');
			p++;
		    }
		    i = p;
		    i1 = p;
		    while (kind.lbl[i1 - 1] > '\001')
			i1++;
		    if (kind.lbl[i1 - 1] != '\0')
			i1++;
		    do
		    {
			kind.lbl[i - 1] = kind.lbl[i1 - 1];
			i++;
			i1++;
		    } while (kind.lbl[i - 2] != '\0');
		    len = i - 1;
		    refr = true;
		    savedflag = false;
		}
		else if (ch == '\004')
		{
		    strcpy(snail, "__@/");
		    nc_putStr((int)(scrwidth - 4), 0, snail);
		    do
		    {
		    } while (!m_pollkbd());
		    if (m_inkeyn() == '\004')
			ch = m_inkey();
		    refr = true;
		}
		else if (ch == '\005' && len > p)
		{
		    for (i = p; i < len; i++)
			kind.lbl[i - 1] = kind.lbl[i];
		    len--;
		    refr = true;
		    savedflag = false;
		}
		else if ((uchar)ch < 32 && ((1L << ch) & 0x2002) != 0 ||
			 ch >= ' ' && (ch & (~127)) == 0)
		{
		    realloclbl(&kind, len + 1L);
		    for (i = len; i >= p; i--)
			kind.lbl[i] = kind.lbl[i - 1];
		    len++;
		    if (ch == '\015')
			kind.lbl[p - 1] = '\001'; /*ENTER*/
		    else
			kind.lbl[p - 1] = ch;
		    if (ch != '\001')
			p++;
		    if (ch >= ' ' && p == len)
			putchar(ch);
		    else
			refr = true;
		    savedflag = false;
		}
	    } while (ch != '\003');
	    if (len > 1 && kind.lbl[len - 2] != '\001')
	    {
		realloclbl(&kind, len + 1L);
		kind.lbl[len - 1] = '\001';
		kind.lbl[len] = '\0';
	    }
	    menuflag = true;
	    nk_settransarray(nk_ktstandard, &keytrans);
	RECOVER(try10);
	    nk_settransarray(nk_ktstandard, &keytrans);
	    _Escape(P_escapecode);
	ENDTRY(try10);
    }
    i = 1;
    y = 0;
    x = 0;
    if (true || curkind == NULL) /*THIS CODE IS DISABLED!*/
	return;
    TRY(try11);
	while (kind.lbl[i - 1] != '\0')
	{
	    if (kind.lbl[i - 1] == '\001')
	    {
		x = 0;
		y++;
		if (y > 23)
		{
		    wrmsg("Warning: more than 24 lines!");
		    P_escapecode = 0;
		    goto _Ltry11;
		}
	    }
	    else
	    {
		x++;
		if (x >= 80)
		{
		    wrmsg("Warning: a line is longer than 80 characters!");
		    P_escapecode = 0;
		    goto _Ltry11;
		}
	    }
	    i++;
	}
    RECOVER2(try11, _Ltry11);
	if (P_escapecode == -20)
	    _Escape(-20);
	menuflag = false;
    ENDTRY(try11);

    /*right*/
    /*up*/
    /*down*/
    /*DELLN or CLREND*/
    /*RECALL*/
    /*DELCH or BACKSP*/
    /*INSLN, ENTER, or char*/
}


/*
 *---------------------------------------------------------------------
 * groupcmd --
 *---------------------------------------------------------------------
 */

static void
groupcmd(void)
{
    long i, j;
    char *STR1;

    if (curkind == NULL)
    {
	wrmsg("No current gate!");
	return;
    }
    TRY(try12);
	if (*argument != '\0')
	{
	    i = strtol(argument, &STR1, 10);
	    j = STR1 - argument + 1;
	    if (i > 8)
		kind.group = 8;
	    else if (i < 0)
		kind.group = 0;
	    else
		kind.group = i;
	    savedflag = false;
	}
	nc_gotoXY(0, (int)(scrheight - 5));
	printf("This gate is in group %d.\n", kind.group);
    RECOVER(try12);
	wrmsg("Bad number format!");
    ENDTRY(try12);
}


typedef char narr[16][9];

narr names = { "NOFLIP", "TOGGLE", "VISIBLE", "NAMED", "NRIGHT", "NOSOLDER",
	       "Z",      "Z",      "Z",       "Z",     "Z",      "Z",
	       "Z",      "Z",      "USER1",   "USER2" };


/*
 *---------------------------------------------------------------------
 * flagcmd --
 *---------------------------------------------------------------------
 */

static void
flagcmd(krec *kind, char *buf, long mode)
{
    long i;
    int TEMP;

    switch (mode)
    {
	case 0:
	    if (curkind != NULL)
	    {
		strupper(argument, argument);
		if (!strcmp(argument, "Z"))
		    kind->flag.i = 0;
		else if (argument[0] != '\0')
		{
		    for (i = 0; i <= 15; i++)
		    {
			if (strbegins(names[i], argument))
			{
			    TEMP = ((kind->flag.a & (1 << i)) == 0);
			    kind->flag.a &= ~(1 << i);
			    kind->flag.a |= TEMP << i;
			    savedflag = false;
			}
		    }
		}
		nc_gotoXY(0, (int)(scrheight - 5));
		printf("Flags Set:");
		for (i = 0; i <= 15; i++)
		{
		    if ((kind->flag.a & (1 << i)) != 0 && strcmp(names[i], "Z"))
			printf(" %s", names[i]);
		}
		printf("  Clear:");
		for (i = 0; i <= 15; i++)
		{
		    if ((kind->flag.a & (1 << i)) == 0 && strcmp(names[i], "Z"))
			printf(" %s", names[i]);
		}
	    }
	    break;

	case 1:
	case 2:
	    *buf = '\0';
	    for (i = 0; i <= 15; i++)
	    {
		if ((kind->flag.a & (1 << i)) != 0 && strcmp(names[i], "Z"))
		{
		    if (*buf != '\0')
			strcat(buf, " ");
		    strcat(buf, names[i]);
		}
	    }
	    break;

	case 3:
	    for (i = 0; i <= 15; i++)
	    {
		if (strcicmp(names[i], buf) == 0)
		    kind->flag.a |= 1 << i;
	    }
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * copycmd --
 *---------------------------------------------------------------------
 */

static void
copycmd(void)
{
    char n[9];
    krec *k, *k1;
    uchar *newproc;
    char *newlbl;
    vectorrec *newvects;
    char ch;

    if (*argument == '\0' || curkind == NULL)
	return;
    flushcurkind();
    k1 = curkind;
    ch = 'Y';
    if (!addkind(argument))
    {
	printf("\"%s\" already exists -- destroy it? ", argument);
	ch = readyn("YN");
    }
    if (ch != 'Y')
    {
	curkind = k1;
	return;
    }
    if (shadowkind == curkind)
	shadowkind = NULL;
    k = curkind->next;
    strcpy(n, curkind->name);
    *curkind = *k1;
    newproc = (uchar *)Malloc(k1->proclen);
    memmove((void *)newproc, (void *)k1->proc, k1->proclen);
    curkind->proc = newproc;
    newlbl = (char *)Malloc(k1->lbllen);
    memmove((void *)newlbl, (void *)k1->lbl, k1->lbllen);
    curkind->lbl = newlbl;
    newvects = (vectorrec *)Malloc(k1->allocvects * sizeof(vectorrec));
    memmove((void *)newvects, (void *)k1->vector,
	    k1->allocvects * sizeof(vectorrec));
    curkind->vector = newvects;
    strlist_copy(&curkind->pinnames, k1->pinnames);
    strcpy(curkind->name, n);
    curkind->next = k;
    kind = *curkind;
    savedflag = false;
    refrkind = true;
}


/*
 *---------------------------------------------------------------------
 * renamecmd --
 *---------------------------------------------------------------------
 */

static void
renamecmd(void)
{
    char n[9];
    krec *k, *k1, *k2;
    char STR2[256];

    if (*argument == '\0' || curkind == NULL)
	return;
    strncpy(n, argument, 8);
    n[8] = '\0';
    strupper(n, n);
    k = kbase;
    k1 = NULL;
    while (k != NULL && before(k->name, n))
    {
	k1 = k;
	k = k->next;
    }
    if (k != NULL && !strcmp(k->name, n))
    {
	sprintf(STR2, "\"%s\" already exists", argument);
	wrmsg(STR2);
	return;
    }
    if (shadowkind == curkind)
	shadowkind = NULL;
    if (k1 != curkind)
    {
	k2 = kbase;
	while (k2 != NULL && k2->next != curkind)
	    k2 = k2->next;
	if (k2 == NULL)
	    kbase = curkind->next;
	else
	    k2->next = curkind->next;
	if (k1 == NULL)
	{
	    curkind->next = kbase;
	    kbase = curkind;
	}
	else
	{
	    curkind->next = k1->next;
	    k1->next = curkind;
	}
    }
    strcpy(curkind->name, n);
    strcpy(kind.name, n);
    savedflag = false;
    refrkind = true;
}


/*
 *---------------------------------------------------------------------
 * dispcurkind --
 *---------------------------------------------------------------------
 */

static void
dispcurkind(void)
{
    Free(kind.proc);
    Free(kind.lbl);
    Free(kind.vector);
    strlist_empty(&kind.pinnames);
    Free(curkind);
}


/*
 *---------------------------------------------------------------------
 * deletecmd --
 *---------------------------------------------------------------------
 */

static void
deletecmd(void)
{
    char ch;
    krec *k, *k1, *k2;
    char ggroup[256];
    boolean current, verf, found, anyfound;

    flushcurkind();
    current = (*argument == '\0');
    wildcards(argument, ggroup, &verf);
    anyfound = false;
    k1 = curkind;
    do
    {
	if (!current)
	{
	    k2 = kbase;
	    found = false;
	    do
	    {
		while (k2 != NULL && !(comparestr(k2->name, argument) &&
				       comparegroup(k2->group, ggroup)))
		    k2 = k2->next;
		if (k2 != NULL)
		{
		    if (verf)
		    {
			nc_gotoXY(0, (int)(scrheight - 3));
			anyfound = true;
			printf("Delete %s? ", k2->name);
			ch = readyn("YNQ");
			switch (ch)
			{
			    case 'Y':
				found = true;
				break;

			    case 'N':
				k2 = k2->next;
				break;

			    case 'Q':
				k2 = NULL;
				break;
			}
			nc_gotoXY(0, (int)(scrheight - 3));
			putchar('\t');
		    }
		    else
			found = true;
		}
		else
		    found = false;
	    } while (!(found || k2 == NULL));
	    if (k2 != NULL)
	    {
		curkind = k2;
		kind = *curkind;
		found = true;
	    }
	}
	else
	    found = (curkind != NULL);
	if (found)
	{
	    if (shadowkind == curkind)
		shadowkind = NULL;
	    k = kbase;
	    while (k != NULL && k->next != curkind)
		k = k->next;
	    if (k == NULL)
		kbase = curkind->next;
	    else
		k->next = curkind->next;
	    if (k1 != curkind)
	    {
		dispcurkind();
		curkind = k1;
		if (k1 != NULL)
		    kind = *curkind;
	    }
	    else
	    {
		k = curkind->next;
		dispcurkind();
		if (k != NULL)
		    curkind = k;
		else
		    curkind = kbase;
		if (curkind != NULL)
		    kind = *curkind;
	    }
	    anyfound = true;
	}
    } while (!current && found);
    if (!anyfound)
    {
	wrmsg("No such gate!");
	return;
    }
    refrkind = true;
    autoscale(1L);
    needrefr = true;
    savedflag = false;
}


/*
 *---------------------------------------------------------------------
 * getdefn --
 *---------------------------------------------------------------------
 */

static void
getdefn(krec *kind, na_strlist **def, long mode)
{
    char name[256];
    void (*proc)(log_action *act);

    if (mode != 3)
	*def = NULL;
    if (kind->simtype == 0)
	return;
    sprintf(name, "LOG_%d_PROC", kind->simtype);
    if (!newci_findprocedure2(name, (void (**)(void))(&proc)))
	return;
    gg.action = act_edit;
    gg.acttool = NULL;
    gg.actproc = kind->proc;
    gg.actx = kind->proclen;
    gg.acty = mode;
    strcpy(gg.actstr, kind->name);
    gg.actstrlist = *def;
    (*proc)(&gg);
    if (mode == 3)
    {
	kind->proc = gg.actproc;
	kind->proclen = gg.actx;
    }
    else
	*def = gg.actstrlist;
}


#define lblx 6.8
#define lblspc 0.15
#define defmin 4.9
#define lblsep 4.5
#define lblmin 0.5
#define headerx1 0.5
#define headerx2 2.5
#define headery 1.2
#define headerspc 0.2


/* Context shared by dumpcmd() and its nested helper functions */
struct dumpcmd_ctx
{
    FILE *f;
};

/*
 *---------------------------------------------------------------------
 * writestr --
 *---------------------------------------------------------------------
 */

static void
writestr(char *s_, struct dumpcmd_ctx *ctx)
{
    char s[256];
    long i;
    char STR1[256];

    strcpy(s, s_);
    i = 1;
    while (i <= strlen(s))
    {
	switch (s[i - 1])
	{
	    case '(':
	    case ')':
	    case '\\':
		sprintf(STR1, "\\%s", s + i - 1);
		strcpy(s + i - 1, STR1);
		i += 2;
		break;

	    default:
		i++;
		break;
	}
    }
    fprintf(ctx->f, "(%s)\n", s);
}


/*
 *---------------------------------------------------------------------
 * dumpcmd --
 *---------------------------------------------------------------------
 */

static void
dumpcmd(void)
{
    struct dumpcmd_ctx ctx;
    long i, n, curcol;
    long st[log_maxpins / 32 + 2];
    na_strlist *def, *fonts, *l1;
    boolean markerfont;
    double x, y, dx, dy, norm;
    char name[256], STR1[256], STR2[256];
    char STR3[256];
    long FORLIM;
    vectorrec *vec;
    long SET[257];
    FILE *preamble;
    int predata;
    char prefile[1024];
    int spool = 0;
    char unixCommand[256];

    ctx.f = NULL;
    if (curkind == NULL)
	wrmsg("No current gate");
    else
    {
	if (*argument == '\0')
	{
	    do
	    {
		sprintf(argument, "/tmp/loged%ld.ps", ma_rand2(0L, 9999L));
		spool = 1;
	    } while (access(argument, F_OK) == 0);
	}
	else
	    newci_fixfname(argument, "ps", "");
	if (ctx.f != NULL)
	    ctx.f = freopen(argument, "w", ctx.f);
	else
	    ctx.f = fopen(argument, "w");
	if (ctx.f == NULL)
	    _EscIO(FileNotFound);
	fprintf(ctx.f, "%%!Not-Quite-PS-Adobe-1.0\n"); /*stolen from Until*/
	fprintf(ctx.f, "%%%%Creator: Loged\n");
	sprintf(prefile, "%s/preamble.ps", LOGLIB);
	preamble = fopen(prefile, "r");
	while ((predata = fgetc(preamble)) != EOF)
	{
	    putc(predata, ctx.f);
	}
	fclose(preamble);
	fprintf(ctx.f,
		"/BOX { 2 copy M 3 index exch L 3 -1 roll 2 index L exch "
		"L CP } def\n");
	fprintf(ctx.f, "%%%%EndProlog\n");
	/*$if false$ writeln(f, '{/TeX-MBB [20 20 576 756] def} Not-In-TeX'); $end$*/
	fprintf(ctx.f, "{/TeX-MBB [0 0 612 792] def} Not-In-TeX\n");
	fprintf(ctx.f, "[ 0 0 8.5 11 ] TeX-do-square-scale\n");
	fprintf(ctx.f, "0 11 translate -90 rotate FILLSTROKE\n");

	/* Gate name */
	fprintf(ctx.f, "/bigfont 40 /Helvetica-Bold DF bigfont SF\n");
	writestr(kind.name, &ctx);
	fprintf(ctx.f, "0.5 8.2 TUL\n");
	writestr(kind.name, &ctx);
	fprintf(ctx.f, "10.5 8.2 TUR\n");

	/* Picture */
	fprintf(ctx.f, "save 3.5 4.5 translate 3 %d div dup scale\n", gridmax);
	fprintf(ctx.f, "/pinfont 10 /Helvetica DF pinfont SF\n");
	fprintf(ctx.f, ".2 pt SLW 0 SG\n");
	fprintf(ctx.f, "NP %d dup dup neg dup BOX SP\n", gridmax);
	fprintf(ctx.f, "2 pt SLW .95 SG\n");
	fprintf(ctx.f, "NP %d %d %d %d BOX SP\n", kind.xx1, -kind.yy1, kind.xx2,
		-kind.yy2);
	fprintf(ctx.f, ".9 SG\n");
	FORLIM = kind.numpins;
	for (i = 0; i < FORLIM; i++)
	{
	    if (kind.pinsim[i] != nopin)
		fprintf(ctx.f, "%d %d 5 pt 0 360 arc FP\n", kind.pin[i].x,
			-kind.pin[i].y);
	}
	fprintf(ctx.f, "1 pt SLW 0 SG gsave 1 SLC 1 SLJ\n");
	fonts = NULL;
	markerfont = false;
	curcol = 1;
	FORLIM = kind.numvects;
	for (i = 0; i < FORLIM; i++)
	{
	    vec = &kind.vector[i];
	    if (vec->col != curcol)
	    {
		curcol = vec->col;
		if (vec->col == 1 || vec->col == 3 && vec->kind == 't')
		    fprintf(ctx.f, "0 SG\n");
		else
		    fprintf(ctx.f, ".5 SG\n");
	    }
	    switch (vec->kind)
	    {
		case 'v':
		    fprintf(ctx.f, "NP %d %d M %d %d L SP\n", vec->x1, -vec->y1,
			    vec->x2, -vec->y2);
		    break;

		case 'F':
		    fprintf(ctx.f, "NP %d %d M %d %d L %d %d L %d %d L CP FP\n",
			    vec->x1, -vec->y1, vec->x2, -vec->y2, vec->x3,
			    -vec->y3, vec->x4, -vec->y4);
		    break;

		case 'C':
		    fprintf(ctx.f, "NP %1.1f %1.1f %1.1f 0 360 arc CP SP\n",
			    (vec->x1 + vec->x2) / 2.0,
			    (vec->y1 + vec->y2) / -2.0,
			    P_imax2((long)abs(vec->x1 - vec->x2),
				    (long)abs(vec->y1 - vec->y2)) /
				    2.0);
		    break;

		case 'e':
		case 'E':
		    fprintf(ctx.f, "NP %d %1.1f M\n", vec->x1,
			    (vec->y1 + vec->y2) / -2.0);
		    fprintf(ctx.f, "%d %1.2f %1.2f %d %1.1f %d curveto\n",
			    vec->x1, -0.22386 * vec->y1 - 0.77614 * vec->y2,
			    0.22386 * vec->x2 + 0.77614 * vec->x1, -vec->y2,
			    (vec->x1 + vec->x2) / 2.0, -vec->y2);
		    fprintf(ctx.f, "%1.2f %d %d %1.2f %d %1.1f curveto\n",
			    0.22386 * vec->x1 + 0.77614 * vec->x2, -vec->y2,
			    vec->x2, -0.22386 * vec->y1 - 0.77614 * vec->y2,
			    vec->x2, (vec->y1 + vec->y2) / -2.0);
		    fprintf(ctx.f, "%d %1.2f %1.2f %d %1.1f %d curveto\n",
			    vec->x2, -0.22386 * vec->y2 - 0.77614 * vec->y1,
			    0.22386 * vec->x1 + 0.77614 * vec->x2, -vec->y1,
			    (vec->x1 + vec->x2) / 2.0, -vec->y1);
		    fprintf(ctx.f, "%1.2f %d %d %1.2f %d %1.1f curveto CP",
			    0.22386 * vec->x2 + 0.77614 * vec->x1, -vec->y1,
			    vec->x1, -0.22386 * vec->y2 - 0.77614 * vec->y1,
			    vec->x1, (vec->y1 + vec->y2) / -2.0);
		    if (vec->kind == 'e')
			fprintf(ctx.f, " SP\n");
		    else
			fprintf(ctx.f, " FP\n");
		    break;

		case 'r':
		    if (abs(vec->x1 - vec->x2) <= vec->num * 2 ||
			abs(vec->y1 - vec->y2) <= vec->num * 2)
			fprintf(ctx.f, "NP %d %d %d %d BOX SP\n", vec->x1,
				-vec->y1, vec->x2, -vec->y2);
		    else
		    {
			fprintf(ctx.f,
				"NP %ld %ld M %ld %ld %d -90 0 arc %ld %ld %d "
				"0 90 arc\n",
				P_imin2((long)vec->x1, (long)vec->x2) +
					vec->num,
				P_imin2((long)(-vec->y1), (long)(-vec->y2)),
				P_imax2((long)vec->x1, (long)vec->x2) -
					vec->num,
				P_imin2((long)(-vec->y1), (long)(-vec->y2)) +
					vec->num,
				vec->num,
				P_imax2((long)vec->x1, (long)vec->x2) -
					vec->num,
				P_imax2((long)(-vec->y1), (long)(-vec->y2)) -
					vec->num,
				vec->num);
			fprintf(ctx.f,
				"%ld %ld %d 90 180 arc %ld %ld %d 180 270 arc "
				"CP SP\n",
				P_imin2((long)vec->x1, (long)vec->x2) +
					vec->num,
				P_imax2((long)(-vec->y1), (long)(-vec->y2)) -
					vec->num,
				vec->num,
				P_imin2((long)vec->x1, (long)vec->x2) +
					vec->num,
				P_imin2((long)(-vec->y1), (long)(-vec->y2)) +
					vec->num,
				vec->num);
		    }
		    break;

		case 'c':
		    fprintf(ctx.f, "NP %d %d M %d %d %d %d %d %d curveto SP\n",
			    vec->x1, -vec->y1, vec->x2, -vec->y2, vec->x3,
			    -vec->y3, vec->x4, -vec->y4);
		    break;

		case 'p':
		    if (!markerfont)
			fprintf(ctx.f, "/markfont 10 /Times-Italic DF\n");
		    markerfont = true;
		    fprintf(ctx.f, "gsave 0 SLW NP \n");
		    fprintf(ctx.f, "%d 3 pt sub %d 3 pt sub M\n", vec->x1,
			    -vec->y1);
		    fprintf(ctx.f, "%d 3 pt add %d 3 pt add L\n", vec->x1,
			    -vec->y1);
		    fprintf(ctx.f, "%d 3 pt sub %d 3 pt add M\n", vec->x1,
			    -vec->y1);
		    fprintf(ctx.f, "%d 3 pt add %d 3 pt sub L\n", vec->x1,
			    -vec->y1);
		    fprintf(ctx.f, "SP grestore markfont SF\n");
		    fprintf(ctx.f, "(%d) %d 8 pt add %d TCL\n", vec->num,
			    vec->x1, -vec->y1);
		    break;

		case 'b':
		    if (!markerfont)
			fprintf(ctx.f, "/markfont 10 /Times-Italic DF\n");
		    markerfont = true;
		    fprintf(ctx.f,
			    "gsave 0 SLW NP %d %d %d %d BOX SP grestore\n",
			    vec->x1, -vec->y1, vec->x2, -vec->y2);
		    fprintf(ctx.f, "markfont SF\n");
		    fprintf(ctx.f, "(%d) %1.1f %1.1f TCC\n", vec->num,
			    (vec->x1 + vec->x2) / 2.0,
			    (vec->y1 + vec->y2) / -2.0);
		    break;

		case 't':
		    sprintf(STR2, "%d", vec->tsize);
		    if (strlist_find(fonts, STR2) == NULL)
		    {
			sprintf(STR1, "%d", vec->tsize);
			l1 = strlist_add(&fonts, STR1);
			fprintf(ctx.f,
				"/font%d /Helvetica findfont %1.1f scalefont "
				"def\n",
				vec->tsize, vec->tsize / 10.0);
		    }
		    fprintf(ctx.f, "font%d SF /STRH %1.3f def\n", vec->tsize,
			    vec->tsize * 0.08);
		    writestr(vec->sp, &ctx);
		    fprintf(ctx.f, "%d %d T%s\n", vec->x1, -vec->y1,
			    strsub(STR2, "ULUCURCLCCCRLLLCLR",
				   vec->torg * 2 + 1, 2));
		    break;
	    }
	}
	fprintf(ctx.f, "grestore\n");
	strlist_empty(&fonts);
	l1 = kind.pinnames;
	FORLIM = kind.numpins;
	for (i = 1; i <= FORLIM; i++)
	{
	    if (kind.pinsim[i - 1] != nopin)
	    {
		dx = kind.pin[i - 1].x;
		dy = -kind.pin[i - 1].y;
		sprintf(name, "%ld", i);
		if (kind.pinsim[i - 1] != kind.simtype)
		    sprintf(name + strlen(name), "/%d", kind.pinsim[i - 1]);
		while (l1 != NULL && (long)l1->value <= i)
		{
		    if ((long)l1->value == i)
			sprintf(name + strlen(name), " \"%s\"", l1->s);
		    l1 = l1->next;
		}
		writestr(name, &ctx);
		if (kind.pin[i - 1].x < kind.xx1 &&
		    P_ibetween((long)kind.yy1, (long)kind.pin[i - 1].y,
			       (long)kind.yy2))
		    fprintf(ctx.f, "%d %d TCR\n", kind.pin[i - 1].x - gridscale,
			    -kind.pin[i - 1].y);
		else if (kind.pin[i - 1].x > kind.xx2 &&
			 P_ibetween((long)kind.yy1, (long)kind.pin[i - 1].y,
				    (long)kind.yy2))
		    fprintf(ctx.f, "%d %d TCL\n", kind.pin[i - 1].x + gridscale,
			    -kind.pin[i - 1].y);
		else if (kind.pin[i - 1].y < kind.yy1 &&
			 P_ibetween((long)kind.xx1, (long)kind.pin[i - 1].x,
				    (long)kind.xx2))
		    fprintf(ctx.f, "%d %d TLC\n", kind.pin[i - 1].x,
			    gridscale - kind.pin[i - 1].y);
		else if (kind.pin[i - 1].y > kind.yy2 &&
			 P_ibetween((long)kind.xx1, (long)kind.pin[i - 1].x,
				    (long)kind.xx2))
		    fprintf(ctx.f, "%d %d TUC\n", kind.pin[i - 1].x,
			    -kind.pin[i - 1].y - gridscale);
		else
		{
		    if (dx != 0 || dy != 0)
		    {
			norm = 2 / sqrt((double)(dx * dx + dy * dy));
			dx *= norm;
			dy *= norm;
		    }
		    fprintf(ctx.f, "%1.2f %1.2f TCC\n", kind.pin[i - 1].x + dx,
			    dy - kind.pin[i - 1].y);
		}
	    }
	}
	fprintf(ctx.f, "restore\n");

	/* Definition */
	fprintf(ctx.f, "/labelfont 10 /Helvetica DF labelfont SF\n");
	fprintf(ctx.f, "/notefont 8 /Times-Italic DF\n");
	getdefn(&kind, &def, 1L);
	if (def != NULL)
	{
	    l1 = def;
	    i = 0;
	    while (l1 != NULL)
	    {
		i++;
		l1 = l1->next;
	    }
	    y = 7.5;
	    l1 = def;
	    while (l1 != NULL && y > defmin)
	    {
		if (*l1->s != '\0')
		{
		    writestr(l1->s, &ctx);
		    fprintf(ctx.f, "%1.2f %1.2f TUL\n", lblx, y);
		}
		y -= lblspc;
		l1 = l1->next;
	    }
	    if (l1 != NULL)
		fprintf(ctx.f,
			"notefont SF (etc\\274) %1.2f %1.2f TUL labelfont SF\n",
			lblx, y);
	    strlist_empty(&def);
	}
	fprintf(ctx.f, ".2 pt SLW NP %1.2f %1.2f M 6 0 R SP\n", lblx - 0.1,
		lblsep);

	/* write labels */
	y = lblsep - 0.2;
	i = 1;
	while (kind.lbl[i - 1] != '\0' && y > lblmin)
	{
	    *name = '\0';
	    while (kind.lbl[i - 1] > '\001' && strlen(name) < 255)
	    {
		sprintf(name + strlen(name), "%c", kind.lbl[i - 1]);
		i++;
	    }
	    if (kind.lbl[i - 1] == '\001')
		i++;
	    if (*name != '\0')
	    {
		writestr(name, &ctx);
		fprintf(ctx.f, "%1.2f %1.2f TUL\n", lblx, y);
	    }
	    y -= lblspc;
	}
	if (kind.lbl[i - 1] != '\0')
	    fprintf(ctx.f, "notefont SF (etc\\274) %1.2f %1.2f TUL\n", lblx, y);

	/* other information */
	fprintf(ctx.f, "/headerfont 12 /Helvetica DF headerfont SF\n");
	x = headerx1;
	y = headery;
	if (*filename != '\0')
	{
	    sprintf(STR3, "File: %s", filename);
	    writestr(STR3, &ctx);
	}
	else
	    writestr("File: (unknown)", &ctx);
	fprintf(ctx.f, "%1.2f %1.2f TLL\n", x, y);
	y -= headerspc;
	sprintf(STR3, "Group: %d", kind.group);
	writestr(STR3, &ctx);
	fprintf(ctx.f, "%1.2f %1.2f TLL\n", x, y);
	y -= headerspc;
	sprintf(STR3, "Simtype: %d", kind.simtype);
	writestr(STR3, &ctx);
	fprintf(ctx.f, "%1.2f %1.2f TLL\n", x, y);
	x = headerx2;
	y = headery - headerspc;
	strcpy(name, "Connectivity: ");
	P_expset(st, 0L);
	FORLIM = kind.numpins;
	for (i = 1; i <= FORLIM; i++)
	{
	    if (kind.pinsim[i - 1] != nopin && kind.pincon[i - 1] != 0 &&
		!P_inset((int)i, st))
	    {
		if (*st != 0L)
		    strcat(name, "; ");
		sprintf(name + strlen(name), "%ld", i);
		n = i;
		do
		{
		    n = kind.pincon[n - 1];
		    if (n != i)
			sprintf(name + strlen(name), ",%ld", n);
		    P_addset(st, (int)n);
		} while (n != i);
	    }
	}
	if (*st == 0L)
	    strcat(name, "None");
	writestr(name, &ctx);
	fprintf(ctx.f, "%1.2f %1.2f TLL\n", x, y);
	y -= headerspc;
	flagcmd(&kind, name, 1L);
	if (*name == '\0')
	    writestr("Flags: None", &ctx);
	else
	{
	    sprintf(STR3, "Flags: %s", name);
	    writestr(STR3, &ctx);
	}
	fprintf(ctx.f, "%1.2f %1.2f TLL\n", x, y);

	fprintf(ctx.f, "{showpage} Not-In-TeX UNTILFINISH\n");
	fprintf(ctx.f, "%%%%EndFile\n");
	if (ctx.f != NULL)
	    fclose(ctx.f);
	ctx.f = NULL;
    }
    if (ctx.f != NULL)
	fclose(ctx.f);
    if (spool)
    {
	strcpy(unixCommand, "lpr -h ");
	strcat(unixCommand, argument);
	system(unixCommand);
	strcpy(unixCommand, "rm -f ");
	strcat(unixCommand, argument);
	system(unixCommand);
    }
}

#undef lblx
#undef lblspc
#undef defmin
#undef lblsep
#undef lblmin
#undef headerx1
#undef headerx2
#undef headery
#undef headerspc


/*
 *---------------------------------------------------------------------
 * addpinname --
 *---------------------------------------------------------------------
 */

static void
addpinname(long num, char *name)
{
    na_strlist *l1, **prev;

    prev = &kind.pinnames;
    while (*prev != NULL && (long)(*prev)->value <= num)
	prev = &(*prev)->next;
    l1 = strlist_insert(prev, name);
    l1->value = (na_long)num;
}


/* Context shared by readfile() and its nested helper functions */
struct readfile_ctx
{
    na_strlist *def, *labels;
    long curcol;
    boolean defining, hasdef, haslabels;
};

/*
 *---------------------------------------------------------------------
 * addvector_ --
 *---------------------------------------------------------------------
 */

static void
addvector_(char knd, struct readfile_ctx *ctx)
{
    vectorrec *vec;

    kind.numvects++;
    reallocvects(&kind, (long)kind.numvects);
    vec = &kind.vector[kind.numvects - 1];
    vec->kind = knd;
    vec->col = ctx->curcol;
}

/*
 *---------------------------------------------------------------------
 * endkind --
 *---------------------------------------------------------------------
 */

static void
endkind(struct readfile_ctx *ctx)
{
    long i;
    na_strlist *l1;

    if (ctx->hasdef)
    {
	reallocproc(&kind, 100L);
	getdefn(&kind, &ctx->def, 3L);
    }
    if (ctx->haslabels)
    {
	i = 1;
	l1 = ctx->labels;
	while (l1 != NULL)
	{
	    i += strlen(l1->s) + 1;
	    l1 = l1->next;
	}
	realloclbl(&kind, i);
	i = 1;
	l1 = ctx->labels;
	while (l1 != NULL)
	{
	    if (*l1->s != '\0')
		memmove((void *)(&kind.lbl[i - 1]), (void *)l1->s,
			(long)strlen(l1->s));
	    i += strlen(l1->s);
	    kind.lbl[i - 1] = '\001';
	    i++;
	    l1 = l1->next;
	}
	kind.lbl[i - 1] = '\0';
    }
    strlist_empty(&ctx->def);
    strlist_empty(&ctx->labels);
    ctx->hasdef = false;
    ctx->haslabels = false;
    ctx->defining = false;
}


/*
 *---------------------------------------------------------------------
 * readfile --
 *---------------------------------------------------------------------
 */

static void
readfile(char *filename_, char *gname_)
{
    struct readfile_ctx ctx;
    char filename[256], gname[256];
    FILE *f;
    char ggroup[256], *buf, wrd[256];
    boolean verify;
    na_strlist *l1;
    long i, num, x, y, sim, lnum, savenumv;
    boolean okay, wasempty;
    char STR1[256];
    char STR2[256];
    char *STR3;
    char *TEMP;
    char *STR4;
    long FORLIM;
    int TEMP1, TEMP2, TEMP3, TEMP4;
    vectorrec *vec;
    int TEMP5, TEMP6, TEMP7, TEMP8;
    long TEMP9;
    char *STR5, STR6[256];
    char *holdbuf;
    char *copybuf;

    strcpy(filename, filename_);
    strcpy(gname, gname_);
    f = NULL;
    okay = false;
    newci_fixfname(filename, "gate", "");
    okay = rshapes(filename, gname);
    if (!okay)
    {
	wasempty = (kbase == NULL);
	wildcards(gname, ggroup, &verify);
	TRY(try13);
	    if (f != NULL)
		f = freopen(filename, "r", f);
	    else
		f = fopen(filename, "r");
	    if (f == NULL)
	    {
		P_escapecode = -10;
		P_ioresult = FileNotFound;
		goto _Ltry13;
	    }
	    okay = true;
	RECOVER2(try13, _Ltry13);
	    if (P_escapecode < 0 && P_escapecode != -20)
	    {
		sprintf(STR2, "Can't find file %s", filename);
		wrmsg(_ShowEscape(STR1, P_escapecode, P_ioresult, STR2));
	    }
	ENDTRY(try13);
	lnum = 0;
	ctx.defining = false;
	ctx.def = NULL;
	ctx.labels = NULL;
	ctx.hasdef = false;
	ctx.haslabels = false;
	ctx.curcol = 1;
	buf = (char *)Malloc(256);
	while (okay && !P_eof(f))
	{
	    lnum++;
	    fgets(buf, 256, f);
	    if (!P_eof(f) && (strlen(buf) == 256 - 1) && !strchr(buf, '\n'))
	    {
		/* read up to end of line. */
		holdbuf = strdup(buf);
		do
		{
		    if (fgets(buf, 256, f))
		    {
			copybuf = (char *)Malloc(strlen(holdbuf) + strlen(buf) +
						 1);
			strcpy(copybuf, holdbuf);
			strcat(copybuf, buf);
			Free(holdbuf);
			holdbuf = strdup(copybuf);
			Free(copybuf);
		    }
		} while (!P_eof(f) && (strlen(buf) == 256 - 1) &&
			 !strchr(buf, '\n'));
		Free(buf);
		buf = strdup(holdbuf);
		Free(holdbuf);
	    }

	    TEMP = (char *)strchr(buf, '\n');
	    if (TEMP != NULL)
		*TEMP = 0;
	    STR4 = (char *)Malloc(strlen(buf) + 1);
	    savenumv = kind.numvects;
	    TRY(try14);
		strword(buf, wrd);
		if (*wrd != '\0' && wrd[0] != '#')
		{
		    strlower(wrd, wrd);
		    STR3 = strdup(buf);
		    strcpy(buf, strrtrim(STR3));
		    Free(STR3);
		    if (!strcmp(wrd, "kind"))
		    {
			if (ctx.defining)
			    endkind(&ctx);
			strword(buf, wrd);
			strupper(wrd, wrd);
			if (comparestr(wrd, gname))
			{
			    ctx.defining = true;
			    makekind(wrd);
			    kind.simtype = 0;
			    kind.group = 0;
			    kind.flag.i = 0;
			    kind.numpins = 0;
			    kind.numpnums = 0;
			    kind.numvects = 0;
			    strlist_empty(&kind.pinnames);
			    kind.proc[0] = '\0';
			    kind.lbl[0] = '\0';
			    kind.xx1 = -25;
			    kind.yy1 = -25;
			    kind.xx2 = 25;
			    kind.yy2 = 25;
			    ctx.curcol = 1;
			}
		    }
		    else if (!strcmp(wrd, "updatekind"))
		    {
			if (curkind != NULL)
			    ctx.defining = true;
		    }
		    else if (ctx.defining)
		    {
			if (!strcmp(wrd, "simtype"))
			{
			    num = strtol(buf, NULL, 0);
			    FORLIM = kind.numpins;
			    for (i = 0; i < FORLIM; i++)
			    {
				if (kind.pinsim[i] == kind.simtype)
				    kind.pinsim[i] = num;
			    }
			    kind.simtype = num;
			}
			else if (!strcmp(wrd, "group"))
			    kind.group = strtol(buf, NULL, 0);
			else if (!strcmp(wrd, "grab"))
			{
			    sscanf(buf, "%d%d%d%d%ln", &TEMP1, &TEMP2, &TEMP3,
				   &TEMP4, &i);
			    kind.xx1 = TEMP1;
			    kind.yy1 = TEMP2;
			    kind.xx2 = TEMP3;
			    kind.yy2 = TEMP4;
			    i++;
			}
			else if (!strcmp(wrd, "color"))
			{
			    strlower(buf, buf);
			    if (!strcmp(buf, "cyan"))
				ctx.curcol = 1;
			    else if (!strcmp(buf, "green"))
				ctx.curcol = 2;
			    else if (!strcmp(buf, "yellow"))
				ctx.curcol = 3;
			    else if (!strcmp(buf, "red"))
				ctx.curcol = 4;
			    else if (!strcmp(buf, "orange"))
				ctx.curcol = 5;
			    else if (!strcmp(buf, "black"))
				ctx.curcol = 6;
			    else if (!strcmp(buf, "white"))
				ctx.curcol = 7;
			    else
				ctx.curcol =
					P_ibound(1L, strtol(buf, NULL, 0), 7L);
			}
			else if (!strcmp(wrd, "vector"))
			{
			    addvector_('v', &ctx);
			    vec = &kind.vector[kind.numvects - 1];
			    sscanf(buf, "%d%d%d%d%ln", &TEMP1, &TEMP2, &TEMP3,
				   &TEMP4, &i);
			    vec->x1 = TEMP1;
			    vec->y1 = TEMP2;
			    vec->x2 = TEMP3;
			    vec->y2 = TEMP4;
			    i++;
			}
			else if (!strcmp(wrd, "circle"))
			{
			    addvector_('C', &ctx);
			    vec = &kind.vector[kind.numvects - 1];
			    sscanf(buf, "%d%d%d%d%ln", &TEMP1, &TEMP2, &TEMP3,
				   &TEMP4, &i);
			    vec->x1 = TEMP1;
			    vec->y1 = TEMP2;
			    vec->x2 = TEMP3;
			    vec->y2 = TEMP4;
			    i++;
			}
			else if (!strcmp(wrd, "fpoly"))
			{
			    addvector_('F', &ctx);
			    vec = &kind.vector[kind.numvects - 1];
			    sscanf(buf, "%d%d%d%d%d%d%d%d%ln", &TEMP1, &TEMP2,
				   &TEMP3, &TEMP4, &TEMP5, &TEMP6, &TEMP7,
				   &TEMP8, &i);
			    vec->x1 = TEMP1;
			    vec->y1 = TEMP2;
			    vec->x2 = TEMP3;
			    vec->y2 = TEMP4;
			    vec->x3 = TEMP5;
			    vec->y3 = TEMP6;
			    vec->x4 = TEMP7;
			    vec->y4 = TEMP8;
			    i++;
			}
			else if (!strcmp(wrd, "ellipse"))
			{
			    addvector_('e', &ctx);
			    vec = &kind.vector[kind.numvects - 1];
			    sscanf(buf, "%d%d%d%d%ln", &TEMP1, &TEMP2, &TEMP3,
				   &TEMP4, &i);
			    vec->x1 = TEMP1;
			    vec->y1 = TEMP2;
			    vec->x2 = TEMP3;
			    vec->y2 = TEMP4;
			    i++;
			}
			else if (!strcmp(wrd, "fellipse"))
			{
			    addvector_('E', &ctx);
			    vec = &kind.vector[kind.numvects - 1];
			    sscanf(buf, "%d%d%d%d%ln", &TEMP1, &TEMP2, &TEMP3,
				   &TEMP4, &i);
			    vec->x1 = TEMP1;
			    vec->y1 = TEMP2;
			    vec->x2 = TEMP3;
			    vec->y2 = TEMP4;
			    i++;
			}
			else if (!strcmp(wrd, "roundbox"))
			{
			    addvector_('r', &ctx);
			    vec = &kind.vector[kind.numvects - 1];
			    sscanf(buf, "%d%d%d%d%d%ln", &TEMP1, &TEMP2, &TEMP3,
				   &TEMP4, &TEMP5, &i);
			    vec->x1 = TEMP1;
			    vec->y1 = TEMP2;
			    vec->x2 = TEMP3;
			    vec->y2 = TEMP4;
			    vec->num = TEMP5;
			    i++;
			}
			else if (!strcmp(wrd, "bezier"))
			{
			    addvector_('c', &ctx);
			    vec = &kind.vector[kind.numvects - 1];
			    sscanf(buf, "%d%d%d%d%d%d%d%d%ln", &TEMP1, &TEMP2,
				   &TEMP3, &TEMP4, &TEMP5, &TEMP6, &TEMP7,
				   &TEMP8, &i);
			    vec->x1 = TEMP1;
			    vec->y1 = TEMP2;
			    vec->x2 = TEMP3;
			    vec->y2 = TEMP4;
			    vec->x3 = TEMP5;
			    vec->y3 = TEMP6;
			    vec->x4 = TEMP7;
			    vec->y4 = TEMP8;
			    i++;
			}
			else if (!strcmp(wrd, "marker"))
			{
			    addvector_('p', &ctx);
			    vec = &kind.vector[kind.numvects - 1];
			    sscanf(buf, "%d%d%d%ln", &TEMP1, &TEMP2, &TEMP3,
				   &i);
			    vec->num = TEMP1;
			    vec->x1 = TEMP2;
			    vec->y1 = TEMP3;
			    i++;
			    if (i <= strlen(buf))
			    {
				vec->kind = 'b';
				sscanf(buf + i - 1, "%d%d%ln", &TEMP1, &TEMP2,
				       &TEMP9);
				vec->x2 = TEMP1;
				vec->y2 = TEMP2;
				i += TEMP9;
			    }
			}
			else if (!strcmp(wrd, "text"))
			{
			    addvector_('t', &ctx);
			    vec = &kind.vector[kind.numvects - 1];
			    strword(buf, wrd);
			    vec->x1 = strtol(wrd, NULL, 0);
			    strword(buf, wrd);
			    vec->y1 = strtol(wrd, NULL, 0);
			    strword(buf, wrd);
			    strlower(wrd, wrd);
			    if (strlen(wrd) == 2)
				vec->torg = ((wrd[0] == 'c') +
					     (wrd[0] == 'l') * 2) *
						    3 +
					    (wrd[1] == 'c') +
					    (wrd[1] == 'r') * 2;
			    else
				vec->torg = 4;
			    strword(buf, wrd);
			    vec->tsize =
				    P_ibound(1L, strtol(wrd, NULL, 0), 255L);
			    if (*buf == '"' && strends(buf, "\""))
				strcpy(buf, strpart(STR4, buf, 2,
						    (int)(strlen(buf) - 1L)));
			    if (*buf == '\0')
				kind.numvects--;
			    else
				vec->sp = strdup(buf);
			}
			else if (!strcmp(wrd, "pinnum"))
			{
			    long tn, tx, ty;
			    sscanf(buf, "%ld%ld%ld", &tn, &tx, &ty);
			    if (kind.numpnums < maxpnums - 1)
			    {
				kind.pinnum[kind.numpnums] = tn;
				kind.pinoff[kind.numpnums].x = tx;
				kind.pinoff[kind.numpnums].y = ty;
				kind.numpnums++;
			    }
			}
			else if (!strcmp(wrd, "pin"))
			{
			    if (*buf == '#')
			    {
				strword(buf, wrd);
				strcpy(wrd, wrd + 1);
				num = strtol(wrd, NULL, 0);
			    }
			    else
			    {
				num = 1;
				while (num <= kind.numpins &&
				       kind.pinsim[num - 1] != nopin)
				    num++;
			    }
			    while (*buf == '"')
			    {
				strword(buf, wrd);
				strcpy(wrd, strpart(STR4, wrd, 2,
						    (int)(strlen(wrd) - 1L)));
				if (*wrd != '\0')
				    addpinname(num, wrd);
			    }
			    sscanf(buf, "%ld%ld%ln", &x, &y, &i);
			    i++;
			    if (i < strlen(buf))
			    {
				sim = strtol(buf + i - 1, &STR5, 10);
				i = STR5 - buf + 1;
			    }
			    else
				sim = kind.simtype;
			    fixnumpins(num);
			    kind.pin[num - 1].x = x;
			    kind.pin[num - 1].y = y;
			    kind.pinsim[num - 1] = sim;
			    kind.pincon[num - 1] = 0;
			}
			else if (!strcmp(wrd, "connect"))
			{
			    strcpy(argument, buf);
			    connectcmd();
			}
			else if (!strcmp(wrd, "flags"))
			{
			    while (*buf != '\0')
			    {
				strword(buf, wrd);
				flagcmd(&kind, wrd, 3L);
			    }
			}
			else if (!strcmp(wrd, "def"))
			{
			    if (*buf == '"' && strends(buf, "\""))
				strcpy(buf, strpart(STR4, buf, 2,
						    (int)(strlen(buf) - 1L)));
			    l1 = strlist_append(&ctx.def, buf);
			    ctx.hasdef = true;
			}
			else if (!strcmp(wrd, "nodef"))
			    ctx.hasdef = true;
			else if (!strcmp(wrd, "label"))
			{
			    if (*buf == '"' && strends(buf, "\""))
				strcpy(buf, strpart(STR4, buf, 2,
						    (int)(strlen(buf) - 1L)));
			    l1 = strlist_append(&ctx.labels, buf);
			    ctx.haslabels = true;
			}
			else if (!strcmp(wrd, "nolabels"))
			    ctx.haslabels = true;
			else
			{
			    sprintf(STR2, "%s, line %ld: Unrecognized command",
				    filename, lnum);
			    wrmsg(STR2);
			}
		    }
		}
	    RECOVER(try14);
		if (P_escapecode == -20)
		    _Escape(P_escapecode);
		sprintf(STR6, "%s, line %ld", filename, lnum);
		wrmsg(_ShowEscape(STR1, P_escapecode, P_ioresult, STR6));
		kind.numvects = savenumv;
	    ENDTRY(try14);
	    Free(STR4);
	}
	if (okay && ctx.defining)
	    endkind(&ctx);
	menuflag = true;
	needrefr = true;
	if (okay)
	    savedflag = wasempty;
	Free(buf);
    }
    if (f != NULL)
	fclose(f);

    /*ignoring this gate*/
}


/* Context shared by writefile() and its nested helper functions */
struct writefile_ctx
{
    FILE *f;
};

/*
 *---------------------------------------------------------------------
 * writeit --
 *---------------------------------------------------------------------
 */

static void
writeit(krec *k, struct writefile_ctx *ctx)
{
    short i, n, curcol;
    na_strlist *def, *l1;
    char buf[256];
    long st[log_maxpins / 32 + 2];
    char STR2[256];
    short FORLIM;
    vectorrec *vec;
    long SET[257];

    fprintf(ctx->f, "kind %s\n", k->name);
    if (k->simtype != 0)
	fprintf(ctx->f, "simtype %d\n", k->simtype);
    if (k->group != 0)
	fprintf(ctx->f, "group %d\n", k->group);
    fprintf(ctx->f, "grab %d %d %d %d\n", k->xx1, k->yy1, k->xx2, k->yy2);
    curcol = 1;
    FORLIM = k->numvects;
    for (i = 0; i < FORLIM; i++)
    {
	vec = &k->vector[i];
	if (vec->col != curcol)
	{
	    fprintf(ctx->f, "color ");
	    switch (vec->col)
	    {
		case 1:
		    fprintf(ctx->f, "cyan");
		    break;

		case 2:
		    fprintf(ctx->f, "green");
		    break;

		case 3:
		    fprintf(ctx->f, "yellow");
		    break;

		case 4:
		    fprintf(ctx->f, "red");
		    break;

		case 5:
		    fprintf(ctx->f, "orange");
		    break;

		case 6:
		    fprintf(ctx->f, "black");
		    break;

		case 7:
		    fprintf(ctx->f, "white");
		    break;
	    }
	    putc('\n', ctx->f);
	    curcol = vec->col;
	}
	switch (vec->kind)
	{
	    case 'v':
		fprintf(ctx->f, "vector %d %d %d %d\n", vec->x1, vec->y1,
			vec->x2, vec->y2);
		break;

	    case 'C':
		fprintf(ctx->f, "circle %d %d %d %d\n", vec->x1, vec->y1,
			vec->x2, vec->y2);
		break;

	    case 'F':
		fprintf(ctx->f, "fpoly %d %d %d %d %d %d %d %d\n", vec->x1,
			vec->y1, vec->x2, vec->y2, vec->x3, vec->y3, vec->x4,
			vec->y4);
		break;

	    case 'e':
		fprintf(ctx->f, "ellipse %d %d %d %d\n", vec->x1, vec->y1,
			vec->x2, vec->y2);
		break;

	    case 'E':
		fprintf(ctx->f, "fellipse %d %d %d %d\n", vec->x1, vec->y1,
			vec->x2, vec->y2);
		break;

	    case 'r':
		fprintf(ctx->f, "roundbox %d %d %d %d %d\n", vec->x1, vec->y1,
			vec->x2, vec->y2, vec->num);
		break;

	    case 'c':
		fprintf(ctx->f, "bezier %d %d %d %d %d %d %d %d\n", vec->x1,
			vec->y1, vec->x2, vec->y2, vec->x3, vec->y3, vec->x4,
			vec->y4);
		break;

	    case 'p':
		fprintf(ctx->f, "marker %d %d %d\n", vec->num, vec->x1,
			vec->y1);
		break;

	    case 'b':
		fprintf(ctx->f, "marker %d %d %d %d %d\n", vec->num, vec->x1,
			vec->y1, vec->x2, vec->y2);
		break;

	    case 't':
		fprintf(ctx->f, "text %d %d %s %d \"%s\"\n", vec->x1, vec->y1,
			strsub(STR2, "ulucurclcccrlllclr", vec->torg * 2 + 1,
			       2),
			vec->tsize, vec->sp);
		break;
	}
    }
    FORLIM = k->numpnums;
    for (i = 1; i <= FORLIM; i++)
    {
	fprintf(ctx->f, "pinnum %d %d %d\n", k->pinnum[i - 1],
		k->pinoff[i - 1].x, k->pinoff[i - 1].y);
    }
    l1 = k->pinnames;
    FORLIM = k->numpins;
    for (i = 1; i <= FORLIM; i++)
    {
	if (k->pinsim[i - 1] != nopin)
	{
	    fprintf(ctx->f, "pin #%d ", i);
	    while (l1 != NULL && (long)l1->value <= i)
	    {
		if ((long)l1->value == i)
		    fprintf(ctx->f, "\"%s\" ", l1->s);
		l1 = l1->next;
	    }
	    fprintf(ctx->f, "%d %d", k->pin[i - 1].x, k->pin[i - 1].y);
	    if (k->pinsim[i - 1] != k->simtype)
		fprintf(ctx->f, " %d", k->pinsim[i - 1]);
	    putc('\n', ctx->f);
	}
    }
    P_expset(st, 0L);
    FORLIM = k->numpins;
    for (i = 1; i <= FORLIM; i++)
    {
	if (k->pinsim[i - 1] != nopin && k->pincon[i - 1] != 0 &&
	    !P_inset(i, st))
	{
	    fprintf(ctx->f, "connect %d", i);
	    n = i;
	    do
	    {
		n = k->pincon[n - 1];
		if (n != i)
		    fprintf(ctx->f, " %d", n);
		P_addset(st, n);
	    } while (n != i);
	    putc('\n', ctx->f);
	}
    }
    flagcmd(k, buf, 2L);
    if (*buf != '\0')
	fprintf(ctx->f, "flags %s\n", buf);
    getdefn(k, &def, 2L);
    l1 = def;
    while (l1 != NULL)
    {
	fprintf(ctx->f, "def \"%s\"\n", l1->s);
	l1 = l1->next;
    }
    i = 1;
    while (k->lbl[i - 1] != '\0')
    {
	*buf = '\0';
	while (k->lbl[i - 1] > '\001' && strlen(buf) < 255)
	{
	    sprintf(buf + strlen(buf), "%c", k->lbl[i - 1]);
	    i++;
	}
	if (*buf != '\0' || k->lbl[i - 1] != '\0')
	    fprintf(ctx->f, "label \"%s\"\n", buf);
	if (k->lbl[i - 1] == '\001')
	    i++;
    }
    putc('\n', ctx->f);
}


/*
 *---------------------------------------------------------------------
 * writefile --
 *---------------------------------------------------------------------
 */

static void
writefile(char *filename_, char *gname_)
{
    struct writefile_ctx ctx;
    char filename[256], gname[256], ggroup[256];
    krec *k;
    boolean verify;
    char STR2[256];

    strcpy(filename, filename_);
    strcpy(gname, gname_);
    ctx.f = NULL;
    newci_fixfname(filename, "gate", "");
    if (strciends(filename, ".gate"))
	wshapes(filename);
    else
    {
	wildcards(gname, ggroup, &verify);
	if (ctx.f != NULL)
	    ctx.f = freopen(filename, "w", ctx.f);
	else
	    ctx.f = fopen(filename, "w");
	if (ctx.f == NULL)
	    _EscIO(FileNotFound);
	fprintf(ctx.f, "# Created by LOGED on %s\n\n\n", strdate(STR2, ""));
	flushcurkind();
	k = kbase;
	while (k != NULL)
	{
	    if (comparestr(k->name, gname) && comparegroup(k->group, ggroup))
		writeit(k, &ctx);
	    k = k->next;
	}
	fprintf(ctx.f, "\n# End of file.\n\n");
	if (ctx.f != NULL)
	    fclose(ctx.f);
	ctx.f = NULL;
	if (*gname == '\0')
	    savedflag = true;
    }
    if (ctx.f != NULL)
	fclose(ctx.f);
}


/*
 *---------------------------------------------------------------------
 * parse --
 *---------------------------------------------------------------------
 */

static void
parse(char *s1, char *s2)
{
    short i;
    char *STR1;
    char *STR3;

    STR1 = strdup(s1);
    strcpy(s1, strltrim(strrtrim(STR1)));
    i = strpos2(s1, " ", 1);
    if (i == 0)
	*s2 = '\0';
    else
    {
	STR3 = (char *)Malloc(strlen(s1) - i + 2);
	sprintf(STR3, "%.*s", (int)(strlen(s1) - i + 1L), s1 + i - 1);
	strcpy(s2, strltrim(STR3));
	s1[i - 1] = '\0';
	Free(STR3);
	/* p2c: Note: Modification of string length may translate incorrectly */
    }
    Free(STR1);
}


/*
 *---------------------------------------------------------------------
 * load20cmd --
 *---------------------------------------------------------------------
 */

static void
load20cmd(void)
{
    char gname[256];

    savedflag = (kbase == NULL);
    parse(argument, gname);
    if (*gname == '\0')
	strcpy(gname, "*");
    if (*argument != '\0')
	strcpy(filename, argument);
    if (*filename == '\0')
    {
	strcpy(filename, "chipmunk.gate");
	nc_gotoXY(0, (int)(scrheight - 5));
	printf("Using file name %s\n", filename);
	nc_gotoXY(0, (int)(scrheight - 3));
    }
    roshapes(filename, gname);
    if (strcmp(gname, "*"))
	*filename = '\0';
}


/*
 *---------------------------------------------------------------------
 * loadcmd --
 *---------------------------------------------------------------------
 */

static void
loadcmd(void)
{
    char gname[256];

    savedflag = (kbase == NULL);
    parse(argument, gname);
    if (*gname == '\0')
	strcpy(gname, "*");
    if (*argument != '\0')
	strcpy(filename, argument);
    if (*filename == '\0')
    {
	strcpy(filename, "chipmunk.gate");
	nc_gotoXY(0, (int)(scrheight - 5));
	printf("Using file name %s\n", filename);
	nc_gotoXY(0, (int)(scrheight - 3));
    }
    readfile(filename, gname);
    if (strcmp(gname, "*"))
	*filename = '\0';
}


/*
 *---------------------------------------------------------------------
 * readcmd --
 *---------------------------------------------------------------------
 */

static void
readcmd(void)
{
    char fname[256], gname[256];

    savedflag = (kbase == NULL);
    parse(argument, gname);
    if (*gname == '\0')
	strcpy(gname, "*");
    if (*argument == '\0')
    {
	wrmsg("No file name to read");
	return;
    }
    strcpy(fname, argument);
    newci_fixfname(fname, "def", "");
    if (access(fname, F_OK) != 0)
    {
	strcpy(fname, argument);
	newci_fixfname(fname, "text", "");
    }
    readfile(fname, gname);
}


/*
 *---------------------------------------------------------------------
 * savecmd --
 *---------------------------------------------------------------------
 */

static void
savecmd(void)
{
    char gname[256];
    char ch;

    flushcurkind();
    ch = 'Y';
    parse(argument, gname);
    if (*argument != '\0')
	strcpy(filename, argument);
    else if (*filename == '\0')
	wrmsg("No file name");
    else
    {
	printf("Use file \"%s\" ? ", filename);
	ch = readyn("YN");
    }
    if (*filename != '\0' && ch == 'Y')
	writefile(filename, gname);
}


/*
 *---------------------------------------------------------------------
 * writecmd --
 *---------------------------------------------------------------------
 */

static void
writecmd(void)
{
    char buf[256], gname[256];

    flushcurkind();
    parse(argument, gname);
    if (*argument == '\0' && *gname != '\0')
    {
	strcpy(buf, gname);
	strword(buf, argument);
    }
    else if (*argument == '\0' && curkind != NULL)
    {
	strcpy(argument, kind.name);
	strcpy(gname, kind.name);
    }
    if (*argument == '\0')
	wrmsg("No file name");
    else
    {
	newci_fixfname(argument, "text", "");
	writefile(argument, gname);
    }
}


/*
 *---------------------------------------------------------------------
 * editcmd --
 *---------------------------------------------------------------------
 */

static void
editcmd(char *argument_)
{
    char argument[256], fn[256];

    strcpy(argument, argument_);
    sprintf(fn, "/tmp/loged%03ld.text", ma_rand2(0L, 999L));
    if (*argument == '\0' && curkind != NULL)
	strcpy(argument, kind.name);
    writefile(fn, argument);
    TRY(try15);
	newci_fulleditescape(fn, "", 1L, 1L);
	readfile(fn, "");
	savedflag = false;
    RECOVER(try15);
	newci_nullrecover();
    ENDTRY(try15);
    unlink(fn);
    dim();
    menuflag = true;
    needrefr = true;
}


/*
 *---------------------------------------------------------------------
 * helpcmd --
 *---------------------------------------------------------------------
 */

static void
helpcmd(void)
{
    TRY(try16);
	if (helpdsc == 0)
	{
	    help_init(helpdsc, helpfile);
	    help_index(helpdsc, "[loged]");
	}
	help_do(helpdsc);
    RECOVER(try16);
	wrmsg("Help is not available");
    ENDTRY(try16);
}


/*
 *---------------------------------------------------------------------
 * memorycmd --
 *---------------------------------------------------------------------
 */

static void
memorycmd(void)
{
    char STR2[256];

    nc_gotoXY(0, (int)(scrheight - 5));
    TRY(try17);
	printf("Memory available: %ld bytes.\n", memavail());
    RECOVER(try17);
	puts(_ShowEscape(STR2, P_escapecode, P_ioresult, "na_memavail"));
    ENDTRY(try17);
}


static void docommand(char *command);

/*
 *---------------------------------------------------------------------
 * docmd --
 *---------------------------------------------------------------------
 */

static void
docmd(void)
{
    char savecmd[256], gname[256], ggroup[256];
    krec *k, *k2;
    short i;
    boolean flag;

    errorflag = false;
    i = strpos2(argument, " ", 1);
    if (i <= 1)
	return;
    sprintf(gname, "%.*s", i - 1, argument);
    strcpy(argument, argument + i);
    strcpy(savecmd, strltrim(argument));
    wildcards(gname, ggroup, &flag);
    k = kbase;
    while (k != NULL && !errorflag)
    {
	k2 = k->next;
	if (comparestr(k->name, gname) && comparegroup(k->group, ggroup))
	{
	    flushcurkind();
	    curkind = k;
	    kind = *curkind;
	    autoscale(1L);
	    docommand(savecmd);
	    menuflag = true;
	    needrefr = true;
	}
	k = k2;
    }
}


/*
 *---------------------------------------------------------------------
 * docommand --
 *---------------------------------------------------------------------
 */

static void
docommand(char *command_)
{
    char command[256];

    strcpy(command, command_);
    parse(command, argument);
    strupper(command, command);
    if (strbegins("LIB", command))
    {
	libcmd();
	return;
    }
    if (strbegins("GATE", command))
    {
	gatecmd();
	return;
    }
    if (strbegins("NEXT", command))
    {
	nextcmd(false);
	return;
    }
    if (strbegins("PREV", command))
    {
	prevcmd(false);
	return;
    }
    if (strbegins("DRAW", command))
    {
	drawcmd();
	return;
    }
    if (strbegins("DEF", command))
    {
	defcmd();
	return;
    }
    if (strbegins("FLAG", command))
    {
	flagcmd(&kind, argument, 0L);
	return;
    }
    if (strbegins("LABEL", command))
    {
	labelcmd();
	return;
    }
    if (strbegins("GROUP", command))
    {
	groupcmd();
	return;
    }
    if (strbegins("COPY", command))
    {
	copycmd();
	return;
    }
    if (strbegins("RENAME", command))
    {
	renamecmd();
	return;
    }
    if (strbegins("DELETE", command))
    {
	deletecmd();
	return;
    }
    if (strbegins("LOAD", command))
    {
	loadcmd();
	return;
    }
    if (strbegins("LOAD20", command))
    {
	load20cmd();
	return;
    }
    if (strbegins("READ", command))
    {
	readcmd();
	return;
    }
    if (strbegins("SAVE", command))
    {
	savecmd();
	return;
    }
    if (strbegins("WRITE", command))
    {
	writecmd();
	return;
    }
    if (strbegins("EDIT", command))
    {
	editcmd(argument);
	return;
    }
    if (strbegins("HELP", command) || strbegins("?", command))
    {
	helpcmd();
	return;
    }
    if (strbegins("EXIT", command) || strbegins("QUIT", command))
    {
	exitflag = true;
	return;
    }
    if (strbegins("SIMTYPE", command))
    {
	simtypecmd();
	return;
    }
    if (strbegins("CONNECT", command))
    {
	connectcmd();
	return;
    }
    if (strbegins("MEMORY", command))
    {
	memorycmd();
	return;
    }
    if (strbegins("DO", command))
    {
	docmd();
	return;
    }
    if (strbegins("DUMP", command))
    {
	dumpcmd();
	return;
    }
    if (!(strbegins("NEW", command) || strbegins("OLD", command)))
    {
	wrmsg("Command Error");
	return;
    }
    grid();
    refresh1();
}


/*
 *---------------------------------------------------------------------
 * commandline --
 *---------------------------------------------------------------------
 */

static void
commandline(void)
{
    long i;
    char s[256];
    long FORLIM;
    char STR1[256];
    char STR2[256];

    if (P_argc < 2)
	return;
    strcpy(filename, P_argv[1]);
    *s = '\0';
    FORLIM = P_argc;
    for (i = 2; i < FORLIM; i++)
	sprintf(s + strlen(s), " %s", P_argv[i]);
    strcpy(STR2, strltrim(strrtrim(strcpy(STR1, s))));
    strcpy(s, STR2);
    readfile(filename, s);
}


/*
 *---------------------------------------------------------------------
 * main --
 *---------------------------------------------------------------------
 */

int
main(int argc, char *argv[])
{ /*main*/
    char STR2[256];
    char STR3[256];

    nc_text_in_window = 1;
    PASCAL_MAIN(argc, argv);

    if (P_argc > 1 && !strcmp(P_argv[1], "-p"))
    { /* piped mode */
	nc_text_in_window = 0;
	newci_eatargument();
    }

    *filename = '\0';
    firsthelp = false;
    savedflag = true;
    kbase = NULL;
    helpdsc = 0;
    newsimtype = 0;
    firstpin = 1;
    initscreen();
    gg.host = log_host_loged;
    gg.runstamp = timers_sysclock();
    gg.traceflag = false;
    gg.traceopen = false;
    gg.dumpopen = false;
    gg.verbose = false;
    gg.quiet = true;
    gg.resetflag = false;
    gg.pwrflag = false;
    gg.refrflag = false;
    gg.rndseed = timers_sysclock();
    *gg.func = '\0';
    gg.time = 0.0;
    gg.simstate = simst_null;
    gg.homedirname = NULL;
    gg.actstr = (char *)Malloc(256);
    clearalpha();
    curkind = NULL;
    shadowkind = NULL;
    autoscale(1L);
    veckind = 'v';
    curcolor = 1;
    firsttime = true;
    if (!onescreen)
	grid();
    commandline();
    do
    {
	TRY(try18);
	    exitflag = false;
	    menuflag = false;
	    needrefr = true;
	    do
	    {
		clearalpha();
		bright();
		if (firsttime)
		{
		    printf("Welcome to New, Improved LOGED!\n\n");
		    printf("LOGED now works on Bobcats as well as "
			   "Chipmunks.\n\n");
		    printf("The DRAW command has been totally redone and is "
			   "now,\n");
		    printf("incredibly enough, \213\202*reasonably nice to "
			   "use*\200\210!\n");
		    printf("The program now uses LOG-like pen motions to "
			   "draw,\n");
		    printf("move, and throw away lines and pin numbers.\n");
		    printf("(To create a pin, grab a number from the left "
			   "edge.)\n");
		    printf("Hit '?' in DRAW for further commands.\n\n");
		    printf("The command OLD switches to old-style DRAW mode, "
			   "and NEW\n");
		    printf("switches back to the new DRAW editor.  The old "
			   "version of\n");
		    printf("the program is available as OLOGED.\n\n");
		    printf("Please let me know what you think,\n");
		    printf("                                                   "
			   "  -- Dave\n");
		}
		else
		{
		    printf("\n\nLIB [gates]          to list all gates\n");
		    printf("GATE name            to choose or make a gate\n");
		    printf("DRAW [name]          to edit a gate's picture\n");
		    printf("DEF [name]           to edit a gate's "
			   "definition\n");
		    printf("SIMTYPE [num [pin]]  to edit a gate's simulation "
			   "type (0-255)\n");
		    printf("CONNECT pin1 [pin2]  to edit a gate's "
			   "connectivity\n");
		    printf("LABEL [name]         to edit a gate's labels\n");
		    printf("GROUP [code]         to edit a gate's group number "
			   "(0-8)\n");
		    printf("COPY name            to make a copy of this "
			   "gate\n");
		    printf("RENAME name          to rename this gate\n");
		    printf("DELETE [gates]       to delete a gate (or this "
			   "gate)\n");
		    printf("NEXT [gates]         to move to the next gate\n");
		    printf("LOAD file [gates]    to load a gates file\n");
		    printf("SAVE [file]          to save the gates\n");
		    printf("DUMP [file.ps]       to print gate info \n");
		    printf("HELP                 to get Help\n");
		    printf("EXIT                 to exit the program\n");
		}
		refrkind = !firsttime;
		menuflag = false;
		do
		{
		    dim();
		    if (needrefr)
		    {
			needrefr = false;
			if (!onescreen)
			{
			    if (curkind != NULL)
				refresh();
			    else
				grid();
			}
		    }
		    m_alpha_on();
		    if (refrkind)
		    {
			nc_gotoXY(0, (int)P_imax2(scrheight - 24, 0L));
			if (curkind != NULL)
			    printf("Current gate:  %s\t", kind.name);
			else
			    printf("No gate selected\t");
			refrname();
			refrkind = false;
		    }
		    nc_gotoXY(0, (int)(scrheight - 4));
		    printf("-> \013");
		    gets(command);
		    if (firsttime)
		    {
			printf("\f");
			menuflag = true;
			firsttime = false;
		    }
		    nc_gotoXY(0, (int)(scrheight - 5));
		    putchar('\t');
		    nc_gotoXY(0, (int)(scrheight - 3));
		    strcpy(STR3, strltrim(command));
		    strcpy(command, STR3);
		    TRY(try19);
			if (*command == '\0' && P_eof(stdin))
			{
			    rewind(stdin);
			    strcpy(command, "QUIT");
			}
			if (*command == '!')
			{
			    newci_fullshellescape(
				    strcpy(STR3, strltrim(command)), "I");
			    initscreen();
			    menuflag = true;
			    needrefr = true;
			}
			else
			    docommand(command);
		    RECOVER(try19);
			if (P_escapecode != -20)
			    goto _Ltry18;
			putchar('\007');
			menuflag = true;
			needrefr = true;
		    ENDTRY(try19);
		} while (!(menuflag || exitflag));
	    } while (!exitflag);
	    if (!savedflag)
	    {
		if (*filename == '\0')
		{
		    printf("Save file? ");
		    if (readyn("YNQ") == 'Y')
		    {
			printf("Enter name of file to save: ");
			gets(argument);
			if (*argument != '\0')
			    writefile(argument, "");
			else
			{
			    printf("Enter name of file to save: ");
			    gets(argument);
			    if (*argument != '\0')
				writefile(argument, "");
			    else
				savedflag = true;
			}
		    }
		    else
			savedflag = true;
		}
		else
		{
		    printf("Save file \"%s\"? ", filename);
		    if (readyn("YNQ") == 'Y')
			writefile(filename, "");
		    else
			savedflag = true;
		}
		exitflag = savedflag;
	    }
	RECOVER2(try18, _Ltry18);
	    iores = P_ioresult;
	    esc = P_escapecode;
	    if (esc != -20)
	    {
		printf("\007%s\n\n",
		       _ShowEscape(STR2, esc, iores, "Internal error"));
		printf("Press Enter key to continue.");
		scanf("%*[^\n]");
		getchar();
	    }
	    initscreen();
	    printf("\f");
	    if (esc == -20)
		_Escape((int)esc);
	ENDTRY(try18);
    } while (!exitflag);
    exit(0);
}


/* End. */
