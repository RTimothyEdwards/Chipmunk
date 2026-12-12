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


#include "physical.h"

#define N_k 0
#define N_q 1
#define N_e_v 2
#define N_e_s 3
#define N_e_ox 4
#define N_ktq 5

#define N_phi_ms 6
#define N_Eg 7
#define N_ni 8

#define GateName "Physical Parameters"


/*
 *---------------------------------------------------------------------
 * initlib_Physical --
 *
 * Installation Procedure
 *---------------------------------------------------------------------
 */

static void
initlib_Physical(Analog_32_action *act)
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
Reload_Physical(Analog_32_action *act)
{
    log_grec *inst;


    inst = act->inst;

    inst->attr[N_k].r = AnaPhysical.k;
    inst->attr[N_k].blnk = false;
    inst->attr[N_k].changed = true;

    inst->attr[N_q].r = AnaPhysical.q;
    inst->attr[N_q].blnk = false;
    inst->attr[N_q].changed = true;

    inst->attr[N_e_v].r = AnaPhysical.e_v;
    inst->attr[N_e_v].blnk = false;
    inst->attr[N_e_v].changed = true;

    inst->attr[N_e_s].r = AnaPhysical.e_s;
    inst->attr[N_e_s].blnk = false;
    inst->attr[N_e_s].changed = true;

    inst->attr[N_e_ox].r = AnaPhysical.e_ox;
    inst->attr[N_e_ox].blnk = false;
    inst->attr[N_e_ox].changed = true;

    inst->attr[N_ktq].r = AnaPhysical.Ut;
    inst->attr[N_ktq].blnk = false;
    inst->attr[N_ktq].changed = true;

    inst->attr[N_phi_ms].r = AnaGenFab.phi_ms;
    inst->attr[N_phi_ms].blnk = false;
    inst->attr[N_phi_ms].changed = true;

    inst->attr[N_Eg].r = AnaGenFab.Eg;
    inst->attr[N_Eg].blnk = false;
    inst->attr[N_Eg].changed = true;

    inst->attr[N_ni].r = AnaGenFab.ni;
    inst->attr[N_ni].blnk = false;
    inst->attr[N_ni].changed = true;
}

/*
 *---------------------------------------------------------------------
 * Attr_Physical --
 *---------------------------------------------------------------------
 */

static void
Attr_Physical(Analog_32_action *act)
{
    long Attrnum;
    log_grec *inst;

    inst = act->inst;
    Attrnum = act->attrnum;
    act->ok = true;

    switch (Attrnum)
    {
	case N_ktq:
	case N_Eg:
	case N_ni:
	    act->ok = false;
	    break;

	case N_k:
	    if (inst->attr[Attrnum].r > AnaMaxPhysical.k ||
		inst->attr[Attrnum].r < AnaMinPhysical.k ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPhysical.k = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Physical(act);
	    }
	    break;

	case N_q:
	    if (inst->attr[Attrnum].r > AnaMaxPhysical.q ||
		inst->attr[Attrnum].r < AnaMinPhysical.q ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPhysical.q = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Physical(act);
	    }
	    break;

	case N_e_v:
	    if (inst->attr[Attrnum].r > AnaMaxPhysical.e_v ||
		inst->attr[Attrnum].r < AnaMinPhysical.e_v ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPhysical.e_v = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Physical(act);
	    }
	    break;

	case N_e_s:
	    if (inst->attr[Attrnum].r > AnaMaxPhysical.e_s ||
		inst->attr[Attrnum].r < AnaMinPhysical.e_s ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPhysical.e_s = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Physical(act);
	    }
	    break;

	case N_e_ox:
	    if (inst->attr[Attrnum].r > AnaMaxPhysical.e_ox ||
		inst->attr[Attrnum].r < AnaMinPhysical.e_ox ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPhysical.e_ox = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Physical(act);
	    }
	    break;

	case N_phi_ms:
	    if (inst->attr[Attrnum].r > AnaMaxGenFab.phi_ms ||
		inst->attr[Attrnum].r < AnaMinGenFab.phi_ms ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaGenFab.phi_ms = inst->attr[Attrnum].r;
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
Openconfig_Physical(Analog_32_action *act)
{
    if (!act->ok)
	return;
    Reload_Physical(act);
}

/*
 *---------------------------------------------------------------------
 * Readgate_Physical --
 *---------------------------------------------------------------------
 */

static void
Readgate_Physical(Analog_32_action *act)
{
    log_grec *inst;

    inst = act->inst;
    if (AnaOldmodel && !inst->attr[0].blnk)
    {
	AnaChangedP = true;
	AnaPhysical.k = inst->attr[N_k].r;
	AnaPhysical.q = inst->attr[N_q].r;
	AnaPhysical.e_v = inst->attr[N_e_v].r;
	AnaPhysical.e_s = inst->attr[N_e_s].r;
	AnaPhysical.e_ox = inst->attr[N_e_ox].r;
	AnaGenFab.phi_ms = inst->attr[N_phi_ms].r;
	AnaParamUpdate();
    }
}


/*
 *---------------------------------------------------------------------
 * Newgate_Physical --
 *---------------------------------------------------------------------
 */

static void
Newgate_Physical(Analog_32_action *act)
{
    Analog_32_action Newact;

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
Log_PHYSICAL_initlib_32(Analog_32_action *act)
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
