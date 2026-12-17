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


/*******************************************************************************/
/*     This routine holds global variable declarations for entire system       */
/*******************************************************************************/


#include "psys/p2c.h"


#include "globals.h"

/* Global variables declared in globals.h */
log_action *AnaLogglobals;
log_action *AnaLogIglobals;
AnaInt_rec *AnaInt_nodelist;
AnaAnalog_Colors AnaColormap;
AnaAnalog_Levels AnaLevelmap;
AnaCheckarray AnaLimits;
AnaCommand_rec *AnaClist;
AnaKlistnode *AnaKlist;
log_sigrec *AnaVddsig, *Anagndsig;
log_nrec *AnaVddnode, *Anagndnode;
boolean AnaReady;
boolean AnaChanged;
boolean AnaStart;
boolean AnaError;
boolean AnaDone, AnaOverflow;
boolean AnaToobig;
boolean AnaToosmall;
boolean AnaGateToobig;
boolean AnaGateNotsmall;
boolean AnaSuccess;
long AnaItercount, AnaItermax;
double AnaAccum;
double AnaDt, AnaDtlast;
boolean AnaChangedDt;
boolean AnaChangedP;
boolean AnaInuse;
long AnaDtcount;
long AnaRelaxcount;
boolean AnaExact;
boolean AnaDifficult;
boolean AnaToomany;
boolean AnaErase;
boolean AnaOldmodel;
boolean AnaDebugset;
long AnaDebugsize;
boolean AnaTimermode;
boolean AnaTimerstate;
long AnaTimerval;
double AnaVshift;
boolean AnaDimgate;
boolean AnaProbeOn;
char AnaLastnodeStr[256];
char AnaLastGate1Str[256];
char AnaLastGate2Str[256];
char AnaLastGate3Str[256];
char AnaLastGate4Str[256];
char AnaLastGate5Str[256];
long AnaGateHystercount;
long AnaNodeHystercount;
Anaepochs_type AnaEpoch;
long AnaLastpage;
log_grec *AnaLastgate;
Anatimetype AnaTimestate;
long AnaStoptime;
double AnaVdd;
double AnaDtmax;
double AnaVstep;
double AnaHighest;
double AnaLowest;
double AnaSmall;
double AnaTol;
double AnaEqn_Epsilon;
double AnaVardone_Epsilon;
double AnaTimefactor;
double AnaTimemin;
long AnaIterfirstmax;
long AnaTimeincrease;
double AnaSrange;
double AnaTimerelax;
double AnaNodecap;
long AnaProbeprec;
long AnaHysteresis;
long AnaSysRow, AnaSysCol;
AnaMatRec *AnaSystem;
AnaSolve_Type AnaS_Section;
boolean AnaMixed;
long AnaLastJ;
AnaPhysicalConstants AnaPhysical;
AnaPhysicalConstants AnaMaxPhysical;
AnaPhysicalConstants AnaMinPhysical;
AnaFabParameters AnaGenFab;
AnaFabParameters AnaMaxGenFab;
AnaFabParameters AnaMinGenFab;
AnaChannelParameters AnaNFab;
AnaChannelParameters AnaMaxNFab;
AnaChannelParameters AnaMinNFab;
AnaChannelParameters AnaPFab;
AnaChannelParameters AnaMaxPFab;
AnaChannelParameters AnaMinPFab;

#include "psys/newcrt.h"


/*
 *---------------------------------------------------------------------
 * AnaProbeVoltStr --
 *---------------------------------------------------------------------
 */

char *
AnaProbeVoltStr(char *AnaResult, double Val)
{
    char Outstr[256];

    if (fabs(Val) < AnaVardone_Epsilon)
	(*AnaLogglobals->hook.realunit)(0.0, (int)AnaProbeprec, "V", Outstr);
    else
	(*AnaLogglobals->hook.realunit)(Val, (int)AnaProbeprec, "V", Outstr);
    return strcpy(AnaResult, Outstr);
}


/*
 *---------------------------------------------------------------------
 * AnaProbeAmpStr --
 *---------------------------------------------------------------------
 */

char *
AnaProbeAmpStr(char *AnaResult, double Val)
{
    char Outstr[256];

    if (fabs(Val) < 1e-15)
	(*AnaLogglobals->hook.realunit)(0.0, (int)AnaProbeprec, "A", Outstr);
    else
	(*AnaLogglobals->hook.realunit)(Val, (int)AnaProbeprec, "A", Outstr);
    return strcpy(AnaResult, Outstr);
}


/*
 *---------------------------------------------------------------------
 * AnaGlowVal --
 *---------------------------------------------------------------------
 */

long
AnaGlowVal(long Intensity)
{
    if (Intensity > AnaLevelmap.Level_c)
    {
	if (Intensity > AnaLevelmap.Level_d)
	{
	    if (Intensity > AnaLevelmap.Level_e)
		return (AnaColormap.C_Glow6);
	    else
		return (AnaColormap.C_Glow5);
	}
	else
	    return (AnaColormap.C_Glow4);
    }
    else
    {
	if (Intensity > AnaLevelmap.Level_b)
	    return (AnaColormap.C_Glow3);
	else
	{
	    if (Intensity > AnaLevelmap.Level_a)
		return (AnaColormap.C_Glow2);
	    else
		return (AnaColormap.C_Glow1);
	}
    }
}


/*
 *---------------------------------------------------------------------
 * AnaTimeReset --
 *---------------------------------------------------------------------
 */

void
AnaTimeReset(void)
{
    /*Should be called whenever: 1)Resetting simulation.
                              2)Initializing analog.
                              3)Changing any of the following variables:
                                 Dtmax
                                 Timerelax
                                 Timefactor                                  */
    if (!(AnaDtmax > AnaTimerelax && AnaTimerelax > 0 && AnaTimefactor > 1))
    { /* from a configuration file or circuit; use the default values */
	(*AnaLogglobals->hook.message)("Bad time step values: using DTMAX "
				       "1e-4, TIMERELAX 1e-20, TIMEFACTOR 2");
	AnaDtmax = 1e-4;
	AnaTimerelax = 1e-20;
	AnaTimefactor = 2.0;
    }
    AnaRelaxcount = 0;
    AnaDt = AnaDtmax;
    while (AnaDt > AnaTimerelax)
    {
	AnaRelaxcount--;
	AnaDt /= AnaTimefactor;
    }
    AnaDt *= AnaTimefactor;
    AnaDtcount = AnaRelaxcount + 1;
    AnaChangedDt = true;
    AnaItermax = AnaIterfirstmax;
    AnaDifficult = false;
}


/*Execution procedure for analog gates that cannot presently simulate*/


/*
 *---------------------------------------------------------------------
 * AnaDummyGate --
 *---------------------------------------------------------------------
 */

void
AnaDummyGate(Analog_action *act)
{
    switch (act->action)
    {
	case Analog_act_newgate:
	    AnaCapInit(act->inst);
	    break;

	case Analog_act_copygate:
	    AnaCapCopy(act->inst);
	    break;

	case Analog_act_disposegate:
	    AnaCapDispose(act->inst);
	    break;

	case Analog_act_attrchange:
	    act->ok = false;
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * AnaDummyInit --
 *---------------------------------------------------------------------
 */

void
AnaDummyInit(log_krec *dummykindptr)
{
    AnaCell_rec *NewCell;
    long Index;

    NewCell = NULL;
    NewCell = (AnaCell_rec *)Malloc(sizeof(AnaCell_rec));
    NewCell->simulatable = false;
    NewCell->proc_cell = AnaDummyGate;
    NewCell->intr_cell = 0;
    NewCell->phase = Anasimple;
    NewCell->plist_cell = AnaNewpinlist(dummykindptr->numpins);
    for (Index = 0; Index < dummykindptr->numpins; Index++)
    {
	NewCell->plist_cell[Index].standalone = false;
	NewCell->plist_cell[Index].active = true;
    }
    NewCell->Ainfo = NULL;
    dummykindptr->info = (void *)NewCell;
}


/********************************************************************************/
/*                   Procedure to set/clear reset memory                        */

/*
 *---------------------------------------------------------------------
 * AnaAnalog_ChangeReset --
 *---------------------------------------------------------------------
 */

void
AnaAnalog_ChangeReset(boolean Erase)
{
    /********************************************************************************/
    log_grec *Count;
    AnaCell_rec *A_Kind;
    long Pages, Index;
    Anainstlist *A_Gate;
    Analog_action Act;
    long numpages;
    log_grec *gate;
    AnaInstpinrec *ipin;

    if (Erase)
	Act.action = Analog_act_clear;
    else
	Act.action = Analog_act_set;
    numpages = AnaLogglobals->numpages;
    for (Pages = 0; Pages < numpages; Pages++)
    {
	Count = AnaLogglobals->gbase[Pages];
	while (Count != NULL)
	{
	    gate = Count;
	    if (gate->kind->simtype->simtype == 32)
	    {
		A_Kind = (AnaCell_rec *)gate->kind->info;
		for (Index = 0; Index < gate->kind->numpins; Index++)
		{
		    if (A_Kind->plist_cell[Index].active &&
			gate->pin[Index]->simtype->simtype == 32)
		    {
			A_Gate = (Anainstlist *)Count->info;
			ipin = &A_Gate->Pininfo[Index];
			if (Erase)
			    ipin->Vreset = AnaNotyet;
			else
			    ipin->Vreset = ipin->Vmem;
		    }
		}
		Act.inst = Count;
		(*A_Kind->proc_cell)(&Act);
	    }
	    Count = Count->next;
	}
    }
}


/*******************************************************************************/
/*            Procedure For Changing Scoreboard Message                        */

/*
 *---------------------------------------------------------------------
 * AnaScoreboard --
 *---------------------------------------------------------------------
 */

void
AnaScoreboard(char *Newmessage, long purpose)
{
    /*******************************************************************************/
    Analog_action Act;
    AnaCell_rec *A_Kind;
    log_grec *GCount;
    long Pages, Numpages;
    log_grec *gate;

    Numpages = AnaLogglobals->numpages;
    Pages = 1;
    while (Pages <= Numpages)
    {
	GCount = AnaLogglobals->gbase[Pages - 1];
	while (GCount != NULL)
	{
	    gate = GCount;
	    if (gate->kind->simtype->simtype == 32)
	    {
		Act.action = Analog_act_message;
		Act.page = Pages;
		Act.inst = GCount;
		strcpy(Act.message, Newmessage);
		Act.messagenum = purpose;
		A_Kind = (AnaCell_rec *)gate->kind->info;
		(*A_Kind->proc_cell)(&Act);
	    }
	    GCount = GCount->next;
	}
	Pages++;
    }
}


/********************************************************************************/
/*     Procedure for handling LOG.CNF calls                                     */

/* Set if invalid numbers were found in the saved state of a circuit */
static boolean BadState = false;

/* Command being processed, for messages about its arguments */
static char CnfCommand[32];

/*
 *---------------------------------------------------------------------
 * AnaGetcommand --
 *---------------------------------------------------------------------
 */

void
AnaGetcommand(char *Keyword, char *Arg, boolean *Found)
{
    /*Key to search under*/
    /*command if found*/
    /*Reports finding of command*/
    AnaCommand_rec *Count, *Last;

    Count = AnaClist;
    *Found = false;
    Last = NULL;
    sprintf(CnfCommand, "%.*s", (int)sizeof(CnfCommand) - 1, Keyword);
    while (Count != NULL && !*Found)
    {
	if (strcmp(Count->Command, Keyword))
	{
	    Last = Count;
	    Count = Count->Next;
	    continue;
	}
	*Found = true;
	strcpy(Arg, Count->Arguments);
	if (Last == NULL)
	    AnaClist = Count->Next;
	else
	    Last->Next = Count->Next;
	Free(Count);
    }
}

/*
 *---------------------------------------------------------------------
 * cnfwarning --
 *
 * Report a problem with the argument of a configuration command, on the
 * screen and on the terminal.
 *---------------------------------------------------------------------
 */

static void
cnfwarning(char *Keyword, char *problem)
{
    char msg[256];

    sprintf(msg, "analog: %s %.20s: %.180s", CnfCommand, Keyword, problem);
    (*AnaLogglobals->hook.message)(msg);
    /* The message on the screen is erased when a circuit is loaded. */
    fprintf(stderr, "%s\n", msg);
}

/*
 *---------------------------------------------------------------------
 * cnfcheck --
 *
 * Check the argument of a configuration command after reading a number from
 * it: "end" is where the number ends, or "Arg" if there was none.  "Value"
 * is the number, or else the default that will be used.
 *---------------------------------------------------------------------
 */

static void
cnfcheck(char *Keyword, char *Arg, char *end, double Value)
{
    char problem[180];

    if (end != Arg)
    {
	if (*strltrim(end) == '\0')
	    return;
	sprintf(problem, "using %g, ignoring \"%.40s\"", Value, strltrim(end));
    }
    else if (*strltrim(Arg) == '\0')
	sprintf(problem, "number missing, using %g", Value);
    else
	sprintf(problem, "bad number \"%.40s\", using %g", Arg, Value);
    cnfwarning(Keyword, problem);
}

/*
 *---------------------------------------------------------------------
 * AnaCnfReal --
 *
 * Read the real argument of a configuration command found by AnaGetcommand().
 * If it is not a number, report that and return the default.
 *---------------------------------------------------------------------
 */

double
AnaCnfReal(char *Keyword, char *Arg, double Default)
{
    char *end;
    double Value = Default;

    P_scanreal(Arg, &end, &Value);
    cnfcheck(Keyword, Arg, end, Value);
    return Value;
}

/*
 *---------------------------------------------------------------------
 * AnaCnfLong --
 *
 * Read the integer argument of a configuration command found by
 * AnaGetcommand().  If it is not a number, report that and return the default.
 *---------------------------------------------------------------------
 */

long
AnaCnfLong(char *Keyword, char *Arg, long Default)
{
    char *end;
    long Value;

    Value = strtol(Arg, &end, 10);
    if (end == Arg)
	Value = Default;
    cnfcheck(Keyword, Arg, end, (double)Value);
    return Value;
}


/*
 *---------------------------------------------------------------------
 * AnaAddcommand --
 *---------------------------------------------------------------------
 */

void
AnaAddcommand(char *Keyword, char *Arg)
{
    /*Key to search under*/
    /*command if found*/
    AnaCommand_rec *Newnode;


    Newnode = (AnaCommand_rec *)Malloc(sizeof(AnaCommand_rec));
    strcpy(Newnode->Command, Keyword);
    strcpy(Newnode->Arguments, Arg);
    Newnode->Next = AnaClist;
    AnaClist = Newnode;
}


/*==============================================================================*/
/*       The following procedures handle the watchdog timer  (new)              */
/*==============================================================================*/


/*=============================================================================*/
/*   Mathmatical library of transcendental functions for cell library          */
/*=============================================================================*/

/*
 *---------------------------------------------------------------------
 * AnaTanch --
 *---------------------------------------------------------------------
 */

double
AnaTanch(double V)
{
    double Temp;

    if (V > 5)
	return 1.0;
    else
    {
	if (V < -5)
	    return -1.0;
	else
	{
	    if (fabs(V) < 0.001)
		return V;
	    else
	    {
		Temp = exp(2 * V);
		return ((Temp - 1) / (Temp + 1));
	    }
	}
    }
}


/*
 *---------------------------------------------------------------------
 * AnaExpo --
 *---------------------------------------------------------------------
 */

double
AnaExpo(double V)
{
    if (V < -700)
	return 0.0;
    else
	return exp(V);
}


/*
 *---------------------------------------------------------------------
 * AnaJunction --
 *
 *	The current of a pn junction with voltage V, and its derivative:
 *	Is * (exp(lam * V) - 1).  Above Vcrow this continues as a straight
 *	line with the same slope, so that the current stays within bounds.
 *---------------------------------------------------------------------
 */

void
AnaJunction(double V, double Is, double lam, double Vcrow, double *I,
	    double *dIdV)
{
    double IsExp;

    IsExp = Is * AnaExpo(lam * ((V > Vcrow) ? Vcrow : V));
    *dIdV = lam * IsExp;
    *I = IsExp - Is;
    if (V > Vcrow)
	*I += *dIdV * (V - Vcrow);
}

/*
 *---------------------------------------------------------------------
 * AnaSqrt --
 *---------------------------------------------------------------------
 */

double
AnaSqrt(double V)
{
    if (V < 0)
	return 0.0;
    else
	return sqrt(V);
}


/*=============================================================================*/
/*     General purpose procedures for attribute range checking                */
/*=============================================================================*/


/*
 *---------------------------------------------------------------------
 * AnaCrange --
 *---------------------------------------------------------------------
 */

boolean
AnaCrange(log_grec *Inst, long Attrnum, boolean OkZero)
{
    boolean AnaResult;

    AnaResult = true;
    if (OkZero)
    {
	if (Inst->attr[Attrnum].blnk || Inst->attr[Attrnum].r < 0 ||
	    Inst->attr[Attrnum].r > AnaCapTooBig)
	    return false;
    }
    else
    {
	if (Inst->attr[Attrnum].blnk ||
	    Inst->attr[Attrnum].r < AnaCapTooSmall ||
	    Inst->attr[Attrnum].r > AnaCapTooBig)
	    return false;
    }
    return AnaResult;
}


/*
 *---------------------------------------------------------------------
 * AnaDisplayrange --
 *---------------------------------------------------------------------
 */

boolean
AnaDisplayrange(log_grec *Inst, long Attrnum)
{
    boolean AnaResult;

    AnaResult = true;
    if (!Inst->attr[Attrnum].blnk &&
	(Inst->attr[Attrnum].i1 < 1 || Inst->attr[Attrnum].i1 > 3))
	return false;
    return AnaResult;
}


/*
 *---------------------------------------------------------------------
 * AnaGate_On_Display --
 *---------------------------------------------------------------------
 */

boolean
AnaGate_On_Display(log_grec *Inst)
{
    boolean AnaResult;
    log_grec *GCount;
    long Showpage;
    boolean Found;

    AnaResult = false;
    Showpage = AnaLogglobals->showpage;
    if (Showpage <= 0)
	return AnaResult;
    Found = false;
    GCount = AnaLogglobals->gbase[Showpage - 1];
    while (GCount != NULL && !Found)
    {
	if (GCount == Inst)
	{
	    Found = true;
	    AnaResult = true;
	}
	else
	    GCount = GCount->next;
    }
    return AnaResult;
}


/*=============================================================================*/
/*        General purpose library to handle pin to ground capacitance          */
/*=============================================================================*/

/*
 *---------------------------------------------------------------------
 * AnaPinIsAnalog --
 *
 *	True if a pin of an analog gate is on an analog node.  A gate that
 *	connects the analog and the digital simulator, such as DTOA, also
 *	has digital pins; these must come after its analog pins.
 *---------------------------------------------------------------------
 */

boolean
AnaPinIsAnalog(log_krec *kind, long pin)
{
    return (kind->pin[pin].s == 32 || kind->pin[pin].s == 33);
}


/*
 *---------------------------------------------------------------------
 * AnaAnalogPins --
 *
 *	The number of analog pins of a gate, which come first.
 *---------------------------------------------------------------------
 */

long
AnaAnalogPins(log_krec *kind)
{
    long Count;

    Count = 0;
    while (Count < kind->numpins && AnaPinIsAnalog(kind, Count))
	Count++;
    return Count;
}


/*
 *---------------------------------------------------------------------
 * AnaCapInit --
 *---------------------------------------------------------------------
 */

void
AnaCapInit(log_grec *inst)
{
    Anainstlist *A_Gate;
    long Index, Numpins;
    AnaInstpinrec *ipin;

    A_Gate = (Anainstlist *)inst->info;
    Numpins = inst->kind->numpins;
    A_Gate->Pininfo = (AnaInstpinrec *)Malloc(sizeof(AnaInstpinrec) * Numpins);
    for (Index = 0; Index < Numpins; Index++)
    {
	ipin = &A_Gate->Pininfo[Index];
	ipin->Cap = AnaNodecap;
	ipin->Tau = 0.0;
	ipin->Vmem = AnaNotyet;
	ipin->Vreset = AnaNotyet;
    }
}


/*
 *---------------------------------------------------------------------
 * AnaCapCopy --
 *---------------------------------------------------------------------
 */

void
AnaCapCopy(log_grec *inst)
{
    Anainstlist *A_Gate, *A_Oldgate;
    long Index, Numpins;
    AnaInstpinrec *ipin;

    A_Gate = (Anainstlist *)inst->info;
    Numpins = inst->kind->numpins;
    A_Gate->Pininfo = (AnaInstpinrec *)Malloc(sizeof(AnaInstpinrec) * Numpins);
    A_Oldgate = (Anainstlist *)AnaLogglobals->actgate2->info;
    for (Index = 0; Index < Numpins; Index++)
    {
	ipin = &A_Gate->Pininfo[Index];
	ipin->Cap = A_Oldgate->Pininfo[Index].Cap;
	ipin->Tau = A_Oldgate->Pininfo[Index].Tau;
	ipin->Vmem = A_Oldgate->Pininfo[Index].Vmem;
	ipin->Vreset = A_Oldgate->Pininfo[Index].Vreset;
    }
}


/*
 *---------------------------------------------------------------------
 * AnaCapDispose --
 *---------------------------------------------------------------------
 */

void
AnaCapDispose(log_grec *inst)
{
    Anainstlist *A_Gate;
    long Numpins;

    A_Gate = (Anainstlist *)inst->info;
    Numpins = inst->kind->numpins;
    Free(A_Gate->Pininfo);
}


/*
 *---------------------------------------------------------------------
 * AnaCapReset --
 *---------------------------------------------------------------------
 */

void
AnaCapReset(log_grec *inst)
{
    Anainstlist *A_Gate;
    long Index, Numpins;
    AnaInstpinrec *ipin;

    A_Gate = (Anainstlist *)inst->info;
    Numpins = inst->kind->numpins;
    for (Index = 0; Index < Numpins; Index++)
    {
	ipin = &A_Gate->Pininfo[Index];
	ipin->Vmem = ipin->Vreset;
    }
}


/*
 *---------------------------------------------------------------------
 * AnaCappass1 --
 *---------------------------------------------------------------------
 */

void
AnaCappass1(log_grec *inst)
{
    Anainstlist *A_Gate;
    long Index, Numpins;
    AnaExt_rec *Extnodeptr;
    AnaInstpinrec *ipin;

    Numpins = inst->kind->numpins;
    A_Gate = (Anainstlist *)inst->info;
    for (Index = 0; Index < Numpins; Index++)
    {
	if (!AnaPinIsAnalog(inst->kind, Index))
	    continue;
	ipin = &A_Gate->Pininfo[Index];
	if (ipin->Vmem != AnaNotyet)
	{ /*If an initial value exists*/
	    Extnodeptr = (AnaExt_rec *)inst->pin[Index]->info;
	    if (Extnodeptr->ltimestep == AnaNotyet)
		Extnodeptr->ltimestep = ipin->Vmem;
	}
    }
}


/*
 *---------------------------------------------------------------------
 * AnaCappass2 --
 *---------------------------------------------------------------------
 */

void
AnaCappass2(log_grec *inst)
{
    Anainstlist *A_Gate;
    long Index, Numpins;
    AnaExt_rec *Extnodeptr;
    AnaInstpinrec *ipin;

    Numpins = inst->kind->numpins;
    A_Gate = (Anainstlist *)inst->info;
    for (Index = 0; Index < Numpins; Index++)
    {
	if (!AnaPinIsAnalog(inst->kind, Index))
	    continue;
	Extnodeptr = (AnaExt_rec *)inst->pin[Index]->info;
	ipin = &A_Gate->Pininfo[Index];
	if (ipin->Vmem != AnaNotyet)
	{ /*If Vmem full, guess if neccessary*/
	    if (Extnodeptr->ltimestep == AnaNotyet)
		Extnodeptr->ltimestep = ipin->Vmem;
	}
	else
	{ /*If Vmem empty,fill it somehow*/
	    if (Extnodeptr->ltimestep != AnaNotyet)
		ipin->Vmem = Extnodeptr->ltimestep;
	    else
	    {
		ipin->Vmem = 0.0;
		Extnodeptr->ltimestep = AnaSmall;
	    }
	}
    }
}


/*
 *---------------------------------------------------------------------
 * AnaCapUpdate --
 *---------------------------------------------------------------------
 */

void
AnaCapUpdate(log_grec *inst)
{
    Anainstlist *A_Gate;
    long Index, Numpins;
    AnaExt_rec *Extnodeptr;

    Numpins = inst->kind->numpins;
    A_Gate = (Anainstlist *)inst->info;
    for (Index = 0; Index < Numpins; Index++)
    {
	if (!AnaPinIsAnalog(inst->kind, Index))
	    continue;
	Extnodeptr = (AnaExt_rec *)inst->pin[Index]->info;
	A_Gate->Pininfo[Index].Vmem = Extnodeptr->now;
    }
}


/*
 *---------------------------------------------------------------------
 * AnaCapex --
 *---------------------------------------------------------------------
 */

void
AnaCapex(log_grec *inst)
{
    Anainstlist *A_Gate;
    long Index, Numpins;
    AnaExt_rec *Extnodeptr;
    AnaInstpinrec *ipin;
    AnaMatRec *mat;

    Numpins = inst->kind->numpins;
    A_Gate = (Anainstlist *)inst->info;
    for (Index = 0; Index < Numpins; Index++)
    {
	if (!AnaPinIsAnalog(inst->kind, Index))
	    continue;
	Extnodeptr = (AnaExt_rec *)inst->pin[Index]->info;
	/*Vmem,Last,Cap,Nodenum,SysCol*/
	ipin = &A_Gate->Pininfo[Index];
	if (Extnodeptr->nodenum != 0)
	{ /*For constant Vdd,Gnd only!!!*/
	    if (AnaChangedDt)
		ipin->Tau = ipin->Cap / AnaDt;
	    mat = AnaSystem;
	    mat->Mat[Extnodeptr->nodenum][AnaSysCol] +=
		    ipin->Tau * (ipin->Vmem - Extnodeptr->last);
	    mat->Mat[Extnodeptr->nodenum][Extnodeptr->nodenum] += ipin->Tau;
	    mat->MatNZ[Extnodeptr->nodenum][AnaSysCol] = true;
	    mat->MatNZ[Extnodeptr->nodenum][Extnodeptr->nodenum] = true;
	}
	else
	    ipin->Tau = 0.0;
    }
}


/*
 *---------------------------------------------------------------------
 * AnaCapIin --
 *---------------------------------------------------------------------
 */

void
AnaCapIin(Analog_action *act)
{
    Anainstlist *A_Gate;
    AnaExt_rec *Extnodeptr;
    AnaInstpinrec *ipin;

    A_Gate = (Anainstlist *)act->inst->info;
    Extnodeptr = (AnaExt_rec *)act->inst->pin[act->pin]->info;
    ipin = &A_Gate->Pininfo[act->pin];
    act->Iin += ipin->Tau * (Extnodeptr->now - ipin->Vmem);
}


/*
 *---------------------------------------------------------------------
 * AnaCapattrload --
 *---------------------------------------------------------------------
 */

void
AnaCapattrload(long base, log_grec *inst, boolean first)
{
    Anainstlist *A_Gate;
    long Index, Address, Numpins;
    AnaInstpinrec *ipin;

    Numpins = inst->kind->numpins;
    A_Gate = (Anainstlist *)inst->info;
    for (Index = 0; Index < Numpins; Index++)
    {
	if (!AnaPinIsAnalog(inst->kind, Index))
	    continue;
	ipin = &A_Gate->Pininfo[Index];
	Address = base + Index * 3;
	if (inst->attr[Address].r != ipin->Vmem)
	{
	    inst->attr[Address].r = ipin->Vmem;
	    inst->attr[Address].changed = true;
	}
	if (first)
	{
	    inst->attr[Address + 1].r = ipin->Vreset;
	    inst->attr[Address + 2].r = ipin->Cap;
	    inst->attr[Address + 1].changed = true;
	    inst->attr[Address + 2].changed = true;
	}
    }
    for (Index = 0; Index < AnaAnalogPins(inst->kind) * 3; Index++)
    {
	if (inst->attr[base + Index].r == AnaNotyet)
	    inst->attr[base + Index].blnk = true;
	else
	    inst->attr[base + Index].blnk = false;
    }
}


/*
 *---------------------------------------------------------------------
 * AnaCapattrwrite --
 *---------------------------------------------------------------------
 */

void
AnaCapattrwrite(log_grec *inst)
{
    Anainstlist *A_Gate;
    long Index, Numpins;
    AnaInstpinrec *ipin;

    Numpins = inst->kind->numpins;
    A_Gate = (Anainstlist *)inst->info;
    for (Index = 0; Index < Numpins; Index++)
    {
	if (!AnaPinIsAnalog(inst->kind, Index))
	    continue;
	ipin = &A_Gate->Pininfo[Index];
	fprintf(*AnaLogglobals->actfile, "% .5E\n", ipin->Vmem);
	fprintf(*AnaLogglobals->actfile, "% .5E\n", ipin->Vreset);
	fprintf(*AnaLogglobals->actfile, "% .5E\n", ipin->Cap);
    }
}


/*
 *---------------------------------------------------------------------
 * AnaNewpinlist --
 *
 *	Make the list of pins for a kind of gate.  They are not active until
 *	the caller says so.
 *---------------------------------------------------------------------
 */

Anapinrec *
AnaNewpinlist(long numpins)
{
    Anapinrec *list;

    list = (Anapinrec *)Malloc(sizeof(Anapinrec) * numpins);
    memset(list, 0, sizeof(Anapinrec) * numpins);
    return list;
}

/*
 *---------------------------------------------------------------------
 * AnaReadstate --
 *
 * Read one number of the simulator state saved in a circuit file.  If the
 * circuit was saved after the simulation had failed, it may be "nan" or
 * "inf", from which the simulation could never recover.  In that case, set
 * the value to zero, note the problem for AnaCheckstate(), and return false.
 *---------------------------------------------------------------------
 */

boolean
AnaReadstate(double *Value)
{
    fscanf(*AnaLogglobals->actfile, "%lg%*[^\n]", Value);
    getc(*AnaLogglobals->actfile);
    if (isfinite(*Value))
	return true;
    *Value = 0.0;
    BadState = true;
    return false;
}

/*
 *---------------------------------------------------------------------
 * AnaCheckstate --
 *
 * Report if any invalid numbers were read by AnaReadstate() since the last
 * call.
 *---------------------------------------------------------------------
 */

void
AnaCheckstate(void)
{
    if (!BadState)
	return;
    BadState = false;
    (*AnaLogglobals->hook.message)(
	    "Circuit was saved with invalid voltages; using reset voltages");
}

/*
 *---------------------------------------------------------------------
 * AnaCapattrread --
 *---------------------------------------------------------------------
 */

void
AnaCapattrread(log_grec *inst)
{
    Anainstlist *A_Gate;
    long Index, Numpins;
    boolean Valid;
    AnaInstpinrec *ipin;

    Numpins = inst->kind->numpins;
    A_Gate = (Anainstlist *)inst->info;
    for (Index = 0; Index < Numpins; Index++)
    {
	if (!AnaPinIsAnalog(inst->kind, Index))
	    continue;
	ipin = &A_Gate->Pininfo[Index];
	Valid = AnaReadstate(&ipin->Vmem);
	AnaReadstate(&ipin->Vreset);
	if (!Valid)
	    ipin->Vmem = ipin->Vreset; /* as Analog_Reset() does */
	AnaReadstate(&ipin->Cap);
    }
}


/*
 *---------------------------------------------------------------------
 * NodevalSet --
 *---------------------------------------------------------------------
 */

static void
NodevalSet(log_nrec *Setnode, double Value, boolean ResetVal)
{
    AnaCell_rec *A_Kind;
    Anainstlist *A_Gate;
    long Index;
    log_grec *Count;
    long Pages, Numpages;
    boolean Erased;
    log_grec *gate;

    Numpages = AnaLogglobals->numpages;
    Erased = (ResetVal && Value == AnaNotyet);
    for (Pages = 0; Pages < Numpages; Pages++)
    {
	Count = AnaLogglobals->gbase[Pages];
	while (Count != NULL)
	{
	    gate = Count;
	    if (gate->kind->simtype->simtype == 32)
	    {
		A_Kind = (AnaCell_rec *)gate->kind->info;
		for (Index = 0; Index < gate->kind->numpins; Index++)
		{
		    if (gate->pin[Index]->simtype->simtype == 32 &&
			A_Kind->plist_cell[Index].active)
		    {
			A_Gate = (Anainstlist *)Count->info;
			if (gate->pin[Index] == Setnode)
			{
			    if (ResetVal)
				A_Gate->Pininfo[Index].Vreset = Value;
			    else
				A_Gate->Pininfo[Index].Vmem = Value;
			}
			if (Erased)
			    Erased = (A_Gate->Pininfo[Index].Vreset ==
				      AnaNotyet);
		    }
		}
	    }
	    Count = Count->next;
	}
    }
    if (Erased)
    {
	AnaErase = true;
	AnaScoreboard("#", AnaMessFlags);
    }
}


/*
 *---------------------------------------------------------------------
 * setpinval --
 *
 *	Set the voltage of a pin, or its voltage after a reset.  The gate is
 *	not in a circuit, and has no nodes, if it is being configured in the
 *	menu at the bottom of the screen.
 *---------------------------------------------------------------------
 */

static void
setpinval(log_grec *inst, long pin, double value, boolean reset)
{
    AnaInstpinrec *ipin;

    if (inst->pin[pin] != NULL)
    {
	NodevalSet(inst->pin[pin], value, reset);
	if (!reset)
	    ((AnaExt_rec *)inst->pin[pin]->info)->ltimestep = value;
	return;
    }
    ipin = &((Anainstlist *)inst->info)->Pininfo[pin];
    if (reset)
	ipin->Vreset = value;
    else
	ipin->Vmem = value;
}


/*
 *---------------------------------------------------------------------
 * AnaCapattrinsert --
 *---------------------------------------------------------------------
 */

void
AnaCapattrinsert(long base, long attrnum, log_grec *inst, boolean *Ok)
{
    Anainstlist *A_Gate;
    long Nodenum, Param;


    *Ok = true;
    A_Gate = (Anainstlist *)inst->info;
    Nodenum = (attrnum - base) / 3;
    Param = (attrnum - base) % 3;
    switch (Param)
    {
	case 0:
	    if (!inst->attr[attrnum].blnk &&
		(inst->attr[attrnum].r < AnaLowest ||
		 inst->attr[attrnum].r > AnaHighest))
		*Ok = false;
	    else
	    {
		if (inst->attr[attrnum].blnk)
		    setpinval(inst, Nodenum, (double)AnaNotyet, false);
		else
		    setpinval(inst, Nodenum, inst->attr[attrnum].r, false);
		AnaCapattrload(base, inst, true);
	    }
	    break;

	case 1:
	    if (!inst->attr[attrnum].blnk &&
		(inst->attr[attrnum].r < AnaLowest ||
		 inst->attr[attrnum].r > AnaHighest))
		*Ok = false;
	    else
	    {
		if (inst->attr[attrnum].blnk)
		    setpinval(inst, Nodenum, (double)AnaNotyet, true);
		else
		{
		    setpinval(inst, Nodenum, inst->attr[attrnum].r, true);
		    AnaErase = false;
		    AnaScoreboard("#", AnaMessFlags);
		}
		AnaCapattrload(base, inst, true);
	    }
	    break;

	case 2:
	    if (inst->attr[attrnum].blnk ||
		inst->attr[attrnum].r < AnaCapTooSmall ||
		inst->attr[attrnum].r > AnaCapTooBig)
		*Ok = false;
	    else
	    {
		inst->attr[attrnum].changed = true;
		A_Gate->Pininfo[Nodenum].Cap = inst->attr[attrnum].r;
	    }
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * Dataout --
 *---------------------------------------------------------------------
 */

static void
Dataout(char *data)
{
    if (AnaLogglobals->traceflag)
	fputs(data, *AnaLogglobals->tracefile);
}


/*
 *---------------------------------------------------------------------
 * Linefeed --
 *---------------------------------------------------------------------
 */

static void
Linefeed(void)
{
    if (AnaLogglobals->traceflag)
	putc('\n', *AnaLogglobals->tracefile);
}


/*
 *---------------------------------------------------------------------
 * Openfiles --
 *---------------------------------------------------------------------
 */

static void
Openfiles(void)
{
    if (!AnaLogglobals->traceopen)
	(*AnaLogglobals->hook.trace)("anaLOG opening tracefile");
}


/*
 *---------------------------------------------------------------------
 * AnaMatdump --
 *---------------------------------------------------------------------
 */

void
AnaMatdump(void)
{
    long Row, Col, Dump;
    char Newdata[256];
    char text[256];
    AnaMatRec *mat;

    if (!AnaLogglobals->traceflag)
	return;
    Openfiles();
    sprintf(text, "Iteration # %ld Timestep %g", AnaItercount, AnaDt);
    Dataout(text);
    Linefeed();
    for (Row = 1; Row <= AnaSysRow; Row++)
    {
	for (Col = 1; Col <= AnaSysCol; Col++)
	{
	    *Newdata = '\0';
	    mat = AnaSystem;
	    if (mat->Mat[Row][Col] >= 0)
	    {
		sprintf(Newdata, "+% .*E ",
			P_max((int)(AnaDebugsize - 1) - 7, 1),
			mat->Mat[Row][Col]);
		Dump = strlen(Newdata) + 1;
	    }
	    else
	    {
		sprintf(Newdata, "% .*E ", P_max((int)AnaDebugsize - 7, 1),
			mat->Mat[Row][Col]);
		Dump = strlen(Newdata) + 1;
	    }
	    Dataout(Newdata);
	}
	Linefeed();
    }
    Linefeed();
    Linefeed();
    for (Row = 1; Row <= AnaSysRow; Row++)
    {
	for (Col = 1; Col <= AnaSysCol; Col++)
	{
	    *Newdata = '\0';
	    mat = AnaSystem;
	    if (mat->MatNZ[Row][Col])
	    {
		sprintf(Newdata, "F");
		Dump = strlen(Newdata) + 1;
	    }
	    else
	    {
		sprintf(Newdata, "Z");
		Dump = strlen(Newdata) + 1;
	    }
	    Dataout(Newdata);
	}
	Linefeed();
    }
    Linefeed();
}


/*
 *---------------------------------------------------------------------
 * PrintResult --
 *---------------------------------------------------------------------
 */

static void
PrintResult(long Rownum)
{
    log_nrec *Ext_Count;
    AnaExt_rec *A_Node;
    AnaInt_rec *Int_Count;
    boolean Found;
    long Dump;
    char Newdata[256];
    AnaMatRec *mat;

    Ext_Count = AnaLogglobals->nbase;
    Found = false;
    while (Ext_Count != NULL && !Found)
    {
	if (Ext_Count->simtype->simtype == 32)
	{
	    A_Node = (AnaExt_rec *)Ext_Count->info;
	    if (A_Node->nodenum == Rownum)
	    {
		Found = true;
		*Newdata = '\0';
		mat = AnaSystem;
		if (A_Node->last + mat->Mat[A_Node->nodenum][AnaSysCol] >= 0)
		{
		    sprintf(Newdata, " +% .*E ",
			    P_max((int)(AnaDebugsize - 1) - 7, 1),
			    A_Node->last +
				    mat->Mat[A_Node->nodenum][AnaSysCol]);
		    Dump = strlen(Newdata) + 1;
		}
		else
		{
		    sprintf(Newdata, " % .*E ", P_max((int)AnaDebugsize - 7, 1),
			    A_Node->last +
				    mat->Mat[A_Node->nodenum][AnaSysCol]);
		    Dump = strlen(Newdata) + 1;
		}
		Dataout(Newdata);
	    }
	}
	Ext_Count = Ext_Count->next;
    }
    Int_Count = AnaInt_nodelist;
    while (Int_Count != NULL && !Found)
    {
	if (Int_Count->nodenum == Rownum)
	{
	    Found = true;
	    *Newdata = '\0';
	    mat = AnaSystem;
	    if (Int_Count->last + mat->Mat[Int_Count->nodenum][AnaSysCol] >= 0)
	    {
		sprintf(Newdata, " +% .*E ",
			P_max((int)(AnaDebugsize - 1) - 7, 1),
			Int_Count->last +
				mat->Mat[Int_Count->nodenum][AnaSysCol]);
		Dump = strlen(Newdata) + 1;
	    }
	    else
	    {
		sprintf(Newdata, " % .*E ", P_max((int)AnaDebugsize - 7, 1),
			Int_Count->last +
				mat->Mat[Int_Count->nodenum][AnaSysCol]);
		Dump = strlen(Newdata) + 1;
	    }
	    Dataout(Newdata);
	}
	Int_Count = Int_Count->next;
    }
}


/*
 *---------------------------------------------------------------------
 * AnaDiffdump --
 *---------------------------------------------------------------------
 */

void
AnaDiffdump(void)
{
    long Row, Col, Dump;
    char Newdata[256];
    AnaMatRec *mat;

    if (!AnaLogglobals->traceflag)
	return;
    Openfiles();
    for (Row = 1; Row <= AnaSysRow; Row++)
    {
	for (Col = 1; Col <= AnaSysCol; Col++)
	{
	    *Newdata = '\0';
	    mat = AnaSystem;
	    if (mat->Mat[Row][Col] >= 0)
	    {
		sprintf(Newdata, "+% .*E ",
			P_max((int)(AnaDebugsize - 1) - 7, 1),
			mat->Mat[Row][Col]);
		Dump = strlen(Newdata) + 1;
	    }
	    else
	    {
		sprintf(Newdata, "% .*E ", P_max((int)AnaDebugsize - 7, 1),
			mat->Mat[Row][Col]);
		Dump = strlen(Newdata) + 1;
	    }
	    Dataout(Newdata);
	}
	if (!AnaError)
	    PrintResult(Row);
	Linefeed();
    }
    for (Row = 1; Row <= AnaSysRow; Row++)
    {
	for (Col = 1; Col <= AnaSysCol; Col++)
	{
	    *Newdata = '\0';
	    mat = AnaSystem;
	    if (mat->MatNZ[Row][Col])
	    {
		sprintf(Newdata, "F");
		Dump = strlen(Newdata) + 1;
	    }
	    else
	    {
		sprintf(Newdata, "Z");
		Dump = strlen(Newdata) + 1;
	    }
	    Dataout(Newdata);
	}
	Linefeed();
    }
    if (AnaError)
	Dataout("(Matrix aborted)>");
    else
	Dataout("(Matrix solved)>");
}


/*%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%*/
/*    The code for a 'safe but slow' way of doing timouts
      The use requires commenting out variable 'Quit' and adding
      the following variable declaration. In addition, comment out
      the watchdog and timinit procedures and add the following                 */
/*%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%*/


/*==============================================================================*/
/*       The following procedures handle the watchdog timer  (old)              */
/*==============================================================================*/


/******************************************************************************/
/*                 Old Procedure for checking timer                           */
/******************************************************************************/

int stepcount = 0;


/*
 *---------------------------------------------------------------------
 * AnaQuit --
 *---------------------------------------------------------------------
 */

boolean
AnaQuit(void)
{
    boolean AnaResult;

    AnaResult = false;
    stepcount++;
    if (timers_sysclock() > AnaStoptime)
    {
	/* printf("Count = %d\n", stepcount); */
	stepcount = 0;
	return true;
    }
    else
    {
	return false;
    }
}


/*
 *---------------------------------------------------------------------
 * AnaTimeinit --
 *
 * Old Procedure For resetting watchdog count
 *---------------------------------------------------------------------
 */

void
AnaTimeinit(void)
{
    AnaLogglobals->acttool->nexttstep = 0.0;
    AnaStoptime = timers_sysclock() + AnaLogglobals->fastspeed;
    stepcount = 0;
}

/*
 *---------------------------------------------------------------------
 * AnaParamUpdate --
 *
 * Updates calculated parameters after changes
 *---------------------------------------------------------------------
 */

void
AnaParamUpdate(void)
{
    AnaPhysical.Ut = (AnaPhysical.k * AnaPhysical.T) / AnaPhysical.q;

    if (AnaPhysical.T < 150)
	AnaGenFab.Eg = (1.1700 + 1.059e-5 * AnaPhysical.T -
			6.05e-7 * AnaPhysical.T * AnaPhysical.T) *
		       AnaPhysical.q;
    else
	AnaGenFab.Eg = (1.1785 - 9.025e-5 * AnaPhysical.T -
			3.05e-7 * AnaPhysical.T * AnaPhysical.T) *
		       AnaPhysical.q;
    AnaGenFab.ni = 1.640e15 * pow(AnaPhysical.T, 1.706) *
		   exp(-AnaGenFab.Eg / (2 * AnaPhysical.k * AnaPhysical.T));

    AnaNFab.Cox = AnaPhysical.e_ox / AnaNFab.Tox;
    AnaPFab.Cox = AnaPhysical.e_ox / AnaPFab.Tox;

    AnaNFab.mu =
	    AnaNFab.del_mu * AnaNFab.mu0 * pow((AnaPhysical.T / 300), -2.42);
    AnaPFab.mu =
	    AnaPFab.del_mu * AnaPFab.mu0 * pow((AnaPhysical.T / 300), -2.30);
}


/* End. */
