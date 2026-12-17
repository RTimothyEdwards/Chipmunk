/* "AnaLOG", the analog simulator for LOG.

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
 * dtoa.c --
 *
 *	DTOA, a digital to analog interface.  Pin 1 is the analog output and
 *	pin 2 the digital input.  The output is a voltage source with an
 *	internal resistance.  Its voltage goes from one level to the other in
 *	the rise or fall time when the input changes.  When nothing drives
 *	the input, the output is not driven either.
 *
 *	The analog simulator takes the input at the start of each time step,
 *	and ends a step at the time when the input changes (see main.c).
 */

#include "psys/p2c.h"

#include "dtoa.h"
#include "simasm.h"


/* Attributes */
#define N_Res 0
#define N_Vlow 1
#define N_Vhigh 2
#define N_Rise 3
#define N_Fall 4
#define Cstart 5 /* the capacitance of the output pin */

#define Gatename "DTOA"


typedef struct DtoaConst
{
    double Conductance;
    log_dig_value Input; /* the input for the present time step */
    double Time;         /* when the input changed */
    double FromV;        /* the output voltage at that time */
    double Videal, NewVideal;
} DtoaConst;


typedef struct ICDtoa
{
    double ICRes;
    double ICVlow;
    double ICVhigh;
    double ICRise;
    double ICFall;
} ICDtoa;


/*
 *---------------------------------------------------------------------
 * Idealvoltage --
 *
 *	The voltage of the source at time t.
 *---------------------------------------------------------------------
 */

static double
Idealvoltage(log_grec *inst, DtoaConst *var, double t)
{
    double To, Ramp, Ratio;

    if (var->Input == log_one)
    {
	To = inst->attr[N_Vhigh].r;
	Ramp = inst->attr[N_Rise].r;
    }
    else
    {
	To = inst->attr[N_Vlow].r;
	Ramp = inst->attr[N_Fall].r;
    }
    Ratio = (t - var->Time) / Ramp;
    if (Ratio >= 1)
	return To;
    if (Ratio <= 0)
	return var->FromV;
    return var->FromV + Ratio * (To - var->FromV);
}


/*
 *---------------------------------------------------------------------
 * Digitalinput --
 *
 *	The value of the input pin, or None if it is not on a digital node.
 *---------------------------------------------------------------------
 */

static log_dig_value
Digitalinput(log_grec *inst)
{
    if (inst->pin[1] == NULL || inst->pin[1]->simtype->simtype != 16 ||
	inst->pin[1]->info == NULL)
	return log_none;
    return ((nodeinfo *)inst->pin[1]->info)->v;
}


/*
 *---------------------------------------------------------------------
 * Dtoa_Changed --
 *
 *	True if the input is not the one of the present time step.
 *---------------------------------------------------------------------
 */

boolean
Dtoa_Changed(log_grec *inst)
{
    DtoaConst *var;

    var = (DtoaConst *)((Anainstlist *)inst->info)->InstVar;
    return (Digitalinput(inst) != var->Input);
}


/*
 *---------------------------------------------------------------------
 * Dtoa_Sample --
 *
 *	Take the input for the time step that begins at AnaAccum.
 *---------------------------------------------------------------------
 */

void
Dtoa_Sample(log_grec *inst)
{
    DtoaConst *var;
    log_dig_value v;
    AnaExt_rec *Pin1Ptr;

    var = (DtoaConst *)((Anainstlist *)inst->info)->InstVar;
    v = Digitalinput(inst);
    if (v == var->Input)
	return;
    if (var->Input == log_none)
    {
	/* not driven before: start at the voltage of the node */
	Pin1Ptr = (AnaExt_rec *)inst->pin[0]->info;
	var->FromV = (Pin1Ptr->ltimestep == AnaNotyet) ? var->Videal
						       : Pin1Ptr->ltimestep;
    }
    else
	var->FromV = var->Videal;
    var->Time = AnaAccum;
    var->Input = v;
}


/*
 *---------------------------------------------------------------------
 * Ex_Dtoa --
 *---------------------------------------------------------------------
 */

static void
Ex_Dtoa(Analog_action *act)
{
    AnaExt_rec *Pin1Ptr;
    long Pin1;
    DtoaConst *var;
    log_grec *inst;
    AnaMatRec *mat;

    inst = act->inst;
    var = (DtoaConst *)((Anainstlist *)inst->info)->InstVar;
    Pin1Ptr = (AnaExt_rec *)inst->pin[0]->info;
    Pin1 = Pin1Ptr->nodenum;
    if (var->Input != log_none)
    {
	var->NewVideal = Idealvoltage(inst, var, AnaAccum + AnaDt);
	mat = AnaSystem;
	mat->Mat[Pin1][AnaSysCol] +=
		var->Conductance * (var->NewVideal - Pin1Ptr->last);
	mat->Mat[Pin1][Pin1] += var->Conductance;
	mat->MatNZ[Pin1][AnaSysCol] = true;
	mat->MatNZ[Pin1][Pin1] = true;
    }
    else
	var->NewVideal = var->Videal;
    AnaCapex(inst);
}


/*
 *---------------------------------------------------------------------
 * Iin_Dtoa --
 *
 *	The current out of the output pin, for current meters.
 *---------------------------------------------------------------------
 */

static void
Iin_Dtoa(Analog_action *act)
{
    DtoaConst *var;
    log_grec *inst;
    double V;

    inst = act->inst;
    var = (DtoaConst *)((Anainstlist *)inst->info)->InstVar;
    if (act->pin != 0)
	return;
    if (var->Input != log_none)
    {
	V = ((AnaExt_rec *)inst->pin[0]->info)->now;
	act->Iin += var->Conductance *
		    (V - Idealvoltage(inst, var, AnaAccum + AnaDtlast));
    }
    AnaCapIin(act);
}


/*
 *---------------------------------------------------------------------
 * GetCnf_Dtoa --
 *---------------------------------------------------------------------
 */

static void
GetCnf_Dtoa(ICDtoa *NewIC)
{
    boolean Found;
    char Arg[256], Keyword[256];

    do
    {
	AnaGetcommand("DTOA", Arg, &Found);
	if (Found)
	{
	    (*AnaLogglobals->hook.getword)(Arg, Keyword);
	    if (!strcmp(Keyword, "RES"))
		NewIC->ICRes = AnaCnfReal(Keyword, Arg, NewIC->ICRes);
	    else if (!strcmp(Keyword, "VLOW"))
		NewIC->ICVlow = AnaCnfReal(Keyword, Arg, NewIC->ICVlow);
	    else if (!strcmp(Keyword, "VHIGH"))
		NewIC->ICVhigh = AnaCnfReal(Keyword, Arg, NewIC->ICVhigh);
	    else if (!strcmp(Keyword, "RISE"))
		NewIC->ICRise = AnaCnfReal(Keyword, Arg, NewIC->ICRise);
	    else if (!strcmp(Keyword, "FALL"))
		NewIC->ICFall = AnaCnfReal(Keyword, Arg, NewIC->ICFall);
	}
    } while (Found);
}


/*
 *---------------------------------------------------------------------
 * initlib_Dtoa --
 *---------------------------------------------------------------------
 */

static void
initlib_Dtoa(Analog_action *act)
{
    AnaCell_rec *NewCell;
    ICDtoa *NewIC;

    NewCell = (AnaCell_rec *)Malloc(sizeof(AnaCell_rec));
    NewCell->simulatable = true;
    NewCell->intr_cell = 0;
    NewCell->phase = Anacomplex;
    NewCell->plist_cell = AnaNewpinlist(act->kind->numpins);
    NewCell->plist_cell[0].standalone = false;
    NewCell->plist_cell[0].active = true;
    NewCell->plist_cell[1].standalone = true; /* the digital input */
    NewCell->plist_cell[1].active = false;
    NewIC = (ICDtoa *)Malloc(sizeof(ICDtoa));
    NewIC->ICRes = 50.0;
    NewIC->ICVlow = 0.0;
    NewIC->ICVhigh = AnaVdd;
    NewIC->ICRise = 1e-9;
    NewIC->ICFall = 1e-9;
    GetCnf_Dtoa(NewIC);
    NewCell->Ainfo = (void *)NewIC;
    act->kind->info = (void *)NewCell;
}


/*
 *---------------------------------------------------------------------
 * Resetvar --
 *---------------------------------------------------------------------
 */

static void
Resetvar(DtoaConst *var)
{
    var->Input = log_none;
    var->Time = -1e20;
    var->FromV = 0.0;
    var->Videal = 0.0;
    var->NewVideal = 0.0;
}


/*
 *---------------------------------------------------------------------
 * Check_Dtoa --
 *
 *	Accept or refuse a new value of an attribute.
 *---------------------------------------------------------------------
 */

static boolean
Check_Dtoa(log_grec *inst, long Attrnum)
{
    DtoaConst *var;
    log_gattrrec *a;

    var = (DtoaConst *)((Anainstlist *)inst->info)->InstVar;
    a = &inst->attr[Attrnum];
    if (a->blnk)
	return false;
    switch (Attrnum)
    {
	case N_Res:
	    if (a->r <= 0 || a->r > AnaResTooBig)
		return false;
	    var->Conductance = 1 / a->r;
	    break;

	case N_Vlow:
	case N_Vhigh:
	    if (a->r < AnaLowest || a->r > AnaHighest)
		return false;
	    break;

	case N_Rise:
	case N_Fall:
	    if (a->r <= 0 || a->r > AnaTimeTooBig)
		return false;
	    break;
    }
    return true;
}


/*
 *---------------------------------------------------------------------
 * Attr_Dtoa --
 *---------------------------------------------------------------------
 */

static void
Attr_Dtoa(Analog_action *act)
{
    if (act->attrnum >= Cstart)
	AnaCapattrinsert(Cstart, act->attrnum, act->inst, &act->ok);
    else
	act->ok = Check_Dtoa(act->inst, act->attrnum);
}


/*
 *---------------------------------------------------------------------
 * Newgate_Dtoa --
 *---------------------------------------------------------------------
 */

static void
Newgate_Dtoa(Analog_action *act)
{
    DtoaConst *var;
    ICDtoa *IC;
    log_grec *inst;
    long Index;

    inst = act->inst;
    IC = (ICDtoa *)((AnaCell_rec *)inst->kind->info)->Ainfo;
    var = (DtoaConst *)Malloc(sizeof(DtoaConst));
    ((Anainstlist *)inst->info)->InstVar = (void *)var;
    Resetvar(var);
    var->Conductance = 1 / IC->ICRes;
    AnaCapInit(inst);
    inst->attr[N_Res].r = IC->ICRes;
    inst->attr[N_Vlow].r = IC->ICVlow;
    inst->attr[N_Vhigh].r = IC->ICVhigh;
    inst->attr[N_Rise].r = IC->ICRise;
    inst->attr[N_Fall].r = IC->ICFall;
    for (Index = 0; Index < Cstart; Index++)
    {
	inst->attr[Index].blnk = false;
	inst->attr[Index].changed = true;
    }
}


/*
 *---------------------------------------------------------------------
 * Copygate_Dtoa --
 *---------------------------------------------------------------------
 */

static void
Copygate_Dtoa(Analog_action *act)
{
    DtoaConst *var, *old;

    old = (DtoaConst *)((Anainstlist *)AnaLogglobals->actgate2->info)->InstVar;
    var = (DtoaConst *)Malloc(sizeof(DtoaConst));
    *var = *old;
    ((Anainstlist *)act->inst->info)->InstVar = (void *)var;
    AnaCapCopy(act->inst);
}


/*
 *---------------------------------------------------------------------
 * Dispose_Dtoa --
 *---------------------------------------------------------------------
 */

static void
Dispose_Dtoa(Analog_action *act)
{
    Free(((Anainstlist *)act->inst->info)->InstVar);
    AnaCapDispose(act->inst);
}


/*
 *---------------------------------------------------------------------
 * Readgate_Dtoa --
 *
 *	The state is not saved: the output follows the input again.
 *---------------------------------------------------------------------
 */

static void
Readgate_Dtoa(Analog_action *act)
{
    DtoaConst *var;
    log_grec *inst;

    AnaCapattrread(act->inst);
    inst = act->inst;
    var = (DtoaConst *)((Anainstlist *)inst->info)->InstVar;
    var->Conductance = 1 / inst->attr[N_Res].r;
    Resetvar(var);
}


/*
 *---------------------------------------------------------------------
 * Probe_Dtoa --
 *---------------------------------------------------------------------
 */

static void
Probe_Dtoa(Analog_action *act)
{
    DtoaConst *var;
    char text[256], msg[256];

    var = (DtoaConst *)((Anainstlist *)act->inst->info)->InstVar;
    AnaScoreboard(Gatename, AnaMessGate1);
    switch (var->Input)
    {
	case log_one:
	    AnaScoreboard("Input is 1", AnaMessGate2);
	    break;

	case log_zero:
	    AnaScoreboard("Input is 0", AnaMessGate2);
	    break;

	default:
	    AnaScoreboard("Input not driven", AnaMessGate2);
	    break;
    }
    if (var->Input == log_none)
	AnaScoreboard("Output not driven", AnaMessGate3);
    else
    {
	sprintf(msg, "V = %s (ideal)", AnaProbeVoltStr(text, var->Videal));
	AnaScoreboard(msg, AnaMessGate3);
    }
    AnaScoreboard("$", AnaMessGate4);
}


/*
 *---------------------------------------------------------------------
 * Log_dtoa_initlib_32 --
 *---------------------------------------------------------------------
 */

void
Log_dtoa_initlib_32(Analog_action *act)
{
    DtoaConst *var;

    switch (act->action)
    {
	case Analog_act_newkind:
	    initlib_Dtoa(act);
	    break;

	case Analog_act_ex:
	    Ex_Dtoa(act);
	    break;

	case Analog_act_update:
	    AnaCapUpdate(act->inst);
	    var = (DtoaConst *)((Anainstlist *)act->inst->info)->InstVar;
	    var->Videal = var->NewVideal;
	    break;

	case Analog_act_pass1:
	    AnaCappass1(act->inst);
	    break;

	case Analog_act_pass2:
	    AnaCappass2(act->inst);
	    break;

	case Analog_act_attrchange:
	    Attr_Dtoa(act);
	    break;

	case Analog_act_reset:
	    AnaCapReset(act->inst);
	    Resetvar((DtoaConst *)((Anainstlist *)act->inst->info)->InstVar);
	    break;

	case Analog_act_newgate:
	    Newgate_Dtoa(act);
	    break;

	case Analog_act_copygate:
	    Copygate_Dtoa(act);
	    break;

	case Analog_act_disposegate:
	    Dispose_Dtoa(act);
	    break;

	case Analog_act_openconfig:
	    AnaCapattrload(Cstart, act->inst, act->ok);
	    break;

	case Analog_act_readgate:
	    Readgate_Dtoa(act);
	    break;

	case Analog_act_writegate:
	    AnaCapattrwrite(act->inst);
	    break;

	case Analog_act_Iin:
	    Iin_Dtoa(act);
	    break;

	case Analog_act_probe:
	    Probe_Dtoa(act);
	    break;
    }
}


/* End. */
