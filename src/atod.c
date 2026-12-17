/* "DigLOG", the digital simulator for LOG.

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

/*
 * atod.c --
 *
 *	ATOD, an analog to digital interface.  Pin 1 is the analog input and
 *	pin 2 the digital output (the gate's definition is "#2 = P").  The
 *	output becomes 1 when the input voltage rises above the high
 *	threshold, and 0 when it falls below the low threshold; in between
 *	it stays as it is.  It uses the voltage of the last time step that the
 *	analog simulator has accepted.
 */

#include "psys/p2c.h"

#include "atod.h"
#include "simasm.h"
#include "analog/globals.h"


/* Attributes */
#define A_Vlow 0  /* low threshold */
#define A_Vhigh 1 /* high threshold */


/*
 *---------------------------------------------------------------------
 * Log_16_atod --
 *---------------------------------------------------------------------
 */

void
Log_16_atod(log_dig_action *act)
{
    log_grec *g;
    log_nrec *n;
    double V;

    g = act->lact->actgate;
    switch (act->action)
    {
	case act_dig_sim:
	    n = g->pin[0];
	    if (n == NULL || n->simtype->simtype != 32 || n->info == NULL)
		break; /* not on an analog node */
	    V = ((AnaExt_rec *)n->info)->ltimestep;
	    if (V == AnaNotyet)
		break;
	    if (V >= g->attr[A_Vhigh].r)
		g->vars |= REG_P;
	    else if (V <= g->attr[A_Vlow].r)
		g->vars &= ~REG_P;
	    break;

	case act_dig_configchgate:
	    if (g->attr[A_Vlow].blnk || g->attr[A_Vhigh].blnk ||
		g->attr[A_Vlow].r > g->attr[A_Vhigh].r)
		act->lact->actflag = false;
	    break;

	default:
	    break;
    }
}


/* End. */
