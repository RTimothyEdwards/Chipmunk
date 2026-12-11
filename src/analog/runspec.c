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


#define RUNSPEC_G
#include "runspec.h"

#define N_fabrun 1
#define N_N_Na 2
#define N_N_Mu 3
#define N_N_Qss 4

#define N_P_Na 5
#define N_P_Mu 6
#define N_P_Qss 7


#define GateName "Fabrication Parameters -- Adjustment Factors"


/*
 *---------------------------------------------------------------------
 * initlib_Runspec --
 *
 * Installation Procedure
 *---------------------------------------------------------------------
 */

static void
initlib_Runspec(act)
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
 * Reload_Runspec --
 *---------------------------------------------------------------------
 */

static void
Reload_Runspec(act)
    Analog_32_action *act;
{
    log_grec *inst;


    inst = act->inst;

    strcpy(inst->attr[N_fabrun - 1].c, AnaGenFab.fabrun);
    inst->attr[N_fabrun - 1].blnk = false;
    inst->attr[N_fabrun - 1].changed = true;

    inst->attr[N_N_Na - 1].r = AnaNFab.del_Na0;
    inst->attr[N_N_Na - 1].blnk = false;
    inst->attr[N_N_Na - 1].changed = true;

    inst->attr[N_N_Mu - 1].r = AnaNFab.del_mu;
    inst->attr[N_N_Mu - 1].blnk = false;
    inst->attr[N_N_Mu - 1].changed = true;

    inst->attr[N_N_Qss - 1].r = AnaNFab.Qss;
    inst->attr[N_N_Qss - 1].blnk = false;
    inst->attr[N_N_Qss - 1].changed = true;

    inst->attr[N_P_Na - 1].r = AnaPFab.del_Na0;
    inst->attr[N_P_Na - 1].blnk = false;
    inst->attr[N_P_Na - 1].changed = true;

    inst->attr[N_P_Mu - 1].r = AnaPFab.del_mu;
    inst->attr[N_P_Mu - 1].blnk = false;
    inst->attr[N_P_Mu - 1].changed = true;

    inst->attr[N_P_Qss - 1].r = AnaPFab.Qss;
    inst->attr[N_P_Qss - 1].blnk = false;
    inst->attr[N_P_Qss - 1].changed = true;
}

/*
 *---------------------------------------------------------------------
 * Attr_Runspec --
 *---------------------------------------------------------------------
 */

static void
Attr_Runspec(act)
    Analog_32_action *act;
{
    long Attrnum;
    log_grec *inst;

    inst = act->inst;
    Attrnum = act->pin;
    act->ok = true;

    switch (Attrnum)
    {
	case N_fabrun:
	    if (inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		strcpy(AnaGenFab.fabrun, inst->attr[N_fabrun - 1].c);
		AnaParamUpdate();
		Reload_Runspec(act);
	    }
	    break;

	case N_N_Na:
	    if (inst->attr[Attrnum - 1].r > AnaMaxNFab.del_Na0 ||
		inst->attr[Attrnum - 1].r < AnaMinNFab.del_Na0 ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaNFab.del_Na0 = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Runspec(act);
	    }
	    break;

	case N_N_Mu:
	    if (inst->attr[Attrnum - 1].r > AnaMaxNFab.del_mu ||
		inst->attr[Attrnum - 1].r < AnaMinNFab.del_mu ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaNFab.del_mu = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Runspec(act);
	    }
	    break;

	case N_N_Qss:
	    if (inst->attr[Attrnum - 1].r > AnaMaxNFab.Qss ||
		inst->attr[Attrnum - 1].r < AnaMinNFab.Qss ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaNFab.Qss = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Runspec(act);
	    }
	    break;

	case N_P_Na:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPFab.del_Na0 ||
		inst->attr[Attrnum - 1].r < AnaMinPFab.del_Na0 ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.del_Na0 = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Runspec(act);
	    }
	    break;

	case N_P_Mu:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPFab.del_mu ||
		inst->attr[Attrnum - 1].r < AnaMinPFab.del_mu ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.del_mu = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Runspec(act);
	    }
	    break;

	case N_P_Qss:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPFab.Qss ||
		inst->attr[Attrnum - 1].r < AnaMinPFab.Qss ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.Qss = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Runspec(act);
	    }
	    break;
    }
}

/*
 *---------------------------------------------------------------------
 * Openconfig_Runspec --
 *---------------------------------------------------------------------
 */

static void
Openconfig_Runspec(act)
    Analog_32_action *act;
{
    long Index;
    log_grec *inst;

    if (!act->ok)
	return;
    inst = act->inst;
    Reload_Runspec(act);
}

/*
 *---------------------------------------------------------------------
 * Readgate_Runspec --
 *---------------------------------------------------------------------
 */

static void
Readgate_Runspec(act)
    Analog_32_action *act;
{
    log_grec *inst;
    char STR1[256];

    inst = act->inst;
    if (AnaOldmodel && !inst->attr[0].blnk)
    {
	AnaChangedP = true;
	strcpy(AnaGenFab.fabrun, inst->attr[N_fabrun - 1].c);
	AnaNFab.del_Na0 = inst->attr[N_N_Na - 1].r;
	AnaNFab.del_mu = inst->attr[N_N_Mu - 1].r;
	AnaNFab.Qss = inst->attr[N_N_Qss - 1].r;
	AnaPFab.del_Na0 = inst->attr[N_P_Na - 1].r;
	AnaPFab.del_mu = inst->attr[N_P_Mu - 1].r;
	AnaPFab.Qss = inst->attr[N_P_Qss - 1].r;
	AnaParamUpdate();
    }
}


/*
 *---------------------------------------------------------------------
 * Newgate_Runspec --
 *---------------------------------------------------------------------
 */

static void
Newgate_Runspec(act)
    Analog_32_action *act;
{
    Analog_32_action Newact;
    char Newout[256];

    Newact.inst = act->inst;
    Newact.ok = true;
    Openconfig_Runspec(&Newact);
}


/*==========================================================================*/
/*                 Library Listing For Cell Runspec                          */
/*==========================================================================*/

/*
 *---------------------------------------------------------------------
 * Log_RUNSPEC_initlib_32 --
 *---------------------------------------------------------------------
 */

void
Log_RUNSPEC_initlib_32(act)
    Analog_32_action *act;
{
    /*Body of procedure*/


    switch (act->action)
    {
	case Analog_act_newkind:
	    initlib_Runspec(act);
	    break;

	case Analog_act_attrchange:
	    Attr_Runspec(act);
	    break;

	case Analog_act_openconfig:
	    Openconfig_Runspec(act);
	    break;

	case Analog_act_readgate:
	    Readgate_Runspec(act);
	    break;

	case Analog_act_newgate:
	    Newgate_Runspec(act);
	    break;
    }
}

#undef N_fabrun
#undef N_N_Na
#undef N_N_Mu
#undef N_N_Qss

#undef N_P_Na
#undef N_P_Mu
#undef N_P_Qss


/* End. */
