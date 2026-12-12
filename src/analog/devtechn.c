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


#include "devtechn.h"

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
 * initlib_Devtechn --
 *
 * Installation Procedure
 *---------------------------------------------------------------------
 */

static void
initlib_Devtechn(Analog_32_action *act)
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
 * Reload_Devtechn --
 *---------------------------------------------------------------------
 */

static void
Reload_Devtechn(Analog_32_action *act)
{
    log_grec *inst;


    inst = act->inst;

    strcpy(inst->attr[N_process].c, AnaGenFab.process);
    inst->attr[N_process].blnk = false;
    inst->attr[N_process].changed = true;

    inst->attr[N_Tox].r = AnaNFab.Tox;
    inst->attr[N_Tox].blnk = false;
    inst->attr[N_Tox].changed = true;

    inst->attr[N_Cox].r = AnaNFab.Cox;
    inst->attr[N_Cox].blnk = false;
    inst->attr[N_Cox].changed = true;

    inst->attr[N_mu0].r = AnaNFab.mu0;
    inst->attr[N_mu0].blnk = false;
    inst->attr[N_mu0].changed = true;

    inst->attr[N_mu].r = AnaNFab.mu;
    inst->attr[N_mu].blnk = false;
    inst->attr[N_mu].changed = true;

    inst->attr[N_Na].r = AnaNFab.Na;
    inst->attr[N_Na].blnk = false;
    inst->attr[N_Na].changed = true;

    inst->attr[N_del_NaS].r = AnaNFab.del_NaS;
    inst->attr[N_del_NaS].blnk = false;
    inst->attr[N_del_NaS].changed = true;

    inst->attr[N_psi].r = AnaNFab.psi;
    inst->attr[N_psi].blnk = false;
    inst->attr[N_psi].changed = true;

    inst->attr[N_lambda].r = AnaGenFab.lambda;
    inst->attr[N_lambda].blnk = false;
    inst->attr[N_lambda].changed = true;

    inst->attr[N_Early_s].r = AnaNFab.Early_s;
    inst->attr[N_Early_s].blnk = false;
    inst->attr[N_Early_s].changed = true;

    inst->attr[N_L_0].r = AnaNFab.L_0;
    inst->attr[N_L_0].blnk = false;
    inst->attr[N_L_0].changed = true;

    inst->attr[N_deltaW].r = AnaNFab.deltaW;
    inst->attr[N_deltaW].blnk = false;
    inst->attr[N_deltaW].changed = true;

    inst->attr[N_deltaL].r = AnaNFab.deltaL;
    inst->attr[N_deltaL].blnk = false;
    inst->attr[N_deltaL].changed = true;

    inst->attr[N_aCactive].r = AnaNFab.aCactive;
    inst->attr[N_aCactive].blnk = false;
    inst->attr[N_aCactive].changed = true;

    inst->attr[N_linCgs].r = AnaNFab.linCgs;
    inst->attr[N_linCgs].blnk = false;
    inst->attr[N_linCgs].changed = true;

    inst->attr[N_aCgw].r = AnaNFab.aCgw;
    inst->attr[N_aCgw].blnk = false;
    inst->attr[N_aCgw].changed = true;

    inst->attr[N_aCwell].r = AnaNFab.aCwell;
    inst->attr[N_aCwell].blnk = false;
    inst->attr[N_aCwell].changed = true;
}

/*
 *---------------------------------------------------------------------
 * Attr_Devtechn --
 *---------------------------------------------------------------------
 */

static void
Attr_Devtechn(Analog_32_action *act)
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
	    if (inst->attr[Attrnum].r > AnaMaxNFab.Tox ||
		inst->attr[Attrnum].r < AnaMinNFab.Tox ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaNFab.Tox = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechn(act);
	    }
	    break;

	case N_mu0:
	    if (inst->attr[Attrnum].r > AnaMaxNFab.mu0 ||
		inst->attr[Attrnum].r < AnaMinNFab.mu0 ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaNFab.mu0 = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechn(act);
	    }
	    break;

	case N_Na:
	    if (inst->attr[Attrnum].r > AnaMaxNFab.Na ||
		inst->attr[Attrnum].r < AnaMinNFab.Na ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaNFab.Na = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechn(act);
	    }
	    break;

	case N_del_NaS:
	    if (inst->attr[Attrnum].r > AnaMaxNFab.del_NaS ||
		inst->attr[Attrnum].r < AnaMinNFab.del_NaS ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaNFab.del_NaS = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechn(act);
	    }
	    break;

	case N_psi:
	    if (inst->attr[Attrnum].r > AnaMaxNFab.psi ||
		inst->attr[Attrnum].r < AnaMinNFab.psi ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaNFab.psi = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechn(act);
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
		Reload_Devtechn(act);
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
		Reload_Devtechn(act);
	    }
	    break;

	case N_Early_s:
	    if (inst->attr[Attrnum].r > AnaMaxNFab.Early_s ||
		inst->attr[Attrnum].r < AnaMinNFab.Early_s ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaNFab.Early_s = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechn(act);
	    }
	    break;

	case N_L_0:
	    if (inst->attr[Attrnum].r > AnaMaxNFab.L_0 ||
		inst->attr[Attrnum].r < AnaMinNFab.L_0 ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaNFab.L_0 = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechn(act);
	    }
	    break;

	case N_deltaW:
	    if (inst->attr[Attrnum].r > AnaMaxNFab.deltaW ||
		inst->attr[Attrnum].r < AnaMinNFab.deltaW ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaNFab.deltaW = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechn(act);
	    }
	    break;

	case N_deltaL:
	    if (inst->attr[Attrnum].r > AnaMaxNFab.deltaL ||
		inst->attr[Attrnum].r < AnaMinNFab.deltaL ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaNFab.deltaL = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechn(act);
	    }
	    break;

	case N_aCactive:
	    if (inst->attr[Attrnum].r > AnaMaxNFab.aCactive ||
		inst->attr[Attrnum].r < AnaMinNFab.aCactive ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaNFab.aCactive = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechn(act);
	    }
	    break;

	case N_linCgs:
	    if (inst->attr[Attrnum].r > AnaMaxNFab.linCgs ||
		inst->attr[Attrnum].r < AnaMinNFab.linCgs ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaNFab.linCgs = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechn(act);
	    }
	    break;

	case N_aCgw:
	    if (inst->attr[Attrnum].r > AnaMaxNFab.aCgw ||
		inst->attr[Attrnum].r < AnaMinNFab.aCgw ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaNFab.aCgw = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechn(act);
	    }
	    break;

	case N_aCwell:
	    if (inst->attr[Attrnum].r > AnaMaxNFab.aCwell ||
		inst->attr[Attrnum].r < AnaMinNFab.aCwell ||
		inst->attr[Attrnum].blnk)
		act->ok = false;
	    else
	    {
		AnaChangedP = true;
		AnaNFab.aCwell = inst->attr[Attrnum].r;
		AnaParamUpdate();
		Reload_Devtechn(act);
	    }
	    break;
    }
}

/*
 *---------------------------------------------------------------------
 * Openconfig_Devtechn --
 *---------------------------------------------------------------------
 */

static void
Openconfig_Devtechn(Analog_32_action *act)
{
    if (!act->ok)
	return;
    Reload_Devtechn(act);
}

/*
 *---------------------------------------------------------------------
 * Readgate_Devtechn --
 *---------------------------------------------------------------------
 */

static void
Readgate_Devtechn(Analog_32_action *act)
{
    log_grec *inst;

    inst = act->inst;
    if (AnaOldmodel && !inst->attr[0].blnk)
    {
	AnaChangedP = true;
	AnaNFab.Tox = inst->attr[N_Tox].r;
	AnaNFab.Cox = inst->attr[N_Cox].r;
	AnaNFab.mu0 = inst->attr[N_mu0].r;
	AnaNFab.mu = inst->attr[N_mu].r;
	AnaNFab.Na = inst->attr[N_Na].r;
	AnaNFab.del_NaS = inst->attr[N_del_NaS].r;
	AnaNFab.psi = inst->attr[N_psi].r;
	AnaGenFab.lambda = inst->attr[N_lambda].r;
	strcpy(AnaGenFab.process, inst->attr[N_process].c);
	AnaNFab.Early_s = inst->attr[N_Early_s].r;
	AnaNFab.L_0 = inst->attr[N_L_0].r;
	AnaNFab.deltaW = inst->attr[N_deltaW].r;
	AnaNFab.deltaL = inst->attr[N_deltaL].r;
	AnaNFab.aCactive = inst->attr[N_aCactive].r;
	AnaNFab.linCgs = inst->attr[N_linCgs].r;
	AnaNFab.aCgw = inst->attr[N_aCgw].r;
	AnaNFab.aCwell = inst->attr[N_aCwell].r;
	AnaParamUpdate();
    }
}


/*
 *---------------------------------------------------------------------
 * Newgate_Devtechn --
 *---------------------------------------------------------------------
 */

static void
Newgate_Devtechn(Analog_32_action *act)
{
    Analog_32_action Newact;

    Newact.inst = act->inst;
    Newact.ok = true;
    Openconfig_Devtechn(&Newact);
}


/*==========================================================================*/
/*                 Library Listing For Cell Devtechn                        */
/*==========================================================================*/

/*
 *---------------------------------------------------------------------
 * Log_DEVTECHN_initlib_32 --
 *---------------------------------------------------------------------
 */

void
Log_DEVTECHN_initlib_32(Analog_32_action *act)
{
    /*Body of procedure*/


    switch (act->action)
    {
	case Analog_act_newkind:
	    initlib_Devtechn(act);
	    break;

	case Analog_act_attrchange:
	    Attr_Devtechn(act);
	    break;

	case Analog_act_openconfig:
	    Openconfig_Devtechn(act);
	    break;

	case Analog_act_readgate:
	    Readgate_Devtechn(act);
	    break;

	case Analog_act_newgate:
	    Newgate_Devtechn(act);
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
