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


#define DEVTECHP_G
#include "devtechp.h"

#define N_process 1
#define N_lambda 2
#define N_deltaL 3
#define N_deltaW 4

#define N_Tox 5
#define N_Cox 6
#define N_mu0 7
#define N_mu 8

#define N_Na 9
#define N_del_NaS 10
#define N_psi 11

#define N_Early_s 12
#define N_L_0 13

#define N_aCactive 14
#define N_linCgs 15
#define N_aCgw 16
#define N_aCwell 17

#define GateName "Device Technology (N-Channel)"


/*
 *---------------------------------------------------------------------
 * initlib_Devtechp --
 *
 * Installation Procedure
 *---------------------------------------------------------------------
 */

static void
initlib_Devtechp(act)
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
 * Reload_Devtechp --
 *---------------------------------------------------------------------
 */

static void
Reload_Devtechp(act)
    Analog_32_action *act;
{
    log_grec *inst;


    inst = act->inst;

    strcpy(inst->attr[N_process - 1].c, AnaGenFab.process);
    inst->attr[N_process - 1].blnk = false;
    inst->attr[N_process - 1].changed = true;

    inst->attr[N_Tox - 1].r = AnaPFab.Tox;
    inst->attr[N_Tox - 1].blnk = false;
    inst->attr[N_Tox - 1].changed = true;

    inst->attr[N_Cox - 1].r = AnaPFab.Cox;
    inst->attr[N_Cox - 1].blnk = false;
    inst->attr[N_Cox - 1].changed = true;

    inst->attr[N_mu0 - 1].r = AnaPFab.mu0;
    inst->attr[N_mu0 - 1].blnk = false;
    inst->attr[N_mu0 - 1].changed = true;

    inst->attr[N_mu - 1].r = AnaPFab.mu;
    inst->attr[N_mu - 1].blnk = false;
    inst->attr[N_mu - 1].changed = true;

    inst->attr[N_Na - 1].r = AnaPFab.Na;
    inst->attr[N_Na - 1].blnk = false;
    inst->attr[N_Na - 1].changed = true;

    inst->attr[N_del_NaS - 1].r = AnaPFab.del_NaS;
    inst->attr[N_del_NaS - 1].blnk = false;
    inst->attr[N_del_NaS - 1].changed = true;

    inst->attr[N_psi - 1].r = AnaPFab.psi;
    inst->attr[N_psi - 1].blnk = false;
    inst->attr[N_psi - 1].changed = true;

    inst->attr[N_lambda - 1].r = AnaGenFab.lambda;
    inst->attr[N_lambda - 1].blnk = false;
    inst->attr[N_lambda - 1].changed = true;

    inst->attr[N_Early_s - 1].r = AnaPFab.Early_s;
    inst->attr[N_Early_s - 1].blnk = false;
    inst->attr[N_Early_s - 1].changed = true;

    inst->attr[N_L_0 - 1].r = AnaPFab.L_0;
    inst->attr[N_L_0 - 1].blnk = false;
    inst->attr[N_L_0 - 1].changed = true;

    inst->attr[N_deltaW - 1].r = AnaPFab.deltaW;
    inst->attr[N_deltaW - 1].blnk = false;
    inst->attr[N_deltaW - 1].changed = true;

    inst->attr[N_deltaL - 1].r = AnaPFab.deltaL;
    inst->attr[N_deltaL - 1].blnk = false;
    inst->attr[N_deltaL - 1].changed = true;

    inst->attr[N_aCactive - 1].r = AnaPFab.aCactive;
    inst->attr[N_aCactive - 1].blnk = false;
    inst->attr[N_aCactive - 1].changed = true;

    inst->attr[N_linCgs - 1].r = AnaPFab.linCgs;
    inst->attr[N_linCgs - 1].blnk = false;
    inst->attr[N_linCgs - 1].changed = true;

    inst->attr[N_aCgw - 1].r = AnaPFab.aCgw;
    inst->attr[N_aCgw - 1].blnk = false;
    inst->attr[N_aCgw - 1].changed = true;

    inst->attr[N_aCwell - 1].r = AnaPFab.aCwell;
    inst->attr[N_aCwell - 1].blnk = false;
    inst->attr[N_aCwell - 1].changed = true;
}

/*
 *---------------------------------------------------------------------
 * Attr_Devtechp --
 *---------------------------------------------------------------------
 */

static void
Attr_Devtechp(act)
    Analog_32_action *act;
{
    long Attrnum;
    log_grec *inst;

    inst = act->inst;
    Attrnum = act->pin;
    act->ok = true;

    switch (Attrnum)
    {
	case N_Cox:
	case N_mu:
	    act->ok = false;
	    break;

	case N_Tox:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPFab.Tox ||
		inst->attr[Attrnum - 1].r < AnaMinPFab.Tox ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.Tox = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_mu0:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPFab.mu0 ||
		inst->attr[Attrnum - 1].r < AnaMinPFab.mu0 ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.mu0 = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_Na:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPFab.Na ||
		inst->attr[Attrnum - 1].r < AnaMinPFab.Na ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.Na = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_del_NaS:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPFab.del_NaS ||
		inst->attr[Attrnum - 1].r < AnaMinPFab.del_NaS ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.del_NaS = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_psi:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPFab.psi ||
		inst->attr[Attrnum - 1].r < AnaMinPFab.psi ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.psi = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;


	case N_process:
	    if (inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		strcpy(AnaGenFab.process, inst->attr[N_process - 1].c);
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_lambda:
	    if (inst->attr[Attrnum - 1].r > AnaMaxGenFab.lambda ||
		inst->attr[Attrnum - 1].r < AnaMinGenFab.lambda ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaGenFab.lambda = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_Early_s:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPFab.Early_s ||
		inst->attr[Attrnum - 1].r < AnaMinPFab.Early_s ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.Early_s = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_L_0:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPFab.L_0 ||
		inst->attr[Attrnum - 1].r < AnaMinPFab.L_0 ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.L_0 = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_deltaW:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPFab.deltaW ||
		inst->attr[Attrnum - 1].r < AnaMinPFab.deltaW ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.deltaW = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_deltaL:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPFab.deltaL ||
		inst->attr[Attrnum - 1].r < AnaMinPFab.deltaL ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.deltaL = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_aCactive:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPFab.aCactive ||
		inst->attr[Attrnum - 1].r < AnaMinPFab.aCactive ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.aCactive = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_linCgs:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPFab.linCgs ||
		inst->attr[Attrnum - 1].r < AnaMinPFab.linCgs ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.linCgs = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_aCgw:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPFab.aCgw ||
		inst->attr[Attrnum - 1].r < AnaMinPFab.aCgw ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.aCgw = inst->attr[Attrnum - 1].r;
		AnaParamUpdate();
		Reload_Devtechp(act);
	    }
	    break;

	case N_aCwell:
	    if (inst->attr[Attrnum - 1].r > AnaMaxPFab.aCwell ||
		inst->attr[Attrnum - 1].r < AnaMinPFab.aCwell ||
		inst->attr[Attrnum - 1].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaPFab.aCwell = inst->attr[Attrnum - 1].r;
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
Openconfig_Devtechp(act)
    Analog_32_action *act;
{
    long Index;
    log_grec *inst;

    if (!act->ok)
	return;
    inst = act->inst;
    Reload_Devtechp(act);
}

/*
 *---------------------------------------------------------------------
 * Readgate_Devtechp --
 *---------------------------------------------------------------------
 */

static void
Readgate_Devtechp(act)
    Analog_32_action *act;
{
    log_grec *inst;
    char STR1[256];

    inst = act->inst;
    if (AnaOldmodel && !inst->attr[0].blnk)
    {
	AnaChangedP = true;
	AnaPFab.Tox = inst->attr[N_Tox - 1].r;
	AnaPFab.Cox = inst->attr[N_Cox - 1].r;
	AnaPFab.mu0 = inst->attr[N_mu0 - 1].r;
	AnaPFab.mu = inst->attr[N_mu - 1].r;
	AnaPFab.Na = inst->attr[N_Na - 1].r;
	AnaPFab.del_NaS = inst->attr[N_del_NaS - 1].r;
	AnaPFab.psi = inst->attr[N_psi - 1].r;
	AnaGenFab.lambda = inst->attr[N_lambda - 1].r;
	strcpy(AnaGenFab.process, inst->attr[N_process - 1].c);
	AnaPFab.Early_s = inst->attr[N_Early_s - 1].r;
	AnaPFab.L_0 = inst->attr[N_L_0 - 1].r;
	AnaPFab.deltaW = inst->attr[N_deltaW - 1].r;
	AnaPFab.deltaL = inst->attr[N_deltaL - 1].r;
	AnaPFab.aCactive = inst->attr[N_aCactive - 1].r;
	AnaPFab.linCgs = inst->attr[N_linCgs - 1].r;
	AnaPFab.aCgw = inst->attr[N_aCgw - 1].r;
	AnaPFab.aCwell = inst->attr[N_aCwell - 1].r;
	AnaParamUpdate();
    }
}


/*
 *---------------------------------------------------------------------
 * Newgate_Devtechp --
 *---------------------------------------------------------------------
 */

static void
Newgate_Devtechp(act)
    Analog_32_action *act;
{
    Analog_32_action Newact;
    char Newout[256];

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
Log_DEVTECHP_initlib_32(act)
    Analog_32_action *act;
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
