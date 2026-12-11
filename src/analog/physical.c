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

/* Output from p2c, the Pascal-to-C translator */
/* From input file "tools.text" */


#include <p2c/p2c.h>


#define PHYSICAL_G
#include "physical.h"

#define N_k 1
#define N_q 2
#define N_e_v 3
#define N_e_s 4
#define N_e_ox 5
#define N_ktq 6

#define N_phi_ms 7
#define N_Eg 8
#define N_ni 9

#define GateName "Physical Parameters"


/*
 *---------------------------------------------------------------------
 * initlib_Physical --
 *
 * Installation Procedure
 *---------------------------------------------------------------------
 */

static void
initlib_Physical(act)
    Analog_32_action *act;
{
    AnaCell_rec *NewCell;

    NewCell = NULL;
    NewCell = (AnaCell_rec *)Malloc(sizeof(AnaCell_rec));
    NewCell->simulatable = true;
    NewCell->intr_cell = 0;
    NewCell->plist_cell = NULL;
    NewCell->phase = Anasimple;
    act->kind->info = (void *)NewCell;
} /*NFET4_Initlib*/


/*
 *---------------------------------------------------------------------
 * Reload_Physical --
 *---------------------------------------------------------------------
 */

static void
Reload_Physical(act)
    Analog_32_action *act;
{
    log_grec *inst;


    inst = act->inst;

    inst->attr[N_k - 1].r = AnaPhysical.k;
    inst->attr[N_k - 1].blnk = false;
    inst->attr[N_k - 1].changed = true;

    inst->attr[N_q - 1].r = AnaPhysical.q;
    inst->attr[N_q - 1].blnk = false;
    inst->attr[N_q - 1].changed = true;

    inst->attr[N_e_v - 1].r = AnaPhysical.e_v;
    inst->attr[N_e_v - 1].blnk = false;
    inst->attr[N_e_v - 1].changed = true;

    inst->attr[N_e_s - 1].r = AnaPhysical.e_s;
    inst->attr[N_e_s - 1].blnk = false;
    inst->attr[N_e_s - 1].changed = true;

    inst->attr[N_e_ox - 1].r = AnaPhysical.e_ox;
    inst->attr[N_e_ox - 1].blnk = false;
    inst->attr[N_e_ox - 1].changed = true;

    inst->attr[N_ktq - 1].r = AnaPhysical.Ut;
    inst->attr[N_ktq - 1].blnk = false;
    inst->attr[N_ktq - 1].changed = true;

    inst->attr[N_phi_ms - 1].r = AnaGenFab.phi_ms;
    inst->attr[N_phi_ms - 1].blnk = false;
    inst->attr[N_phi_ms - 1].changed = true;

    inst->attr[N_Eg - 1].r = AnaGenFab.Eg;
    inst->attr[N_Eg - 1].blnk = false;
    inst->attr[N_Eg - 1].changed = true;

    inst->attr[N_ni - 1].r = AnaGenFab.ni;
    inst->attr[N_ni - 1].blnk = false;
    inst->attr[N_ni - 1].changed = true;
}

/*
 *---------------------------------------------------------------------
 * Attr_Physical --
 *---------------------------------------------------------------------
 */

static void
Attr_Physical(act)
    Analog_32_action *act;
{
    long Attrnum;
    log_grec *inst;

    inst = act->inst;
    Attrnum = act->pin;
    act->ok = true;

    switch (Attrnum)
    {
	case N_ktq:
	case N_Eg:
	case N_ni:
	    act->ok = false;
	    break;

	case N_k:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPhysical.k ||
		inst->attr[Attrnum - 1].r < AnaMinPhysical.k ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPhysical.k = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Physical(act);
	    }
	    break;

	case N_q:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPhysical.q ||
		inst->attr[Attrnum - 1].r < AnaMinPhysical.q ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPhysical.q = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Physical(act);
	    }
	    break;

	case N_e_v:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPhysical.e_v ||
		inst->attr[Attrnum - 1].r < AnaMinPhysical.e_v ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPhysical.e_v = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Physical(act);
	    }
	    break;

	case N_e_s:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPhysical.e_s ||
		inst->attr[Attrnum - 1].r < AnaMinPhysical.e_s ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPhysical.e_s = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Physical(act);
	    }
	    break;

	case N_e_ox:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPhysical.e_ox ||
		inst->attr[Attrnum - 1].r < AnaMinPhysical.e_ox ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPhysical.e_ox = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Physical(act);
	    }
	    break;

	case N_phi_ms:
	    if (inst->attr[Attrnum - 1].r > AnaMaxGenFab.phi_ms ||
		inst->attr[Attrnum - 1].r < AnaMinGenFab.phi_ms ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaGenFab.phi_ms = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Physical(act);
	    }
	    break;
    }
}

/*
 *---------------------------------------------------------------------
 * Openconfig_Physical --
 *---------------------------------------------------------------------
 */

static void
Openconfig_Physical(act)
    Analog_32_action *act;
{
    long Index;
    log_grec *inst;

    if (!act->ok)
	return;
    inst = act->inst;
    Reload_Physical(act);
}

/*
 *---------------------------------------------------------------------
 * Readgate_Physical --
 *---------------------------------------------------------------------
 */

static void
Readgate_Physical(act)
    Analog_32_action *act;
{
    log_grec *inst;
    char STR1[256];

    inst = act->inst;
    if (AnaOldmodel && !inst->attr[0].blnk)
    {
	AnaChangedP = true;
	AnaPhysical.k = inst->attr[N_k - 1].r;
	AnaPhysical.q = inst->attr[N_q - 1].r;
	AnaPhysical.e_v = inst->attr[N_e_v - 1].r;
	AnaPhysical.e_s = inst->attr[N_e_s - 1].r;
	AnaPhysical.e_ox = inst->attr[N_e_ox - 1].r;
	AnaGenFab.phi_ms = inst->attr[N_phi_ms - 1].r;
	AnaParamUpdate();
    }
}


/*
 *---------------------------------------------------------------------
 * Newgate_Physical --
 *---------------------------------------------------------------------
 */

static void
Newgate_Physical(act)
    Analog_32_action *act;
{
    Analog_32_action Newact;
    char Newout[256];

    Newact.inst = act->inst;
    Newact.ok = true;
    Openconfig_Physical(&Newact);
}


/*==========================================================================*/
/*                 Library Listing For Cell Physical                    */
/*==========================================================================*/

/*
 *---------------------------------------------------------------------
 * Log_PHYSICAL_initlib_32 --
 *---------------------------------------------------------------------
 */

void
Log_PHYSICAL_initlib_32(act)
    Analog_32_action *act;
{
    /*Body of procedure*/


    switch (act->action)
    {
	case Analog_act_newkind:
	    initlib_Physical(act);
	    break;

	case Analog_act_attrchange:
	    Attr_Physical(act);
	    break;

	case Analog_act_openconfig:
	    Openconfig_Physical(act);
	    break;

	case Analog_act_readgate:
	    Readgate_Physical(act);
	    break;

	case Analog_act_newgate:
	    Newgate_Physical(act);
	    break;
    }
}


#undef N_k
#undef N_q
#undef N_e_v
#undef N_e_s
#undef N_e_ox
#undef N_ktq
#undef N_phi_ms
#undef N_Eg
#undef N_ni


/* End. */
