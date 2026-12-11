
/* edited by Bhusan Gupta to add fourth terminal */
/* and w and l data and display                  */

/* "LOG", a circuit editing and simulation system,

   "DigLOG", the digital simulator for LOG.

   Copyright (C) 1985, 1990 California Institute of Technology.
   Author: David Gillespie
   Maintainers: John Lazzaro and Dave Gillespie
   Maintainers's address: lazzaro@hobiecat.cs.caltech.edu;
                          CB 425/ CU Boulder/Boulder CO 91125.
                          daveg@csvax.caltech.edu;
                          256-80 Caltech/Pasadena CA 91125.
                          Send questions, bug fixes, to these addresses.

   "AnaLOG", the analog simulator for LOG.
   Copyright (C) 1985, 1990 California Institute of Technology.
   Author: John Lazzaro
   Maintainer: John Lazzaro
   Maintainers's address: lazzaro@hobiecat.cs.caltech.edu;
                          CB 425/ CU Boulder/Boulder CO 91125.
                          Send questions, bug fixes, to this address.


This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation (Version 1, 1989).

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; see the file COPYING.  If not, write to
the Free Software Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA. */


/* Output from p2c, the Pascal-to-C translator */
/* From input file "swiss.text" */


#include <p2c/p2c.h>


#define PSPC1_G
#include "pspc1.h"


#define Cstart 1
#define N_Cb 12
#define N_Cgd 13
#define N_Cgs 14
#define N_W 15
#define N_L 16
#define N_Vt 17
#define N_Beta 18
#define N_Kappa 19
#define N_Ktq 20
#define N_Early 21
#define N_Number 22

#define Gatename "PSPC1"


typedef struct PfetConst
{
    double k1;        /*2*Ratio*Beta*Vo*Vo/Kappa*/
    double k2;        /*Kappa/(2*Vo)*/
    double k3;        /*1/Kappa*/
    double k4;        /*2*Ratio*Beta*Vo*/
    double k5;        /*(Kappa*Vt)/(2*Vo)*/
    double k6;        /*1/(2*Vo)*/
    double k7;        /*(1-Kappa)/(2*Vo)*/
    double k8;        /*2*W/L*Beta*Vo*((1/Kappa)-1)*/
    double InvVcross; /*Inverse Early Voltage*/
    double TauCgd;    /*Tau for capacitor*/
    double TauCgs;    /*Tau for capacitor*/
    double W;         /* for display only */
    double L;         /* for display only */
} PfetConst;


typedef struct ICPfet
{
    double InitVt, InitBeta, InitKappa, InitKtq, InitCgd, InitCgs, InitCb,
	    InitCgb, InitCdb, InitCsb, InitEarly, InitW, InitL, InitNumber;
} ICPfet;


/*
 *---------------------------------------------------------------------
 * Show_W_L --
 *---------------------------------------------------------------------
 */

static void
Show_W_L(Inst, erase)
    log_grec *Inst;
    boolean erase;
{
    short Lx, Ly, Wx, Wy;
    void drawnum3();
    long oldWx, oldWy, oldLx, oldLy;
    int W, L;
    float scale;
    Anainstlist *A_Gate;
    PfetConst *PfetVar;

    (*AnaLogglobals->hook.hidecursor)();
    /*
  W = Inst->attr[N_W - 1].r;
  L = Inst->attr[N_L - 1].r;
*/
    A_Gate = (Anainstlist *)Inst->info;
    PfetVar = (PfetConst *)A_Gate->InstVar;
    W = (int)PfetVar->W;
    L = (int)PfetVar->L;

    Lx = oldLx = 0;
    Ly = oldLy = 4;
    Wx = oldWx = 0;
    Wy = oldWy = -8;
    (*AnaLogglobals->hook.xform)(Inst, &Lx, &Ly);
    (*AnaLogglobals->hook.xform)(Inst, &Wx, &Wy);

    scale = fabs((fabs((float)(Wx + Wy)) - fabs((float)(Lx + Ly))) / 28.0);
    if (erase)
    {
	m_color((long)AnaLogglobals->color.backgr);
    }
    else
    {
	m_color((long)AnaColormap.C_Limiton);
    }

    /* where I got the formulas for the W and L label placing, just don't ask */

    if (Wx == Lx && Wy > Ly) /* facing left */
    {
	Wx = (short)(70.247 - 106.44 * scale + 56.185 * scale * scale);
	Wy = 7;
	Lx = (short)(70.247 - 106.44 * scale + 56.185 * scale * scale);
	Ly = -7;
	(*AnaLogglobals->hook.xform)(Inst, &Lx, &Ly);
	(*AnaLogglobals->hook.xform)(Inst, &Wx, &Wy);
    }
    else if (Wx == Lx && Wy < Ly) /* facing right */
    {
	Wx = (short)(-57.897 + 95.0855 * scale - 47.32 * scale * scale);
	Wy = -9;
	Lx = (short)(-57.897 + 95.0855 * scale - 47.32 * scale * scale);
	Ly = 7;
	(*AnaLogglobals->hook.xform)(Inst, &Lx, &Ly);
	(*AnaLogglobals->hook.xform)(Inst, &Wx, &Wy);
    }
    else if (Wy == Ly && Wx > Lx) /* facing down */
    {
	Lx = 10;
	Ly = (short)(78.95 - 151.38 * scale + 82.29 * scale * scale);
	Wy = (short)(78.95 - 151.38 * scale + 82.29 * scale * scale);
	Wx = -3;
	(*AnaLogglobals->hook.xform)(Inst, &Wx, &Wy);
	(*AnaLogglobals->hook.xform)(Inst, &Lx, &Ly);
	/* do some intelligent shift */
    }
    else if (Wy == Ly && Wx < Lx) /* facing up */
    {
	Wx = 15;
	Wy = (short)-(78.95 - 151.38 * scale + 82.29 * scale * scale);
	Lx = 3;
	Ly = (short)-(78.95 - 151.38 * scale + 82.29 * scale * scale);
	(*AnaLogglobals->hook.xform)(Inst, &Wx, &Wy);
	(*AnaLogglobals->hook.xform)(Inst, &Lx, &Ly);
	/* do some intelligent shift */
    }
    drawnum3(Wx, Wy, W);
    drawnum3(Lx, Ly, L);
    (*AnaLogglobals->hook.unhidecursor)();
}


/*
 *---------------------------------------------------------------------
 * Ex_PSPC1 --
 *
 * Procedure To Simulate Cell In Algorithm
 *---------------------------------------------------------------------
 */

static void
Ex_PSPC1(act)
    Analog_32_action *act;
{
    double MinI2, dI2dV1, dI2dV2, dI2dV3, dI2dV4, MinI3, dI3dV1, dI3dV2, dI3dV3,
	    dI3dV4, MinI1, dI1dV1, dI1dV2, dI1dV3, dI1dV4, MinI4, dI4dV1,
	    dI4dV2, dI4dV3, dI4dV4;
    AnaExt_rec *Pin1Ptr, *Pin2Ptr, *Pin3Ptr, *Pin4Ptr;
    long Pin1, Pin2, Pin3, Pin4;
    double VPin1, VPin2, VPin3, VPin4, VMem1, VMem2, VMem3, VMem4; /*1*/
    double ICap;
    PfetConst *PfetVar;
    Anainstlist *A_Gate;
    double Vds, Vgs, Vgd, Vg, Vd, Vs, Vb, Ids, dIdsdG, dIdsdS, dIdsdD, dIdsdB;

    /*new model*/

    double K2Vg, K7Vb, ExpFor, OnePlusExpFor, LogOnePlusExpFor, Ifor, DIforDVg,
	    DIforDVs, ExpRev, OnePlusExpRev, LogOnePlusExpRev, Irev, DIrevDVg,
	    DIrevDVd, DIforMath, DIrevMath, DIforDVb, DIrevDVb;

    /*early voltage*/

    double ExpVds, Blend, InvBlend, VdsInvVcross, ResForward, ResReverse, Early,
	    dBlenddS, dEarlydS, dEarlydD;

    double Itotal, dItotaldG, dItotaldS, dItotaldD, dItotaldB;
    log_grec *inst;
    AnaMatRec *mat;


    inst = act->inst;
    A_Gate = (Anainstlist *)inst->info;
    PfetVar = (PfetConst *)A_Gate->InstVar;
    Pin1Ptr = (AnaExt_rec *)inst->pin[0]->info;
    Pin2Ptr = (AnaExt_rec *)inst->pin[1]->info;
    Pin3Ptr = (AnaExt_rec *)inst->pin[2]->info;
    Pin4Ptr = (AnaExt_rec *)inst->pin[3]->info;
    Pin1 = Pin1Ptr->nodenum;
    Pin2 = Pin2Ptr->nodenum;
    Pin3 = Pin3Ptr->nodenum;
    Pin4 = Pin4Ptr->nodenum;
    VPin1 = Pin1Ptr->last;           /*Vpin1 is the gate*/
    VPin2 = Pin2Ptr->last;           /*Vpin2 is the drain*/
    VPin3 = Pin3Ptr->last;           /*Vpin3 is the source*/
    VPin4 = Pin4Ptr->last;           /*Vpin4 is the bulk */
    VMem1 = A_Gate->Pininfo[0].Vmem; /*Memories for capacitors*/
    VMem2 = A_Gate->Pininfo[1].Vmem; /*...*/
    VMem3 = A_Gate->Pininfo[2].Vmem; /*...*/
    VMem4 = A_Gate->Pininfo[3].Vmem; /*...*/
    Vg = VPin1;
    Vd = VPin2;
    Vs = VPin3;
    Vb = VPin4;
    Vds = VPin2 - VPin3;
    Vgs = VPin1 - VPin3;
    Vgd = VPin1 - VPin2;

    K2Vg = PfetVar->k2 * Vg;
    K7Vb = PfetVar->k7 * Vb;

    ExpFor = AnaExpo(-K2Vg - PfetVar->k5 + PfetVar->k6 * Vs - K7Vb);
    OnePlusExpFor = 1 + ExpFor;
    LogOnePlusExpFor = log1p(ExpFor);
    Ifor = PfetVar->k1 * LogOnePlusExpFor * LogOnePlusExpFor;
    DIforMath = LogOnePlusExpFor * (-1.0 / OnePlusExpFor) * ExpFor;
    DIforDVg = PfetVar->k4 * DIforMath;
    DIforDVs = PfetVar->k3 * DIforDVg;
    DIforDVb = PfetVar->k8 * DIforMath;

    ExpRev = AnaExpo(-K2Vg - PfetVar->k5 + PfetVar->k6 * Vd - K7Vb);
    OnePlusExpRev = 1 + ExpRev;
    LogOnePlusExpRev = log1p(ExpRev);
    Irev = PfetVar->k1 * LogOnePlusExpRev * LogOnePlusExpRev;

    DIrevMath = LogOnePlusExpRev * (-1.0 / OnePlusExpRev) * ExpRev;
    DIrevDVg = PfetVar->k4 * DIrevMath;
    DIrevDVd = PfetVar->k3 * DIrevDVg;
    DIrevDVb = PfetVar->k8 * DIrevMath;

    Ids = Irev - Ifor;
    dIdsdG = -DIforDVg + DIrevDVg;
    dIdsdD = -DIrevDVd;
    dIdsdS = DIforDVs;
    dIdsdB = DIrevDVb - DIforDVb;

    if (fabs(Vds) < 0.000708)
    {
	ExpVds = AnaExpo(1000000L * Vds);
	Blend = 1 / (1 + ExpVds);
	InvBlend = 1 - Blend;
	VdsInvVcross = Vds * PfetVar->InvVcross;
	ResForward = 1 + VdsInvVcross;
	ResReverse = 1 - VdsInvVcross;
	Early = Blend * ResReverse + InvBlend * ResForward;
	dBlenddS = 1000000L * (ExpVds * Blend * Blend); /* bug fix */
	dEarlydS = dBlenddS * ResReverse + Blend * PfetVar->InvVcross -
		   dBlenddS * ResForward - PfetVar->InvVcross * InvBlend;
	dEarlydD = -dEarlydS;
    }
    else
    {
	if (Vds > 0)
	{
	    Early = 1 + Vds * PfetVar->InvVcross;
	    dEarlydS = -PfetVar->InvVcross;
	    dEarlydD = PfetVar->InvVcross;
	}
	else
	{
	    Early = 1 - Vds * PfetVar->InvVcross;
	    dEarlydS = PfetVar->InvVcross;
	    dEarlydD = -PfetVar->InvVcross;
	}
    }

    Itotal = Ids * Early;
    dItotaldG = dIdsdG * Early;
    dItotaldS = dIdsdS * Early + Ids * dEarlydS;
    dItotaldD = dIdsdD * Early + Ids * dEarlydD;
    dItotaldB = dIdsdB * Early;

    MinI3 = Itotal;
    MinI2 = -Itotal;
    dI2dV1 = dItotaldG;
    dI3dV1 = -dItotaldG;
    dI2dV3 = dItotaldS;
    dI3dV3 = -dItotaldS;
    dI2dV2 = dItotaldD;
    dI3dV2 = -dItotaldD;
    dI2dV4 = dItotaldB;
    dI3dV4 = -dItotaldB;

    MinI1 = 0.0;
    dI1dV1 = 0.0;
    dI1dV2 = 0.0;
    dI1dV3 = 0.0;
    dI1dV4 = 0.0;

    MinI4 = 0.0;
    dI4dV1 = 0.0;
    dI4dV2 = 0.0;
    dI4dV3 = 0.0;
    dI4dV4 = 0.0;

    if (inst->attr[N_Cgd - 1].r != 0)
    { /*C gate-drain*/
	if (AnaChangedDt)
	    PfetVar->TauCgd = inst->attr[N_Cgd - 1].r / AnaDt;
	ICap = PfetVar->TauCgd * (VMem1 - VMem2 - Vgd); /*4*/
	MinI2 -= ICap;
	dI2dV1 -= PfetVar->TauCgd;
	dI2dV2 += PfetVar->TauCgd;
	MinI1 += ICap;
	dI1dV1 += PfetVar->TauCgd;
	dI1dV2 -= PfetVar->TauCgd;
    }
    /*3*/
    if (inst->attr[N_Cgs - 1].r != 0)
    { /*C gate-source*/
	if (AnaChangedDt)
	    PfetVar->TauCgs = inst->attr[N_Cgs - 1].r / AnaDt;
	ICap = PfetVar->TauCgs * (VMem1 - VMem3 - Vgs);
	MinI3 -= ICap;
	dI3dV1 -= PfetVar->TauCgs;
	dI3dV3 += PfetVar->TauCgs;
	MinI1 += ICap;
	dI1dV1 += PfetVar->TauCgs;
	dI1dV3 -= PfetVar->TauCgs;
    }
    mat = AnaSystem;
    if (Pin1 != 0)
    {
	mat->Mat[Pin1][AnaSysCol] += MinI1;
	mat->Mat[Pin1][Pin1] += dI1dV1;
	mat->Mat[Pin1][Pin2] += dI1dV2;
	mat->Mat[Pin1][Pin3] += dI1dV3;
	mat->Mat[Pin1][Pin4] += dI1dV4;
	mat->MatNZ[Pin1][AnaSysCol] = true;
	mat->MatNZ[Pin1][Pin1] = true;
	mat->MatNZ[Pin1][Pin2] = true;
	mat->MatNZ[Pin1][Pin3] = true;
	mat->MatNZ[Pin1][Pin4] = true;
    }
    if (Pin2 != 0)
    {
	mat->Mat[Pin2][AnaSysCol] += MinI2;
	mat->Mat[Pin2][Pin1] += dI2dV1;
	mat->Mat[Pin2][Pin2] += dI2dV2;
	mat->Mat[Pin2][Pin3] += dI2dV3;
	mat->Mat[Pin2][Pin4] += dI2dV4;
	mat->MatNZ[Pin2][AnaSysCol] = true;
	mat->MatNZ[Pin2][Pin1] = true;
	mat->MatNZ[Pin2][Pin2] = true;
	mat->MatNZ[Pin2][Pin3] = true;
	mat->MatNZ[Pin2][Pin4] = true;
    }
    if (Pin3 != 0)
    {
	mat->Mat[Pin3][AnaSysCol] += MinI3;
	mat->Mat[Pin3][Pin1] += dI3dV1;
	mat->Mat[Pin3][Pin2] += dI3dV2;
	mat->Mat[Pin3][Pin3] += dI3dV3;
	mat->Mat[Pin3][Pin4] += dI3dV4;
	mat->MatNZ[Pin3][AnaSysCol] = true;
	mat->MatNZ[Pin3][Pin1] = true;
	mat->MatNZ[Pin3][Pin2] = true;
	mat->MatNZ[Pin3][Pin3] = true;
	mat->MatNZ[Pin3][Pin4] = true;
    }
    if (Pin4 != 0)
    {
	mat->Mat[Pin4][AnaSysCol] += MinI4;
	mat->Mat[Pin4][Pin1] += dI4dV1;
	mat->Mat[Pin4][Pin2] += dI4dV2;
	mat->Mat[Pin4][Pin3] += dI4dV3;
	mat->Mat[Pin4][Pin4] += dI4dV4;
	mat->MatNZ[Pin4][AnaSysCol] = true;
	mat->MatNZ[Pin4][Pin1] = true;
	mat->MatNZ[Pin4][Pin2] = true;
	mat->MatNZ[Pin4][Pin3] = true;
	mat->MatNZ[Pin4][Pin4] = true;
    }
    AnaCapex(act->inst); /*5*/
} /*Ex_Pspc1*/


/*
 *---------------------------------------------------------------------
 * Iin_PSPC1 --
 *
 * Procedure To Supply Current  Out of a Cell To Current Meters
 *---------------------------------------------------------------------
 */

static void
Iin_PSPC1(act)
    Analog_32_action *act;
{
    AnaExt_rec *Pin1Ptr, *Pin2Ptr, *Pin3Ptr, *Pin4Ptr;
    double VPin1, VPin2, VPin3, VPin4, VMem1, VMem2, VMem3, VMem4;
    PfetConst *PfetVar;
    Anainstlist *A_Gate;
    double Ids, Vg, Vd, Vs, Vb, Vds, K2Vg, K7Vb, ExpFor, OnePlusExpFor,
	    LogOnePlusExpFor, Ifor, ExpRev, OnePlusExpRev, LogOnePlusExpRev,
	    Irev, Blend, VdsInvVcross, Early, Itotal;
    log_grec *gate;

    switch (act->pin)
    {
	case 1:
	    gate = act->inst;
	    Pin1Ptr = (AnaExt_rec *)gate->pin[0]->info;
	    Pin2Ptr = (AnaExt_rec *)gate->pin[1]->info;
	    Pin3Ptr = (AnaExt_rec *)gate->pin[2]->info;
	    Pin4Ptr = (AnaExt_rec *)gate->pin[3]->info;
	    A_Gate = (Anainstlist *)gate->info;
	    PfetVar = (PfetConst *)A_Gate->InstVar;
	    VMem1 = A_Gate->Pininfo[0].Vmem;
	    VMem2 = A_Gate->Pininfo[1].Vmem;
	    VMem3 = A_Gate->Pininfo[2].Vmem;
	    VMem4 = A_Gate->Pininfo[3].Vmem;
	    VPin1 = Pin1Ptr->now;
	    VPin2 = Pin2Ptr->now;
	    VPin3 = Pin3Ptr->now;
	    VPin4 = Pin4Ptr->now;
	    if (gate->attr[N_Cgd - 1].r != 0) /*C gate-drain*/
		act->Iin = PfetVar->TauCgd * (VPin1 - VPin2 - VMem1 + VMem2) +
			   act->Iin;
	    if (gate->attr[N_Cgs - 1].r != 0) /*C gate-source*/
		act->Iin = PfetVar->TauCgs * (VPin1 - VPin3 - VMem1 + VMem3) +
			   act->Iin;
	    AnaCapIin(act);
	    break;
	    /* bulk current = 0 */
	case 4:
	    AnaCapIin(act);
	    break;

	case 2:
	case 3:
	    gate = act->inst;

	    Pin1Ptr = (AnaExt_rec *)gate->pin[0]->info;
	    Pin2Ptr = (AnaExt_rec *)gate->pin[1]->info;
	    Pin3Ptr = (AnaExt_rec *)gate->pin[2]->info;
	    Pin4Ptr = (AnaExt_rec *)gate->pin[3]->info;
	    A_Gate = (Anainstlist *)gate->info;
	    PfetVar = (PfetConst *)A_Gate->InstVar;
	    VMem1 = A_Gate->Pininfo[0].Vmem;
	    VPin1 = Pin1Ptr->now;
	    VPin2 = Pin2Ptr->now;
	    VPin3 = Pin3Ptr->now;
	    VPin4 = Pin4Ptr->now;
	    switch (act->pin)
	    {
		case 2:
		    if (gate->attr[N_Cgd - 1].r != 0)
		    {
			VMem2 = A_Gate->Pininfo[1].Vmem;
			act->Iin = PfetVar->TauCgd *
					   (VPin2 - VPin1 - VMem2 + VMem1) +
				   act->Iin;
		    }
		    break;

		case 3:
		    if (gate->attr[N_Cgs - 1].r != 0)
		    {
			VMem3 = A_Gate->Pininfo[2].Vmem;
			act->Iin = PfetVar->TauCgs *
					   (VPin3 - VPin1 - VMem3 + VMem1) +
				   act->Iin;
		    }
		    break;
	    }
	    Vg = VPin1;
	    Vd = VPin2;
	    Vs = VPin3;
	    Vb = VPin4;
	    Vds = Vd - Vs;

	    K2Vg = PfetVar->k2 * Vg;
	    K7Vb = PfetVar->k7 * Vb;

	    ExpFor = AnaExpo(-K2Vg - PfetVar->k5 + PfetVar->k6 * Vs - K7Vb);
	    OnePlusExpFor = 1 + ExpFor;
	    LogOnePlusExpFor = log1p(ExpFor);
	    Ifor = PfetVar->k1 * LogOnePlusExpFor * LogOnePlusExpFor;

	    ExpRev = AnaExpo(-K2Vg - PfetVar->k5 + PfetVar->k6 * Vd - K7Vb);
	    OnePlusExpRev = 1 + ExpRev;
	    LogOnePlusExpRev = log1p(ExpRev);
	    Irev = PfetVar->k1 * LogOnePlusExpRev * LogOnePlusExpRev;

	    Ids = -Ifor + Irev;

	    if (fabs(Vds) < 0.000708)
	    {
		Blend = 1 / (1 + AnaExpo(1000000L * Vds));
		VdsInvVcross = Vds * PfetVar->InvVcross;
		Early = Blend * (1 - VdsInvVcross) +
			(1 - Blend) * (1 + VdsInvVcross);
	    }
	    else
	    {
		if (Vds > 0)
		    Early = 1 + Vds * PfetVar->InvVcross;
		else
		    Early = 1 - Vds * PfetVar->InvVcross;
	    }

	    Itotal = Ids * Early;

	    switch (act->pin)
	    {
		case 2:
		    act->Iin += Itotal;
		    break;

		case 3:
		    act->Iin -= Itotal;
		    break;
	    }
	    AnaCapIin(act);
	    break;
	default:
	    printf("Data Structure Corruption\n");
	    _Escape(1002);
	    break;
    }
} /*Iin_Pspc1*/


/*
 *---------------------------------------------------------------------
 * GetCnf_Pspc1 --
 *---------------------------------------------------------------------
 */

static void
GetCnf_Pspc1(NewIC)
    ICPfet *NewIC;
{
    boolean Found;
    char Arg[256], Keyword[256];
    long Dummy;
    char *STR1;

    do
    {
	AnaGetcommand("PSPC1", Arg, &Found);
	if (Found)
	{
	    (*AnaLogglobals->hook.getword)(Arg, Keyword);
	    if (!strcmp(Keyword, "NUMBER"))
	    {
		TRY(try13);
		    NewIC->InitW = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try13);
		    NewIC->InitNumber = 1;
		ENDTRY(try13);
	    }
	    if (!strcmp(Keyword, "W"))
	    {
		TRY(try12);
		    NewIC->InitW = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try12);
		    NewIC->InitW = 4.0;
		ENDTRY(try12);
	    }
	    if (!strcmp(Keyword, "L"))
	    {
		TRY(try13);
		    NewIC->InitL = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try13);
		    NewIC->InitL = 4.0;
		ENDTRY(try13);
	    }
	    /*
      if (!strcmp(Keyword, "W/L")) {
	TRY(try1);
	  WITH->InitRatio = strtod(Arg, &STR1);
	  Dummy = STR1 - Arg + 1;
	RECOVER(try1);
	  WITH->InitRatio = 1.0;
	ENDTRY(try1);
      }
*/
	    if (!strcmp(Keyword, "VT"))
	    {
		TRY(try2);
		    NewIC->InitVt = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try2);
		    NewIC->InitVt = 0.9;
		ENDTRY(try2);
	    }
	    if (!strcmp(Keyword, "BETA"))
	    {
		TRY(try3);
		    NewIC->InitBeta = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try3);
		    NewIC->InitBeta = 50e-6;
		ENDTRY(try3);
	    }
	    if (!strcmp(Keyword, "KAPPA"))
	    {
		TRY(try4);
		    NewIC->InitKappa = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try4);
		    NewIC->InitKappa = 1.0;
		ENDTRY(try4);
	    }
	    if (!strcmp(Keyword, "KT/Q"))
	    {
		TRY(try5);
		    NewIC->InitKtq = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try5);
		    NewIC->InitKtq = 0.025;
		ENDTRY(try5);
	    }
	    if (!strcmp(Keyword, "CB"))
	    {
		TRY(try14);
		    NewIC->InitCb = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try14);
		    NewIC->InitCb = 10e-15;
		ENDTRY(try14);
	    }
	    if (!strcmp(Keyword, "CGS"))
	    {
		TRY(try6);
		    NewIC->InitCgs = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try6);
		    NewIC->InitCgs = 10e-15;
		ENDTRY(try6);
	    }
	    if (!strcmp(Keyword, "CGD"))
	    {
		TRY(try7);
		    NewIC->InitCgd = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try7);
		    NewIC->InitCgd = 10e-15;
		ENDTRY(try7);
	    }
	    if (!strcmp(Keyword, "CGB"))
	    {
		TRY(try8);
		    NewIC->InitCgb = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try8);
		    NewIC->InitCgb = 10e-15;
		ENDTRY(try8);
	    }
	    if (!strcmp(Keyword, "CDB"))
	    {
		TRY(try9);
		    NewIC->InitCdb = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try9);
		    NewIC->InitCdb = 10e-15;
		ENDTRY(try9);
	    }
	    if (!strcmp(Keyword, "CSB"))
	    {
		TRY(try10);
		    NewIC->InitCsb = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try10);
		    NewIC->InitCsb = 10e-15;
		ENDTRY(try10);
	    }
	    if (!strcmp(Keyword, "EARLY"))
	    {
		TRY(try11);
		    NewIC->InitEarly = strtod(Arg, &STR1);
		    Dummy = STR1 - Arg + 1;
		RECOVER(try11);
		    NewIC->InitEarly = 50.0;
		ENDTRY(try11);
	    }
	}
    } while (Found);
}

/*
 *---------------------------------------------------------------------
 * initlib_PSPC1 --
 *
 * Installation Procedure
 *---------------------------------------------------------------------
 */

static void
initlib_PSPC1(act)
    Analog_32_action *act;
{
    AnaCell_rec *NewCell;
    ICPfet *NewIC;

    NewCell = NULL;
    NewCell = (AnaCell_rec *)Malloc(sizeof(AnaCell_rec));
    NewCell->simulatable = true;
    NewCell->intr_cell = 0;
    NewCell->phase = Anasimple;
    NewCell->plist_cell =
	    (Anapinrec *)Malloc(sizeof(Anapinrec) * act->kind->numpins);
    NewCell->plist_cell[0].standalone = false;
    NewCell->plist_cell[0].active = true;
    NewCell->plist_cell[1].standalone = false;
    NewCell->plist_cell[1].active = true;
    NewCell->plist_cell[2].standalone = false;
    NewCell->plist_cell[2].active = true;
    NewCell->plist_cell[3].standalone = false;
    NewCell->plist_cell[3].active = true;
    NewIC = (ICPfet *)Malloc(sizeof(ICPfet));
    NewIC->InitVt = 0.9;
    NewIC->InitBeta = 50e-6;
    NewIC->InitKappa = 1.0;
    NewIC->InitKtq = 0.025;
    NewIC->InitCb = 10e-15;
    NewIC->InitCgs = 10e-15;
    NewIC->InitCgd = 10e-15;
    NewIC->InitCgb = 10e-15;
    NewIC->InitCdb = 10e-15;
    NewIC->InitCsb = 10e-15;
    NewIC->InitEarly = 50.0;
    NewIC->InitW = 4.0;
    NewIC->InitL = 4.0;
    NewIC->InitNumber = 1;
    GetCnf_Pspc1(NewIC);
    NewCell->Ainfo = (void *)NewIC;
    act->kind->info = (void *)NewCell;
} /*PSPC1_Initlib*/


/*
 *---------------------------------------------------------------------
 * Pfetcheck --
 *---------------------------------------------------------------------
 */

static boolean
Pfetcheck(Inst, Attrnum)
    log_grec *Inst;
    long Attrnum;
{
    boolean Result;
    PfetConst *PfetVar;
    Anainstlist *A_Gate;

    Result = true;
    A_Gate = (Anainstlist *)Inst->info;
    PfetVar = (PfetConst *)A_Gate->InstVar;
    switch (Attrnum)
    {
	case N_W:
	    if (Inst->attr[N_W - 1].r < 0 || Inst->attr[N_W - 1].blnk ||
		Inst->attr[N_W - 1].r > 1e20)
		Result = false;
	    else
	    {
		Show_W_L(Inst, true);
		PfetVar->k1 =
			2 * Inst->attr[N_W - 1].r / Inst->attr[N_L - 1].r *
			Inst->attr[N_Beta - 1].r * Inst->attr[N_Ktq - 1].r *
			Inst->attr[N_Ktq - 1].r / Inst->attr[N_Kappa - 1].r;
		PfetVar->k4 = 2 * Inst->attr[N_W - 1].r /
			      Inst->attr[N_L - 1].r * Inst->attr[N_Beta - 1].r *
			      Inst->attr[N_Ktq - 1].r;
		PfetVar->k8 = 2 * Inst->attr[N_W - 1].r /
			      Inst->attr[N_L - 1].r * Inst->attr[N_Beta - 1].r *
			      Inst->attr[N_Ktq - 1].r *
			      ((1 / Inst->attr[N_Kappa - 1].r) - 1);
		PfetVar->W = Inst->attr[N_W - 1].r;
		Show_W_L(Inst, false);
	    }
	    break;

	case N_L:
	    if (Inst->attr[N_L - 1].r <= 0.0 || Inst->attr[N_L - 1].blnk ||
		Inst->attr[N_L - 1].r > 1e20)
		Result = false;
	    else
	    {
		Show_W_L(Inst, true);
		PfetVar->k1 =
			2 * Inst->attr[N_W - 1].r / Inst->attr[N_L - 1].r *
			Inst->attr[N_Beta - 1].r * Inst->attr[N_Ktq - 1].r *
			Inst->attr[N_Ktq - 1].r / Inst->attr[N_Kappa - 1].r;
		PfetVar->k4 = 2 * Inst->attr[N_W - 1].r /
			      Inst->attr[N_L - 1].r * Inst->attr[N_Beta - 1].r *
			      Inst->attr[N_Ktq - 1].r;
		PfetVar->L = Inst->attr[N_L - 1].r;
		Show_W_L(Inst, false);
	    }
	    break;

	case N_Vt:
	    if (Inst->attr[N_Vt - 1].r < -AnaVdd ||
		Inst->attr[N_Vt - 1].r > AnaVdd || Inst->attr[N_Vt - 1].blnk ||
		Inst->attr[N_Vt - 1].r == 0)
		Result = false;
	    else
		PfetVar->k5 = Inst->attr[N_Kappa - 1].r *
			      Inst->attr[N_Vt - 1].r /
			      (2 * Inst->attr[N_Ktq - 1].r);
	    break;

	case N_Beta:
	    if ((unsigned)Inst->attr[N_Beta - 1].r > 1 ||
		Inst->attr[N_Beta - 1].blnk)
		Result = false;
	    else
	    {
		PfetVar->k1 =
			2 * Inst->attr[N_W - 1].r / Inst->attr[N_L - 1].r *
			Inst->attr[N_Beta - 1].r * Inst->attr[N_Ktq - 1].r *
			Inst->attr[N_Ktq - 1].r / Inst->attr[N_Kappa - 1].r;
		PfetVar->k4 = 2 * Inst->attr[N_W - 1].r /
			      Inst->attr[N_L - 1].r * Inst->attr[N_Beta - 1].r *
			      Inst->attr[N_Ktq - 1].r;
		PfetVar->k8 = 2 * Inst->attr[N_W - 1].r /
			      Inst->attr[N_L - 1].r * Inst->attr[N_Beta - 1].r *
			      Inst->attr[N_Ktq - 1].r *
			      ((1 / Inst->attr[N_Kappa - 1].r) - 1);
	    }
	    break;

	case N_Kappa:
	    if (Inst->attr[N_Kappa - 1].r <= 0 ||
		Inst->attr[N_Kappa - 1].r > 1 || Inst->attr[N_Kappa - 1].blnk)
		Result = false;
	    else
	    {
		PfetVar->k1 =
			2 * Inst->attr[N_W - 1].r / Inst->attr[N_L - 1].r *
			Inst->attr[N_Beta - 1].r * Inst->attr[N_Ktq - 1].r *
			Inst->attr[N_Ktq - 1].r / Inst->attr[N_Kappa - 1].r;
		PfetVar->k2 = Inst->attr[N_Kappa - 1].r /
			      (2 * Inst->attr[N_Ktq - 1].r);
		PfetVar->k3 = 1 / Inst->attr[N_Kappa - 1].r;
		PfetVar->k5 = Inst->attr[N_Kappa - 1].r *
			      Inst->attr[N_Vt - 1].r /
			      (2 * Inst->attr[N_Ktq - 1].r);
		PfetVar->k7 = (1 - Inst->attr[N_Kappa - 1].r) /
			      (2 * Inst->attr[N_Ktq - 1].r);
		PfetVar->k8 = 2 * Inst->attr[N_W - 1].r /
			      Inst->attr[N_L - 1].r * Inst->attr[N_Beta - 1].r *
			      Inst->attr[N_Ktq - 1].r *
			      ((1 / Inst->attr[N_Kappa - 1].r) - 1);
	    }
	    break;

	case N_Ktq:
	    if (Inst->attr[N_Ktq - 1].r <= 0 || Inst->attr[N_Ktq - 1].r > 1 ||
		Inst->attr[N_Ktq - 1].blnk)
		Result = false;
	    else
	    {
		PfetVar->k1 =
			2 * Inst->attr[N_W - 1].r / Inst->attr[N_L - 1].r *
			Inst->attr[N_Beta - 1].r * Inst->attr[N_Ktq - 1].r *
			Inst->attr[N_Ktq - 1].r / Inst->attr[N_Kappa - 1].r;
		PfetVar->k2 = Inst->attr[N_Kappa - 1].r /
			      (2 * Inst->attr[N_Ktq - 1].r);
		PfetVar->k4 = 2 * Inst->attr[N_W - 1].r /
			      Inst->attr[N_L - 1].r * Inst->attr[N_Beta - 1].r *
			      Inst->attr[N_Ktq - 1].r;
		PfetVar->k5 = Inst->attr[N_Kappa - 1].r *
			      Inst->attr[N_Vt - 1].r /
			      (2 * Inst->attr[N_Ktq - 1].r);
		PfetVar->k6 = 1 / (2 * Inst->attr[N_Ktq - 1].r);
		PfetVar->k7 = (1 - Inst->attr[N_Kappa - 1].r) /
			      (2 * Inst->attr[N_Ktq - 1].r);
		PfetVar->k8 = 2 * Inst->attr[N_W - 1].r /
			      Inst->attr[N_L - 1].r * Inst->attr[N_Beta - 1].r *
			      Inst->attr[N_Ktq - 1].r *
			      ((1 / Inst->attr[N_Kappa - 1].r) - 1);
	    }
	    break;

	case N_Early:
	    if (Inst->attr[N_Early - 1].r <= 0 ||
		Inst->attr[N_Early - 1].r > AnaVTooBig)
		Result = false;
	    else
	    {
		if (Inst->attr[N_Early - 1].blnk)
		    PfetVar->InvVcross = 0.0;
		else
		    PfetVar->InvVcross = 1 / Inst->attr[N_Early - 1].r;
	    }
	    break;
	case N_Number:
	    break;
    }
    return Result;
}


/*
 *---------------------------------------------------------------------
 * Attr_Pspc1 --
 *---------------------------------------------------------------------
 */

static void
Attr_Pspc1(act)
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
	((1L << Attrnum) & ((1L << N_Cgs) | (1L << N_Cb) | (1L << N_Cgd))) != 0)
    {
	act->ok = AnaCrange(act->inst, Attrnum, true);
    }
    else
    {
	act->ok = Pfetcheck(act->inst, Attrnum);
    }
    /*
  if (AnaLogglobals->showpage == act->page) 
  {
      Show_W_L(act->inst,false);
  }
*/
}


/*
 *---------------------------------------------------------------------
 * Newgate_Pspc1 --
 *---------------------------------------------------------------------
 */

static void
Newgate_Pspc1(act)
    Analog_32_action *act;
{
    PfetConst *PfetVar;
    Anainstlist *A_Gate;
    AnaCell_rec *Cellptr;
    ICPfet *ICptr;
    log_grec *inst;

    Cellptr = (AnaCell_rec *)act->inst->kind->info;
    ICptr = (ICPfet *)Cellptr->Ainfo;
    PfetVar = (PfetConst *)Malloc(sizeof(PfetConst));
    PfetVar->k1 = 2 * ICptr->InitW / ICptr->InitL * ICptr->InitBeta *
		  ICptr->InitKtq * ICptr->InitKtq / ICptr->InitKappa;
    PfetVar->k2 = ICptr->InitKappa / (2 * ICptr->InitKtq);
    PfetVar->k3 = 1 / ICptr->InitKappa;
    PfetVar->k4 =
	    2 * ICptr->InitW / ICptr->InitL * ICptr->InitBeta * ICptr->InitKtq;
    PfetVar->k5 = ICptr->InitKappa * ICptr->InitVt / (2 * ICptr->InitKtq);
    PfetVar->k6 = 1 / (2 * ICptr->InitKtq);
    PfetVar->k7 = (1 - ICptr->InitKappa) / (2 * ICptr->InitKtq);
    PfetVar->k8 = 2 * ICptr->InitW / ICptr->InitL * ICptr->InitBeta *
		  ICptr->InitKtq * ((1 / ICptr->InitKappa) - 1);
    PfetVar->W = ICptr->InitW;
    PfetVar->L = ICptr->InitL;

    if (ICptr->InitEarly == 0)
	PfetVar->InvVcross = 0.0;
    else
	PfetVar->InvVcross = 1 / ICptr->InitEarly;
    PfetVar->TauCgd = 0.0;
    PfetVar->TauCgs = 0.0;
    A_Gate = (Anainstlist *)act->inst->info;
    A_Gate->InstVar = (void *)PfetVar;
    AnaCapInit(act->inst); /*6*/
    A_Gate->Pininfo[0].Cap = ICptr->InitCgb;
    A_Gate->Pininfo[1].Cap = ICptr->InitCdb;
    A_Gate->Pininfo[2].Cap = ICptr->InitCsb;
    A_Gate->Pininfo[3].Cap = ICptr->InitCb;
    inst = act->inst;
    inst->attr[N_Cb - 1].r = ICptr->InitCb; /*Cb*/
    inst->attr[N_Cb - 1].blnk = false;
    inst->attr[N_Cb - 1].changed = true;
    inst->attr[N_Cgd - 1].r = ICptr->InitCgd; /*Cgd*/
    inst->attr[N_Cgd - 1].blnk = false;
    inst->attr[N_Cgd - 1].changed = true;
    inst->attr[N_Cgs - 1].r = ICptr->InitCgs; /*Cgs*/
    inst->attr[N_Cgs - 1].blnk = false;
    inst->attr[N_Cgs - 1].changed = true;
    inst->attr[N_Vt - 1].r = ICptr->InitVt; /*Vt*/
    inst->attr[N_Vt - 1].blnk = false;
    inst->attr[N_Vt - 1].changed = true;
    inst->attr[N_Beta - 1].r = ICptr->InitBeta; /*Beta*/
    inst->attr[N_Beta - 1].blnk = false;
    inst->attr[N_Beta - 1].changed = true;
    inst->attr[N_Kappa - 1].r = ICptr->InitKappa; /*Kappa*/
    inst->attr[N_Kappa - 1].blnk = false;
    inst->attr[N_Kappa - 1].changed = true;
    inst->attr[N_Ktq - 1].r = ICptr->InitKtq; /*Kt/q*/
    inst->attr[N_Ktq - 1].blnk = false;
    inst->attr[N_Ktq - 1].changed = true;
    inst->attr[N_Early - 1].r = ICptr->InitEarly;
    inst->attr[N_Early - 1].blnk = false;
    inst->attr[N_Early - 1].changed = true;
    inst->attr[N_W - 1].r = ICptr->InitW;
    inst->attr[N_W - 1].blnk = false;
    inst->attr[N_W - 1].changed = true;
    inst->attr[N_L - 1].r = ICptr->InitL;
    inst->attr[N_L - 1].blnk = false;
    inst->attr[N_L - 1].changed = true;
    inst->attr[N_Number - 1].r = ICptr->InitNumber;
    inst->attr[N_Number - 1].blnk = false;
    inst->attr[N_Number - 1].changed = true;
}

/*
 *---------------------------------------------------------------------
 * Copygate_Pspc1 --
 *---------------------------------------------------------------------
 */

static void
Copygate_Pspc1(act)
    Analog_32_action *act;
{
    PfetConst *PfetVar, *Old_Pfetvar;
    Anainstlist *A_Gate, *A_Oldgate;

    A_Oldgate = (Anainstlist *)AnaLogglobals->actgate2->info;
    Old_Pfetvar = (PfetConst *)A_Oldgate->InstVar;
    PfetVar = (PfetConst *)Malloc(sizeof(PfetConst));
    *PfetVar = *Old_Pfetvar;
    A_Gate = (Anainstlist *)act->inst->info;
    A_Gate->InstVar = (void *)PfetVar;
    AnaCapCopy(act->inst); /*6*/
}

/*
 *---------------------------------------------------------------------
 * Dispose_Pspc1 --
 *---------------------------------------------------------------------
 */

static void
Dispose_Pspc1(act)
    Analog_32_action *act;
{
    PfetConst *PfetVar;
    Anainstlist *A_Gate;

    A_Gate = (Anainstlist *)act->inst->info;
    PfetVar = (PfetConst *)A_Gate->InstVar;
    Free(PfetVar);
    AnaCapDispose(act->inst); /*7*/
}

/*
 *---------------------------------------------------------------------
 * Readgate_Pspc1 --
 *---------------------------------------------------------------------
 */

static void
Readgate_Pspc1(act)
    Analog_32_action *act;
{
    PfetConst *PfetVar;
    Anainstlist *A_Gate;
    AnaCell_rec *Cellptr;
    ICPfet *ICptr;
    log_grec *gate;

    AnaCapattrread(1L, act->inst);
    A_Gate = (Anainstlist *)act->inst->info;
    PfetVar = (PfetConst *)A_Gate->InstVar;
    if (!AnaOldmodel)
    {
	Cellptr = (AnaCell_rec *)act->inst->kind->info;
	ICptr = (ICPfet *)Cellptr->Ainfo;
	A_Gate->Pininfo[0].Cap = ICptr->InitCgb;
	A_Gate->Pininfo[1].Cap = ICptr->InitCdb;
	A_Gate->Pininfo[2].Cap = ICptr->InitCsb;
	A_Gate->Pininfo[3].Cap = ICptr->InitCb;
	gate = act->inst;
	gate->attr[N_Cb - 1].r = ICptr->InitCb; /*Cgd*/
	gate->attr[N_Cb - 1].blnk = false;
	gate->attr[N_Cb - 1].changed = true;
	gate->attr[N_Cgd - 1].r = ICptr->InitCgd; /*Cgd*/
	gate->attr[N_Cgd - 1].blnk = false;
	gate->attr[N_Cgd - 1].changed = true;
	gate->attr[N_Cgs - 1].r = ICptr->InitCgs; /*Cgs*/
	gate->attr[N_Cgs - 1].blnk = false;
	gate->attr[N_Cgs - 1].changed = true;
	gate->attr[N_Vt - 1].r = ICptr->InitVt; /*Vt*/
	gate->attr[N_Vt - 1].blnk = false;
	gate->attr[N_Vt - 1].changed = true;
	gate->attr[N_Beta - 1].r = ICptr->InitBeta; /*Beta*/
	gate->attr[N_Beta - 1].blnk = false;
	gate->attr[N_Beta - 1].changed = true;
	gate->attr[N_Kappa - 1].r = ICptr->InitKappa; /*Kappa*/
	gate->attr[N_Kappa - 1].blnk = false;
	gate->attr[N_Kappa - 1].changed = true;
	gate->attr[N_Ktq - 1].r = ICptr->InitKtq; /*Kt/q*/
	gate->attr[N_Ktq - 1].blnk = false;
	gate->attr[N_Ktq - 1].changed = true;
	gate->attr[N_Early - 1].r = ICptr->InitEarly; /*Early*/
	gate->attr[N_Early - 1].blnk = false;
	gate->attr[N_Early - 1].changed = true;

	gate->attr[N_W - 1].r = ICptr->InitW; /*W*/
	gate->attr[N_W - 1].blnk = false;
	gate->attr[N_W - 1].changed = true;
	gate->attr[N_L - 1].r = ICptr->InitL; /*L*/
	gate->attr[N_L - 1].blnk = false;
	gate->attr[N_L - 1].changed = true;
	gate->attr[N_Number - 1].r = ICptr->InitNumber; /*Number*/
	gate->attr[N_Number - 1].blnk = false;
	gate->attr[N_Number - 1].changed = true;
    }
    gate = act->inst;
    PfetVar->k1 = 2 * gate->attr[N_W - 1].r / gate->attr[N_L - 1].r *
		  gate->attr[N_Beta - 1].r * gate->attr[N_Ktq - 1].r *
		  gate->attr[N_Ktq - 1].r / gate->attr[N_Kappa - 1].r;
    PfetVar->k2 = gate->attr[N_Kappa - 1].r / (2 * gate->attr[N_Ktq - 1].r);
    PfetVar->k3 = 1 / gate->attr[N_Kappa - 1].r;
    PfetVar->k4 = 2 * gate->attr[N_W - 1].r / gate->attr[N_L - 1].r *
		  gate->attr[N_Beta - 1].r * gate->attr[N_Ktq - 1].r;
    PfetVar->k5 = gate->attr[N_Kappa - 1].r * gate->attr[N_Vt - 1].r /
		  (2 * gate->attr[N_Ktq - 1].r);
    PfetVar->k6 = 1 / (2 * gate->attr[N_Ktq - 1].r);
    PfetVar->k7 =
	    (1 - gate->attr[N_Kappa - 1].r) / (2 * gate->attr[N_Ktq - 1].r);
    PfetVar->k8 = 2 * gate->attr[N_W - 1].r / gate->attr[N_L - 1].r *
		  gate->attr[N_Beta - 1].r * gate->attr[N_Ktq - 1].r *
		  ((1 / gate->attr[N_Kappa - 1].r) - 1);
    PfetVar->W = gate->attr[N_W - 1].r;
    PfetVar->L = gate->attr[N_L - 1].r;

    if (gate->attr[N_Early - 1].blnk)
	PfetVar->InvVcross = 0.0;
    else
	PfetVar->InvVcross = 1 / gate->attr[N_Early - 1].r;
    PfetVar->TauCgd = 0.0;
    PfetVar->TauCgs = 0.0;
}

/*
 *---------------------------------------------------------------------
 * Probe_Pspc1 --
 *---------------------------------------------------------------------
 */

static void
Probe_Pspc1(act)
    Analog_32_action *act;
{
    Anainstlist *A_Gate;
    AnaExt_rec *Node1Ptr, *Node2Ptr, *Node3Ptr, *Node4Ptr;
    double Node1, Node2, Node3, Node4, Pin1, Pin2, Pin3, Pin4, d1, d2;
    char Name2[256], Name3[256];
    log_grec *inst;
    char STR1[25];
    char STR2[14];
    char STR3[256];
    char STR4[256];

    inst = act->inst;
    A_Gate = (Anainstlist *)inst->info;
    Pin1 = A_Gate->Pininfo[0].Vmem;
    Pin2 = A_Gate->Pininfo[1].Vmem;
    Pin3 = A_Gate->Pininfo[2].Vmem;
    Pin4 = A_Gate->Pininfo[3].Vmem;
    Node1Ptr = (AnaExt_rec *)inst->pin[0]->info;
    Node2Ptr = (AnaExt_rec *)inst->pin[1]->info;
    Node3Ptr = (AnaExt_rec *)inst->pin[2]->info;
    Node4Ptr = (AnaExt_rec *)inst->pin[3]->info;
    Node1 = Node1Ptr->ltimestep;
    Node2 = Node2Ptr->ltimestep;
    Node3 = Node3Ptr->ltimestep;
    Node4 = Node4Ptr->ltimestep;
    if (Node1 != Pin1 || Node2 != Pin2 || Node3 != Pin3 || Node1 == AnaNotyet ||
	Node2 == AnaNotyet || Node3 == AnaNotyet || Node4 != Pin4 ||
	Node4 == AnaNotyet)
    {
	sprintf(STR1, "%s <undefined>", Gatename);
	AnaScoreboard(STR1, (long)AnaMessGate1);
	AnaScoreboard("$", (long)AnaMessGate2);
	AnaScoreboard("$", (long)AnaMessGate3);
	return;
    }
    d1 = Pin2 - Pin3;
    if (d1 >= 0)
    {
	d2 = Pin2 - Pin1;
	strcpy(Name2, " (source)");
	strcpy(Name3, " (drain)");
    }
    else
    {
	d1 = -d1;
	d2 = Pin3 - Pin1;
	strcpy(Name2, " (drain)");
	strcpy(Name3, " (source)");
    }
    switch (AnaLogglobals->probepin)
    {
	case 0:
	    AnaScoreboard(Gatename, (long)AnaMessGate1);
	    break;

	case 1:
	    sprintf(STR2, "%s (gate)", Gatename);
	    AnaScoreboard(STR2, (long)AnaMessGate1);
	    break;

	case 2:
	    sprintf(STR3, "%s%s", Gatename, Name2);
	    AnaScoreboard(STR3, (long)AnaMessGate1);
	    break;

	case 3:
	    sprintf(STR3, "%s%s", Gatename, Name3);
	    AnaScoreboard(STR3, (long)AnaMessGate1);
	    break;

	case 4:
	    sprintf(STR3, "%s (bulk)", Gatename);
	    AnaScoreboard(STR3, (long)AnaMessGate1);
	    break;
    }
    sprintf(STR3, "Vsd = %s", AnaProbeVoltStr(STR4, d1));
    AnaScoreboard(STR3, (long)AnaMessGate2);
    sprintf(STR3, "Vsg = %s", AnaProbeVoltStr(STR4, d2));
    AnaScoreboard(STR3, (long)AnaMessGate3);
}


/*==========================================================================*/
/*                 Library Listing For   Cell Pspc1                    */
/*==========================================================================*/


/*
 *---------------------------------------------------------------------
 * Log_PSPC1_INITLIB_32 --
 *---------------------------------------------------------------------
 */

void
Log_PSPC1_INITLIB_32(act)
    Analog_32_action *act;
{
    /*Main Procedure*/


    switch (act->action)
    {
	case Analog_act_newkind:
	    initlib_PSPC1(act);
	    break;

	case Analog_act_ex:
	    Ex_PSPC1(act);
	    break;

	case Analog_act_update: /*8*/
	    AnaCapUpdate(act->inst);
	    break;

	case Analog_act_display:
	    if (AnaLogglobals->showpage == act->page)
		Show_W_L(act->inst, false);
	    break;

	case Analog_act_pass1:
	    AnaCappass1(act->inst);
	    break;

	case Analog_act_pass2:
	    AnaCappass2(act->inst);
	    break;

	case Analog_act_attrchange:
	    Attr_Pspc1(act);
	    break;

	case Analog_act_reset:
	    AnaCapReset(act->inst);
	    break;

	case Analog_act_newgate:
	    Newgate_Pspc1(act);
	    break;

	case Analog_act_copygate:
	    Copygate_Pspc1(act);
	    break;

	case Analog_act_disposegate:
	    Dispose_Pspc1(act);
	    break;

	case Analog_act_openconfig:
	    AnaCapattrload((long)Cstart, act->inst, act->ok);
	    break;

	case Analog_act_readgate:
	    Readgate_Pspc1(act);
	    break;

	case Analog_act_writegate:
	    AnaCapattrwrite((long)Cstart, act->inst);
	    break;

	case Analog_act_Iin:
	    Iin_PSPC1(act);
	    break;

	case Analog_act_erase:
	    Show_W_L(act->inst, true);
	    break;

	case Analog_act_refresh:
	    Show_W_L(act->inst, false);

	case Analog_act_probe:
	    Probe_Pspc1(act);
	    break;
    }
}

#undef Cstart
#undef N_Cgd
#undef N_Cgs
/* #undef N_Ratio */
#undef N_Vt
#undef N_Beta
#undef N_Kappa
#undef N_Ktq
#undef N_Early
#undef N_W
#undef N_L
#undef N_Number
#undef Gatename


/* End. */
