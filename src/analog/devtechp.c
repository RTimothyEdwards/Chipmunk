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


#include "devtechp.h"

#define N_process 0
#define N_lambda 1
#define N_deltaL 2
#define N_deltaW 3

#define N_Tox 4
#define N_Cox 5
#define N_mu0 6
#define N_mu 7

#define N_Na 8
#define N_del_NaS 9
#define N_psi 10

#define N_Early_s 11
#define N_L_0 12

#define N_aCactive 13
#define N_linCgs 14
#define N_aCgw 15
#define N_aCwell 16

#define GateName "Device Technology (N-Channel)"


/*
 *---------------------------------------------------------------------
 * initlib_Devtechp --
 *
 * Installation Procedure
 *---------------------------------------------------------------------
 */

static void
initlib_Devtechp(Analog_32_action *act)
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
 * Reload_Devtechp --
 *---------------------------------------------------------------------
 */

static void
Reload_Devtechp(Analog_32_action *act)
{
    log_grec *inst;


    inst = act->inst;

    strcpy(inst->attr[N_process].c, AnaGenFab.process);
    inst->attr[N_process].blnk = false;
    inst->attr[N_process].changed = true;

    inst->attr[N_Tox].r = AnaPFab.Tox;
    inst->attr[N_Tox].blnk = false;
    inst->attr[N_Tox].changed = true;

    inst->attr[N_Cox].r = AnaPFab.Cox;
    inst->attr[N_Cox].blnk = false;
    inst->attr[N_Cox].changed = true;

    inst->attr[N_mu0].r = AnaPFab.mu0;
    inst->attr[N_mu0].blnk = false;
    inst->attr[N_mu0].changed = true;

    inst->attr[N_mu].r = AnaPFab.mu;
    inst->attr[N_mu].blnk = false;
    inst->attr[N_mu].changed = true;

    inst->attr[N_Na].r = AnaPFab.Na;
    inst->attr[N_Na].blnk = false;
    inst->attr[N_Na].changed = true;

    inst->attr[N_del_NaS].r = AnaPFab.del_NaS;
    inst->attr[N_del_NaS].blnk = false;
    inst->attr[N_del_NaS].changed = true;

    inst->attr[N_psi].r = AnaPFab.psi;
    inst->attr[N_psi].blnk = false;
    inst->attr[N_psi].changed = true;

    inst->attr[N_lambda].r = AnaGenFab.lambda;
    inst->attr[N_lambda].blnk = false;
    inst->attr[N_lambda].changed = true;

    inst->attr[N_Early_s].r = AnaPFab.Early_s;
    inst->attr[N_Early_s].blnk = false;
    inst->attr[N_Early_s].changed = true;

    inst->attr[N_L_0].r = AnaPFab.L_0;
    inst->attr[N_L_0].blnk = false;
    inst->attr[N_L_0].changed = true;

    inst->attr[N_deltaW].r = AnaPFab.deltaW;
    inst->attr[N_deltaW].blnk = false;
    inst->attr[N_deltaW].changed = true;

    inst->attr[N_deltaL].r = AnaPFab.deltaL;
    inst->attr[N_deltaL].blnk = false;
    inst->attr[N_deltaL].changed = true;

    inst->attr[N_aCactive].r = AnaPFab.aCactive;
    inst->attr[N_aCactive].blnk = false;
    inst->attr[N_aCactive].changed = true;

    inst->attr[N_linCgs].r = AnaPFab.linCgs;
    inst->attr[N_linCgs].blnk = false;
    inst->attr[N_linCgs].changed = true;

    inst->attr[N_aCgw].r = AnaPFab.aCgw;
    inst->attr[N_aCgw].blnk = false;
    inst->attr[N_aCgw].changed = true;

    inst->attr[N_aCwell].r = AnaPFab.aCwell;
    inst->attr[N_aCwell].blnk = false;
    inst->attr[N_aCwell].changed = true;
}

/*
 *---------------------------------------------------------------------
 * Attr_Devtechp --
 *---------------------------------------------------------------------
 */

static void
Attr_Devtechp(Analog_32_action *act)
{
    long Attrnum;
    log_grec *inst;

    inst = act->inst;
    Attrnum = act->attrnum;
    act->ok = true;

    switch (Attrnum)
    {
	case N_Cox:
	case N_mu:
	    act->ok = false;
	    break;

	case N_Tox:
	    if (inst->attr[Attrnum].r > AnaMaxPFab.Tox ||
		inst->attr[Attrnum].r < AnaMinPFab.Tox ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.Tox = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_mu0:
	    if (inst->attr[Attrnum].r > AnaMaxPFab.mu0 ||
		inst->attr[Attrnum].r < AnaMinPFab.mu0 ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.mu0 = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_Na:
	    if (inst->attr[Attrnum].r > AnaMaxPFab.Na ||
		inst->attr[Attrnum].r < AnaMinPFab.Na ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.Na = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_del_NaS:
	    if (inst->attr[Attrnum].r > AnaMaxPFab.del_NaS ||
		inst->attr[Attrnum].r < AnaMinPFab.del_NaS ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.del_NaS = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_psi:
	    if (inst->attr[Attrnum].r > AnaMaxPFab.psi ||
		inst->attr[Attrnum].r < AnaMinPFab.psi ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.psi = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;


	case N_process:
	    if (inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		strcpy(AnaGenFab.process, inst->attr[N_process].c);
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_lambda:
	    if (inst->attr[Attrnum].r > AnaMaxGenFab.lambda ||
		inst->attr[Attrnum].r < AnaMinGenFab.lambda ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaGenFab.lambda = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_Early_s:
	    if (inst->attr[Attrnum].r > AnaMaxPFab.Early_s ||
		inst->attr[Attrnum].r < AnaMinPFab.Early_s ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.Early_s = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_L_0:
	    if (inst->attr[Attrnum].r > AnaMaxPFab.L_0 ||
		inst->attr[Attrnum].r < AnaMinPFab.L_0 ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.L_0 = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_deltaW:
	    if (inst->attr[Attrnum].r > AnaMaxPFab.deltaW ||
		inst->attr[Attrnum].r < AnaMinPFab.deltaW ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.deltaW = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_deltaL:
	    if (inst->attr[Attrnum].r > AnaMaxPFab.deltaL ||
		inst->attr[Attrnum].r < AnaMinPFab.deltaL ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.deltaL = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_aCactive:
	    if (inst->attr[Attrnum].r > AnaMaxPFab.aCactive ||
		inst->attr[Attrnum].r < AnaMinPFab.aCactive ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.aCactive = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_linCgs:
	    if (inst->attr[Attrnum].r > AnaMaxPFab.linCgs ||
		inst->attr[Attrnum].r < AnaMinPFab.linCgs ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.linCgs = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_aCgw:
	    if (inst->attr[Attrnum].r > AnaMaxPFab.aCgw ||
		inst->attr[Attrnum].r < AnaMinPFab.aCgw ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.aCgw = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_aCwell:
	    if (inst->attr[Attrnum].r > AnaMaxPFab.aCwell ||
		inst->attr[Attrnum].r < AnaMinPFab.aCwell ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.aCwell = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;
    }
}

/*
 *---------------------------------------------------------------------
 * Openconfig_Devtechp --
 *---------------------------------------------------------------------
 */

static void
Openconfig_Devtechp(Analog_32_action *act)
{
    if (!act->ok)
	return;
    Reload_Devtechp(act);
}

/*
 *---------------------------------------------------------------------
 * Readgate_Devtechp --
 *---------------------------------------------------------------------
 */

static void
Readgate_Devtechp(Analog_32_action *act)
{
    log_grec *inst;

    inst = act->inst;
    if (AnaOldmodel && !inst->attr[0].blnk)
    {
	AnaChangedP = true;
	AnaPFab.Tox = inst->attr[N_Tox].r;
	AnaPFab.Cox = inst->attr[N_Cox].r;
	AnaPFab.mu0 = inst->attr[N_mu0].r;
	AnaPFab.mu = inst->attr[N_mu].r;
	AnaPFab.Na = inst->attr[N_Na].r;
	AnaPFab.del_NaS = inst->attr[N_del_NaS].r;
	AnaPFab.psi = inst->attr[N_psi].r;
	AnaGenFab.lambda = inst->attr[N_lambda].r;
	strcpy(AnaGenFab.process, inst->attr[N_process].c);
	AnaPFab.Early_s = inst->attr[N_Early_s].r;
	AnaPFab.L_0 = inst->attr[N_L_0].r;
	AnaPFab.deltaW = inst->attr[N_deltaW].r;
	AnaPFab.deltaL = inst->attr[N_deltaL].r;
	AnaPFab.aCactive = inst->attr[N_aCactive].r;
	AnaPFab.linCgs = inst->attr[N_linCgs].r;
	AnaPFab.aCgw = inst->attr[N_aCgw].r;
	AnaPFab.aCwell = inst->attr[N_aCwell].r;
	AnaParamUpdate();
    }
}


/*
 *---------------------------------------------------------------------
 * Newgate_Devtechp --
 *---------------------------------------------------------------------
 */

static void
Newgate_Devtechp(Analog_32_action *act)
{
    Analog_32_action Newact;

    Newact.inst = act->inst;
    Newact.ok = true;
    Openconfig_Devtechp(&Newact);
}


/*==========================================================================*/
/*                 Library Listing For Cell Devtechp                        */
/*==========================================================================*/

/*
 *---------------------------------------------------------------------
 * Log_DEVTECHP_initlib_32 --
 *---------------------------------------------------------------------
 */

void
Log_DEVTECHP_initlib_32(Analog_32_action *act)
{
    /*Body of procedure*/


    switch (act->action)
    {
	case Analog_act_newkind:
	    initlib_Devtechp(act);
	    break;

	case Analog_act_attrchange:
	    Attr_Devtechp(act);
	    break;

	case Analog_act_openconfig:
	    Openconfig_Devtechp(act);
	    break;

	case Analog_act_readgate:
	    Readgate_Devtechp(act);
	    break;

	case Analog_act_newgate:
	    Newgate_Devtechp(act);
	    break;
    }
}


#undef N_process
#undef N_Tox
#undef N_Cox
#undef N_mu0
#undef N_mu

#undef N_Na
#undef N_del_NaS
#undef N_psi

#undef N_lambda
#undef N_Early_s
#undef N_L_0
#undef N_deltaW
#undef N_deltaL

#undef N_aCactive
#undef N_linCgs
#undef N_aCgw
#undef N_aCwell


/* End. */
