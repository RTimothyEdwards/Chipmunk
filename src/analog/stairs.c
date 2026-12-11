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


#define STAIRS_G
#include "stairs.h"


/*For Attributes*/

#define N_Freeze 1
#define N_Res 2
#define N_Type 3
#define N_tVstart 4
#define N_tVend 5
#define N_tNumsteps 6
#define N_tSteptime 7
#define N_tTrantime 8
#define N_tRdelay 9

#define Cstart 10

#define Gatename "Stairstep Generator"


typedef struct StairsConst
{
    double Conductance, Timez;
    boolean First, Limit, OldLimit, NewLimit;
    double Videal, Reset_Time;
    boolean Reset_First, Reset_Freeze;
} StairsConst;


typedef struct ICStairs
{
    boolean ICFreeze;   /*Default Off*/
    double ICRes;       /*Default 50ohm*/
    long ICType;        /*Default 0*/
    double ICtVstart;   /*Default 0*/
    double ICtVend;     /*Default Vdd*/
    long ICtNumsteps;   /*Default 5*/
    double ICtSteptime; /*Default Dtmax*10*/
    double ICtTrantime; /*Default Dtmax*2*/
    double ICtRdelay;   /*Default 0*/
} ICStairs;


/*
 *---------------------------------------------------------------------
 * Switchfill --
 *---------------------------------------------------------------------
 */

static void
Switchfill(Inst, Erase)
    log_grec *Inst;
    boolean Erase;
{
    short LLx, LLy, URx, URy;

    (*AnaLogglobals->hook.hidecursor)();
    LLx = 6;
    LLy = 1;
    URx = 9;
    URy = 4;
    (*AnaLogglobals->hook.xform)(Inst, &LLx, &LLy);
    (*AnaLogglobals->hook.xform)(Inst, &URx, &URy);
    if (Erase)
	m_color((long)AnaLogglobals->color.backgr);
    else
    {
	if (Inst->attr[N_Freeze - 1].b)
	    m_color((long)AnaColormap.C_Switchoff);
	else
	    m_color((long)AnaColormap.C_Switchon);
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
    LLx = -6;
    LLy = 1;
    URx = -9;
    URy = 4;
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
 * Stairmaker --
 *---------------------------------------------------------------------
 */

static double
Stairmaker(Inst, Ftime, First)
    log_grec *Inst;
    double Ftime;
    boolean First;
{
    double Result;
    boolean Found;
    double Period;
    long Step;
    double Steplength, Vinc;

    Found = false;
    if (First)
    {
	if (Ftime < Inst->attr[N_tRdelay - 1].r)
	{
	    Result = Inst->attr[N_tVstart - 1].r;
	    Found = true;
	}
	else
	    Ftime -= Inst->attr[N_tRdelay - 1].r;
    }
    if (Found)
	return Result;
    if (Inst->attr[N_tNumsteps - 1].i1 == 0)
	Vinc = 0.0;
    else
	Vinc = (Inst->attr[N_tVend - 1].r - Inst->attr[N_tVstart - 1].r) /
	       Inst->attr[N_tNumsteps - 1].i1;
    Steplength = Inst->attr[N_tSteptime - 1].r + Inst->attr[N_tTrantime - 1].r;
    Period = (Inst->attr[N_tNumsteps - 1].i1 + 1) * Steplength;
    if (Ftime > Period)
	Ftime -= Period * (long)(Ftime / Period);
    Step = (long)(Ftime / Steplength);
    Ftime -= Step * Steplength;
    if (Ftime <= Inst->attr[N_tSteptime - 1].r)
	return (Inst->attr[N_tVstart - 1].r + Step * Vinc);
    else
    {
	Ftime -= Inst->attr[N_tSteptime - 1].r;
	if (Step < Inst->attr[N_tNumsteps - 1].i1)
	    return (Ftime / Inst->attr[N_tTrantime - 1].r *
			    (Inst->attr[N_tVstart - 1].r + (Step + 1) * Vinc) +
		    (1 - Ftime / Inst->attr[N_tTrantime - 1].r) *
			    (Inst->attr[N_tVstart - 1].r + Step * Vinc));
	else
	    return (Ftime / Inst->attr[N_tTrantime - 1].r *
			    Inst->attr[N_tVstart - 1].r +
		    (1 - Ftime / Inst->attr[N_tTrantime - 1].r) *
			    (Inst->attr[N_tVstart - 1].r + Step * Vinc));
    }
    return Result;
}


/*
 *---------------------------------------------------------------------
 * Ex_Stairs --
 *
 * Procedure To Simulate Cell In Algorithm
 *---------------------------------------------------------------------
 */

static void
Ex_Stairs(act)
    Analog_32_action *act;
{
    /*Stairserent*/
    double MinI1, MinI2, dI1dV1, dI1dV2, dI2dV1, dI2dV2;
    AnaExt_rec *Pin1Ptr, *Pin2Ptr;
    long Pin1, Pin2;
    double VPin1, VPin2;
    StairsConst *StairsVar;
    Anainstlist *A_Gate;
    double Fout, Ftime;
    log_grec *inst;
    AnaMatRec *mat;

    inst = act->inst;
    A_Gate = (Anainstlist *)inst->info;
    StairsVar = (StairsConst *)A_Gate->InstVar;
    Pin1Ptr = (AnaExt_rec *)inst->pin[0]->info;
    Pin1 = Pin1Ptr->nodenum;
    VPin1 = Pin1Ptr->last;
    Pin2Ptr = (AnaExt_rec *)inst->pin[1]->info;
    Pin2 = Pin2Ptr->nodenum;
    VPin2 = Pin2Ptr->last; /*Use with statement to get to internal variables*/
    if (inst->attr[N_Freeze - 1].b)
	Ftime = StairsVar->Timez;
    else
	Ftime = StairsVar->Timez + AnaDt;
    switch (inst->attr[N_Type - 1].nv)
    {
	case 0:
	    Fout = Stairmaker(act->inst, Ftime, StairsVar->First);
	    break;
    }
    StairsVar->Videal = Fout;
    MinI1 = StairsVar->Conductance * (VPin2 + Fout - VPin1);
    MinI2 = -MinI1;
    dI1dV1 = StairsVar->Conductance;
    dI1dV2 = -StairsVar->Conductance;
    dI2dV1 = -StairsVar->Conductance;
    dI2dV2 = StairsVar->Conductance;
    mat = AnaSystem;
    mat->Mat[Pin1][AnaSysCol] += MinI1;
    mat->Mat[Pin1][Pin1] += dI1dV1;
    mat->Mat[Pin1][Pin2] += dI1dV2;
    mat->Mat[Pin2][AnaSysCol] += MinI2;
    mat->Mat[Pin2][Pin1] += dI2dV1;
    mat->Mat[Pin2][Pin2] += dI2dV2;

    mat->MatNZ[Pin1][AnaSysCol] = true;
    mat->MatNZ[Pin1][Pin1] = true;
    mat->MatNZ[Pin1][Pin2] = true;
    mat->MatNZ[Pin2][AnaSysCol] = true;
    mat->MatNZ[Pin2][Pin1] = true;
    mat->MatNZ[Pin2][Pin2] = true;
    AnaCapex(act->inst);
} /*Ex_Stairs*/


/*
 *---------------------------------------------------------------------
 * Iin_Stairs --
 *
 * Procedure To Supply Current  Out of a Cell To Current Meters
 *---------------------------------------------------------------------
 */

static void
Iin_Stairs(act)
    Analog_32_action *act;
{
    /*Stairserent*/
    AnaExt_rec *Pin1Ptr, *Pin2Ptr;
    double VPin1, Vpin2;
    StairsConst *StairsVar;
    Anainstlist *A_Gate;
    double Fout, Ftime;
    log_grec *gate;

    gate = act->inst;
    A_Gate = (Anainstlist *)gate->info;
    StairsVar = (StairsConst *)A_Gate->InstVar;
    Pin1Ptr = (AnaExt_rec *)gate->pin[0]->info;
    VPin1 = Pin1Ptr->now;
    Pin2Ptr = (AnaExt_rec *)gate->pin[1]->info;
    Vpin2 = Pin2Ptr->now;
    switch (act->pin)
    {
	case 1:
	    gate = act->inst;
	    if (gate->attr[N_Freeze - 1].b)
		Ftime = StairsVar->Timez;
	    else
		Ftime = StairsVar->Timez + AnaDtlast;
	    switch (gate->attr[N_Type - 1].nv)
	    {
		case 0:
		    Fout = Stairmaker(act->inst, Ftime, StairsVar->First);
		    break;
	    }
	    act->Iin =
		    StairsVar->Conductance * (VPin1 - Vpin2 - Fout) + act->Iin;
	    AnaCapIin(act);
	    break;

	case 2:
	    gate = act->inst;
	    if (gate->attr[N_Freeze - 1].b)
		Ftime = StairsVar->Timez;
	    else
		Ftime = StairsVar->Timez + AnaDtlast;
	    switch (gate->attr[N_Type - 1].nv)
	    {
		case 0:
		    Fout = Stairmaker(act->inst, Ftime, StairsVar->First);
		    break;
	    }
	    act->Iin =
		    StairsVar->Conductance * (Vpin2 + Fout - VPin1) + act->Iin;
	    AnaCapIin(act);
	    break;

	default:
	    printf("Data Structure Corruption\n");
	    _Escape(1002);
	    break;
    }
} /*Iin_Stairs*/

/*
 *---------------------------------------------------------------------
 * GetCnf_Stairs --
 *---------------------------------------------------------------------
 */

static void
GetCnf_Stairs(NewIC)
    ICStairs *NewIC;
{
    boolean Found;
    char Arg[256], Keyword[256];
    long Dummy;
    char *STR1;

    do
    {
	AnaGetcommand("STAIRS", Arg, &Found);
	if (Found)
	{
	    (*AnaLogglobals->hook.getword)(Arg, Keyword);
	    if (!strcmp(Keyword, "FREEZE"))
	    {
		(*AnaLogglobals->hook.getword)(Arg, Keyword);
		NewIC->ICFreeze = false;
		if (!strcmp(Keyword, "ON"))
		    NewIC->ICFreeze = true;
	    }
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
		if (!strcmp(Keyword, "STAIRS"))
		    NewIC->ICType = 0;
		else
		    NewIC->ICType = 0;
	    }
	    if (!strcmp(Keyword, "STAIRSTEP"))
	    {
		(*AnaLogglobals->hook.getword)(Arg, Keyword);
		if (!strcmp(Keyword, "VSTART"))
		{
		    TRY(try2);
			NewIC->ICtVstart = strtod(Arg, &STR1);
			Dummy = STR1 - Arg + 1;
		    RECOVER(try2);
			NewIC->ICtVstart = 0.0;
		    ENDTRY(try2);
		}
		if (!strcmp(Keyword, "VEND"))
		{
		    TRY(try3);
			NewIC->ICtVend = strtod(Arg, &STR1);
			Dummy = STR1 - Arg + 1;
		    RECOVER(try3);
			NewIC->ICtVend = AnaVdd;
		    ENDTRY(try3);
		}
		if (!strcmp(Keyword, "NUMSTEPS"))
		{
		    TRY(try4);
			NewIC->ICtNumsteps = strtol(Arg, &STR1, 10);
			Dummy = STR1 - Arg + 1;
		    RECOVER(try4);
			NewIC->ICtNumsteps = 5;
		    ENDTRY(try4);
		}
		if (!strcmp(Keyword, "STEPTIME"))
		{
		    TRY(try5);
			NewIC->ICtSteptime = strtod(Arg, &STR1);
			Dummy = STR1 - Arg + 1;
		    RECOVER(try5);
			NewIC->ICtSteptime = AnaDtmax * 10;
		    ENDTRY(try5);
		}
		if (!strcmp(Keyword, "TRAN"))
		{
		    TRY(try6);
			NewIC->ICtTrantime = strtod(Arg, &STR1);
			Dummy = STR1 - Arg + 1;
		    RECOVER(try6);
			NewIC->ICtTrantime = AnaDtmax * 2;
		    ENDTRY(try6);
		}
		if (!strcmp(Keyword, "RDELAY"))
		{
		    TRY(try7);
			NewIC->ICtRdelay = strtod(Arg, &STR1);
			Dummy = STR1 - Arg + 1;
		    RECOVER(try7);
			NewIC->ICtRdelay = 0.0;
		    ENDTRY(try7);
		}
	    }
	}
    } while (Found);
}


/*
 *---------------------------------------------------------------------
 * initlib_Stairs --
 *
 * Installation Procedure
 *---------------------------------------------------------------------
 */

static void
initlib_Stairs(act)
    Analog_32_action *act;
{
    /*Stairserent*/
    AnaCell_rec *NewCell;
    ICStairs *NewIC;

    NewCell = NULL;
    NewCell = (AnaCell_rec *)Malloc(sizeof(AnaCell_rec));
    NewCell->simulatable = true;
    NewCell->intr_cell = 0;
    NewCell->phase = Anacomplex;
    NewCell->plist_cell =
	    (Anapinrec *)Malloc(sizeof(Anapinrec) * act->kind->numpins);
    NewCell->plist_cell[0].standalone = false;
    NewCell->plist_cell[0].active = true;
    NewCell->plist_cell[1].standalone = false;
    NewCell->plist_cell[1].active = true;
    NewIC = (ICStairs *)Malloc(sizeof(ICStairs));
    NewIC->ICFreeze = false;
    NewIC->ICRes = 50.0;
    NewIC->ICType = 0;
    NewIC->ICtVstart = 0.0;
    NewIC->ICtVend = AnaVdd;
    NewIC->ICtNumsteps = 5;
    NewIC->ICtSteptime = AnaDtmax * 10;
    NewIC->ICtTrantime = AnaDtmax * 2;
    NewIC->ICtRdelay = 0.0;
    GetCnf_Stairs(NewIC);
    NewCell->Ainfo = (void *)NewIC;
    act->kind->info = (void *)NewCell;
} /*Stairs_Initlib*/


/*
 *---------------------------------------------------------------------
 * Stairscheck --
 *---------------------------------------------------------------------
 */

static boolean
Stairscheck(Inst, Attrnum)
    log_grec *Inst;
    long Attrnum;
{
    boolean Result;
    StairsConst *StairsVar;
    Anainstlist *A_Gate;

    Result = true;
    A_Gate = (Anainstlist *)Inst->info;
    StairsVar = (StairsConst *)A_Gate->InstVar;
    switch (Attrnum)
    {
	case N_Freeze:
	    Result = false;
	    break;

	case N_Type:
	    if (Inst->attr[Attrnum - 1].blnk)
		Result = false;
	    break;

	case N_Res:
	    if (Inst->attr[Attrnum - 1].r <= 0 ||
		Inst->attr[Attrnum - 1].r > AnaResTooBig ||
		Inst->attr[Attrnum - 1].blnk)
		Result = false;
	    else
		StairsVar->Conductance = 1 / Inst->attr[Attrnum - 1].r;
	    break;

	case N_tVstart:
	    if (Inst->attr[Attrnum - 1].r < AnaLowest ||
		Inst->attr[Attrnum - 1].r > AnaHighest ||
		Inst->attr[Attrnum - 1].blnk)
		Result = false;
	    break;

	case N_tVend:
	    if (Inst->attr[Attrnum - 1].r < AnaLowest ||
		Inst->attr[Attrnum - 1].r > AnaHighest ||
		Inst->attr[Attrnum - 1].blnk)
		Result = false;
	    break;

	case N_tNumsteps:
	    if (Inst->attr[N_tNumsteps - 1].i1 < 0 ||
		Inst->attr[Attrnum - 1].blnk)
		Result = false;
	    break;

	case N_tSteptime:
	case N_tTrantime:
	case N_tRdelay:
	    if (Inst->attr[Attrnum - 1].r <= 0 ||
		Inst->attr[Attrnum - 1].blnk ||
		Inst->attr[Attrnum - 1].r > AnaTimeTooBig)
		Result = false;
	    break;
    }
    return Result;
}


/*
 *---------------------------------------------------------------------
 * Attr_Stairs --
 *---------------------------------------------------------------------
 */

static void
Attr_Stairs(act)
    Analog_32_action *act;
{
    long Attrnum;

    Attrnum = act->pin;
    if (Attrnum >= Cstart && Attrnum <= Cstart + 5)
	AnaCapattrinsert((long)Cstart, Attrnum, act->inst, &act->ok);
    else
	act->ok = Stairscheck(act->inst, Attrnum);
}


/*
 *---------------------------------------------------------------------
 * Newgate_Stairs --
 *---------------------------------------------------------------------
 */

static void
Newgate_Stairs(act)
    Analog_32_action *act;
{
    StairsConst *StairsVar;
    Anainstlist *A_Gate;
    AnaCell_rec *Cellptr;
    ICStairs *ICptr;
    long Index;
    log_grec *inst;

    Cellptr = (AnaCell_rec *)act->inst->kind->info;
    ICptr = (ICStairs *)Cellptr->Ainfo;
    StairsVar = (StairsConst *)Malloc(sizeof(StairsConst));
    StairsVar->Conductance = 1 / ICptr->ICRes;
    StairsVar->Reset_Time = 0.0;
    StairsVar->Reset_First = true;
    StairsVar->Reset_Freeze = ICptr->ICFreeze;
    StairsVar->Timez = StairsVar->Reset_Time;
    StairsVar->First = StairsVar->Reset_First;
    StairsVar->Limit = false;
    StairsVar->OldLimit = false;
    StairsVar->NewLimit = false;
    A_Gate = (Anainstlist *)act->inst->info;
    A_Gate->InstVar = (void *)StairsVar;
    AnaCapInit(act->inst);
    inst = act->inst;
    inst->attr[N_Freeze - 1].b = ICptr->ICFreeze;
    inst->attr[N_Res - 1].r = ICptr->ICRes;
    inst->attr[N_Type - 1].nv = ICptr->ICType;
    inst->attr[N_tVstart - 1].r = ICptr->ICtVstart;
    inst->attr[N_tVend - 1].r = ICptr->ICtVend;
    inst->attr[N_tNumsteps - 1].i1 = ICptr->ICtNumsteps;
    inst->attr[N_tSteptime - 1].r = ICptr->ICtSteptime;
    inst->attr[N_tTrantime - 1].r = ICptr->ICtTrantime;
    inst->attr[N_tRdelay - 1].r = ICptr->ICtRdelay;
    for (Index = 0; Index <= Cstart - 2; Index++)
    {
	inst->attr[Index].blnk = false;
	inst->attr[Index].changed = true;
    }
}

/*
 *---------------------------------------------------------------------
 * Copygate_Stairs --
 *---------------------------------------------------------------------
 */

static void
Copygate_Stairs(act)
    Analog_32_action *act;
{
    StairsConst *StairsVar, *Old_Stairsvar;
    Anainstlist *A_Gate, *A_Oldgate;

    A_Oldgate = (Anainstlist *)AnaLogglobals->actgate2->info;
    Old_Stairsvar = (StairsConst *)A_Oldgate->InstVar;
    StairsVar = (StairsConst *)Malloc(sizeof(StairsConst));
    *StairsVar = *Old_Stairsvar;
    A_Gate = (Anainstlist *)act->inst->info;
    A_Gate->InstVar = (void *)StairsVar;
    AnaCapCopy(act->inst);
}


/*
 *---------------------------------------------------------------------
 * Dispose_Stairs --
 *---------------------------------------------------------------------
 */

static void
Dispose_Stairs(act)
    Analog_32_action *act;
{
    StairsConst *StairsVar;
    Anainstlist *A_Gate;

    A_Gate = (Anainstlist *)act->inst->info;
    StairsVar = (StairsConst *)A_Gate->InstVar;
    Free(StairsVar);
    AnaCapDispose(act->inst); /*7*/
}

/*
 *---------------------------------------------------------------------
 * Readgate_Stairs --
 *---------------------------------------------------------------------
 */

static void
Readgate_Stairs(act)
    Analog_32_action *act;
{
    StairsConst *StairsVar;
    Anainstlist *A_Gate;
    log_grec *inst;
    char STR1[256];

    AnaCapattrread((long)Cstart, act->inst); /*Read capacitors*/
    A_Gate = (Anainstlist *)act->inst->info;
    StairsVar = (StairsConst *)A_Gate->InstVar;
    inst = act->inst;
    StairsVar->Conductance = 1 / inst->attr[N_Res - 1].r;
    fscanf(*AnaLogglobals->actfile, "%lg%*[^\n]", &StairsVar->Timez);
    getc(*AnaLogglobals->actfile);
    fscanf(*AnaLogglobals->actfile, " %[a-zA-Z]%*[^\n]", STR1);
    getc(*AnaLogglobals->actfile);
    StairsVar->First = (*STR1 == 'T' || *STR1 == 't');
    fscanf(*AnaLogglobals->actfile, " %[a-zA-Z]%*[^\n]", STR1);
    getc(*AnaLogglobals->actfile);
    StairsVar->Limit = (*STR1 == 'T' || *STR1 == 't');
    fscanf(*AnaLogglobals->actfile, "%lg%*[^\n]", &StairsVar->Videal);
    getc(*AnaLogglobals->actfile);
    fscanf(*AnaLogglobals->actfile, "%lg%*[^\n]", &StairsVar->Reset_Time);
    getc(*AnaLogglobals->actfile);
    fscanf(*AnaLogglobals->actfile, " %[a-zA-Z]%*[^\n]", STR1);
    getc(*AnaLogglobals->actfile);
    StairsVar->Reset_First = (*STR1 == 'T' || *STR1 == 't');
    fscanf(*AnaLogglobals->actfile, " %[a-zA-Z]%*[^\n]", STR1);
    getc(*AnaLogglobals->actfile);
    StairsVar->Reset_Freeze = (*STR1 == 'T' || *STR1 == 't');
}

/*
 *---------------------------------------------------------------------
 * Writegate_Stairs --
 *---------------------------------------------------------------------
 */

static void
Writegate_Stairs(act)
    Analog_32_action *act;
{
    StairsConst *StairsVar;
    Anainstlist *A_Gate;

    AnaCapattrwrite((long)Cstart, act->inst); /*Write capacitors*/
    A_Gate = (Anainstlist *)act->inst->info;
    StairsVar = (StairsConst *)A_Gate->InstVar;
    fprintf(*AnaLogglobals->actfile, "% .5E\n", StairsVar->Timez);
    fprintf(*AnaLogglobals->actfile, "%s\n",
	    StairsVar->First ? " TRUE" : "FALSE");
    fprintf(*AnaLogglobals->actfile, "%s\n",
	    StairsVar->Limit ? " TRUE" : "FALSE");
    fprintf(*AnaLogglobals->actfile, "% .5E\n", StairsVar->Videal);
    fprintf(*AnaLogglobals->actfile, "% .5E\n", StairsVar->Reset_Time);
    fprintf(*AnaLogglobals->actfile, "%s\n",
	    StairsVar->Reset_First ? " TRUE" : "FALSE");
    fprintf(*AnaLogglobals->actfile, "%s\n",
	    StairsVar->Reset_Freeze ? " TRUE" : "FALSE");
}


/*
 *---------------------------------------------------------------------
 * Reset_Stairs --
 *---------------------------------------------------------------------
 */

static void
Reset_Stairs(act)
    Analog_32_action *act;
{
    StairsConst *StairsVar;
    Anainstlist *A_Gate;

    AnaCapReset(act->inst);
    A_Gate = (Anainstlist *)act->inst->info;
    StairsVar = (StairsConst *)A_Gate->InstVar;
    StairsVar->Timez = StairsVar->Reset_Time;
    StairsVar->First = StairsVar->Reset_First;
    act->inst->attr[N_Freeze - 1].b = StairsVar->Reset_Freeze;
    StairsVar->Limit = false;
    StairsVar->OldLimit = false;
    StairsVar->NewLimit = false;
    if (AnaLogglobals->showpage == act->page)
    {
	Limitfill(act->inst, StairsVar->Limit, false);
	Switchfill(act->inst, false);
    }
}

/*
 *---------------------------------------------------------------------
 * Set_Stairs --
 *---------------------------------------------------------------------
 */

static void
Set_Stairs(act)
    Analog_32_action *act;
{
    StairsConst *StairsVar;
    Anainstlist *A_Gate;

    A_Gate = (Anainstlist *)act->inst->info;
    StairsVar = (StairsConst *)A_Gate->InstVar;
    StairsVar->Reset_Time = StairsVar->Timez;
    StairsVar->Reset_First = StairsVar->First;
    StairsVar->Reset_Freeze = act->inst->attr[N_Freeze - 1].b;
}

/*
 *---------------------------------------------------------------------
 * Clear_Stairs --
 *---------------------------------------------------------------------
 */

static void
Clear_Stairs(act)
    Analog_32_action *act;
{
    StairsConst *StairsVar;
    Anainstlist *A_Gate;
    AnaCell_rec *Cellptr;
    ICStairs *ICptr;

    A_Gate = (Anainstlist *)act->inst->info;
    StairsVar = (StairsConst *)A_Gate->InstVar;
    Cellptr = (AnaCell_rec *)act->inst->kind->info;
    ICptr = (ICStairs *)Cellptr->Ainfo;
    StairsVar->Reset_Time = 0.0;
    StairsVar->Reset_First = true;
    StairsVar->Reset_Freeze = ICptr->ICFreeze;
}

/*
 *---------------------------------------------------------------------
 * PreUpdate_Stairs --
 *---------------------------------------------------------------------
 */

static void
PreUpdate_Stairs(act)
    Analog_32_action *act;
{
    StairsConst *StairsVar;
    Anainstlist *A_Gate;
    AnaExt_rec *Pin1Ptr, *Pin2Ptr;
    double VPin1, VPin2;
    log_grec *inst;

    A_Gate = (Anainstlist *)act->inst->info;
    StairsVar = (StairsConst *)A_Gate->InstVar;
    inst = act->inst;
    Pin1Ptr = (AnaExt_rec *)inst->pin[0]->info;
    VPin1 = Pin1Ptr->now;
    Pin2Ptr = (AnaExt_rec *)inst->pin[1]->info;
    VPin2 = Pin2Ptr->now;
    StairsVar->NewLimit = (fabs(VPin1 - VPin2 - StairsVar->Videal) > 0.1);
}

/*
 *---------------------------------------------------------------------
 * Update_Stairs --
 *---------------------------------------------------------------------
 */

static void
Update_Stairs(act)
    Analog_32_action *act;
{
    StairsConst *StairsVar;
    Anainstlist *A_Gate;
    log_grec *inst;

    AnaCapUpdate(act->inst);
    A_Gate = (Anainstlist *)act->inst->info;
    StairsVar = (StairsConst *)A_Gate->InstVar;
    inst = act->inst;
    StairsVar->OldLimit = StairsVar->Limit;
    StairsVar->Limit = StairsVar->NewLimit;
    if (!inst->attr[N_Freeze - 1].b)
	StairsVar->Timez += AnaDtlast;
}

/*
 *---------------------------------------------------------------------
 * Display_Stairs --
 *---------------------------------------------------------------------
 */

static void
Display_Stairs(act)
    Analog_32_action *act;
{
    StairsConst *StairsVar;
    Anainstlist *A_Gate;
    double Period;
    log_grec *inst;

    A_Gate = (Anainstlist *)act->inst->info;
    StairsVar = (StairsConst *)A_Gate->InstVar;
    inst = act->inst;
    if (!inst->attr[N_Freeze - 1].b)
    {
	if (inst->attr[N_Type - 1].nv == 1)
	{
	    if (StairsVar->First)
	    {
		if (StairsVar->Timez > inst->attr[N_tRdelay - 1].r)
		{
		    StairsVar->First = false;
		    StairsVar->Timez -= inst->attr[N_tRdelay - 1].r;
		}
	    }
	    if (!StairsVar->First)
	    {
		Period = (inst->attr[N_tNumsteps - 1].i1 + 1) *
			 (inst->attr[N_tSteptime - 1].r +
			  inst->attr[N_tTrantime - 1].r);
		if (StairsVar->Timez > Period)
		    StairsVar->Timez -=
			    Period * (long)(StairsVar->Timez / Period);
	    }
	}
    }
    if (StairsVar->OldLimit != StairsVar->Limit &&
	AnaLogglobals->showpage == act->page)
	Limitfill(act->inst, StairsVar->Limit, false);
}


/*
 *---------------------------------------------------------------------
 * Touch_Stairs --
 *---------------------------------------------------------------------
 */

static void
Touch_Stairs(act)
    Analog_32_action *act;
{
    log_action *act2;
    log_grec *inst;

    act2 = AnaLogglobals;
    inst = act->inst;
    if (act2->actx != 1 && act2->actx != 2 ||
	act2->acty != 0 && act2->acty != 1)
	return;
    inst->attr[N_Freeze - 1].b = !inst->attr[N_Freeze - 1].b;
    act2->actflag = true;
    AnaChanged = true;
    Switchfill(act->inst, false);
}


/*
 *---------------------------------------------------------------------
 * Erase_Stairs --
 *---------------------------------------------------------------------
 */

static void
Erase_Stairs(Inst)
    log_grec *Inst;
{
    StairsConst *StairsVar;
    Anainstlist *A_Gate;

    A_Gate = (Anainstlist *)Inst->info;
    StairsVar = (StairsConst *)A_Gate->InstVar;
    Switchfill(Inst, true);
    Limitfill(Inst, StairsVar->Limit, true);
}

/*
 *---------------------------------------------------------------------
 * Refresh_Stairs --
 *---------------------------------------------------------------------
 */

static void
Refresh_Stairs(Inst)
    log_grec *Inst;
{
    StairsConst *StairsVar;
    Anainstlist *A_Gate;

    A_Gate = (Anainstlist *)Inst->info;
    StairsVar = (StairsConst *)A_Gate->InstVar;
    Switchfill(Inst, false);
    Limitfill(Inst, StairsVar->Limit, false);
}

/*
 *---------------------------------------------------------------------
 * Probe_Stairs --
 *---------------------------------------------------------------------
 */

static void
Probe_Stairs(act)
    Analog_32_action *act;
{
    Anainstlist *A_Gate;
    StairsConst *StairsVar;
    AnaExt_rec *Node1Ptr, *Node2Ptr;
    double Node1, Node2, Pin1, Pin2, d;
    log_grec *inst;
    char STR1[256];
    char STR2[256];

    inst = act->inst;
    A_Gate = (Anainstlist *)inst->info;
    Pin1 = A_Gate->Pininfo[0].Vmem;
    Pin2 = A_Gate->Pininfo[1].Vmem;
    Node1Ptr = (AnaExt_rec *)inst->pin[0]->info;
    Node2Ptr = (AnaExt_rec *)inst->pin[1]->info;
    Node1 = Node1Ptr->ltimestep;
    Node2 = Node2Ptr->ltimestep;
    A_Gate = (Anainstlist *)act->inst->info;
    StairsVar = (StairsConst *)A_Gate->InstVar;
    AnaScoreboard(Gatename, (long)AnaMessGate1);
    if (Node1 != Pin1 || Node1 == AnaNotyet || Node2 != Pin2 ||
	Node2 == AnaNotyet)
    {
	AnaScoreboard(" <undefined state>", (long)AnaMessGate2);
	AnaScoreboard("$", (long)AnaMessGate3);
	return;
    }
    d = Node1 - Node2;
    sprintf(STR2, "dV = %s", AnaProbeVoltStr(STR1, d));
    AnaScoreboard(STR2, (long)AnaMessGate2);
    if (StairsVar->Limit)
	AnaScoreboard("Current limited", (long)AnaMessGate3);
    else
	AnaScoreboard("Full voltage delivered", (long)AnaMessGate3);
}


/*$If Float$
$float_hdw on$
$End$*/
/*$If Debugflag$
$Debug$
$End$*/

/*=============================================================================*/
/*                 Library Listing For Cell Stairs                            */
/*=============================================================================*/


/*
 *---------------------------------------------------------------------
 * Log_stairs_initlib_32 --
 *---------------------------------------------------------------------
 */

void
Log_stairs_initlib_32(act)
    Analog_32_action *act;
{
    /*Main Procedure*/

    switch (act->action)
    {
	case Analog_act_newkind:
	    initlib_Stairs(act);
	    break;

	case Analog_act_ex:
	    Ex_Stairs(act);
	    break;

	case Analog_act_preupdate:
	    PreUpdate_Stairs(act);
	    break;

	case Analog_act_update:
	    Update_Stairs(act);
	    break;

	case Analog_act_display:
	    Display_Stairs(act);
	    break;

	case Analog_act_pass1:
	    AnaCappass1(act->inst);
	    break;

	case Analog_act_pass2:
	    AnaCappass2(act->inst);
	    break;

	case Analog_act_attrchange:
	    Attr_Stairs(act);
	    break;

	case Analog_act_reset:
	    Reset_Stairs(act);
	    break;

	case Analog_act_newgate:
	    Newgate_Stairs(act);
	    break;

	case Analog_act_copygate:
	    Copygate_Stairs(act);
	    break;

	case Analog_act_disposegate:
	    Dispose_Stairs(act);
	    break;

	case Analog_act_openconfig:
	    AnaCapattrload((long)Cstart, act->inst, act->ok);
	    break;

	case Analog_act_readgate:
	    Readgate_Stairs(act);
	    break;

	case Analog_act_writegate:
	    Writegate_Stairs(act);
	    break;

	case Analog_act_Iin:
	    Iin_Stairs(act);
	    break;

	case Analog_act_erase:
	    Erase_Stairs(act->inst);
	    break;

	case Analog_act_refresh:
	    Refresh_Stairs(act->inst);
	    break;

	case Analog_act_touch:
	    Touch_Stairs(act);
	    break;

	case Analog_act_set:
	    Set_Stairs(act);
	    break;

	case Analog_act_clear:
	    Clear_Stairs(act);
	    break;

	case Analog_act_probe:
	    Probe_Stairs(act);
	    break;
    }
}

#undef N_Freeze
#undef N_Res
#undef N_Type
#undef N_tVstart
#undef N_tVend
#undef N_tNumsteps
#undef N_tSteptime
#undef N_tTrantime
#undef N_tRdelay
#undef Cstart
#undef Gatename


/* End. */
