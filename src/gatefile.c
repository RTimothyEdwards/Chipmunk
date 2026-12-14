/* Reading and writing .gate files, used by diglog, analog and loged */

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

#include <stdio.h>
#include <string.h>
#include "psys/p2c.h"
#include "psys/newasm.h"
#include "gatefile.h"

/*
 *---------------------------------------------------------------------
 * readrecord --
 *
 *	Read the next record of the file.  At the end of the file, or after an
 *	error, return false; the record is then empty.
 *---------------------------------------------------------------------
 */

boolean
readrecord(FILE *f, filerec *rec)
{
    if (fread(rec, sizeof(*rec), 1, f) == 1)
	return true;
    memset(rec, 0, sizeof(*rec));
    return false;
}


/*
 *---------------------------------------------------------------------
 * writerecord --
 *
 *	Write a record.  The contents of *rec do not change, so the caller
 *	can go on filling it.  Use ferror() at the end to find out if all of
 *	the records have been written.
 *---------------------------------------------------------------------
 */

void
writerecord(FILE *f, filerec *rec)
{
    fwrite(rec, sizeof(*rec), 1, f);
}


/*
 *---------------------------------------------------------------------
 * reversebits --
 *
 *	Reverse the order of 16 bits.  Pascal numbered bits from the top,
 *	and the flags are stored in that order.
 *---------------------------------------------------------------------
 */

static unsigned short
reversebits(unsigned int bits)
{
    unsigned int result = 0;
    int i;

    for (i = 0; i < 16; i++)
	if (bits & (1 << i))
	    result |= 0x8000 >> i;
    return result;
}


/*
 *---------------------------------------------------------------------
 * readdesc --
 *
 *	Unpack a descriptor from 16 bytes of a record.
 *---------------------------------------------------------------------
 */

descrec
readdesc(uchar *b)
{
    descrec d;

    d.ptr = (long)b[0] << 24 | (long)b[1] << 16 | b[2] << 8 | b[3];
    d.numvects = b[4];
    d.numpins = b[5];
    d.numpnums = b[6];
    d.lblsize = b[7];
    d.simtype = b[8];
    d.procsize = b[9];
    d.flags = reversebits(b[10] << 8 | b[11]);
    d.xx1 = b[12];
    d.yy1 = b[13];
    d.xx2 = b[14];
    d.yy2 = b[15];
    return d;
}


/*
 *---------------------------------------------------------------------
 * writedesc --
 *
 *	Pack a descriptor into 16 bytes of a record.
 *---------------------------------------------------------------------
 */

void
writedesc(uchar *b, descrec *d)
{
    unsigned int flags = reversebits(d->flags);

    b[0] = d->ptr >> 24;
    b[1] = d->ptr >> 16;
    b[2] = d->ptr >> 8;
    b[3] = d->ptr;
    b[4] = d->numvects;
    b[5] = d->numpins;
    b[6] = d->numpnums;
    b[7] = d->lblsize;
    b[8] = d->simtype;
    b[9] = d->procsize;
    b[10] = flags >> 8;
    b[11] = flags;
    b[12] = d->xx1;
    b[13] = d->yy1;
    b[14] = d->xx2;
    b[15] = d->yy2;
}


/*
 *---------------------------------------------------------------------
 * readpnum --
 *
 *	Unpack a pin number from 4 bytes of a record.
 *---------------------------------------------------------------------
 */

log_pnumrec
readpnum(uchar *b)
{
    log_pnumrec p;

    p.x = b[0];
    p.y = b[1];
    p.num = b[2] << 8 | b[3];
    return p;
}


/*
 *---------------------------------------------------------------------
 * writepnum --
 *
 *	Pack a pin number into 4 bytes of a record.
 *---------------------------------------------------------------------
 */

void
writepnum(uchar *b, int x, int y, int num)
{
    b[0] = x;
    b[1] = y;
    b[2] = num >> 8;
    b[3] = num;
}


/*
 *---------------------------------------------------------------------
 * uncompress --
 *
 *	Expand a length stored in one byte; see "expanded" in gatefile.h.
 *---------------------------------------------------------------------
 */

long
uncompress(long i)
{
    if (i < 0)
	i += 256;
    if (i == 0)
	return 0;
    else
	return (na_po2(i / 16) * ((i & 15) + 16) * 4);
}


/*
 *---------------------------------------------------------------------
 * compress --
 *
 *	The reverse of uncompress(), rounding up.
 *---------------------------------------------------------------------
 */

long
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
	return ((j - 2) * 16 + k - 16);
    }
}
