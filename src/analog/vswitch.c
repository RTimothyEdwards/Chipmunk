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
/* From input file "vtools.text" */


#include <p2c/p2c.h>


#define VSWITCH_G
#include "vswitch.h"


/*For Attributes*/

#define N_Res 1
#define N_Type 2
#define N_bVinit 3
#define N_bVpulse 4
#define N_bRise 5
#define N_bFall 6
#define N_bState 7
#define N_mVinit 8
#define N_mVpulse 9
#define N_mRise 10
#define N_mFall 11
#define N_mWidth 12
#define Cstart 13

#define Bistable 0
#define Monostable 1
#define Off 0
#define On 1

#define Gatename "Voltage Source Switch"


typedef struct VswitchConst
{
    double Conductance;
    boolean State, OldState, NewState;
    double Time;
    boolean Limit, OldLimit, NewLimit;
    double OldVideal, NewVideal, Videal, Reset_Time, Reset_Videal;
    boolean Reset_State;
} VswitchConst;


typedef struct ICVswitch
{
    double ICRes;     /*Default 50ohm*/
    long ICType;      /*Default 0*/
    double ICbVinit;  /*Default 0*/
    double ICbVpulse; /*Default Vdd*/
    double ICbRise;   /*Default Dtmax*/
    double ICbFall;   /*Default Dtmax*/
    long ICbState;    /*Default 0*/
    double ICmVinit;  /*Default 0*/
    double ICmVpulse; /*Default Vdd*/
    double ICmRise;   /*Default Dtmax*/
    double ICmFall;   /*Default Dtmax*/
    double ICmWidth;  /*Default 5*Dtmax*/
} ICVswitch;


/*
 *---------------------------------------------------------------------
 * Vswitchfill --
 *---------------------------------------------------------------------
 */

static void
Vswitchfill(Inst, State, Erase)
    log_grec *Inst;
    boolean State, Erase;
{
    short LLx, LLy, URx, URy;

    (*AnaLogglobals->hook.hidecursor)();
    LLx = -17;
    LLy = 2;
    URx = -13;
    URy = -2;
    (*AnaLogglobals->hook.xform)(Inst, &LLx, &LLy);
    (*AnaLogglobals->hook.xform)(Inst, &URx, &URy);
    if (Erase)
	m_color((long)AnaLogglobals->color.backgr);
    else
    {
	if (State)
	    m_color((long)AnaColormap.C_Switchon);
	else
	    m_color((long)AnaColormap.C_Switchoff);
    }
    m_fillrect((long)LLx, (long)LLy, (long)URx, (long)URy);
    (*AnaLogglobals->hook.unhidecursor)();
}

/*
 *---------------------------------------------------------------------
 * Limitfill --
 *---------------------------------------------------------------------
 */

static void
Limitfill(Inst, Limitflag, Erase)
    log_grec *Inst;
    boolean Limitflag, Erase;
{
    short LLx, LLy, URx, URy;

    (*AnaLogglobals->hook.hidecursor)();
    LLx = -2;
    LLy = 2;
    URx = 2;
    URy = -2;
    (*AnaLogglobals->hook.xform)(Inst, &LLx, &LLy);
    (*AnaLogglobals->hook.xform)(Inst, &URx, &URy);
    if (Erase)
	m_color((long)AnaLogglobals->color.backgr);
    else
    {
	if (Limitflag)
	    m_color((long)AnaColormap.C_Limiton);
	else
	    m_color((long)AnaLogglobals->color.backgr);
    }
    m_fillrect((long)LLx, (long)LLy, (long)URx, (long)URy);
    (*AnaLogglobals->hook.unhidecursor)();
}


/*
 *---------------------------------------------------------------------
 * Bistablemaker --
 *---------------------------------------------------------------------
 */

static double
Bistablemaker(Inst, time, State, Ex, OldVideal)
    log_grec *Inst;
    double time;
    boolean State, Ex;
    double OldVideal;
{
    double Newtime, Ratio;

    if (Ex)
	Newtime = AnaAccum + AnaDt - time;
    else
	Newtime = AnaAccum + AnaDtlast - time;
    if (State)
    {
	if (Newtime >= Inst->attr[N_bRise - 1].r)
	    return (Inst->attr[N_bVpulse - 1].r);
	else
	{
	    Ratio = Newtime / Inst->attr[N_bRise - 1].r;
	    return (Ratio * Inst->attr[N_bVpulse - 1].r +
		    (1 - Ratio) * OldVideal);
	}
    }
    else
    {
	if (Newtime >= Inst->attr[N_bFall - 1].r)
	    return (Inst->attr[N_bVinit - 1].r);
	else
	{
	    Ratio = Newtime / Inst->attr[N_bFall - 1].r;
	    return (Ratio * Inst->attr[N_bVinit - 1].r +
		    (1 - Ratio) * OldVideal);
	}
    }
}


/*
 *---------------------------------------------------------------------
 * Monostablemaker --
 *---------------------------------------------------------------------
 */

static double
Monostablemaker(Inst, time, State, Ex, OldVideal)
    log_grec *Inst;
    double time;
    boolean State, Ex;
    double OldVideal;
{
    double Newtime, Ratio;

    if (State)
    {
	if (Ex)
	    Newtime = AnaAccum + AnaDt - time;
	else
	    Newtime = AnaAccum + AnaDtlast - time;
	if (Newtime < Inst->attr[N_mRise - 1].r)
	{
	    Ratio = Newtime / Inst->attr[N_mRise - 1].r;
	    return (Ratio * Inst->attr[N_mVpulse - 1].r +
		    (1 - Ratio) * OldVideal);
	}
	else
	{
	    Newtime -= Inst->attr[N_mRise - 1].r;
	    if (Newtime < Inst->attr[N_mWidth - 1].r)
		return (Inst->attr[N_mVpulse - 1].r);
	    else
	    {
		Newtime -= Inst->attr[N_mWidth - 1].r;
		if (Newtime < Inst->attr[N_mFall - 1].r)
		{
		    Ratio = Newtime / Inst->attr[N_mFall - 1].r;
		    return (Ratio * Inst->attr[N_mVinit - 1].r +
			    (1 - Ratio) * Inst->attr[N_mVpulse - 1].r);
		}
		else
		    return (Inst->attr[N_mVinit - 1].r);
	    }
	}
    }
    else
	return (Inst->attr[N_mVinit - 1].r);
}


/*
 *---------------------------------------------------------------------
 * Ex_Vswitch --
 *
 * Procedure To Simulate Cell In Algorithm
 *---------------------------------------------------------------------
 */

static void
Ex_Vswitch(act)
    Analog_32_action *act;
{
    double MinI1, dI1dV1;
    AnaExt_rec *Pin1Ptr;
    long Pin1;
    double VPin1;
    VswitchConst *VswitchVar;
    Anainstlist *A_Gate;
    double Fout;
    log_grec *inst;
    AnaMatRec *mat;

    inst = act->inst;
    A_Gate = (Anainstlist *)inst->info;
    VswitchVar = (VswitchConst *)A_Gate->InstVar;
    Pin1Ptr = (AnaExt_rec *)inst->pin[0]->info;
    Pin1 = Pin1Ptr->nodenum;
    VPin1 = Pin1Ptr->last; /*Use with statement to get to internal variables*/
    switch (inst->attr[N_Type - 1].nv)
    {
	case Bistable:
	    Fout = Bistablemaker(act->inst, VswitchVar->Time, VswitchVar->State,
				 true, VswitchVar->OldVideal);
	    break;

	case Monostable:
	    Fout = Monostablemaker(act->inst, VswitchVar->Time,
				   VswitchVar->State, true,
				   VswitchVar->OldVideal);
	    break;
    }
    VswitchVar->NewVideal = Fout;
    MinI1 = VswitchVar->Conductance * (Fout - VPin1);
    dI1dV1 = VswitchVar->Conductance;
    mat = AnaSystem;
    mat->Mat[Pin1][AnaSysCol] += MinI1;
    mat->Mat[Pin1][Pin1] += dI1dV1;
    mat->MatNZ[Pin1][AnaSysCol] = true;
    mat->MatNZ[Pin1][Pin1] = true;
    AnaCapex(act->inst);
} /*Ex_Vswitch*/


/*
 *---------------------------------------------------------------------
 * Iin_Vswitch --
 *
 * Procedure To Supply Current  Out of a Cell To Current Meters
 *---------------------------------------------------------------------
 */

static void
Iin_Vswitch(act)
    Analog_32_action *act;
{
    AnaExt_rec *Pin1Ptr;
    double VPin1;
    VswitchConst *VswitchVar;
    Anainstlist *A_Gate;
    double Fout;
    log_grec *gate;

    gate = act->inst;
    A_Gate = (Anainstlist *)gate->info;
    VswitchVar = (VswitchConst *)A_Gate->InstVar;
    Pin1Ptr = (AnaExt_rec *)gate->pin[0]->info;
    VPin1 = Pin1Ptr->now;
    switch (act->pin)
    {
	case 1:
	    gate = act->inst;
	    switch (gate->attr[N_Type - 1].nv)
	    {
		case Bistable:
		    Fout = Bistablemaker(act->inst, VswitchVar->Time,
					 VswitchVar->State, false,
					 VswitchVar->OldVideal);
		    break;

		case Monostable:
		    Fout = Monostablemaker(act->inst, VswitchVar->Time,
					   VswitchVar->State, false,
					   VswitchVar->OldVideal);
		    break;
	    }
	    act->Iin = VswitchVar->Conductance * (VPin1 - Fout) + act->Iin;
	    AnaCapIin(act);
	    break;

	default:
	    printf("Data Structure Corruption\n");
	    _Escape(1002);
	    break;
    }
} /*Iin_Vswitch*/


/*
 *---------------------------------------------------------------------
 * GetCnf_Vswitch --
 *---------------------------------------------------------------------
 */

static void
GetCnf_Vswitch(NewIC)
    ICVswitch *NewIC;
{
    boolean Found;
    char Arg[256], Keyword[256];
    long Dummy;
    char *STR1;

    do
    {
	AnaGetcommand("VSWITCH", Arg, &Found);
	if (Found)
	{
	    (*AnaLogglobals->hook.getword)(Arg, Keyword);
	    if (!strcmp(Keyword, "RES"))
	    {
		TRY(try1);
		    NewIC->ICRes = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try1);
		    NewIC->ICRes = 50.0;
		ENDTRY(try1);
	    }
	    if (!strcmp(Keyword, "TYPE"))
	    {
		(*AnaLogglobals->hook.getword)(Arg, Keyword);
		if (!strcmp(Keyword, "MONOSTABLE"))
		    NewIC->ICType = 1;
		else
		    NewIC->ICType = 0;
	    }
	    if (!strcmp(Keyword, "BISTABLE"))
	    {
		(*AnaLogglobals->hook.getword)(Arg, Keyword);
		if (!strcmp(Keyword, "VINIT"))
		{
		    TRY(try2);
			NewIC->ICbVinit = strtod(Arg, &STR1);
			Dummy = STR1 - Arg + 1;
		    RECOVER(try2);
			NewIC->ICbVinit = 0.0;
		    ENDTRY(try2);
		}
		if (!strcmp(Keyword, "VPULSE"))
		{
		    TRY(try3);
			NewIC->ICbVpulse = strtod(Arg, &STR1);
			Dummy = STR1 - Arg + 1;
		    RECOVER(try3);
			NewIC->ICbVpulse = AnaVdd;
		    ENDTRY(try3);
		}
		if (!strcmp(Keyword, "RISE"))
		{
		    TRY(try4);
			NewIC->ICbRise = strtod(Arg, &STR1);
			Dummy = STR1 - Arg + 1;
		    RECOVER(try4);
			NewIC->ICbRise = 3 * AnaDtmax;
		    ENDTRY(try4);
		}
		if (!strcmp(Keyword, "FALL"))
		{
		    TRY(try5);
			NewIC->ICbFall = strtod(Arg, &STR1);
			Dummy = STR1 - Arg + 1;
		    RECOVER(try5);
			NewIC->ICbFall = 3 * AnaDtmax;
		    ENDTRY(try5);
		}
		if (!strcmp(Keyword, "STATE"))
		{
		    (*AnaLogglobals->hook.getword)(Arg, Keyword);
		    if (!strcmp(Keyword, "ON"))
			NewIC->ICbState = On;
		    else
			NewIC->ICbState = Off;
		}
	    }
	    if (!strcmp(Keyword, "MONOSTABLE"))
	    {
		(*AnaLogglobals->hook.getword)(Arg, Keyword);
		if (!strcmp(Keyword, "VINIT"))
		{
		    TRY(try6);
			NewIC->ICmVinit = strtod(Arg, &STR1);
			Dummy = STR1 - Arg + 1;
		    RECOVER(try6);
			NewIC->ICmVinit = 0.0;
		    ENDTRY(try6);
		}
		if (!strcmp(Keyword, "VPULSE"))
		{
		    TRY(try7);
			NewIC->ICmVpulse = strtod(Arg, &STR1);
			Dummy = STR1 - Arg + 1;
		    RECOVER(try7);
			NewIC->ICmVpulse = AnaVdd;
		    ENDTRY(try7);
		}
		if (!strcmp(Keyword, "RISE"))
		{
		    TRY(try8);
			NewIC->ICmRise = strtod(Arg, &STR1);
			Dummy = STR1 - Arg + 1;
		    RECOVER(try8);
			NewIC->ICmRise = 3 * AnaDtmax;
		    ENDTRY(try8);
		}
		if (!strcmp(Keyword, "FALL"))
		{
		    TRY(try9);
			NewIC->ICmFall = strtod(Arg, &STR1);
			Dummy = STR1 - Arg + 1;
		    RECOVER(try9);
			NewIC->ICmFall = 3 * AnaDtmax;
		    ENDTRY(try9);
		}
		if (!strcmp(Keyword, "WIDTH"))
		{
		    TRY(try10);
			NewIC->ICmWidth = strtod(Arg, &STR1);
			Dummy = STR1 - Arg + 1;
		    RECOVER(try10);
			NewIC->ICmWidth = 6 * AnaDtmax;
		    ENDTRY(try10);
		}
	    }
	}
    } while (Found);
}


/*
 *---------------------------------------------------------------------
 * initlib_Vswitch --
 *
 * Installation Procedure
 *---------------------------------------------------------------------
 */

static void
initlib_Vswitch(act)
    Analog_32_action *act;
{
    AnaCell_rec *NewCell;
    ICVswitch *NewIC;

    NewCell = NULL;
    NewCell = (AnaCell_rec *)Malloc(sizeof(AnaCell_rec));
    NewCell->simulatable = true;
    NewCell->intr_cell = 0;
    NewCell->phase = Anacomplex;
    NewCell->plist_cell =
	    (Anapinrec *)Malloc(sizeof(Anapinrec) * act->kind->numpins);
    NewCell->plist_cell[0].standalone = false;
    NewCell->plist_cell[0].active = true;
    NewIC = (ICVswitch *)Malloc(sizeof(ICVswitch));
    NewIC->ICRes = 50.0;
    NewIC->ICType = 0;
    NewIC->ICbVinit = 0.0;
    NewIC->ICbVpulse = AnaVdd;
    NewIC->ICbRise = 3 * AnaDtmax;
    NewIC->ICbFall = 3 * AnaDtmax;
    NewIC->ICbState = Off;
    NewIC->ICmVinit = 0.0;
    NewIC->ICmVpulse = AnaVdd;
    NewIC->ICmRise = 3 * AnaDtmax;
    NewIC->ICmFall = 3 * AnaDtmax;
    NewIC->ICmWidth = 6 * AnaDtmax;
    GetCnf_Vswitch(NewIC);
    NewCell->Ainfo = (void *)NewIC;
    act->kind->info = (void *)NewCell;
} /*Vswitch_Initlib*/


/*
 *---------------------------------------------------------------------
 * ResetInit_Vswitch --
 *---------------------------------------------------------------------
 */

static void
ResetInit_Vswitch(act)
    Analog_32_action *act;
{
    VswitchConst *VswitchVar;
    Anainstlist *A_Gate;
    log_grec *inst;

    A_Gate = (Anainstlist *)act->inst->info;
    VswitchVar = (VswitchConst *)A_Gate->InstVar;
    inst = act->inst;
    VswitchVar->Reset_Time = -1e20;
    if (inst->attr[N_Type - 1].nv != Bistable)
    {
	VswitchVar->Reset_Videal = inst->attr[N_mVinit - 1].r;
	VswitchVar->Reset_State = false;
	return;
    }
    if (inst->attr[N_bState - 1].nv == Off)
    {
	VswitchVar->Reset_Videal = inst->attr[N_bVinit - 1].r;
	VswitchVar->Reset_State = false;
    }
    else
    {
	VswitchVar->Reset_Videal = inst->attr[N_bVpulse - 1].r;
	VswitchVar->Reset_State = true;
    }
}


/*
 *---------------------------------------------------------------------
 * Vswitchcheck --
 *---------------------------------------------------------------------
 */

static boolean
Vswitchcheck(Inst, Attrnum, act)
    log_grec *Inst;
    long Attrnum;
    Analog_32_action *act;
{
    boolean Result;
    VswitchConst *VswitchVar;
    Anainstlist *A_Gate;

    Result = true;
    A_Gate = (Anainstlist *)Inst->info;
    VswitchVar = (VswitchConst *)A_Gate->InstVar;
    switch (Attrnum)
    {
	case N_Type:
	    if (Inst->attr[Attrnum - 1].blnk)
		Result = false;
	    else
	    {
		if (Inst->attr[N_Type - 1].nv == Bistable)
		{
		    if (Inst->attr[N_bState - 1].nv == Off)
			VswitchVar->State = false;
		    else
			VswitchVar->State = true;
		    VswitchVar->OldVideal = VswitchVar->Videal;
		}
		else
		{
		    VswitchVar->OldVideal = Inst->attr[N_mVinit - 1].r;
		    VswitchVar->Videal = VswitchVar->OldVideal;
		    VswitchVar->State = false;
		}
		VswitchVar->Time = AnaAccum;
		Vswitchfill(act->inst, VswitchVar->State, false);
		ResetInit_Vswitch(act);
	    }
	    break;

	case N_Res:
	    if (Inst->attr[Attrnum - 1].r <= 0 ||
		Inst->attr[Attrnum - 1].r > AnaResTooBig ||
		Inst->attr[Attrnum - 1].blnk)
		Result = false;
	    else
		VswitchVar->Conductance = 1 / Inst->attr[Attrnum - 1].r;
	    break;

	case N_bVinit:
	case N_bVpulse:
	case N_mVinit:
	case N_mVpulse:
	    if (Inst->attr[Attrnum - 1].r < AnaLowest ||
		Inst->attr[Attrnum - 1].blnk ||
		Inst->attr[Attrnum - 1].r > AnaHighest)
		Result = false;
	    break;

	case N_bRise:
	case N_bFall:
	case N_mRise:
	case N_mFall:
	case N_mWidth:
	    if (Inst->attr[Attrnum - 1].r <= 0 ||
		Inst->attr[Attrnum - 1].blnk ||
		Inst->attr[Attrnum - 1].r > AnaTimeTooBig)
		Result = false;
	    break;

	case N_bState:
	    if (VswitchVar->Reset_Time == -1e20)
		ResetInit_Vswitch(act);
	    break;
    }
    return Result;
}


/*
 *---------------------------------------------------------------------
 * Attr_Vswitch --
 *---------------------------------------------------------------------
 */

static void
Attr_Vswitch(act)
    Analog_32_action *act;
{
    long Attrnum;

    Attrnum = act->pin;
    if (Attrnum >= Cstart && Attrnum <= Cstart + 2)
	AnaCapattrinsert((long)Cstart, Attrnum, act->inst, &act->ok);
    else
	act->ok = Vswitchcheck(act->inst, Attrnum, act);
}


/*
 *---------------------------------------------------------------------
 * Newgate_Vswitch --
 *---------------------------------------------------------------------
 */

static void
Newgate_Vswitch(act)
    Analog_32_action *act;
{
    VswitchConst *VswitchVar;
    Anainstlist *A_Gate;
    AnaCell_rec *Cellptr;
    ICVswitch *ICptr;
    long Index;
    log_grec *inst;

    Cellptr = (AnaCell_rec *)act->inst->kind->info;
    ICptr = (ICVswitch *)Cellptr->Ainfo;
    VswitchVar = (VswitchConst *)Malloc(sizeof(VswitchConst));
    A_Gate = (Anainstlist *)act->inst->info;
    A_Gate->InstVar = (void *)VswitchVar;
    ResetInit_Vswitch(act);
    VswitchVar->Conductance = 1 / ICptr->ICRes;
    VswitchVar->Limit = false;
    VswitchVar->OldLimit = false;
    VswitchVar->NewLimit = false;
    VswitchVar->State = VswitchVar->Reset_State;
    VswitchVar->Time = VswitchVar->Reset_Time;
    VswitchVar->OldVideal = VswitchVar->Reset_Videal;
    VswitchVar->Videal = VswitchVar->OldVideal;
    AnaCapInit(act->inst);
    inst = act->inst;
    inst->attr[N_Res - 1].r = ICptr->ICRes;
    inst->attr[N_Type - 1].nv = ICptr->ICType;
    inst->attr[N_bVinit - 1].r = ICptr->ICbVinit;
    inst->attr[N_bVpulse - 1].r = ICptr->ICbVpulse;
    inst->attr[N_mVinit - 1].r = ICptr->ICmVinit;
    inst->attr[N_mVpulse - 1].r = ICptr->ICmVpulse;
    inst->attr[N_bRise - 1].r = ICptr->ICbRise;
    inst->attr[N_bFall - 1].r = ICptr->ICbFall;
    inst->attr[N_mRise - 1].r = ICptr->ICmRise;
    inst->attr[N_bState - 1].nv = ICptr->ICbState;
    inst->attr[N_mFall - 1].r = ICptr->ICmFall;
    inst->attr[N_mWidth - 1].r = ICptr->ICmWidth;
    for (Index = 0; Index <= Cstart - 2; Index++)
    {
	inst->attr[Index].blnk = false;
	inst->attr[Index].changed = true;
    }
}

/*
 *---------------------------------------------------------------------
 * Copygate_Vswitch --
 *---------------------------------------------------------------------
 */

static void
Copygate_Vswitch(act)
    Analog_32_action *act;
{
    VswitchConst *VswitchVar, *Old_Vswitchvar;
    Anainstlist *A_Gate, *A_Oldgate;

    A_Oldgate = (Anainstlist *)AnaLogglobals->actgate2->info;
    Old_Vswitchvar = (VswitchConst *)A_Oldgate->InstVar;
    VswitchVar = (VswitchConst *)Malloc(sizeof(VswitchConst));
    *VswitchVar = *Old_Vswitchvar;
    A_Gate = (Anainstlist *)act->inst->info;
    A_Gate->InstVar = (void *)VswitchVar;
    AnaCapCopy(act->inst);
}


/*
 *---------------------------------------------------------------------
 * Dispose_Vswitch --
 *---------------------------------------------------------------------
 */

static void
Dispose_Vswitch(act)
    Analog_32_action *act;
{
    VswitchConst *VswitchVar;
    Anainstlist *A_Gate;

    A_Gate = (Anainstlist *)act->inst->info;
    VswitchVar = (VswitchConst *)A_Gate->InstVar;
    Free(VswitchVar);
    AnaCapDispose(act->inst); /*7*/
}

/*
 *---------------------------------------------------------------------
 * Readgate_Vswitch --
 *---------------------------------------------------------------------
 */

static void
Readgate_Vswitch(act)
    Analog_32_action *act;
{
    VswitchConst *VswitchVar;
    Anainstlist *A_Gate;
    log_grec *inst;
    char STR1[256];

    AnaCapattrread((long)Cstart, act->inst); /*Read capacitors*/
    A_Gate = (Anainstlist *)act->inst->info;
    VswitchVar = (VswitchConst *)A_Gate->InstVar;
    inst = act->inst;
    VswitchVar->Conductance = 1 / inst->attr[N_Res - 1].r;
    fscanf(*AnaLogglobals->actfile, "%lg%*[^\n]", &VswitchVar->Time);
    getc(*AnaLogglobals->actfile);
    fscanf(*AnaLogglobals->actfile, " %[a-zA-Z]%*[^\n]", STR1);
    getc(*AnaLogglobals->actfile);
    VswitchVar->State = (*STR1 == 'T' || *STR1 == 't');
    fscanf(*AnaLogglobals->actfile, " %[a-zA-Z]%*[^\n]", STR1);
    getc(*AnaLogglobals->actfile);
    VswitchVar->Limit = (*STR1 == 'T' || *STR1 == 't');
    fscanf(*AnaLogglobals->actfile, "%lg%*[^\n]", &VswitchVar->OldVideal);
    getc(*AnaLogglobals->actfile);
    fscanf(*AnaLogglobals->actfile, "%lg%*[^\n]", &VswitchVar->Reset_Time);
    getc(*AnaLogglobals->actfile);
    fscanf(*AnaLogglobals->actfile, " %[a-zA-Z]%*[^\n]", STR1);
    getc(*AnaLogglobals->actfile);
    VswitchVar->Reset_State = (*STR1 == 'T' || *STR1 == 't');
    fscanf(*AnaLogglobals->actfile, "%lg%*[^\n]", &VswitchVar->Reset_Videal);
    getc(*AnaLogglobals->actfile);
    VswitchVar->Time = AnaAccum - fabs(VswitchVar->Time);
    /*ABS due to -1e20 in old file formats*/
    VswitchVar->Videal = VswitchVar->OldVideal;
}

/*
 *---------------------------------------------------------------------
 * Writegate_Vswitch --
 *---------------------------------------------------------------------
 */

static void
Writegate_Vswitch(act)
    Analog_32_action *act;
{
    VswitchConst *VswitchVar;
    Anainstlist *A_Gate;

    AnaCapattrwrite((long)Cstart, act->inst); /*Write capacitors*/
    A_Gate = (Anainstlist *)act->inst->info;
    VswitchVar = (VswitchConst *)A_Gate->InstVar;
    fprintf(*AnaLogglobals->actfile, "% .5E\n", AnaAccum - VswitchVar->Time);
    fprintf(*AnaLogglobals->actfile, "%s\n",
	    VswitchVar->State ? " TRUE" : "FALSE");
    fprintf(*AnaLogglobals->actfile, "%s\n",
	    VswitchVar->Limit ? " TRUE" : "FALSE");
    fprintf(*AnaLogglobals->actfile, "% .5E\n", VswitchVar->OldVideal);
    fprintf(*AnaLogglobals->actfile, "% .5E\n", VswitchVar->Reset_Time);
    fprintf(*AnaLogglobals->actfile, "%s\n",
	    VswitchVar->Reset_State ? " TRUE" : "FALSE");
    fprintf(*AnaLogglobals->actfile, "% .5E\n", VswitchVar->Reset_Videal);
}


/*
 *---------------------------------------------------------------------
 * Reset_Vswitch --
 *---------------------------------------------------------------------
 */

static void
Reset_Vswitch(act)
    Analog_32_action *act;
{
    VswitchConst *VswitchVar;
    Anainstlist *A_Gate;

    AnaCapReset(act->inst);
    A_Gate = (Anainstlist *)act->inst->info;
    VswitchVar = (VswitchConst *)A_Gate->InstVar;
    VswitchVar->Limit = false;
    VswitchVar->OldLimit = false;
    VswitchVar->NewLimit = false;
    VswitchVar->Time = VswitchVar->Reset_Time;
    VswitchVar->State = VswitchVar->Reset_State;
    VswitchVar->OldVideal = VswitchVar->Reset_Videal;
    VswitchVar->Videal = VswitchVar->Reset_Videal;
    if (AnaLogglobals->showpage == act->page)
    {
	Vswitchfill(act->inst, VswitchVar->State, false);
	Limitfill(act->inst, VswitchVar->Limit, false);
    }
}


/*
 *---------------------------------------------------------------------
 * Set_Vswitch --
 *---------------------------------------------------------------------
 */

static void
Set_Vswitch(act)
    Analog_32_action *act;
{
    VswitchConst *VswitchVar;
    Anainstlist *A_Gate;
    log_grec *inst;

    A_Gate = (Anainstlist *)act->inst->info;
    VswitchVar = (VswitchConst *)A_Gate->InstVar;
    inst = act->inst;
    VswitchVar->Reset_State = VswitchVar->State;
    VswitchVar->Reset_Videal = VswitchVar->OldVideal;
    VswitchVar->Reset_Time = VswitchVar->Time - AnaAccum;
}


/*
 *---------------------------------------------------------------------
 * PreUpdate_Vswitch --
 *---------------------------------------------------------------------
 */

static void
PreUpdate_Vswitch(act)
    Analog_32_action *act;
{
    VswitchConst *VswitchVar;
    Anainstlist *A_Gate;
    AnaExt_rec *Pin1Ptr;
    double VPin1;
    log_grec *inst;

    A_Gate = (Anainstlist *)act->inst->info;
    VswitchVar = (VswitchConst *)A_Gate->InstVar;
    inst = act->inst;
    Pin1Ptr = (AnaExt_rec *)inst->pin[0]->info;
    VPin1 = Pin1Ptr->last;
    VswitchVar->NewLimit = (fabs(VswitchVar->NewVideal - VPin1) > 0.1);
    if (inst->attr[N_Type - 1].nv != Monostable)
	return;
    if (VswitchVar->State &&
	AnaAccum + AnaDtlast >
		inst->attr[N_mRise - 1].r + inst->attr[N_mFall - 1].r +
			inst->attr[N_mWidth - 1].r + VswitchVar->Time)
	VswitchVar->NewState = false;
    else
	VswitchVar->NewState = VswitchVar->State;
}

/*
 *---------------------------------------------------------------------
 * Update_Vswitch --
 *---------------------------------------------------------------------
 */

static void
Update_Vswitch(act)
    Analog_32_action *act;
{
    VswitchConst *VswitchVar;
    Anainstlist *A_Gate;

    AnaCapUpdate(act->inst);
    A_Gate = (Anainstlist *)act->inst->info;
    VswitchVar = (VswitchConst *)A_Gate->InstVar;
    if (act->inst->attr[N_Type - 1].nv == Monostable)
    {
	VswitchVar->OldState = VswitchVar->State;
	VswitchVar->State = VswitchVar->NewState;
    }
    VswitchVar->Videal = VswitchVar->NewVideal;
    VswitchVar->OldLimit = VswitchVar->Limit;
    VswitchVar->Limit = VswitchVar->NewLimit;
}

/*
 *---------------------------------------------------------------------
 * Display_Vswitch --
 *---------------------------------------------------------------------
 */

static void
Display_Vswitch(act)
    Analog_32_action *act;
{
    VswitchConst *VswitchVar;
    Anainstlist *A_Gate;
    log_grec *inst;

    A_Gate = (Anainstlist *)act->inst->info;
    VswitchVar = (VswitchConst *)A_Gate->InstVar;
    inst = act->inst;
    if (AnaLogglobals->showpage != act->page)
	return;
    if (inst->attr[N_Type - 1].nv == Monostable)
    {
	if (VswitchVar->State != VswitchVar->OldState)
	    Vswitchfill(act->inst, VswitchVar->State, false);
    }
    if (VswitchVar->OldLimit != VswitchVar->Limit)
	Limitfill(act->inst, VswitchVar->Limit, false);
}


/*
 *---------------------------------------------------------------------
 * Touch_Vswitch --
 *---------------------------------------------------------------------
 */

static void
Touch_Vswitch(act)
    Analog_32_action *act;
{
    VswitchConst *VswitchVar;
    Anainstlist *A_Gate;
    log_action *act2;
    log_grec *inst;

    act2 = AnaLogglobals;
    inst = act->inst;
    if (act2->actx != -2 && act2->actx != -3 && act2->actx != -4 ||
	act2->acty != 0)
	return;
    A_Gate = (Anainstlist *)act->inst->info;
    VswitchVar = (VswitchConst *)A_Gate->InstVar;
    if (inst->attr[N_Type - 1].nv == Bistable)
    {
	VswitchVar->State = !VswitchVar->State;
	VswitchVar->Time = AnaAccum;
    }
    else
    {
	if (!VswitchVar->State)
	{
	    VswitchVar->State = true;
	    VswitchVar->Time = AnaAccum;
	}
    }
    VswitchVar->OldVideal = VswitchVar->Videal;
    Vswitchfill(act->inst, VswitchVar->State, false);
    act2->actflag = true;
    AnaChanged = true;
}

/*
 *---------------------------------------------------------------------
 * Refresh_Vswitch --
 *---------------------------------------------------------------------
 */

static void
Refresh_Vswitch(act)
    Analog_32_action *act;
{
    VswitchConst *VswitchVar;
    Anainstlist *A_Gate;

    A_Gate = (Anainstlist *)act->inst->info;
    VswitchVar = (VswitchConst *)A_Gate->InstVar;
    Vswitchfill(act->inst, VswitchVar->State, false);
    Limitfill(act->inst, VswitchVar->Limit, false);
}

/*
 *---------------------------------------------------------------------
 * Erase_Vswitch --
 *---------------------------------------------------------------------
 */

static void
Erase_Vswitch(act)
    Analog_32_action *act;
{
    VswitchConst *VswitchVar;
    Anainstlist *A_Gate;

    A_Gate = (Anainstlist *)act->inst->info;
    VswitchVar = (VswitchConst *)A_Gate->InstVar;
    Vswitchfill(act->inst, VswitchVar->State, true);
    Limitfill(act->inst, VswitchVar->Limit, true);
}


/*
 *---------------------------------------------------------------------
 * Probe_Vswitch --
 *---------------------------------------------------------------------
 */

static void
Probe_Vswitch(act)
    Analog_32_action *act;
{
    Anainstlist *A_Gate;
    VswitchConst *VswitchVar;
    AnaExt_rec *Node1Ptr;
    double Node1, Pin1;
    log_grec *inst;
    char STR1[256];
    char STR3[256];

    inst = act->inst;
    A_Gate = (Anainstlist *)inst->info;
    Pin1 = A_Gate->Pininfo[0].Vmem;
    Node1Ptr = (AnaExt_rec *)inst->pin[0]->info;
    Node1 = Node1Ptr->ltimestep;
    AnaScoreboard(Gatename, (long)AnaMessGate1);
    if (Node1 != Pin1 || Node1 == AnaNotyet)
    {
	AnaScoreboard(" <undefined state>", (long)AnaMessGate2);
	AnaScoreboard("$", (long)AnaMessGate3);
	AnaScoreboard("$", (long)AnaMessGate4);
	return;
    }
    A_Gate = (Anainstlist *)act->inst->info;
    VswitchVar = (VswitchConst *)A_Gate->InstVar;
    if (inst->attr[N_Type - 1].nv == Bistable)
    {
	if (VswitchVar->State)
	    AnaScoreboard("Bistable - On", (long)AnaMessGate2);
	else
	    AnaScoreboard("Bistable - Off", (long)AnaMessGate2);
    }
    else
    {
	if (VswitchVar->State)
	    AnaScoreboard("Monostable - On", (long)AnaMessGate2);
	else
	    AnaScoreboard("Monostable - Off", (long)AnaMessGate2);
    }
    sprintf(STR3, "V = %s (Ideal)", AnaProbeVoltStr(STR1, VswitchVar->Videal));
    AnaScoreboard(STR3, (long)AnaMessGate3);
    if (VswitchVar->Limit)
	AnaScoreboard("Current limited", (long)AnaMessGate4);
    else
	AnaScoreboard("Full voltage delivered", (long)AnaMessGate4);
}


/*=============================================================================*/
/*                 Library Listing For Cell Vswitch                            */
/*=============================================================================*/


/*
 *---------------------------------------------------------------------
 * Log_vswitch_initlib_32 --
 *---------------------------------------------------------------------
 */

void
Log_vswitch_initlib_32(act)
    Analog_32_action *act;
{
    /*Main Procedure*/

    switch (act->action)
    {
	case Analog_act_newkind:
	    initlib_Vswitch(act);
	    break;

	case Analog_act_ex:
	    Ex_Vswitch(act);
	    break;

	case Analog_act_preupdate:
	    PreUpdate_Vswitch(act);
	    break;

	case Analog_act_update:
	    Update_Vswitch(act);
	    break;

	case Analog_act_display:
	    Display_Vswitch(act);
	    break;

	case Analog_act_pass1:
	    AnaCappass1(act->inst);
	    break;

	case Analog_act_pass2:
	    AnaCappass2(act->inst);
	    break;

	case Analog_act_attrchange:
	    Attr_Vswitch(act);
	    break;

	case Analog_act_reset:
	    Reset_Vswitch(act);
	    break;

	case Analog_act_newgate:
	    Newgate_Vswitch(act);
	    break;

	case Analog_act_copygate:
	    Copygate_Vswitch(act);
	    break;

	case Analog_act_disposegate:
	    Dispose_Vswitch(act);
	    break;

	case Analog_act_openconfig:
	    AnaCapattrload((long)Cstart, act->inst, act->ok);
	    break;

	case Analog_act_readgate:
	    Readgate_Vswitch(act);
	    break;

	case Analog_act_writegate:
	    Writegate_Vswitch(act);
	    break;

	case Analog_act_Iin:
	    Iin_Vswitch(act);
	    break;

	case Analog_act_erase:
	    Erase_Vswitch(act);
	    break;

	case Analog_act_refresh:
	    Refresh_Vswitch(act);
	    break;

	case Analog_act_touch:
	    Touch_Vswitch(act);
	    break;

	case Analog_act_set:
	    Set_Vswitch(act);
	    break;

	case Analog_act_clear:
	    ResetInit_Vswitch(act);
	    break;

	case Analog_act_probe:
	    Probe_Vswitch(act);
	    break;
    }
}

#undef N_Res
#undef N_Type
#undef N_bVinit
#undef N_bVpulse
#undef N_bRise
#undef N_bFall
#undef N_bState
#undef N_mVinit
#undef N_mVpulse
#undef N_mRise
#undef N_mFall
#undef N_mWidth
#undef Cstart
#undef Bistable
#undef Monostable
#undef Off
#undef On
#undef Gatename


/* End. */
