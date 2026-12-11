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
/* From input file "stdlib.text" */


/*When its time to add subthreshold light, look at IDIFF for new update,
  write procedures*/


#include <p2c/p2c.h>


#define HRES_G
#include "hres.h"


#define N_Voffset 1
#define N_Ipos 2
#define N_Ineg 3
#define N_IKtqn 4

#define N_Leakage 5
#define N_Vt 6
#define N_Early 7
#define N_Ktqn 8
#define N_CapVlow 9
#define N_CapVhigh 10
#define N_CapVdiff 11


#define Cstart 12

/*Actual pin coordinates*/

#define H_Vin 1
#define H_Vout 2
#define H_Vlow 3
#define H_Vhigh 4

#define Gatename "Horizontal Resistor"


typedef struct HresConst
{
    /*Put any internal variables for system here*/
    /*Internal variables for transistor paramters used in model*/

    double IV0;        /*kt/qn for tanh*/
    double IKn2;       /*qn/kt for tanh*/
    double HalfIKn2;   /*0.5*IKn2*/
    double HalfOffset; /*0.5*attr^[Voffset].r*/

    double V0;        /*kt/qn*/
    double Kn1;       /*nfet diode leakage current*(W/L)*/
    double Kn2;       /*qn/kt*/
    double Kn4;       /*Kn1*Expo(Kn2*Vtn)/(Vtn*Vtn)*/
    double TwoKn4;    /*2*Kn4*/
    double Kn5;       /*Expo(-Kn2*Vtn)*/
    double InvVcross; /*Inverse Early Voltage*/

    double Kp1;    /*Kp1/3*/
    double Kp4;    /*Kp4/3*/
    double TwoKp4; /*2*Kp4*/

    double TauVlow, TauVhigh, TauVdiff;

    boolean Limit, OldLimit, NewLimit;

    /*For every 'state variable'*/
    /*OldState:Statetype;*/
    /*Newstate:Statetype;*/
    /*State:statetype;*/
} HresConst;


typedef struct ICHres
{
    double InitVoffset, InitIpos, InitIneg, InitIKtqn;

    double InitLeakage, InitVt, InitEarly, InitKtqn, InitCapVlow, InitCapVhigh,
	    InitCapVdiff;

    double InitCgbVin, InitCgbVout, InitCdbVlow, InitCgbVhigh;
} ICHres;


typedef enum
{
    Positive,
    Negative,
    Zero
} Deltasign;


/*
 *---------------------------------------------------------------------
 * Limitfill --
 *
 * Procedure To Light 'Limiting' Light
 *---------------------------------------------------------------------
 */

static void
Limitfill(Inst, Limitflag, Erase)
    log_grec *Inst;
    boolean Limitflag, Erase;
{
    short LLx, LLy, URx, URy;

    (*AnaLogglobals->hook.hidecursor)();
    LLx = 8;
    URx = 12;
    LLy = 11;
    URy = 7;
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
 * GetCnf_Hres --
 *
 * Cell Installation Procedures
 *---------------------------------------------------------------------
 */

static void
GetCnf_Hres(NewIC)
    ICHres *NewIC;
{
    boolean Found;
    char Arg[256], Keyword[256];
    long Dummy;
    char *STR1;

    do
    {
	AnaGetcommand("HRES", Arg, &Found);
	if (Found)
	{
	    (*AnaLogglobals->hook.getword)(Arg, Keyword);
	    if (!strcmp(Keyword, "VOFFSET"))
	    {
		TRY(try1);
		    NewIC->InitVoffset = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try1);
		    NewIC->InitVoffset = 0.0;
		ENDTRY(try1);
	    }
	    if (!strcmp(Keyword, "IPOS"))
	    {
		TRY(try2);
		    NewIC->InitIpos = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try2);
		    NewIC->InitIpos = 1.0;
		ENDTRY(try2);
	    }
	    if (!strcmp(Keyword, "INEG"))
	    {
		TRY(try3);
		    NewIC->InitIneg = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try3);
		    NewIC->InitIneg = 1.0;
		ENDTRY(try3);
	    }
	    if (!strcmp(Keyword, "IKT/QN"))
	    {
		TRY(try4);
		    NewIC->InitIKtqn = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try4);
		    NewIC->InitIKtqn = 0.04;
		ENDTRY(try4);
	    }
	    if (!strcmp(Keyword, "I0"))
	    {
		TRY(try5);
		    NewIC->InitLeakage = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try5);
		    NewIC->InitLeakage = 5e-17;
		ENDTRY(try5);
	    }
	    if (!strcmp(Keyword, "VT"))
	    {
		TRY(try6);
		    NewIC->InitVt = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try6);
		    NewIC->InitVt = 0.9;
		ENDTRY(try6);
	    }
	    if (!strcmp(Keyword, "EARLY"))
	    {
		TRY(try7);
		    NewIC->InitEarly = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try7);
		    NewIC->InitEarly = 50.0;
		ENDTRY(try7);
	    }
	    if (!strcmp(Keyword, "KT/QN"))
	    {
		TRY(try8);
		    NewIC->InitKtqn = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try8);
		    NewIC->InitKtqn = 0.04;
		ENDTRY(try8);
	    }
	    if (!strcmp(Keyword, "CAPVLOW"))
	    {
		TRY(try9);
		    NewIC->InitCapVlow = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try9);
		    NewIC->InitCapVlow = 10e-15;
		ENDTRY(try9);
	    }
	    if (!strcmp(Keyword, "CAPVHIGH"))
	    {
		TRY(try10);
		    NewIC->InitCapVhigh = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try10);
		    NewIC->InitCapVhigh = 10e-15;
		ENDTRY(try10);
	    }
	    if (!strcmp(Keyword, "CAPVDIFF"))
	    {
		TRY(try11);
		    NewIC->InitCapVdiff = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try11);
		    NewIC->InitCapVdiff = 10e-15;
		ENDTRY(try11);
	    }
	    if (!strcmp(Keyword, "CGBVIN"))
	    {
		TRY(try12);
		    NewIC->InitCgbVin = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try12);
		    NewIC->InitCgbVin = 10e-15;
		ENDTRY(try12);
	    }
	    if (!strcmp(Keyword, "CGBVOUT"))
	    {
		TRY(try13);
		    NewIC->InitCgbVout = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try13);
		    NewIC->InitCgbVout = 10e-15;
		ENDTRY(try13);
	    }
	    if (!strcmp(Keyword, "CDBVLOW"))
	    {
		TRY(try14);
		    NewIC->InitCdbVlow = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try14);
		    NewIC->InitCdbVlow = 10e-15;
		ENDTRY(try14);
	    }
	    if (!strcmp(Keyword, "CGBVHIGH"))
	    {
		TRY(try15);
		    NewIC->InitCgbVhigh = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try15);
		    NewIC->InitCgbVhigh = 10e-15;
		ENDTRY(try15);
	    }
	}
    } while (Found);
}


/*
 *---------------------------------------------------------------------
 * INITLIB_Hres --
 *---------------------------------------------------------------------
 */

static void
INITLIB_Hres(act)
    Analog_32_action *act;
{
    AnaCell_rec *NewCell;
    ICHres *NewIC;

    NewCell = NULL;
    NewCell = (AnaCell_rec *)Malloc(sizeof(AnaCell_rec));
    NewCell->simulatable = true;
    NewCell->intr_cell = 0;
    NewCell->phase = Anacomplex;
    NewCell->plist_cell =
	    (Anapinrec *)Malloc(sizeof(Anapinrec) * act->kind->numpins);
    NewCell->plist_cell[H_Vin - 1].standalone = false;
    NewCell->plist_cell[H_Vin - 1].active = true;
    NewCell->plist_cell[H_Vout - 1].standalone = false;
    NewCell->plist_cell[H_Vout - 1].active = true;
    NewCell->plist_cell[H_Vlow - 1].standalone = false;
    NewCell->plist_cell[H_Vlow - 1].active = true;
    NewCell->plist_cell[H_Vhigh - 1].standalone = false;
    NewCell->plist_cell[H_Vhigh - 1].active = true;
    NewIC = (ICHres *)Malloc(sizeof(ICHres));
    NewIC->InitVoffset = 0.0;
    NewIC->InitIpos = 1.0;
    NewIC->InitIneg = 1.0;
    NewIC->InitIKtqn = 0.04;
    NewIC->InitLeakage = 5e-17;
    NewIC->InitVt = 0.9;
    NewIC->InitEarly = 50.0;
    NewIC->InitKtqn = 0.04;
    NewIC->InitCapVlow = 10e-15;
    NewIC->InitCapVhigh = 10e-15;
    NewIC->InitCapVdiff = 10e-15;
    NewIC->InitCgbVin = 10e-15;
    NewIC->InitCgbVout = 10e-15;
    NewIC->InitCdbVlow = 10e-15;
    NewIC->InitCgbVhigh = 10e-15;
    GetCnf_Hres(NewIC);
    NewCell->Ainfo = (void *)NewIC;
    act->kind->info = (void *)NewCell;
} /*Hres_Initlib*/


/*Some useful constants from globals (in addition to Vdd,Highest,Lowest,0)
      CapTooSmall=1e-60;
      CapTooBig=1e3;
      ResTooSmall=1e-15;
      ResTooBig=1e15;
      ITooBig=1e15;
      ITooSmall=1e-60;
      VTooBig=1e3;
      VTooSmall=1e-60;
      PhaseTooBig=1e3;
      FreqTooBig=1e5;
      TimeTooBig=1e60;
      TimeTooSmall=1e-60;*/


/*
 *---------------------------------------------------------------------
 * Hrescheck --
 *---------------------------------------------------------------------
 */

static boolean
Hrescheck(Inst, Attrnum)
    log_grec *Inst;
    long Attrnum;
{
    boolean Result;
    HresConst *HresVar;
    Anainstlist *A_Gate;

    Result = true;
    A_Gate = (Anainstlist *)Inst->info;
    HresVar = (HresConst *)A_Gate->InstVar;
    switch (Attrnum)
    {
	case N_Voffset:
	    if (fabs(Inst->attr[Attrnum - 1].r) > AnaVdd ||
		Inst->attr[Attrnum - 1].blnk)
		Result = false;
	    else
		HresVar->HalfOffset = Inst->attr[Attrnum - 1].r / 2;
	    break;

	case N_Ipos:
	    if (Inst->attr[Attrnum - 1].r <= 0 || Inst->attr[Attrnum - 1].blnk)
		Result = false;
	    break;

	case N_Ineg:
	    if (Inst->attr[Attrnum - 1].r <= 0 || Inst->attr[Attrnum - 1].blnk)
		Result = false;
	    break;

	case N_IKtqn:
	    if ((unsigned)Inst->attr[N_IKtqn - 1].r > 1 ||
		Inst->attr[N_IKtqn - 1].blnk)
		Result = false;
	    else
	    {
		HresVar->IV0 = Inst->attr[N_IKtqn - 1].r;
		HresVar->IKn2 = 1 / HresVar->IV0;
		HresVar->HalfIKn2 = HresVar->IKn2 / 2;
	    }
	    break;

	case N_Vt:
	    if (Inst->attr[N_Vt - 1].r < -AnaVdd ||
		Inst->attr[N_Vt - 1].r > AnaVdd || Inst->attr[N_Vt - 1].blnk ||
		Inst->attr[N_Vt - 1].r == 0)
		Result = false;
	    else
	    {
		HresVar->Kn4 =
			HresVar->Kn1 *
			AnaExpo(HresVar->Kn2 * Inst->attr[N_Vt - 1].r) /
			(Inst->attr[N_Vt - 1].r * Inst->attr[N_Vt - 1].r);
		HresVar->Kp4 = HresVar->Kn4 / 3;
		HresVar->TwoKn4 = 2 * HresVar->Kn4;
		HresVar->TwoKp4 = 2 * HresVar->Kp4;
		HresVar->Kn5 = AnaExpo(-HresVar->Kn2 * Inst->attr[N_Vt - 1].r);
	    }
	    break;

	case N_Leakage:
	    if ((unsigned)Inst->attr[N_Leakage - 1].r > 1 ||
		Inst->attr[N_Leakage - 1].blnk)
		Result = false;
	    else
	    {
		HresVar->Kn1 = Inst->attr[N_Leakage - 1].r;
		HresVar->Kp1 = HresVar->Kn1 / 3;
		HresVar->Kn4 =
			HresVar->Kn1 *
			AnaExpo(HresVar->Kn2 * Inst->attr[N_Vt - 1].r) /
			(Inst->attr[N_Vt - 1].r * Inst->attr[N_Vt - 1].r);
		HresVar->Kp4 = HresVar->Kn4 / 3;
		HresVar->TwoKn4 = 2 * HresVar->Kn4;
		HresVar->TwoKp4 = 2 * HresVar->Kp4;
	    }
	    break;

	case N_Early:
	    if (Inst->attr[N_Early - 1].r <= 0 ||
		Inst->attr[N_Early - 1].r > AnaVTooBig)
		Result = false;
	    else
	    {
		if (Inst->attr[N_Early - 1].blnk)
		    HresVar->InvVcross = 0.0;
		else
		    HresVar->InvVcross = 1 / Inst->attr[N_Early - 1].r;
	    }
	    break;

	case N_Ktqn:
	    if ((unsigned)Inst->attr[N_Ktqn - 1].r > 1 ||
		Inst->attr[N_Ktqn - 1].blnk)
		Result = false;
	    else
	    {
		HresVar->V0 = Inst->attr[N_Ktqn - 1].r;
		HresVar->Kn2 = 1 / HresVar->V0;
		HresVar->Kn4 =
			HresVar->Kn1 *
			AnaExpo(HresVar->Kn2 * Inst->attr[N_Vt - 1].r) /
			(Inst->attr[N_Vt - 1].r * Inst->attr[N_Vt - 1].r);
		HresVar->Kp4 = HresVar->Kn4 / 3;
		HresVar->TwoKn4 = 2 * HresVar->Kn4;
		HresVar->TwoKp4 = 2 * HresVar->Kp4;
		HresVar->Kn5 = AnaExpo(-HresVar->Kn2 * Inst->attr[N_Vt - 1].r);
	    }
	    break;
    }
    return Result;

    /*Recompute all internal variables that depend on it*/
    /*Recompute all internal variables that depend on it*/
}


/*
 *---------------------------------------------------------------------
 * Attr_Hres --
 *---------------------------------------------------------------------
 */

static void
Attr_Hres(act)
    Analog_32_action *act;
{
    long Attrnum;

    Attrnum = act->pin;
    if (Attrnum >= Cstart && Attrnum <= Cstart + 11)
    {
	AnaCapattrinsert((long)Cstart, Attrnum, act->inst, &act->ok);
	return;
    }
    if ((unsigned long)Attrnum < 32 &&
	((1L << Attrnum) &
	 ((1L << N_CapVlow) | (1L << N_CapVhigh) | (1L << N_CapVdiff))) != 0)
	act->ok = AnaCrange(act->inst, Attrnum, true);
    else
	act->ok = Hrescheck(act->inst, Attrnum);
}


/*
 *---------------------------------------------------------------------
 * Newgate_Hres --
 *---------------------------------------------------------------------
 */

static void
Newgate_Hres(act)
    Analog_32_action *act;
{
    HresConst *HresVar;
    Anainstlist *A_Gate;
    AnaCell_rec *Cellptr;
    ICHres *ICptr;
    log_grec *inst;

    Cellptr = (AnaCell_rec *)act->inst->kind->info;
    ICptr = (ICHres *)Cellptr->Ainfo;
    HresVar = (HresConst *)Malloc(sizeof(HresConst));
    HresVar->HalfOffset = ICptr->InitVoffset / 2;
    HresVar->IV0 = ICptr->InitIKtqn;
    HresVar->IKn2 = 1 / HresVar->IV0;
    HresVar->HalfIKn2 = HresVar->IKn2 / 2;
    HresVar->V0 = ICptr->InitKtqn;     /*kt/qn*/
    HresVar->Kn1 = ICptr->InitLeakage; /*nfet diode leakage current*1*/
    HresVar->Kp1 = HresVar->Kn1 / 3;   /*pfet diode leakage current*1*/
    HresVar->Kn2 = 1 / HresVar->V0;    /*qn/kt*/
    HresVar->Kn4 = HresVar->Kn1 * AnaExpo(HresVar->Kn2 * ICptr->InitVt) /
		   (ICptr->InitVt * ICptr->InitVt);
    /*Kn1*Expo(Kn2*Vtn)/(Vtn*Vtn)*/
    HresVar->Kp4 = HresVar->Kn4 / 3;                       /*p equivalent*/
    HresVar->TwoKn4 = 2 * HresVar->Kn4;                    /*2*Kn4*/
    HresVar->TwoKp4 = 2 * HresVar->Kp4;                    /*2*Kp4*/
    HresVar->Kn5 = AnaExpo(-HresVar->Kn2 * ICptr->InitVt); /*Expo(-Kn2*Vtn)*/
    if (ICptr->InitEarly == 0)
	HresVar->InvVcross = 0.0;
    else
	HresVar->InvVcross = 1 / ICptr->InitEarly;
    HresVar->Limit = false;
    HresVar->OldLimit = false;
    HresVar->NewLimit = false;
    /*Give internal variables values derived from initial attribute values*/
    A_Gate = (Anainstlist *)act->inst->info;
    A_Gate->InstVar = (void *)HresVar;
    AnaCapInit(act->inst); /*Initialize attributes of Cstart*/
    A_Gate->Pininfo[H_Vin - 1].Cap = ICptr->InitCgbVin;
    A_Gate->Pininfo[H_Vout - 1].Cap = ICptr->InitCgbVout;
    A_Gate->Pininfo[H_Vlow - 1].Cap = ICptr->InitCdbVlow;
    A_Gate->Pininfo[H_Vhigh - 1].Cap = ICptr->InitCgbVhigh;
    inst = act->inst;
    inst->attr[N_Voffset - 1].r = ICptr->InitVoffset;
    inst->attr[N_Voffset - 1].blnk = false;
    inst->attr[N_Voffset - 1].changed = true;
    inst->attr[N_Ipos - 1].r = ICptr->InitIpos;
    inst->attr[N_Ipos - 1].blnk = false;
    inst->attr[N_Ipos - 1].changed = true;
    inst->attr[N_Ineg - 1].r = ICptr->InitIneg;
    inst->attr[N_Ineg - 1].blnk = false;
    inst->attr[N_Ineg - 1].changed = true;
    inst->attr[N_IKtqn - 1].r = ICptr->InitIKtqn;
    inst->attr[N_IKtqn - 1].blnk = false;
    inst->attr[N_IKtqn - 1].changed = true;
    inst->attr[N_Leakage - 1].r = ICptr->InitLeakage;
    inst->attr[N_Leakage - 1].blnk = false;
    inst->attr[N_Leakage - 1].changed = true;
    inst->attr[N_Vt - 1].r = ICptr->InitVt;
    inst->attr[N_Vt - 1].blnk = false;
    inst->attr[N_Vt - 1].changed = true;
    inst->attr[N_Early - 1].r = ICptr->InitEarly;
    inst->attr[N_Early - 1].blnk = false;
    inst->attr[N_Early - 1].changed = true;
    inst->attr[N_Ktqn - 1].r = ICptr->InitKtqn;
    inst->attr[N_Ktqn - 1].blnk = false;
    inst->attr[N_Ktqn - 1].changed = true;
    inst->attr[N_CapVlow - 1].r = ICptr->InitCapVlow;
    inst->attr[N_CapVlow - 1].blnk = false;
    inst->attr[N_CapVlow - 1].changed = true;
    inst->attr[N_CapVhigh - 1].r = ICptr->InitCapVhigh;
    inst->attr[N_CapVhigh - 1].blnk = false;
    inst->attr[N_CapVhigh - 1].changed = true;
    inst->attr[N_CapVdiff - 1].r = ICptr->InitCapVdiff;
    inst->attr[N_CapVdiff - 1].blnk = false;
    inst->attr[N_CapVdiff - 1].changed = true;
}

/*
 *---------------------------------------------------------------------
 * Copygate_Hres --
 *---------------------------------------------------------------------
 */

static void
Copygate_Hres(act)
    Analog_32_action *act;
{
    HresConst *HresVar, *Old_Hresvar;
    Anainstlist *A_Gate, *A_Oldgate;

    A_Oldgate = (Anainstlist *)AnaLogglobals->actgate2->info;
    Old_Hresvar = (HresConst *)A_Oldgate->InstVar;
    HresVar = (HresConst *)Malloc(sizeof(HresConst));
    *HresVar = *Old_Hresvar;
    A_Gate = (Anainstlist *)act->inst->info;
    A_Gate->InstVar = (void *)HresVar;
    AnaCapCopy(act->inst);
}


/*
 *---------------------------------------------------------------------
 * Dispose_Hres --
 *---------------------------------------------------------------------
 */

static void
Dispose_Hres(act)
    Analog_32_action *act;
{
    HresConst *HresVar;
    Anainstlist *A_Gate;

    A_Gate = (Anainstlist *)act->inst->info;
    HresVar = (HresConst *)A_Gate->InstVar;
    Free(HresVar);
    AnaCapDispose(act->inst);
}


/*
 *---------------------------------------------------------------------
 * Readgate_Hres --
 *---------------------------------------------------------------------
 */

static void
Readgate_Hres(act)
    Analog_32_action *act;
{
    HresConst *HresVar;
    Anainstlist *A_Gate;
    AnaCell_rec *Cellptr;
    ICHres *ICptr;
    log_grec *gate;

    AnaCapattrread((long)Cstart, act->inst); /*Read capacitors*/
    A_Gate = (Anainstlist *)act->inst->info;
    HresVar = (HresConst *)A_Gate->InstVar;
    if (!AnaOldmodel)
    {
	Cellptr = (AnaCell_rec *)act->inst->kind->info;
	ICptr = (ICHres *)Cellptr->Ainfo;
	A_Gate->Pininfo[H_Vin - 1].Cap = ICptr->InitCgbVin;
	A_Gate->Pininfo[H_Vout - 1].Cap = ICptr->InitCgbVout;
	A_Gate->Pininfo[H_Vlow - 1].Cap = ICptr->InitCdbVlow;
	A_Gate->Pininfo[H_Vhigh - 1].Cap = ICptr->InitCgbVhigh;
	gate = act->inst;
	gate->attr[N_Voffset - 1].r = ICptr->InitVoffset;
	gate->attr[N_Voffset - 1].blnk = false;
	gate->attr[N_Voffset - 1].changed = true;
	gate->attr[N_Ipos - 1].r = ICptr->InitIpos;
	gate->attr[N_Ipos - 1].blnk = false;
	gate->attr[N_Ipos - 1].changed = true;
	gate->attr[N_Ineg - 1].r = ICptr->InitIneg;
	gate->attr[N_Ineg - 1].blnk = false;
	gate->attr[N_Ineg - 1].changed = true;
	gate->attr[N_IKtqn - 1].r = ICptr->InitIKtqn;
	gate->attr[N_IKtqn - 1].blnk = false;
	gate->attr[N_IKtqn - 1].changed = true;
	gate->attr[N_Leakage - 1].r = ICptr->InitLeakage;
	gate->attr[N_Leakage - 1].blnk = false;
	gate->attr[N_Leakage - 1].changed = true;
	gate->attr[N_Vt - 1].r = ICptr->InitVt;
	gate->attr[N_Vt - 1].blnk = false;
	gate->attr[N_Vt - 1].changed = true;
	gate->attr[N_Early - 1].r = ICptr->InitEarly;
	gate->attr[N_Early - 1].blnk = false;
	gate->attr[N_Early - 1].changed = true;
	gate->attr[N_Ktqn - 1].r = ICptr->InitKtqn;
	gate->attr[N_Ktqn - 1].blnk = false;
	gate->attr[N_Ktqn - 1].changed = true;
	gate->attr[N_CapVlow - 1].r = ICptr->InitCapVlow;
	gate->attr[N_CapVlow - 1].blnk = false;
	gate->attr[N_CapVlow - 1].changed = true;
	gate->attr[N_CapVhigh - 1].r = ICptr->InitCapVhigh;
	gate->attr[N_CapVhigh - 1].blnk = false;
	gate->attr[N_CapVhigh - 1].changed = true;
	gate->attr[N_CapVdiff - 1].r = ICptr->InitCapVdiff;
	gate->attr[N_CapVdiff - 1].blnk = false;
	gate->attr[N_CapVdiff - 1].changed = true;
    }
    gate = act->inst;
    HresVar->HalfOffset = gate->attr[N_Voffset - 1].r / 2;
    HresVar->IV0 = gate->attr[N_IKtqn - 1].r; /*kt/qn for tanh*/
    HresVar->IKn2 = 1 / HresVar->IV0;         /*qn/kt for tanh*/
    HresVar->HalfIKn2 = HresVar->IKn2 / 2;
    HresVar->V0 = gate->attr[N_Ktqn - 1].r; /*kt/qn*/
    HresVar->Kn1 = gate->attr[N_Leakage - 1].r;
    /*n diode leakage current*(W/L)*/
    HresVar->Kp1 = HresVar->Kn1 / 3; /*p diode leakage current*(W/L)*/
    HresVar->Kn2 = 1 / HresVar->V0;  /*qn/kt*/
    HresVar->Kn4 = HresVar->Kn1 *
		   AnaExpo(HresVar->Kn2 * gate->attr[N_Vt - 1].r) /
		   (gate->attr[N_Vt - 1].r * gate->attr[N_Vt - 1].r);
    /*Kn1*Expo(Kn2*Vtn)/(Vtn*Vtn)*/
    HresVar->Kp4 = HresVar->Kn4 / 3;    /*p equivalent*/
    HresVar->TwoKn4 = 2 * HresVar->Kn4; /*2*Kn4*/
    HresVar->TwoKp4 = 2 * HresVar->Kp4; /*2*Kp4*/
    HresVar->Kn5 = AnaExpo(-HresVar->Kn2 * gate->attr[N_Vt - 1].r);
    /*Expo(-Kn2*Vtn)*/
    if (gate->attr[N_Early - 1].blnk)
	HresVar->InvVcross = 0.0;
    else
	HresVar->InvVcross = 1 / gate->attr[N_Early - 1].r;
}


/*
 *---------------------------------------------------------------------
 * Reset_Hres --
 *---------------------------------------------------------------------
 */

static void
Reset_Hres(act)
    Analog_32_action *act;
{
    HresConst *HresVar;
    Anainstlist *A_Gate;

    AnaCapReset(act->inst);
    A_Gate = (Anainstlist *)act->inst->info;
    HresVar = (HresConst *)A_Gate->InstVar;
    HresVar->Limit = false;
    HresVar->OldLimit = false;
    HresVar->NewLimit = false;
    if (AnaLogglobals->showpage == act->page)
	Limitfill(act->inst, HresVar->Limit, false);
}

/*
 *---------------------------------------------------------------------
 * PreUpdate_Hres --
 *---------------------------------------------------------------------
 */

static void
PreUpdate_Hres(act)
    Analog_32_action *act;
{
    HresConst *HresVar;
    Anainstlist *A_Gate;
    AnaExt_rec *PinInPtr;
    double VPinIn;
    AnaExt_rec *PinOutPtr;
    double VPinOut;
    AnaExt_rec *PinLowPtr;
    double VPinLow;
    AnaExt_rec *PinHighPtr;
    double VPinHigh;
    log_grec *inst;

    A_Gate = (Anainstlist *)act->inst->info;
    HresVar = (HresConst *)A_Gate->InstVar;
    inst = act->inst;
    PinInPtr = (AnaExt_rec *)inst->pin[H_Vin - 1]->info;
    VPinIn = PinInPtr->last;
    PinOutPtr = (AnaExt_rec *)inst->pin[H_Vout - 1]->info;
    VPinOut = PinOutPtr->last;
    PinLowPtr = (AnaExt_rec *)inst->pin[H_Vlow - 1]->info;
    VPinLow = PinLowPtr->last;
    PinHighPtr = (AnaExt_rec *)inst->pin[H_Vhigh - 1]->info;
    VPinHigh = PinHighPtr->last;
    HresVar->NewLimit = (VPinLow >= inst->attr[N_Vt - 1].r ||
			 AnaVdd - VPinHigh >= inst->attr[N_Vt - 1].r);
}


/*
 *---------------------------------------------------------------------
 * Update_Hres --
 *---------------------------------------------------------------------
 */

static void
Update_Hres(act)
    Analog_32_action *act;
{
    HresConst *HresVar;
    Anainstlist *A_Gate;

    AnaCapUpdate(act->inst);
    A_Gate = (Anainstlist *)act->inst->info;
    HresVar = (HresConst *)A_Gate->InstVar;
    HresVar->OldLimit = HresVar->Limit;
    HresVar->Limit = HresVar->NewLimit;
}


/*
 *---------------------------------------------------------------------
 * Display_Hres --
 *---------------------------------------------------------------------
 */

static void
Display_Hres(act)
    Analog_32_action *act;
{
    HresConst *HresVar;
    Anainstlist *A_Gate;
    log_grec *inst;

    A_Gate = (Anainstlist *)act->inst->info;
    HresVar = (HresConst *)A_Gate->InstVar;
    inst = act->inst;
    if (AnaLogglobals->showpage == act->page)
    {
	if (HresVar->OldLimit != HresVar->Limit)
	    Limitfill(act->inst, HresVar->Limit, false);
    }
}


/*
 *---------------------------------------------------------------------
 * Refresh_Hres --
 *---------------------------------------------------------------------
 */

static void
Refresh_Hres(act)
    Analog_32_action *act;
{
    HresConst *HresVar;
    Anainstlist *A_Gate;

    A_Gate = (Anainstlist *)act->inst->info;
    HresVar = (HresConst *)A_Gate->InstVar;
    Limitfill(act->inst, HresVar->Limit, false);
}


/*
 *---------------------------------------------------------------------
 * Erase_Hres --
 *---------------------------------------------------------------------
 */

static void
Erase_Hres(act)
    Analog_32_action *act;
{
    HresConst *HresVar;
    Anainstlist *A_Gate;

    A_Gate = (Anainstlist *)act->inst->info;
    HresVar = (HresConst *)A_Gate->InstVar;
    Limitfill(act->inst, HresVar->Limit, true);
}


/*
 *---------------------------------------------------------------------
 * Ex_Hres --
 *
 * Procedure To Simulate Cell In Algorithm
 *---------------------------------------------------------------------
 */

static void
Ex_Hres(act)
    Analog_32_action *act;
{
    double MinIin, dIindVin, dIindVout, dIindVlow, dIindVhigh, MinIout,
	    dIoutdVin, dIoutdVout, dIoutdVlow, dIoutdVhigh, MinIlow, dIlowdVin,
	    dIlowdVout, dIlowdVlow, dIlowdVhigh, MinIhigh, dIhighdVin,
	    dIhighdVout, dIhighdVlow, dIhighdVhigh;
    AnaExt_rec *PinInPtr;
    long PinIn;
    double VPinIn, VMemIn;
    AnaExt_rec *PinOutPtr;
    long PinOut;
    double VPinOut, VMemOut;
    AnaExt_rec *PinLowPtr;
    long PinLow;
    double VPinLow, VMemLow;
    AnaExt_rec *PinHighPtr;
    long PinHigh;
    double VPinHigh, VMemHigh;
    HresConst *HresVar;
    Anainstlist *A_Gate;
    double Icap, DeltaVin, DeltaVout, DeltaVlow, DeltaVhigh;
    Deltasign Sign;
    double VInOffset, VOutOffset, Del, ExpoDel, BlendDel, InvBlendDel,
	    dBlendDeldVout, MaxVinVout, dMaxVinVoutdVout, dMaxVinVoutdVin,
	    MinVinVout, dMinVinVoutdVin, dMinVinVoutdVout, ExpoBot, BlendBot,
	    dBlendBotdVlow, dBlendBotdVin, dBlendBotdVout, ExpoTop, BlendTop,
	    dBlendTopdVhigh, dBlendTopdVin, dBlendTopdVout, ExpoVlow,
	    Kn5_ExpoVlow, BlendVlow, InvBlendVlow, dBlendVlowdVlow, ExpoVhigh,
	    Kn5_ExpoVhigh, BlendVhigh, InvBlendVhigh, dBlendVhighdVhigh,
	    Kn1_ExpoVlow, Kn1_ExpoVlow_BlendVlow, Kn4_Vlow_Vlow, PureLow,
	    dPureLowdVlow, pVhigh, Kp1_ExpoVhigh, Kp1_ExpoVhigh_BlendVhigh,
	    Kp4_pVhigh_pVhigh, PureHigh, dPureHighdVhigh, Ineg_PureLow, Isetlow,
	    dIsetlowdVlow, dIsetlowdVin, dIsetlowdVout, Ipos_PureHigh, Isethigh,
	    dIsethighdVhigh, dIsethighdVin, dIsethighdVout, HresTanch,
	    dHresTanchdVin, Vdd_InvVcross, Vin_InvVcross, Vout_InvVcross,
	    ResVinHigh, ResVinLow, ResVoutHigh, ResVoutLow,
	    InvBlendDel_ResVinLow, BlendDel_ResVinHigh, Isetlow_ResVinLow,
	    IsetHigh_ResVinHigh, dBlendDeldVout_Isetlow_ResVinLow,
	    dBlendDeldVout_IsetHigh_ResVinHigh, IsetHigh_InvVcross,
	    Isetlow_InvVcross, IinRes, dIinResdVin, dIinResdVout, dIinResdVlow,
	    dIinResdVhigh, BlendDel_ResVoutLow, InvBlendDel_ResVoutHigh,
	    IsetHigh_ResVoutHigh, Isetlow_ResVoutLow,
	    dBlendDeldVout_IsetHigh_ResVoutHigh,
	    dBlendDeldVout_Isetlow_ResVoutLow, IoutRes, dIoutResdVin,
	    dIoutResdVout, dIoutResdVlow, dIoutResdVhigh;
    log_grec *inst;
    AnaMatRec *mat;


    inst = act->inst;
    A_Gate = (Anainstlist *)inst->info;
    HresVar = (HresConst *)A_Gate->InstVar;
    PinInPtr = (AnaExt_rec *)inst->pin[H_Vin - 1]->info;
    PinIn = PinInPtr->nodenum;
    VPinIn = PinInPtr->last;
    VMemIn = A_Gate->Pininfo[H_Vin - 1].Vmem;
    PinOutPtr = (AnaExt_rec *)inst->pin[H_Vout - 1]->info;
    PinOut = PinOutPtr->nodenum;
    VPinOut = PinOutPtr->last;
    VMemOut = A_Gate->Pininfo[H_Vout - 1].Vmem;
    PinLowPtr = (AnaExt_rec *)inst->pin[H_Vlow - 1]->info;
    PinLow = PinLowPtr->nodenum;
    VPinLow = PinLowPtr->last;
    VMemLow = A_Gate->Pininfo[H_Vlow - 1].Vmem;
    PinHighPtr = (AnaExt_rec *)inst->pin[H_Vhigh - 1]->info;
    PinHigh = PinHighPtr->nodenum;
    VPinHigh = PinHighPtr->last;
    VMemHigh = A_Gate->Pininfo[H_Vhigh - 1].Vmem;
    /*Use with statement to get to internal variables*/

    VInOffset = VPinIn + HresVar->HalfOffset;
    VOutOffset = VPinOut - HresVar->HalfOffset;
    Del = VInOffset - VOutOffset;
    if (fabs(Del) < 0.000708)
    {
	ExpoDel = AnaExpo(100000L * Del);
	BlendDel = 1 / (1 + ExpoDel);
	InvBlendDel = 1 - BlendDel;
	dBlendDeldVout = 100000L * ExpoDel * BlendDel * BlendDel;
	MaxVinVout = VOutOffset * BlendDel + VInOffset * InvBlendDel;
	dMaxVinVoutdVout = BlendDel - Del * dBlendDeldVout;
	dMaxVinVoutdVin = 1 - dMaxVinVoutdVout;
	MinVinVout = VInOffset * BlendDel + VOutOffset * InvBlendDel;
	dMinVinVoutdVin = dMaxVinVoutdVout;
	dMinVinVoutdVout = dMaxVinVoutdVin;
	Sign = Zero;
    }
    else
    {
	if (Del > 0)
	{
	    BlendDel = 0.0;
	    InvBlendDel = 1.0;
	    dBlendDeldVout = 0.0;
	    MaxVinVout = VInOffset;
	    dMaxVinVoutdVout = 0.0;
	    dMaxVinVoutdVin = 1.0;
	    MinVinVout = VOutOffset;
	    dMinVinVoutdVin = 0.0;
	    dMinVinVoutdVout = 1.0;
	    Sign = Positive;
	}
	else
	{
	    BlendDel = 1.0;
	    InvBlendDel = 0.0;
	    dBlendDeldVout = 0.0;
	    MaxVinVout = VOutOffset;
	    dMaxVinVoutdVout = 1.0;
	    dMaxVinVoutdVin = 0.0;
	    MinVinVout = VInOffset;
	    dMinVinVoutdVin = 1.0;
	    dMinVinVoutdVout = 0.0;
	    Sign = Negative;
	}
    }


    ExpoVlow = AnaExpo(HresVar->Kn2 * VPinLow);
    Kn5_ExpoVlow = HresVar->Kn5 * ExpoVlow;
    BlendVlow = 1 / (1 + Kn5_ExpoVlow);
    InvBlendVlow = 1 - BlendVlow;
    dBlendVlowdVlow = -HresVar->Kn2 * BlendVlow * BlendVlow * Kn5_ExpoVlow;

    Kn1_ExpoVlow = HresVar->Kn1 * ExpoVlow;
    Kn1_ExpoVlow_BlendVlow = Kn1_ExpoVlow * BlendVlow;
    Kn4_Vlow_Vlow = HresVar->Kn4 * VPinLow * VPinLow;
    PureLow = Kn1_ExpoVlow_BlendVlow + InvBlendVlow * Kn4_Vlow_Vlow;
    dPureLowdVlow = HresVar->Kn2 * Kn1_ExpoVlow_BlendVlow +
		    dBlendVlowdVlow * (Kn1_ExpoVlow - Kn4_Vlow_Vlow) +
		    InvBlendVlow * HresVar->TwoKn4 * VPinLow;


    ExpoVhigh = AnaExpo(HresVar->Kn2 * (AnaVdd - VPinHigh));
    Kn5_ExpoVhigh = HresVar->Kn5 * ExpoVhigh;
    BlendVhigh = 1 / (1 + Kn5_ExpoVhigh);
    InvBlendVhigh = 1 - BlendVhigh;
    dBlendVhighdVhigh = HresVar->Kn2 * BlendVhigh * BlendVhigh * Kn5_ExpoVhigh;

    pVhigh = AnaVdd - VPinHigh;
    Kp1_ExpoVhigh = HresVar->Kp1 * ExpoVhigh;
    Kp1_ExpoVhigh_BlendVhigh = Kp1_ExpoVhigh * BlendVhigh;
    Kp4_pVhigh_pVhigh = HresVar->Kp4 * pVhigh * pVhigh;
    PureHigh = Kp1_ExpoVhigh_BlendVhigh + InvBlendVhigh * Kp4_pVhigh_pVhigh;
    dPureHighdVhigh = dBlendVhighdVhigh * (Kp1_ExpoVhigh - Kp4_pVhigh_pVhigh) -
		      HresVar->Kn2 * Kp1_ExpoVhigh_BlendVhigh -
		      InvBlendVhigh * HresVar->TwoKp4 * pVhigh;


    ExpoBot = AnaExpo(HresVar->Kn2 * (VPinLow - MaxVinVout));
    BlendBot = 1 / (1 + ExpoBot);
    dBlendBotdVlow = -HresVar->Kn2 * BlendBot * BlendBot * ExpoBot;
    dBlendBotdVin = -dBlendBotdVlow * dMaxVinVoutdVin;
    dBlendBotdVout = -dBlendBotdVlow * dMaxVinVoutdVout;

    Ineg_PureLow = inst->attr[N_Ineg - 1].r * PureLow;
    Isetlow = BlendBot * Ineg_PureLow;
    dIsetlowdVlow = Ineg_PureLow * dBlendBotdVlow +
		    inst->attr[N_Ineg - 1].r * BlendBot * dPureLowdVlow;
    dIsetlowdVin = Ineg_PureLow * dBlendBotdVin;
    dIsetlowdVout = Ineg_PureLow * dBlendBotdVout;


    ExpoTop = AnaExpo(HresVar->Kn2 * (MinVinVout - VPinHigh));
    BlendTop = 1 / (1 + ExpoTop);
    dBlendTopdVhigh = HresVar->Kn2 * BlendTop * BlendTop * ExpoTop;
    dBlendTopdVin = -dBlendTopdVhigh * dMinVinVoutdVin;
    dBlendTopdVout = -dBlendTopdVhigh * dMinVinVoutdVout;

    Ipos_PureHigh = inst->attr[N_Ipos - 1].r * PureHigh;
    Isethigh = BlendTop * Ipos_PureHigh;
    dIsethighdVhigh = Ipos_PureHigh * dBlendTopdVhigh +
		      inst->attr[N_Ipos - 1].r * BlendTop * dPureHighdVhigh;
    dIsethighdVin = Ipos_PureHigh * dBlendTopdVin;
    dIsethighdVout = Ipos_PureHigh * dBlendTopdVout;


    HresTanch = AnaTanch(Del * HresVar->HalfIKn2);
    dHresTanchdVin = (1 - HresTanch * HresTanch) * HresVar->HalfIKn2;


    Vdd_InvVcross = AnaVdd * HresVar->InvVcross;
    Vin_InvVcross = VPinIn * HresVar->InvVcross;
    Vout_InvVcross = VPinOut * HresVar->InvVcross;
    ResVinHigh = 1 + Vdd_InvVcross - Vin_InvVcross;
    ResVinLow = 1 + Vin_InvVcross;
    ResVoutHigh = 1 + Vdd_InvVcross - Vout_InvVcross;
    ResVoutLow = 1 + Vout_InvVcross;

    InvBlendDel_ResVinLow = InvBlendDel * ResVinLow;
    BlendDel_ResVinHigh = BlendDel * ResVinHigh;
    Isetlow_ResVinLow = Isetlow * ResVinLow;
    IsetHigh_ResVinHigh = Isethigh * ResVinHigh;
    dBlendDeldVout_Isetlow_ResVinLow = dBlendDeldVout * Isetlow_ResVinLow;
    dBlendDeldVout_IsetHigh_ResVinHigh = dBlendDeldVout * IsetHigh_ResVinHigh;
    IsetHigh_InvVcross = Isethigh * HresVar->InvVcross;
    Isetlow_InvVcross = Isetlow * HresVar->InvVcross;

    IinRes = InvBlendDel_ResVinLow * Isetlow + BlendDel_ResVinHigh * Isethigh;
    dIinResdVin = dBlendDeldVout_Isetlow_ResVinLow +
		  InvBlendDel_ResVinLow * dIsetlowdVin +
		  InvBlendDel * Isetlow_InvVcross -
		  dBlendDeldVout_IsetHigh_ResVinHigh +
		  BlendDel_ResVinHigh * dIsethighdVin -
		  BlendDel * IsetHigh_InvVcross;
    dIinResdVout = InvBlendDel_ResVinLow * dIsetlowdVout -
		   dBlendDeldVout_Isetlow_ResVinLow +
		   dBlendDeldVout_IsetHigh_ResVinHigh +
		   BlendDel_ResVinHigh * dIsethighdVout;
    dIinResdVlow = InvBlendDel_ResVinLow * dIsetlowdVlow;
    dIinResdVhigh = BlendDel_ResVinHigh * dIsethighdVhigh;


    BlendDel_ResVoutLow = BlendDel * ResVoutLow;
    InvBlendDel_ResVoutHigh = InvBlendDel * ResVoutHigh;
    IsetHigh_ResVoutHigh = Isethigh * ResVoutHigh;
    Isetlow_ResVoutLow = Isetlow * ResVoutLow;
    dBlendDeldVout_IsetHigh_ResVoutHigh = dBlendDeldVout * IsetHigh_ResVoutHigh;
    dBlendDeldVout_Isetlow_ResVoutLow = dBlendDeldVout * Isetlow_ResVoutLow;

    IoutRes =
	    InvBlendDel_ResVoutHigh * Isethigh + BlendDel_ResVoutLow * Isetlow;
    dIoutResdVin = dBlendDeldVout_IsetHigh_ResVoutHigh +
		   InvBlendDel_ResVoutHigh * dIsethighdVin -
		   dBlendDeldVout_Isetlow_ResVoutLow +
		   BlendDel_ResVoutLow * dIsetlowdVin;
    dIoutResdVout = InvBlendDel_ResVoutHigh * dIsethighdVout -
		    dBlendDeldVout_IsetHigh_ResVoutHigh -
		    InvBlendDel * IsetHigh_InvVcross +
		    dBlendDeldVout_Isetlow_ResVoutLow +
		    BlendDel_ResVoutLow * dIsetlowdVout +
		    BlendDel * Isetlow_InvVcross;
    dIoutResdVlow = BlendDel_ResVoutLow * dIsetlowdVlow;
    dIoutResdVhigh = InvBlendDel_ResVoutHigh * dIsethighdVhigh;

    MinIin = -IinRes * HresTanch;
    MinIout = IoutRes * HresTanch;
    dIindVin = dIinResdVin * HresTanch + IinRes * dHresTanchdVin;
    dIindVout = dIinResdVout * HresTanch - IinRes * dHresTanchdVin;
    dIindVlow = dIinResdVlow * HresTanch;
    dIindVhigh = dIinResdVhigh * HresTanch;
    dIoutdVin = -dIoutResdVin * HresTanch - IoutRes * dHresTanchdVin;
    dIoutdVout = IoutRes * dHresTanchdVin - dIoutResdVout * HresTanch;
    dIoutdVlow = -dIoutResdVlow * HresTanch;
    dIoutdVhigh = -dIoutResdVhigh * HresTanch;

    DeltaVin = VPinIn - VMemIn;
    DeltaVout = VPinOut - VMemOut;
    DeltaVlow = VPinLow - VMemLow;
    DeltaVhigh = VPinHigh - VMemHigh;

    if (AnaChangedDt)
	HresVar->TauVlow = inst->attr[N_CapVlow - 1].r / AnaDt;
    Icap = HresVar->TauVlow * (DeltaVlow - DeltaVin);
    MinIlow = -Icap;
    dIlowdVin = -HresVar->TauVlow;
    dIlowdVlow = HresVar->TauVlow;
    MinIin += Icap;
    dIindVin += HresVar->TauVlow;
    dIindVlow -= HresVar->TauVlow;
    Icap = HresVar->TauVlow * (DeltaVlow - DeltaVout);
    MinIlow -= Icap;
    dIlowdVout = -HresVar->TauVlow;
    dIlowdVlow += HresVar->TauVlow;
    MinIout += Icap;
    dIoutdVout += HresVar->TauVlow;
    dIoutdVlow -= HresVar->TauVlow;

    if (AnaChangedDt)
	HresVar->TauVhigh = inst->attr[N_CapVhigh - 1].r / AnaDt;
    Icap = HresVar->TauVhigh * (DeltaVhigh - DeltaVin);
    MinIhigh = -Icap;
    dIhighdVin = -HresVar->TauVhigh;
    dIhighdVhigh = HresVar->TauVhigh;
    MinIin += Icap;
    dIindVin += HresVar->TauVhigh;
    dIindVhigh -= HresVar->TauVhigh;
    Icap = HresVar->TauVhigh * (DeltaVhigh - DeltaVout);
    MinIhigh -= Icap;
    dIhighdVout = -HresVar->TauVhigh;
    dIhighdVhigh += HresVar->TauVhigh;
    MinIout += Icap;
    dIoutdVout += HresVar->TauVhigh;
    dIoutdVhigh -= HresVar->TauVhigh;

    if (AnaChangedDt)
	HresVar->TauVdiff = inst->attr[N_CapVdiff - 1].r / AnaDt;
    Icap = HresVar->TauVdiff * (DeltaVin - DeltaVout);
    MinIin -= Icap;
    dIindVout -= HresVar->TauVdiff;
    dIindVin += HresVar->TauVdiff;
    MinIout += Icap;
    dIoutdVout += HresVar->TauVdiff;
    dIoutdVin -= HresVar->TauVdiff;
    Icap = HresVar->TauVdiff * (DeltaVlow - DeltaVhigh);
    MinIlow -= Icap;
    dIlowdVhigh = -HresVar->TauVdiff;
    dIlowdVlow += HresVar->TauVdiff;
    MinIhigh += Icap;
    dIhighdVhigh += HresVar->TauVdiff;
    dIhighdVlow = -HresVar->TauVdiff;


    mat = AnaSystem;
    mat->Mat[PinIn][AnaSysCol] += MinIin;
    mat->Mat[PinIn][PinIn] += dIindVin;
    mat->Mat[PinIn][PinOut] += dIindVout;
    mat->Mat[PinIn][PinLow] += dIindVlow;
    mat->Mat[PinIn][PinHigh] += dIindVhigh;
    mat->Mat[PinOut][AnaSysCol] += MinIout;
    mat->Mat[PinOut][PinIn] += dIoutdVin;
    mat->Mat[PinOut][PinOut] += dIoutdVout;
    mat->Mat[PinOut][PinLow] += dIoutdVlow;
    mat->Mat[PinOut][PinHigh] += dIoutdVhigh;
    mat->Mat[PinLow][AnaSysCol] += MinIlow;
    mat->Mat[PinLow][PinIn] += dIlowdVin;
    mat->Mat[PinLow][PinOut] += dIlowdVout;
    mat->Mat[PinLow][PinLow] += dIlowdVlow;
    mat->Mat[PinLow][PinHigh] += dIlowdVhigh;
    mat->Mat[PinHigh][AnaSysCol] += MinIhigh;
    mat->Mat[PinHigh][PinIn] += dIhighdVin;
    mat->Mat[PinHigh][PinOut] += dIhighdVout;
    mat->Mat[PinHigh][PinLow] += dIhighdVlow;
    mat->Mat[PinHigh][PinHigh] += dIhighdVhigh;
    mat->MatNZ[PinIn][AnaSysCol] = true;
    mat->MatNZ[PinIn][PinIn] = true;
    mat->MatNZ[PinIn][PinOut] = true;
    mat->MatNZ[PinIn][PinLow] = true;
    mat->MatNZ[PinIn][PinHigh] = true;
    mat->MatNZ[PinOut][AnaSysCol] = true;
    mat->MatNZ[PinOut][PinIn] = true;
    mat->MatNZ[PinOut][PinOut] = true;
    mat->MatNZ[PinOut][PinLow] = true;
    mat->MatNZ[PinOut][PinHigh] = true;
    mat->MatNZ[PinLow][AnaSysCol] = true;
    mat->MatNZ[PinLow][PinIn] = true;
    mat->MatNZ[PinLow][PinOut] = true;
    mat->MatNZ[PinLow][PinLow] = true;
    mat->MatNZ[PinLow][PinHigh] = true;
    mat->MatNZ[PinHigh][AnaSysCol] = true;
    mat->MatNZ[PinHigh][PinIn] = true;
    mat->MatNZ[PinHigh][PinOut] = true;
    mat->MatNZ[PinHigh][PinLow] = true;
    mat->MatNZ[PinHigh][PinHigh] = true;
    AnaCapex(act->inst); /*Does execution of node capacitors*/
} /*Ex_Hres*/


/*
 *---------------------------------------------------------------------
 * Iin_Hres --
 *
 * Procedure To Supply Current  Out of a Cell To Current Meters
 *---------------------------------------------------------------------
 */

static void
Iin_Hres(act)
    Analog_32_action *act;
{
    AnaExt_rec *PinInPtr;
    double VPinIn, VMemIn;
    AnaExt_rec *PinOutPtr;
    double VPinOut, VMemOut;
    AnaExt_rec *PinLowPtr;
    double VPinLow, VMemLow;
    AnaExt_rec *PinHighPtr;
    double VPinHigh, VMemHigh;
    HresConst *HresVar;
    Anainstlist *A_Gate;
    double DeltaVin, DeltaVout, DeltaVlow, DeltaVhigh;
    Deltasign Sign;
    double VInOffset, VOutOffset, Del, BlendDel, InvBlendDel, MaxVinVout,
	    MinVinVout, ExpoVlow, BlendVlow, PureLow, ExpoVhigh, BlendVhigh,
	    pVhigh, PureHigh, Isetlow, Isethigh;
    log_grec *gate;


    gate = act->inst; /*Use Dtlast, Dtlast+Accum for time values*/
    A_Gate = (Anainstlist *)gate->info;
    HresVar = (HresConst *)A_Gate->InstVar;
    PinInPtr = (AnaExt_rec *)gate->pin[H_Vin - 1]->info;
    VPinIn = PinInPtr->now;
    VMemIn = A_Gate->Pininfo[H_Vin - 1].Vmem;
    PinOutPtr = (AnaExt_rec *)gate->pin[H_Vout - 1]->info;
    VPinOut = PinOutPtr->now;
    VMemOut = A_Gate->Pininfo[H_Vout - 1].Vmem;
    PinLowPtr = (AnaExt_rec *)gate->pin[H_Vlow - 1]->info;
    VPinLow = PinLowPtr->now;
    VMemLow = A_Gate->Pininfo[H_Vlow - 1].Vmem;
    PinHighPtr = (AnaExt_rec *)gate->pin[H_Vhigh - 1]->info;
    VPinHigh = PinHighPtr->now;
    VMemHigh = A_Gate->Pininfo[H_Vhigh - 1].Vmem;
    switch (act->pin)
    {
	case H_Vin: /*Allows attr^[]. access*/
	    gate = act->inst;
	    VInOffset = VPinIn + HresVar->HalfOffset;
	    VOutOffset = VPinOut - HresVar->HalfOffset;
	    Del = VInOffset - VOutOffset;
	    if (fabs(Del) < 0.000708)
	    {
		BlendDel = 1 / (1 + AnaExpo(100000L * Del));
		InvBlendDel = 1 - BlendDel;
		MaxVinVout = VOutOffset * BlendDel + VInOffset * InvBlendDel;
		MinVinVout = VInOffset * BlendDel + VOutOffset * InvBlendDel;
		Sign = Zero;
	    }
	    else
	    {
		if (Del > 0)
		{
		    BlendDel = 0.0;
		    InvBlendDel = 1.0;
		    MaxVinVout = VInOffset;
		    MinVinVout = VOutOffset;
		    Sign = Positive;
		}
		else
		{
		    BlendDel = 1.0;
		    InvBlendDel = 0.0;
		    MaxVinVout = VOutOffset;
		    MinVinVout = VInOffset;
		    Sign = Negative;
		}
	    }
	    ExpoVlow = AnaExpo(HresVar->Kn2 * VPinLow);
	    BlendVlow = 1 / (1 + HresVar->Kn5 * ExpoVlow);
	    PureLow = HresVar->Kn1 * ExpoVlow * BlendVlow +
		      (1 - BlendVlow) * HresVar->Kn4 * VPinLow * VPinLow;
	    ExpoVhigh = AnaExpo(HresVar->Kn2 * (AnaVdd - VPinHigh));
	    BlendVhigh = 1 / (1 + HresVar->Kn5 * ExpoVhigh);
	    pVhigh = AnaVdd - VPinHigh;
	    PureHigh = HresVar->Kp1 * ExpoVhigh * BlendVhigh +
		       (1 - BlendVhigh) * HresVar->Kp4 * pVhigh * pVhigh;
	    Isetlow = 1 / (1 + AnaExpo(HresVar->Kn2 * (VPinLow - MaxVinVout))) *
		      gate->attr[N_Ineg - 1].r * PureLow;
	    Isethigh = 1 /
		       (1 + AnaExpo(HresVar->Kn2 * (MinVinVout - VPinHigh))) *
		       gate->attr[N_Ipos - 1].r * PureHigh;

	    DeltaVin = VPinIn - VMemIn;
	    act->Iin =
		    AnaTanch(Del * HresVar->HalfIKn2) *
			    (InvBlendDel * (1 + VPinIn * HresVar->InvVcross) *
				     Isetlow +
			     BlendDel *
				     (1 +
				      (AnaVdd - VPinIn) * HresVar->InvVcross) *
				     Isethigh) +
		    HresVar->TauVhigh * (DeltaVin - VPinHigh + VMemHigh) +
		    HresVar->TauVlow * (DeltaVin - VPinLow + VMemLow) +
		    HresVar->TauVdiff * (DeltaVin - VPinOut + VMemOut) +
		    act->Iin;
	    AnaCapIin(act); /*Add nodal capacitance*/
	    break;
	    /*Allows internal variable access*/

	case H_Vout: /*Allows attr^[]. access*/
	    gate = act->inst;
	    VInOffset = VPinIn + HresVar->HalfOffset;
	    VOutOffset = VPinOut - HresVar->HalfOffset;
	    Del = VInOffset - VOutOffset;
	    if (fabs(Del) < 0.000708)
	    {
		BlendDel = 1 / (1 + AnaExpo(100000L * Del));
		InvBlendDel = 1 - BlendDel;
		MaxVinVout = VOutOffset * BlendDel + VInOffset * InvBlendDel;
		MinVinVout = VInOffset * BlendDel + VOutOffset * InvBlendDel;
		Sign = Zero;
	    }
	    else
	    {
		if (Del > 0)
		{
		    BlendDel = 0.0;
		    InvBlendDel = 1.0;
		    MaxVinVout = VInOffset;
		    MinVinVout = VOutOffset;
		    Sign = Positive;
		}
		else
		{
		    BlendDel = 1.0;
		    InvBlendDel = 0.0;
		    MaxVinVout = VOutOffset;
		    MinVinVout = VInOffset;
		    Sign = Negative;
		}
	    }
	    ExpoVlow = AnaExpo(HresVar->Kn2 * VPinLow);
	    BlendVlow = 1 / (1 + HresVar->Kn5 * ExpoVlow);
	    PureLow = HresVar->Kn1 * ExpoVlow * BlendVlow +
		      (1 - BlendVlow) * HresVar->Kn4 * VPinLow * VPinLow;
	    ExpoVhigh = AnaExpo(HresVar->Kn2 * (AnaVdd - VPinHigh));
	    BlendVhigh = 1 / (1 + HresVar->Kn5 * ExpoVhigh);
	    pVhigh = AnaVdd - VPinHigh;
	    PureHigh = HresVar->Kp1 * ExpoVhigh * BlendVhigh +
		       (1 - BlendVhigh) * HresVar->Kp4 * pVhigh * pVhigh;
	    Isetlow = 1 / (1 + AnaExpo(HresVar->Kn2 * (VPinLow - MaxVinVout))) *
		      gate->attr[N_Ineg - 1].r * PureLow;
	    Isethigh = 1 /
		       (1 + AnaExpo(HresVar->Kn2 * (MinVinVout - VPinHigh))) *
		       gate->attr[N_Ipos - 1].r * PureHigh;
	    DeltaVout = VPinOut - VMemOut;
	    act->Iin = HresVar->TauVhigh * (DeltaVout - VPinHigh + VMemHigh) -
		       AnaTanch(Del * HresVar->HalfIKn2) *
			       (InvBlendDel *
					(1 + (AnaVdd - VPinOut) *
						     HresVar->InvVcross) *
					Isethigh +
				BlendDel * (1 + VPinOut * HresVar->InvVcross) *
					Isetlow) +
		       HresVar->TauVlow * (DeltaVout - VPinLow + VMemLow) +
		       HresVar->TauVdiff * (DeltaVout - VPinIn + VMemIn) +
		       act->Iin;
	    AnaCapIin(act); /*Add nodal capacitance*/
	    break;
	    /*Allows internal variable access*/

	case H_Vlow: /*Allows attr^[]. access*/
	    gate = act->inst;
	    DeltaVlow = VPinLow - VMemLow;
	    act->Iin = HresVar->TauVlow * (DeltaVlow - VPinIn + VMemIn) +
		       HresVar->TauVlow * (DeltaVlow - VPinOut + VMemOut) +
		       HresVar->TauVdiff * (DeltaVlow - VPinHigh + VMemHigh) +
		       act->Iin;
	    AnaCapIin(act); /*Add nodal capacitance*/
	    break;
	    /*Allows internal variable access*/

	case H_Vhigh: /*Allows attr^[]. access*/
	    gate = act->inst;
	    DeltaVhigh = VPinHigh - VMemHigh;
	    act->Iin = HresVar->TauVhigh * (DeltaVhigh - VPinOut + VMemOut) +
		       HresVar->TauVhigh * (DeltaVhigh - VPinIn + VMemIn) +
		       HresVar->TauVdiff * (DeltaVhigh - VPinLow + VMemLow) +
		       act->Iin;
	    AnaCapIin(act); /*Add nodal capacitance*/
	    break;
	    /*Allows internal variable access*/

	default:
	    printf("Data Structure Corruption\n");
	    _Escape(0);
	    break;
    }
} /*Iin_Hres*/


/*
 *---------------------------------------------------------------------
 * Probe_Hres --
 *---------------------------------------------------------------------
 */

static void
Probe_Hres(act)
    Analog_32_action *act;
{
    Anainstlist *A_Gate;
    AnaExt_rec *NodeInPtr, *NodeOutPtr, *NodeHighPtr, *NodeLowPtr;
    double NodeIn, NodeOut, NodeHigh, NodeLow, PinIn, PinOut, PinHigh, PinLow;
    HresConst *HresVar;
    double ExpoVhigh, BlendVhigh, Ihigh, pVhigh, ExpoVlow, BlendVlow, Ilow;
    log_grec *inst;
    char STR1[256];
    char STR2[256];

    inst = act->inst;
    A_Gate = (Anainstlist *)inst->info;
    PinIn = A_Gate->Pininfo[H_Vin - 1].Vmem;
    PinOut = A_Gate->Pininfo[H_Vout - 1].Vmem;
    PinHigh = A_Gate->Pininfo[H_Vhigh - 1].Vmem;
    PinLow = A_Gate->Pininfo[H_Vlow - 1].Vmem;
    NodeInPtr = (AnaExt_rec *)inst->pin[H_Vin - 1]->info;
    NodeOutPtr = (AnaExt_rec *)inst->pin[H_Vout - 1]->info;
    NodeHighPtr = (AnaExt_rec *)inst->pin[H_Vhigh - 1]->info;
    NodeLowPtr = (AnaExt_rec *)inst->pin[H_Vlow - 1]->info;
    NodeIn = NodeInPtr->ltimestep;
    NodeOut = NodeOutPtr->ltimestep;
    NodeHigh = NodeHighPtr->ltimestep;
    NodeLow = NodeLowPtr->ltimestep;
    HresVar = (HresConst *)A_Gate->InstVar;
    AnaScoreboard(Gatename, (long)AnaMessGate1);
    if (NodeIn != PinIn || NodeOut != PinOut || NodeIn == AnaNotyet ||
	NodeOut == AnaNotyet || NodeLow != PinLow || NodeHigh != PinHigh ||
	NodeLow == AnaNotyet || NodeHigh == AnaNotyet)
    {
	AnaScoreboard(" <undefined>", (long)AnaMessGate2);
	AnaScoreboard("$", (long)AnaMessGate3);
	AnaScoreboard("$", (long)AnaMessGate4);
	return;
    }
    if (PinLow > inst->attr[N_Vt - 1].r)
	AnaScoreboard("Ilow out of subthreshold", (long)AnaMessGate2);
    else
    {
	if (PinLow > PinIn && PinLow > PinOut)
	    AnaScoreboard("Ilow limited by inputs", (long)AnaMessGate2);
	else
	{
	    ExpoVlow = AnaExpo(HresVar->Kn2 * PinLow);
	    BlendVlow = 1 / (1 + HresVar->Kn5 * ExpoVlow);
	    Ilow = HresVar->Kn1 * ExpoVlow * BlendVlow +
		   HresVar->Kn4 * PinLow * PinLow * (1 - BlendVlow);
	    sprintf(STR2, "Ilow = %s", AnaProbeAmpStr(STR1, Ilow));
	    AnaScoreboard(STR2, (long)AnaMessGate2);
	}
    }
    if (PinHigh < AnaVdd - inst->attr[N_Vt - 1].r)
	AnaScoreboard("Ihigh out of subthreshold", (long)AnaMessGate3);
    else
    {
	if (PinHigh < PinIn && PinHigh < PinOut)
	    AnaScoreboard("Ihigh limited by inputs", (long)AnaMessGate3);
	else
	{
	    ExpoVhigh = AnaExpo(HresVar->Kn2 * (AnaVdd - PinHigh));
	    BlendVhigh = 1 / (1 + HresVar->Kn5 * ExpoVhigh);
	    pVhigh = AnaVdd - PinHigh;
	    Ihigh = HresVar->Kp1 * ExpoVhigh * BlendVhigh +
		    (1 - BlendVhigh) * HresVar->Kp4 * pVhigh * pVhigh;
	    sprintf(STR2, "Ihigh = %s", AnaProbeAmpStr(STR1, Ihigh));
	    AnaScoreboard(STR2, (long)AnaMessGate3);
	}
    }
    if (fabs(PinIn - PinOut) < 2 * inst->attr[N_Ktqn - 1].r)
	AnaScoreboard("Tanh linear", (long)AnaMessGate4);
    else
	AnaScoreboard("Tanh saturated", (long)AnaMessGate4);
}


/*
 *---------------------------------------------------------------------
 * Log_hres_initlib_32 --
 *---------------------------------------------------------------------
 */

void
Log_hres_initlib_32(act)
    Analog_32_action *act;
{
    /*Main Procedure*/


    switch (act->action)
    {
	case Analog_act_newkind:
	    INITLIB_Hres(act);
	    break;

	case Analog_act_ex:
	    Ex_Hres(act);
	    break;

	case Analog_act_preupdate:
	    PreUpdate_Hres(act);
	    break;

	case Analog_act_update: /*For complex gates - see IDIFF*/
	    Update_Hres(act);
	    break;

	case Analog_act_display:
	    Display_Hres(act);
	    break;

	case Analog_act_pass1:
	    AnaCappass1(act->inst);
	    break;

	case Analog_act_pass2:
	    AnaCappass2(act->inst);
	    break;

	case Analog_act_attrchange:
	    Attr_Hres(act);
	    break;

	case Analog_act_reset:
	    Reset_Hres(act);
	    break;

	case Analog_act_newgate:
	    Newgate_Hres(act);
	    break;

	case Analog_act_copygate:
	    Copygate_Hres(act);
	    break;

	case Analog_act_disposegate:
	    Dispose_Hres(act);
	    break;

	case Analog_act_openconfig:
	    AnaCapattrload((long)Cstart, act->inst, act->ok);
	    break;

	case Analog_act_readgate:
	    Readgate_Hres(act);
	    break;

	case Analog_act_writegate:
	    AnaCapattrwrite((long)Cstart, act->inst);
	    break;

	case Analog_act_Iin:
	    Iin_Hres(act);
	    break;

	case Analog_act_erase:
	    Erase_Hres(act);
	    break;

	case Analog_act_refresh:
	    Refresh_Hres(act);
	    break;

	case Analog_act_probe:
	    Probe_Hres(act);
	    break;
    }
}

#undef N_Voffset
#undef N_Ipos
#undef N_Ineg
#undef N_IKtqn
#undef N_Leakage
#undef N_Vt
#undef N_Early
#undef N_Ktqn
#undef N_CapVlow
#undef N_CapVhigh
#undef N_CapVdiff
#undef Cstart
#undef H_Vin
#undef H_Vout
#undef H_Vlow
#undef H_Vhigh
#undef Gatename


/* End. */
