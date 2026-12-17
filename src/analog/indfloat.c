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
 * indfloat.c --
 *
 *	INDFLOAT, an inductor between pin 1 and pin 2.  The current I flows
 *	from pin 1 through the inductor to pin 2, and L dI/dt = V1 - V2.  As
 *	for the capacitors, a time step is calculated with the backward
 *	Euler method: at the end of a step of length dt
 *
 *		I = Imem + (dt / L) * (V1 - V2)
 *
 *	where Imem is the current at the end of the step before.  Within a
 *	step the inductor is a conductance dt / L and a current source Imem.
 *
 *	The analog simulator chooses the time step by the change of the node
 *	voltages, which says little about the current of an inductor (in an
 *	LC circuit with a small voltage, a step can become as long as a
 *	period).  So the inductor estimates the error of the backward Euler
 *	method, dt^2 / 2 times the second derivative of the current, and asks
 *	for a smaller step when it is more than RELTOL times the current plus
 *	ABSTOL, as SPICE does.  RELTOL is smaller than SPICE's 1e-3, as
 *	backward Euler damps an oscillation more than the trapezoidal rule
 *	of SPICE: an LC circuit then loses a few percent too much per cycle.
 */

#include "psys/p2c.h"

#include "indfloat.h"


/* Attributes */
#define N_Ind 0    /* inductance */
#define N_Imem 1   /* the present current */
#define N_Ireset 2 /* the current after a reset */
#define Cstart 3   /* the capacitances of the pins */

#define GateName "Inductor"

#define RELTOL 1e-4  /* allowed error, relative to the current */
#define ABSTOL 1e-12 /* and in amperes */


typedef struct IndfloatConst
{
    double Imem;   /* the current at the end of the last time step */
    double Iprev;  /* and at the end of the one before */
    double Dtprev; /* the length of the last time step, or 0 */
    double Ireset; /* the current after a reset, or AnaNotyet */
    double G;      /* dt / L */
} IndfloatConst;


typedef struct ICIndfloat
{
    double ICInd;
} ICIndfloat;


/*
 *---------------------------------------------------------------------
 * Current --
 *
 *	The current through the inductor at the end of the present time
 *	step, with the voltages V1 and V2.
 *---------------------------------------------------------------------
 */

static double
Current(IndfloatConst *var, double V1, double V2)
{
    return var->Imem + var->G * (V1 - V2);
}


/*
 *---------------------------------------------------------------------
 * Checkerror --
 *
 *	Tell the simulator if the time step is too big, or should not grow,
 *	for the current I at its end.
 *---------------------------------------------------------------------
 */

static void
Checkerror(IndfloatConst *var, double I)
{
    double Slope, Oldslope, Error, Tolerance;

    if (var->Dtprev <= 0)
	return; /* no step before */
    Slope = (I - var->Imem) / AnaDt;
    Oldslope = (var->Imem - var->Iprev) / var->Dtprev;
    Error = fabs(Slope - Oldslope) * AnaDt * AnaDt / (AnaDt + var->Dtprev);
    Tolerance = RELTOL * fmax(fabs(I), fabs(var->Imem)) + ABSTOL;
    if (Error > Tolerance)
	AnaGateToobig = true;
    if (Error > Tolerance / 8) /* a doubled step would be too big */
	AnaGateNotsmall = true;
}


/*
 *---------------------------------------------------------------------
 * Ex_Indfloat --
 *---------------------------------------------------------------------
 */

static void
Ex_Indfloat(Analog_action *act)
{
    AnaExt_rec *Pin1Ptr, *Pin2Ptr;
    long Pin1, Pin2;
    double I;
    IndfloatConst *var;
    log_grec *inst;
    AnaMatRec *mat;

    inst = act->inst;
    var = (IndfloatConst *)((Anainstlist *)inst->info)->InstVar;
    Pin1Ptr = (AnaExt_rec *)inst->pin[0]->info;
    Pin2Ptr = (AnaExt_rec *)inst->pin[1]->info;
    Pin1 = Pin1Ptr->nodenum;
    Pin2 = Pin2Ptr->nodenum;
    var->G = AnaDt / inst->attr[N_Ind].r;
    I = Current(var, Pin1Ptr->last, Pin2Ptr->last);
    Checkerror(var, I);
    mat = AnaSystem;
    /* I flows out of pin 1 and into pin 2 */
    mat->Mat[Pin1][AnaSysCol] -= I;
    mat->Mat[Pin2][AnaSysCol] += I;
    mat->Mat[Pin1][Pin1] += var->G;
    mat->Mat[Pin1][Pin2] -= var->G;
    mat->Mat[Pin2][Pin1] -= var->G;
    mat->Mat[Pin2][Pin2] += var->G;
    mat->MatNZ[Pin1][AnaSysCol] = true;
    mat->MatNZ[Pin2][AnaSysCol] = true;
    mat->MatNZ[Pin1][Pin1] = true;
    mat->MatNZ[Pin1][Pin2] = true;
    mat->MatNZ[Pin2][Pin1] = true;
    mat->MatNZ[Pin2][Pin2] = true;
    AnaCapex(inst);
}


/*
 *---------------------------------------------------------------------
 * Update_Indfloat --
 *
 *	Remember the current at the end of the time step that is accepted.
 *---------------------------------------------------------------------
 */

static void
Update_Indfloat(Analog_action *act)
{
    IndfloatConst *var;
    log_grec *inst;

    inst = act->inst;
    var = (IndfloatConst *)((Anainstlist *)inst->info)->InstVar;
    var->Iprev = var->Imem;
    var->Imem = Current(var, ((AnaExt_rec *)inst->pin[0]->info)->now,
			((AnaExt_rec *)inst->pin[1]->info)->now);
    var->Dtprev = AnaDtlast;
    AnaCapUpdate(inst);
}


/*
 *---------------------------------------------------------------------
 * Iin_Indfloat --
 *
 *	The current into a pin, for current meters.
 *---------------------------------------------------------------------
 */

static void
Iin_Indfloat(Analog_action *act)
{
    IndfloatConst *var;
    log_grec *inst;
    double I;

    inst = act->inst;
    var = (IndfloatConst *)((Anainstlist *)inst->info)->InstVar;
    I = Current(var, ((AnaExt_rec *)inst->pin[0]->info)->now,
		((AnaExt_rec *)inst->pin[1]->info)->now);
    switch (act->pin)
    {
	case 0:
	    act->Iin += I;
	    break;

	case 1:
	    act->Iin -= I;
	    break;

	default:
	    fatalerror("Iin_Indfloat: no such pin");
	    break;
    }
    AnaCapIin(act);
}


/*
 *---------------------------------------------------------------------
 * initlib_Indfloat --
 *---------------------------------------------------------------------
 */

static void
initlib_Indfloat(Analog_action *act)
{
    AnaCell_rec *NewCell;
    ICIndfloat *NewIC;
    boolean Found;
    char Arg[256], Keyword[256];

    NewCell = (AnaCell_rec *)Malloc(sizeof(AnaCell_rec));
    NewCell->simulatable = true;
    NewCell->intr_cell = 0;
    NewCell->phase = Anasimple;
    NewCell->plist_cell = AnaNewpinlist(act->kind->numpins);
    NewCell->plist_cell[0].standalone = false;
    NewCell->plist_cell[0].active = true;
    NewCell->plist_cell[1].standalone = false;
    NewCell->plist_cell[1].active = true;
    NewIC = (ICIndfloat *)Malloc(sizeof(ICIndfloat));
    NewIC->ICInd = 1e-6;
    do
    {
	AnaGetcommand("INDFLOAT", Arg, &Found);
	if (Found)
	{
	    (*AnaLogglobals->hook.getword)(Arg, Keyword);
	    if (!strcmp(Keyword, "IND"))
		NewIC->ICInd = AnaCnfReal(Keyword, Arg, NewIC->ICInd);
	}
    } while (Found);
    NewCell->Ainfo = (void *)NewIC;
    act->kind->info = (void *)NewCell;
}


/*
 *---------------------------------------------------------------------
 * Showcurrents --
 *
 *	Put the currents in the attributes that show them.
 *---------------------------------------------------------------------
 */

static void
Showcurrents(log_grec *inst, IndfloatConst *var)
{
    if (inst->attr[N_Imem].r != var->Imem || inst->attr[N_Imem].blnk)
    {
	inst->attr[N_Imem].r = var->Imem;
	inst->attr[N_Imem].blnk = false;
	inst->attr[N_Imem].changed = true;
    }
    inst->attr[N_Ireset].blnk = (var->Ireset == AnaNotyet);
    if (!inst->attr[N_Ireset].blnk)
	inst->attr[N_Ireset].r = var->Ireset;
    inst->attr[N_Ireset].changed = true;
}


/*
 *---------------------------------------------------------------------
 * Attr_Indfloat --
 *---------------------------------------------------------------------
 */

static void
Attr_Indfloat(Analog_action *act)
{
    IndfloatConst *var;
    log_gattrrec *a;

    var = (IndfloatConst *)((Anainstlist *)act->inst->info)->InstVar;
    a = &act->inst->attr[act->attrnum];
    act->ok = true;
    switch (act->attrnum)
    {
	case N_Ind:
	    act->ok = (!a->blnk && a->r > 0 && a->r <= AnaCapTooBig);
	    break;

	case N_Imem:
	    if (a->blnk || fabs(a->r) > AnaITooBig)
		act->ok = false;
	    else
	    {
		var->Imem = a->r;
		var->Iprev = a->r;
		var->Dtprev = 0.0;
	    }
	    break;

	case N_Ireset:
	    if (!a->blnk && fabs(a->r) > AnaITooBig)
		act->ok = false;
	    else
		var->Ireset = a->blnk ? AnaNotyet : a->r;
	    break;

	default:
	    AnaCapattrinsert(Cstart, act->attrnum, act->inst, &act->ok);
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * Newgate_Indfloat --
 *---------------------------------------------------------------------
 */

static void
Newgate_Indfloat(Analog_action *act)
{
    IndfloatConst *var;
    log_grec *inst;

    inst = act->inst;
    var = (IndfloatConst *)Malloc(sizeof(IndfloatConst));
    var->Imem = 0.0;
    var->Iprev = 0.0;
    var->Dtprev = 0.0;
    var->Ireset = AnaNotyet;
    var->G = 0.0;
    ((Anainstlist *)inst->info)->InstVar = (void *)var;
    AnaCapInit(inst);
    inst->attr[N_Ind].r =
	    ((ICIndfloat *)((AnaCell_rec *)inst->kind->info)->Ainfo)->ICInd;
    inst->attr[N_Ind].blnk = false;
    inst->attr[N_Ind].changed = true;
    Showcurrents(inst, var);
}


/*
 *---------------------------------------------------------------------
 * Copygate_Indfloat --
 *---------------------------------------------------------------------
 */

static void
Copygate_Indfloat(Analog_action *act)
{
    IndfloatConst *var;

    var = (IndfloatConst *)Malloc(sizeof(IndfloatConst));
    *var = *(IndfloatConst *)((Anainstlist *)AnaLogglobals->actgate2->info)
		    ->InstVar;
    ((Anainstlist *)act->inst->info)->InstVar = (void *)var;
    AnaCapCopy(act->inst);
}


/*
 *---------------------------------------------------------------------
 * Readgate_Indfloat --
 *---------------------------------------------------------------------
 */

static void
Readgate_Indfloat(Analog_action *act)
{
    IndfloatConst *var;

    AnaCapattrread(act->inst);
    var = (IndfloatConst *)((Anainstlist *)act->inst->info)->InstVar;
    if (!AnaReadstate(&var->Imem))
	var->Imem = 0.0;
    var->Iprev = var->Imem;
    var->Dtprev = 0.0;
    AnaReadstate(&var->Ireset);
}


/*
 *---------------------------------------------------------------------
 * Writegate_Indfloat --
 *---------------------------------------------------------------------
 */

static void
Writegate_Indfloat(Analog_action *act)
{
    IndfloatConst *var;

    AnaCapattrwrite(act->inst);
    var = (IndfloatConst *)((Anainstlist *)act->inst->info)->InstVar;
    fprintf(*AnaLogglobals->actfile, "% .5E\n", var->Imem);
    fprintf(*AnaLogglobals->actfile, "% .5E\n", var->Ireset);
}


/*
 *---------------------------------------------------------------------
 * Probe_Indfloat --
 *---------------------------------------------------------------------
 */

static void
Probe_Indfloat(Analog_action *act)
{
    IndfloatConst *var;
    char text[256], msg[256];

    var = (IndfloatConst *)((Anainstlist *)act->inst->info)->InstVar;
    AnaScoreboard(GateName, AnaMessGate1);
    sprintf(msg, "I = %s", AnaProbeAmpStr(text, var->Imem));
    AnaScoreboard(msg, AnaMessGate2);
    AnaScoreboard("$", AnaMessGate3);
}


/*
 *---------------------------------------------------------------------
 * Log_indfloat_initlib_32 --
 *---------------------------------------------------------------------
 */

void
Log_indfloat_initlib_32(Analog_action *act)
{
    IndfloatConst *var;

    var = NULL;
    if (act->action != Analog_act_newkind &&
	act->action != Analog_act_newgate && act->action != Analog_act_copygate)
	var = (IndfloatConst *)((Anainstlist *)act->inst->info)->InstVar;
    switch (act->action)
    {
	case Analog_act_newkind:
	    initlib_Indfloat(act);
	    break;

	case Analog_act_ex:
	    Ex_Indfloat(act);
	    break;

	case Analog_act_update:
	    Update_Indfloat(act);
	    break;

	case Analog_act_pass1:
	    AnaCappass1(act->inst);
	    break;

	case Analog_act_pass2:
	    AnaCappass2(act->inst);
	    break;

	case Analog_act_attrchange:
	    Attr_Indfloat(act);
	    break;

	case Analog_act_reset:
	    AnaCapReset(act->inst);
	    var->Imem = (var->Ireset == AnaNotyet) ? 0.0 : var->Ireset;
	    var->Iprev = var->Imem;
	    var->Dtprev = 0.0;
	    break;

	case Analog_act_set:
	    var->Ireset = var->Imem;
	    break;

	case Analog_act_clear:
	    var->Ireset = AnaNotyet;
	    break;

	case Analog_act_newgate:
	    Newgate_Indfloat(act);
	    break;

	case Analog_act_copygate:
	    Copygate_Indfloat(act);
	    break;

	case Analog_act_disposegate:
	    Free(var);
	    AnaCapDispose(act->inst);
	    break;

	case Analog_act_openconfig:
	    Showcurrents(act->inst, var);
	    AnaCapattrload(Cstart, act->inst, act->ok);
	    break;

	case Analog_act_readgate:
	    Readgate_Indfloat(act);
	    break;

	case Analog_act_writegate:
	    Writegate_Indfloat(act);
	    break;

	case Analog_act_Iin:
	    Iin_Indfloat(act);
	    break;

	case Analog_act_probe:
	    Probe_Indfloat(act);
	    break;
    }
}


/* End. */
