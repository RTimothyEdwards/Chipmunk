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


#define MMETER_G
#include "mmeter.h"


#define N_Present 1
#define N_Format 2
#define N_Prec 3
#define N_Function 4
#define Vdisplay 0
#define Idisplay 1

#define Gatename "Multimeter"


typedef struct ICMmeter
{
    char InitVsymbol[33], InitIsymbol[33];
    long Initprec;
} ICMmeter;


typedef struct Inoderec
{
    log_grec *Igate; /*Gate connected to meter*/
    long Ipin;       /*Pin connected to meter*/
    struct Inoderec *Next;
} Inoderec;

typedef struct Imeterrec
{
    Inoderec *Ilist;
    double NewValue;
    boolean NewBlank;
    char NewOutStr[256], OldOutStr[256];
    boolean Valid, OldValid;
} Imeterrec;


/******************************************************************************/
/*              Procedure to correctly position labels                        */


/*
 *---------------------------------------------------------------------
 * Mmeter_Locate --
 *---------------------------------------------------------------------
 */

static void
Mmeter_Locate(rot, Tx, Ty, Left)
    long rot;
    short *Tx, *Ty;
    boolean *Left;
{
    /******************************************************************************/
    switch (rot)
    {
	case 0:
	case 4:
	    *Tx = 7;
	    *Ty = -3;
	    break;

	case 2:
	case 6:
	    *Tx = 7;
	    *Ty = 3;
	    break;

	case 3:
	case 5:
	    *Tx = -3;
	    *Ty = -7;
	    break;

	case 1:
	case 7:
	    *Tx = 3;
	    *Ty = -7;
	    break;
    }
    if ((unsigned long)rot < 32 && ((1L << rot) & 0xc9) != 0)
	*Left = true;
    else
	*Left = false;
}


/*
 *---------------------------------------------------------------------
 * Itot --
 *---------------------------------------------------------------------
 */

static double
Itot(act)
    Analog_32_action *act;
{
    Imeterrec *Intptr;
    Anainstlist *A_Gate;
    Inoderec *Count;
    Analog_32_action Iinact;
    AnaCell_rec *A_Kind;

    A_Gate = (Anainstlist *)act->inst->info;
    Intptr = (Imeterrec *)A_Gate->InstVar;
    Count = Intptr->Ilist;
    if (Count == NULL)
    {
	act->ok = false;
	return 0.0;
    }
    else
    {
	act->ok = true;
	Iinact.Iin = 0.0;
	while (Count != NULL)
	{
	    Iinact.pin = Count->Ipin;
	    Iinact.inst = Count->Igate;
	    Iinact.action = Analog_act_Iin;
	    A_Kind = (AnaCell_rec *)Count->Igate->kind->info;
	    (*A_Kind->proc_cell)(&Iinact);
	    Count = Count->Next;
	}
	return (Iinact.Iin);
    }
}


/*
 *---------------------------------------------------------------------
 * PreUpdate_Mmeter --
 *
 * Procedure to update cell in algorithm
 *---------------------------------------------------------------------
 */

static void
PreUpdate_Mmeter(act)
    Analog_32_action *act;
{
    AnaExt_rec *A_Node;
    AnaCell_rec *Cellptr;
    ICMmeter *ICptr;
    Imeterrec *Intptr;
    Anainstlist *A_Gate;
    log_grec *inst;
    Imeterrec *meter;
    ICMmeter *ic;
    char Newout[256];

    Cellptr = (AnaCell_rec *)act->inst->kind->info;
    ICptr = (ICMmeter *)Cellptr->Ainfo;
    A_Gate = (Anainstlist *)act->inst->info;
    Intptr = (Imeterrec *)A_Gate->InstVar;
    inst = act->inst;
    meter = Intptr;
    ic = ICptr;
    meter->OldValid = meter->Valid;
    meter->Valid = false;
    A_Node = (AnaExt_rec *)inst->pin[0]->info;
    if (A_Node->refcnt == 0)
    {
	meter->NewValue = 0.0;
	if (inst->attr[N_Function - 1].nv == Vdisplay)
	    strcpy(meter->NewOutStr, ic->InitVsymbol);
	else
	    strcpy(meter->NewOutStr, ic->InitIsymbol);
	meter->NewBlank = true;
	return;
    }
    if (inst->attr[N_Function - 1].nv == Vdisplay)
    {
	meter->NewValue = A_Node->now;
	if (fabs(meter->NewValue) < AnaVardone_Epsilon)
	    (*AnaLogglobals->hook.realunit)(0.0, (int)inst->attr[N_Prec - 1].i1,
					    "V", Newout);
	else
	    (*AnaLogglobals->hook.realunit)(meter->NewValue,
					    (int)inst->attr[N_Prec - 1].i1, "V",
					    Newout);
	strcpy(meter->NewOutStr, Newout);
	meter->NewBlank = false;
	return;
    }
    meter->NewValue = Itot(act);
    if (act->ok)
    {
	meter->NewBlank = false;
	if (fabs(meter->NewValue) < 1e-15)
	    (*AnaLogglobals->hook.realunit)(0.0, (int)inst->attr[N_Prec - 1].i1,
					    "A", Newout);
	else
	    (*AnaLogglobals->hook.realunit)(meter->NewValue,
					    (int)inst->attr[N_Prec - 1].i1, "A",
					    Newout);
	strcpy(meter->NewOutStr, Newout);
	return;
    }
    meter->NewBlank = true;
    strcpy(meter->NewOutStr, ic->InitIsymbol);
    meter->NewValue = 0.0;
} /*PreUpdate_Mmeter*/

/*
 *---------------------------------------------------------------------
 * Update_Mmeter --
 *
 * Procedure to update cell in algorithm
 *---------------------------------------------------------------------
 */

static void
Update_Mmeter(act)
    Analog_32_action *act;
{
    Imeterrec *Intptr;
    Anainstlist *A_Gate;
    log_grec *inst;
    log_gattrrec *gattr;

    A_Gate = (Anainstlist *)act->inst->info;
    Intptr = (Imeterrec *)A_Gate->InstVar;
    inst = act->inst;
    Intptr->Valid = true;
    gattr = &inst->attr[N_Present - 1];
    gattr->changed = true;
    if (Intptr->NewBlank)
	gattr->blnk = true;
    else
    {
	gattr->r = Intptr->NewValue;
	gattr->blnk = false;
    }
    gattr = &inst->attr[N_Format - 1];
    if (!Intptr->OldValid)
	strcpy(Intptr->OldOutStr, gattr->c);
    strcpy(gattr->c, Intptr->NewOutStr);
    gattr->changed = true;
} /*Update_Mmeter*/

/*
 *---------------------------------------------------------------------
 * Display_Mmeter --
 *
 * Procedure to update cell in algorithm
 *---------------------------------------------------------------------
 */

static void
Display_Mmeter(act)
    Analog_32_action *act;
{
    short tx, ty;
    boolean Left;
    Imeterrec *Intptr;
    Anainstlist *A_Gate;
    log_grec *inst;
    Imeterrec *meter;

    A_Gate = (Anainstlist *)act->inst->info;
    Intptr = (Imeterrec *)A_Gate->InstVar;
    inst = act->inst;
    meter = Intptr;
    meter->Valid = false;
    if (!strcmp(meter->OldOutStr, meter->NewOutStr) ||
	act->page != AnaLogglobals->showpage)
	return;
    (*AnaLogglobals->hook.hidecursor)();
    Mmeter_Locate((long)inst->rot, &tx, &ty, &Left);
    (*AnaLogglobals->hook.xform)(act->inst, &tx, &ty);
    m_color((long)AnaLogglobals->color.backgr);
    if (Left)
	m_drawstr((long)tx, (long)ty, NULL, meter->OldOutStr);
    else
	m_rightstr((long)tx, (long)ty, NULL, meter->OldOutStr);
    if (inst->attr[N_Function - 1].nv == Vdisplay)
	m_color((long)AnaColormap.C_Vmeter);
    else
	m_color((long)AnaColormap.C_Imeter);
    if (Left)
	m_drawstr((long)tx, (long)ty, NULL, meter->NewOutStr);
    else
	m_rightstr((long)tx, (long)ty, NULL, meter->NewOutStr);
    (*AnaLogglobals->hook.unhidecursor)();
} /*Update_Mmeter*/


/*
 *---------------------------------------------------------------------
 * Pass1_Mmeter --
 *---------------------------------------------------------------------
 */

static void
Pass1_Mmeter(act)
    Analog_32_action *act;
{
    long Mx, My;
    Imeterrec *Intptr;
    Anainstlist *A_Gate;
    Inoderec *Count, *Newnode;
    log_grec *Gcount;
    long Index;
    log_grec *gate;
    long FORLIM;

    if (act->inst->attr[N_Function - 1].nv != 1) /*If a current meter*/
	return;
    gate = act->inst;
    Mx = gate->pinpos[0].x;
    My = gate->pinpos[0].y;
    A_Gate = (Anainstlist *)gate->info;
    Intptr = (Imeterrec *)A_Gate->InstVar;
    Count = Intptr->Ilist;
    while (Count != NULL)
    { /*Dispose any previous list*/
	Newnode = Count;
	Count = Count->Next;
	Free(Newnode);
    }
    Intptr->Ilist = NULL;
    Gcount = AnaLogglobals->gbase[act->page - 1];
    while (Gcount != NULL)
    { /*Make new list*/
	gate = Gcount;
	if (gate->kind->simtype->simtype == 32 && Gcount != act->inst)
	{
	    FORLIM = gate->kind->numpins;
	    for (Index = 1; Index <= FORLIM; Index++)
	    {
		if (gate->pinpos[Index - 1].x == Mx &&
		    gate->pinpos[Index - 1].y == My)
		{
		    Newnode = (Inoderec *)Malloc(sizeof(Inoderec));
		    Newnode->Igate = Gcount;
		    Newnode->Ipin = Index;
		    Newnode->Next = Intptr->Ilist;
		    Intptr->Ilist = Newnode;
		}
	    }
	}
	Gcount = Gcount->next;
    }
}

/*
 *---------------------------------------------------------------------
 * Refresh_Mmeter --
 *
 * Procedure to update cell in algorithm
 *---------------------------------------------------------------------
 */

static void
Refresh_Mmeter(act)
    Analog_32_action *act;
{
    short tx, ty;
    boolean Left;
    Imeterrec *Intptr;
    Anainstlist *A_Gate;
    log_grec *inst;
    Imeterrec *meter;

    A_Gate = (Anainstlist *)act->inst->info;
    Intptr = (Imeterrec *)A_Gate->InstVar;
    inst = act->inst;
    meter = Intptr;
    (*AnaLogglobals->hook.hidecursor)();
    Mmeter_Locate((long)inst->rot, &tx, &ty, &Left);
    (*AnaLogglobals->hook.xform)(act->inst, &tx, &ty);
    if (meter->Valid)
    {
	meter->Valid = false;
	if (strcmp(meter->OldOutStr, inst->attr[N_Format - 1].c))
	{
	    m_color((long)AnaLogglobals->color.backgr);
	    if (Left)
		m_drawstr((long)tx, (long)ty, NULL, meter->OldOutStr);
	    else
		m_rightstr((long)tx, (long)ty, NULL, meter->OldOutStr);
	}
    }
    if (inst->attr[N_Function - 1].nv == Vdisplay)
	m_color((long)AnaColormap.C_Vmeter);
    else
	m_color((long)AnaColormap.C_Imeter);
    if (Left)
	m_drawstr((long)tx, (long)ty, NULL, inst->attr[N_Format - 1].c);
    else
	m_rightstr((long)tx, (long)ty, NULL, inst->attr[N_Format - 1].c);
    (*AnaLogglobals->hook.unhidecursor)();
} /*Refresh_Mmeter*/

/*
 *---------------------------------------------------------------------
 * Iin_Mmeter --
 *
 * Procedure to give current into cell
 *---------------------------------------------------------------------
 */

static void
Iin_Mmeter(act)
    Analog_32_action *act;
{
    log_grec *inst;

    inst = act->inst;
}

/*
 *---------------------------------------------------------------------
 * Erase_Mmeter --
 *
 * Procedure to update meter display
 *---------------------------------------------------------------------
 */

static void
Erase_Mmeter(act)
    Analog_32_action *act;
{
    short tx, ty;
    boolean Left;
    Imeterrec *Intptr;
    Anainstlist *A_Gate;
    log_grec *inst;
    Imeterrec *meter;

    A_Gate = (Anainstlist *)act->inst->info;
    Intptr = (Imeterrec *)A_Gate->InstVar;
    inst = act->inst;
    meter = Intptr;
    (*AnaLogglobals->hook.hidecursor)();
    Mmeter_Locate((long)inst->rot, &tx, &ty, &Left);
    (*AnaLogglobals->hook.xform)(act->inst, &tx, &ty);
    m_color((long)AnaLogglobals->color.backgr);
    if (meter->Valid)
    {
	meter->Valid = false;
	if (Left)
	    m_drawstr((long)tx, (long)ty, NULL, meter->OldOutStr);
	else
	    m_rightstr((long)tx, (long)ty, NULL, meter->OldOutStr);
    }
    else
    {
	if (Left)
	    m_drawstr((long)tx, (long)ty, NULL, inst->attr[N_Format - 1].c);
	else
	    m_rightstr((long)tx, (long)ty, NULL, inst->attr[N_Format - 1].c);
    }
    (*AnaLogglobals->hook.unhidecursor)();
} /*Erase_Mmeter*/


/*
 *---------------------------------------------------------------------
 * GetCnf_Mmeter --
 *---------------------------------------------------------------------
 */

static void
GetCnf_Mmeter(NewIC)
    ICMmeter *NewIC;
{
    boolean Found;
    char Arg[256], Keyword[256];
    long Dummy;
    char STR1[256];
    char STR2[256];
    char *STR3;

    do
    {
	AnaGetcommand("MMETER", Arg, &Found);
	if (Found)
	{
	    (*AnaLogglobals->hook.getword)(Arg, Keyword);
	    if (!strcmp(Keyword, "VNULL"))
	    {
		strcpy(Keyword, Arg);
		strcpy(STR1, strltrim(strrtrim(strcpy(STR2, Keyword))));
		strcpy(Keyword, STR1);
		/* Strread(Arg,1,Dummy,KeyWord); */
		if (strlen(Keyword) > 32)
		    Keyword[32] = '\0';
		strcpy(NewIC->InitVsymbol, Keyword);
		strcpy(Keyword, " ");
	    }
	    if (!strcmp(Keyword, "INULL"))
	    {
		strcpy(Keyword, Arg);
		strcpy(STR1, strltrim(strrtrim(strcpy(STR2, Keyword))));
		strcpy(Keyword, STR1);
		/* Strread(Arg,1,Dummy,KeyWord); */
		if (strlen(Keyword) > 32)
		    Keyword[32] = '\0';
		strcpy(NewIC->InitIsymbol, Keyword);
		strcpy(Keyword, " ");
	    }
	    if (!strcmp(Keyword, "PREC"))
	    {
		TRY(try1);
		    NewIC->Initprec = strtol(Arg, &STR3, 10);
		    Dummy = STR3 - Arg + 1;
		RECOVER(try1);
		    NewIC->Initprec = 3;
		ENDTRY(try1);
	    }
	}
    } while (Found);
}


/*
 *---------------------------------------------------------------------
 * INITLIB_Mmeter --
 *
 * Procedure to initialize cell in library
 *---------------------------------------------------------------------
 */

static void
INITLIB_Mmeter(act)
    Analog_32_action *act;
{
    AnaCell_rec *NewCell;
    ICMmeter *NewIC;

    NewCell = NULL;
    NewCell = (AnaCell_rec *)Malloc(sizeof(AnaCell_rec));
    NewCell->simulatable = true;
    NewCell->intr_cell = 0;
    NewCell->phase = Anacomplex;
    NewCell->plist_cell =
	    (Anapinrec *)Malloc(sizeof(Anapinrec) * act->kind->numpins);
    NewCell->plist_cell[0].standalone = false;
    NewCell->plist_cell[0].active = false;
    NewIC = (ICMmeter *)Malloc(sizeof(ICMmeter));
    strcpy(NewIC->InitVsymbol, "~");
    strcpy(NewIC->InitIsymbol, "Not on a pin");
    NewIC->Initprec = 3;
    GetCnf_Mmeter(NewIC);
    NewCell->Ainfo = (void *)NewIC;
    act->kind->info = (void *)NewCell;
} /*Mmeter_initlib*/


/*
 *---------------------------------------------------------------------
 * Attr_Mmeter --
 *---------------------------------------------------------------------
 */

static void
Attr_Mmeter(act)
    Analog_32_action *act;
{
    long Attrnum;
    char Oldout[256], Newout[256];
    double Lastval;
    short tx, ty;
    boolean Left;
    AnaCell_rec *Cellptr;
    ICMmeter *ICptr;
    Imeterrec *Intptr;
    Anainstlist *A_Gate;
    ICMmeter *ic;
    log_grec *gate;
    log_gattrrec *gattr;

    Cellptr = (AnaCell_rec *)act->inst->kind->info;
    ICptr = (ICMmeter *)Cellptr->Ainfo;
    A_Gate = (Anainstlist *)act->inst->info;
    Intptr = (Imeterrec *)A_Gate->InstVar;
    ic = ICptr;
    Attrnum = act->pin;
    if ((unsigned long)Attrnum < 32 && ((1L << Attrnum) & 0x6) != 0)
    {
	act->ok = false;
	return;
    }
    if (Attrnum == 3)
    {
	act->ok = AnaDisplayrange(act->inst, Attrnum);
	if (!act->ok || act->inst->attr[N_Present - 1].blnk)
	    return;
	gate = act->inst;
	Lastval = gate->attr[N_Present - 1].r;
	if (gate->attr[N_Function - 1].nv == 0)
	{
	    if (fabs(Lastval) < AnaVardone_Epsilon)
	    {
		Lastval = 0.0;
	    }
	    (*AnaLogglobals->hook.realunit)(
		    Lastval, (int)gate->attr[N_Prec - 1].i1, "V", Newout);
	}
	else
	{
	    if (fabs(Lastval) < 1e-15)
	    {
		Lastval = 0.0;
	    }
	    (*AnaLogglobals->hook.realunit)(
		    Lastval, (int)gate->attr[N_Prec - 1].i1, "A", Newout);
	}
	if (Intptr->Valid)
	{
	    Intptr->Valid = false;
	    strcpy(Oldout, Intptr->OldOutStr);
	}
	else
	    strcpy(Oldout, gate->attr[N_Format - 1].c);
	gattr = &gate->attr[N_Format - 1];
	strcpy(gattr->c, Newout);
	gattr->changed = true;
	if (!AnaGate_On_Display(act->inst))
	    return;
	(*AnaLogglobals->hook.hidecursor)();
	Mmeter_Locate((long)gate->rot, &tx, &ty, &Left);
	(*AnaLogglobals->hook.xform)(act->inst, &tx, &ty);
	m_color((long)AnaLogglobals->color.backgr);
	if (Left)
	    m_drawstr((long)tx, (long)ty, NULL, Oldout);
	else
	    m_rightstr((long)tx, (long)ty, NULL, Oldout);
	if (gate->attr[N_Function - 1].nv == Vdisplay)
	    m_color((long)AnaColormap.C_Vmeter);
	else
	    m_color((long)AnaColormap.C_Imeter);
	if (Left)
	    m_drawstr((long)tx, (long)ty, NULL, Newout);
	else
	    m_rightstr((long)tx, (long)ty, NULL, Newout);
	(*AnaLogglobals->hook.unhidecursor)();
	return;
    }
    if (Attrnum != 4)
	return;
    gate = act->inst;
    if (Intptr->Valid)
    {
	Intptr->Valid = false;
	strcpy(Oldout, Intptr->OldOutStr);
    }
    else
	strcpy(Oldout, gate->attr[N_Format - 1].c);
    gattr = &gate->attr[N_Format - 1];
    strcpy(gattr->c, ic->InitVsymbol);
    gattr->changed = true;
    gattr = &gate->attr[N_Present - 1];
    gattr->blnk = true;
    gattr->changed = true;
    if (!AnaGate_On_Display(act->inst))
	return;
    (*AnaLogglobals->hook.hidecursor)();
    Mmeter_Locate((long)gate->rot, &tx, &ty, &Left);
    (*AnaLogglobals->hook.xform)(act->inst, &tx, &ty);
    m_color((long)AnaLogglobals->color.backgr);
    if (Left)
	m_drawstr((long)tx, (long)ty, NULL, Oldout);
    else
	m_rightstr((long)tx, (long)ty, NULL, Oldout);
    if (gate->attr[N_Function - 1].nv == Vdisplay)
	m_color((long)AnaColormap.C_Vmeter);
    else
	m_color((long)AnaColormap.C_Imeter);
    if (Left)
	m_drawstr((long)tx, (long)ty, NULL, gate->attr[N_Format - 1].c);
    else
	m_rightstr((long)tx, (long)ty, NULL, gate->attr[N_Format - 1].c);
    (*AnaLogglobals->hook.unhidecursor)();
}

/*
 *---------------------------------------------------------------------
 * Reset_Mmeter --
 *
 * Procedure to reset cell in algorithm
 *---------------------------------------------------------------------
 */

static void
Reset_Mmeter(act)
    Analog_32_action *act;
{
    short tx, ty;
    char Oldout[256];
    boolean Left;
    AnaCell_rec *Cellptr;
    ICMmeter *ICptr;
    Imeterrec *Intptr;
    Anainstlist *A_Gate;
    log_grec *inst;
    ICMmeter *ic;
    log_gattrrec *gattr;

    Cellptr = (AnaCell_rec *)act->inst->kind->info;
    ICptr = (ICMmeter *)Cellptr->Ainfo;
    inst = act->inst;
    ic = ICptr;
    if (act->page == AnaLogglobals->showpage)
    {
	A_Gate = (Anainstlist *)act->inst->info;
	Intptr = (Imeterrec *)A_Gate->InstVar;
	if (Intptr->Valid)
	{
	    Intptr->Valid = false;
	    strcpy(Oldout, Intptr->OldOutStr);
	}
	else
	    strcpy(Oldout, inst->attr[N_Format - 1].c);
	(*AnaLogglobals->hook.hidecursor)();
	Mmeter_Locate((long)inst->rot, &tx, &ty, &Left);
	(*AnaLogglobals->hook.xform)(act->inst, &tx, &ty);
	m_color((long)AnaLogglobals->color.backgr);
	if (Left)
	    m_drawstr((long)tx, (long)ty, NULL, Oldout);
	else
	    m_rightstr((long)tx, (long)ty, NULL, Oldout);
    }
    gattr = &inst->attr[N_Format - 1];
    strcpy(gattr->c, ic->InitVsymbol);
    gattr->changed = true;
    gattr = &inst->attr[N_Present - 1];
    gattr->blnk = true;
    gattr->changed = true;
    if (act->page != AnaLogglobals->showpage)
	return;
    strcpy(Oldout, inst->attr[N_Format - 1].c);
    if (inst->attr[N_Function - 1].nv == Vdisplay)
	m_color((long)AnaColormap.C_Vmeter);
    else
	m_color((long)AnaColormap.C_Imeter);
    if (Left)
	m_drawstr((long)tx, (long)ty, NULL, Oldout);
    else
	m_rightstr((long)tx, (long)ty, NULL, Oldout);
    (*AnaLogglobals->hook.unhidecursor)();
} /*Reset_Mmeter*/

/*
 *---------------------------------------------------------------------
 * Disconnect_Mmeter --
 *
 * Procedure to disconnect a Mmeter
 *---------------------------------------------------------------------
 */

static void
Disconnect_Mmeter(act)
    Analog_32_action *act;
{
    short tx, ty;
    char Oldout[256];
    boolean Left;
    AnaCell_rec *Cellptr;
    ICMmeter *ICptr;
    Imeterrec *Intptr;
    Anainstlist *A_Gate;
    log_grec *inst;
    ICMmeter *ic;
    log_gattrrec *gattr;

    Cellptr = (AnaCell_rec *)act->inst->kind->info;
    ICptr = (ICMmeter *)Cellptr->Ainfo;
    inst = act->inst;
    ic = ICptr;
    A_Gate = (Anainstlist *)act->inst->info;
    Intptr = (Imeterrec *)A_Gate->InstVar;
    if (Intptr->Valid)
    {
	Intptr->Valid = false;
	strcpy(Oldout, Intptr->OldOutStr);
    }
    else
	strcpy(Oldout, inst->attr[N_Format - 1].c);
    (*AnaLogglobals->hook.hidecursor)();
    Mmeter_Locate((long)inst->rot, &tx, &ty, &Left);
    (*AnaLogglobals->hook.xform)(act->inst, &tx, &ty);
    m_color((long)AnaLogglobals->color.backgr);
    if (Left)
	m_drawstr((long)tx, (long)ty, NULL, Oldout);
    else
	m_rightstr((long)tx, (long)ty, NULL, Oldout);
    (*AnaLogglobals->hook.unhidecursor)();
    gattr = &inst->attr[N_Format - 1];
    strcpy(gattr->c, ic->InitVsymbol);
    gattr->changed = true;
    gattr = &inst->attr[N_Present - 1];
    gattr->blnk = true;
    gattr->changed = true;
} /*Disconnect_Mmeter*/


/*
 *---------------------------------------------------------------------
 * Newgate_Mmeter --
 *---------------------------------------------------------------------
 */

static void
Newgate_Mmeter(act)
    Analog_32_action *act;
{
    AnaCell_rec *Cellptr;
    ICMmeter *ICptr;
    Imeterrec *NewIV;
    Anainstlist *A_Gate;
    log_grec *inst;

    Cellptr = (AnaCell_rec *)act->inst->kind->info;
    ICptr = (ICMmeter *)Cellptr->Ainfo;
    inst = act->inst;
    strcpy(inst->attr[N_Format - 1].c, ICptr->InitVsymbol);
    inst->attr[N_Format - 1].blnk = false;
    inst->attr[N_Format - 1].changed = true;
    inst->attr[N_Prec - 1].i1 = ICptr->Initprec;
    inst->attr[N_Prec - 1].blnk = false;
    inst->attr[N_Prec - 1].changed = true;
    inst->attr[N_Function - 1].nv = 0;
    inst->attr[N_Function - 1].blnk = false;
    inst->attr[N_Function - 1].changed = true;
    NewIV = (Imeterrec *)Malloc(sizeof(Imeterrec));
    NewIV->Ilist = NULL;
    NewIV->NewValue = 0.0;
    NewIV->NewBlank = true;
    strcpy(NewIV->NewOutStr, ICptr->InitVsymbol);
    strcpy(NewIV->OldOutStr, ICptr->InitVsymbol);
    NewIV->Valid = false;
    NewIV->OldValid = false;
    A_Gate = (Anainstlist *)act->inst->info;
    A_Gate->InstVar = (void *)NewIV;
}

/*
 *---------------------------------------------------------------------
 * Copygate_Mmeter --
 *---------------------------------------------------------------------
 */

static void
Copygate_Mmeter(act)
    Analog_32_action *act;
{
    AnaCell_rec *Cellptr;
    ICMmeter *ICptr;
    Imeterrec *NewIV;
    Anainstlist *A_Gate;

    Cellptr = (AnaCell_rec *)act->inst->kind->info;
    ICptr = (ICMmeter *)Cellptr->Ainfo;
    NewIV = (Imeterrec *)Malloc(sizeof(Imeterrec));
    NewIV->Ilist = NULL;
    NewIV->NewValue = 0.0;
    NewIV->NewBlank = true;
    strcpy(NewIV->NewOutStr, ICptr->InitVsymbol);
    strcpy(NewIV->OldOutStr, ICptr->InitVsymbol);
    NewIV->Valid = false;
    NewIV->OldValid = false;
    A_Gate = (Anainstlist *)act->inst->info;
    A_Gate->InstVar = (void *)NewIV;
}


/*
 *---------------------------------------------------------------------
 * Probe_Mmeter --
 *---------------------------------------------------------------------
 */

static void
Probe_Mmeter(act)
    Analog_32_action *act;
{
    AnaScoreboard(Gatename, (long)AnaMessGate1);
}


/*=============================================================================*/
/*                  Cell Library Entry   Mmeter                                */
/*=============================================================================*/

/*
 *---------------------------------------------------------------------
 * Log_mmeter_initlib_32 --
 *---------------------------------------------------------------------
 */

void
Log_mmeter_initlib_32(act)
    Analog_32_action *act;
{
    /*Body of procedure*/


    switch (act->action)
    {
	case Analog_act_newkind:
	    INITLIB_Mmeter(act);
	    break;

	case Analog_act_preupdate:
	    PreUpdate_Mmeter(act);
	    break;

	case Analog_act_update:
	    Update_Mmeter(act);
	    break;

	case Analog_act_display:
	    Display_Mmeter(act);
	    break;

	case Analog_act_erase:
	    Erase_Mmeter(act);
	    break;

	case Analog_act_refresh:
	    Refresh_Mmeter(act);
	    break;

	case Analog_act_attrchange:
	    Attr_Mmeter(act);
	    break;

	case Analog_act_reset:
	    Reset_Mmeter(act);
	    break;

	case Analog_act_disconnect:
	    Disconnect_Mmeter(act);
	    break;

	case Analog_act_newgate:
	    Newgate_Mmeter(act);
	    break;

	case Analog_act_copygate:
	    Copygate_Mmeter(act);
	    break;

	case Analog_act_Iin:
	    Iin_Mmeter(act);
	    break;

	case Analog_act_pass1:
	    Pass1_Mmeter(act);
	    break;

	case Analog_act_probe:
	    Probe_Mmeter(act);
	    break;
    }
}

#undef N_Present
#undef N_Format
#undef N_Prec
#undef N_Function
#undef Vdisplay
#undef Idisplay
#undef Gatename


/* End. */
