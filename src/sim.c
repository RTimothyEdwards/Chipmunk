/* Output from p2c, the Pascal-to-C translator */
/* From input file "logsim.text" */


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


/*

      LOG 4.1   Digital logic simulation routines

      David Gillespie  7/13/85

      The following module is subject to change at any time.
*/


/* $debug$ {*/


#include <p2c/p2c.h>


#include "sim.h"


#define newci_findprocedure findprocedure
extern boolean findprocedure(char *name, void (**start)());


/*$ if debugging $
   $ debug on $
$ end $*/


#define traceactions false

#define digtimestep 0
#define stabdelay 1
#define digonoff 2

#define histcolor 0
#define histvis 1
#define histsize 2


typedef log_16_value tlist[(long)log_one - (long)log_none + 1];
typedef tlist ttable[(long)log_one - (long)log_none + 1];
typedef long histcolortabletype[12];


static const ttable bcomb = { { log_none, log_zero, log_one },
			      { log_zero, log_zero, log_one },
			      { log_one, log_one, log_one } };

static const histcolortabletype histcolortable = {
    log_cyan,  log_orange, log_yellow, log_pink,  log_green,   log_red,
    log_white, log_mred,   log_lgray,  log_dcyan, log_dyellow, log_dred
};


static long newsystime, oldsystime, stabtime, resetcounter;
static log_sigrec *vddsig, *gndsig, *resetsig;
static boolean isstable, stabilizing, passready, maketimebid;
static double nexttimebid;
static boolean noprogloaded;
static log_krec *kbase_16;

static na_strlistrec *diglbl;
static short dignumattrs;
static log_kattrrec *digkattr;
static log_gattrrec *diggattr;

static short backgrcolor, ledoncolor, ledoffcolor, scopecolor, scopescancolor;


/* The following routines are exported so that users' gates can use them. */


/*
 *---------------------------------------------------------------------
 * log_16_input --
 *---------------------------------------------------------------------
 */

static void
log_16_input(log_action *lact, log_nrec *n, log_16_value *v)
{
    nodeinfo *ni;

    ni = (nodeinfo *)n->info;
    *v = ni->v;
}


/*
 *---------------------------------------------------------------------
 * log_16_output --
 *---------------------------------------------------------------------
 */

static void
log_16_output(log_action *lact, log_nrec *n, log_16_value v)
{
    nodeinfo *ni;

    ni = (nodeinfo *)n->info;
    if ((int)v > 2)
	v = log_one;
    if (ni->v0 == log_none)
	ni->v0 = v;
    else if (ni->v0 != v && v != log_none)
	(*lact->hook.nodeconflict)(n);
}


/*
 *---------------------------------------------------------------------
 * log_16_ocoutput --
 *---------------------------------------------------------------------
 */

static void
log_16_ocoutput(log_action *lact, log_nrec *n, log_16_value v)
{
    nodeinfo *ni;

    if (v != log_zero)
	return;
    ni = (nodeinfo *)n->info;
    if (ni->v0 != log_none)
	(*lact->hook.nodeconflict)(n);
    else
	ni->v0 = v;
}


/*
 *---------------------------------------------------------------------
 * getpointmark --
 *---------------------------------------------------------------------
 */

static void
getpointmark(short num, short defx, short defy, short *x, short *y)
{
    log_action *lact;
    log_hook2 *hook2;

    *x = defx;
    *y = defy;
    lact = logsima_action.lact;
    hook2 = lact->hook2;
    (*hook2->findpointmarker)(lact->actgate->kind, num, x, y);
}


/*
 *---------------------------------------------------------------------
 * log_16_led --
 *---------------------------------------------------------------------
 */

static void
log_16_led(log_action *lact, short x, short y, log_16_value v)
{
    (*lact->hook.xform)(lact->actgate, &x, &y);
    (*lact->hook.hidecursorrect)(x - 2L, y - 2L, x + 2L, y + 2L);
    switch (v)
    {
	case log_none:
	    m_color((long)lact->color.backgr);
	    break;

	case log_zero:
	    m_color((long)ledoffcolor);
	    break;

	case log_one:
	    m_color((long)ledoncolor);
	    break;
    }
    m_fillrect(x - 2L, y - 2L, x + 2L, y + 2L);
    (*lact->hook.unhidecursor)();
}


/*
 *---------------------------------------------------------------------
 * log_16_eraled --
 *---------------------------------------------------------------------
 */

static void
log_16_eraled(log_action *lact, short x, short y)
{
    (*lact->hook.xform)(lact->actgate, &x, &y);
    (*lact->hook.hidecursorrect)(x - 2L, y - 2L, x + 2L, y + 2L);
    m_color((long)lact->color.backgr);
    m_fillrect(x - 2L, y - 2L, x + 2L, y + 2L);
    (*lact->hook.unhidecursor)();
}


/*
 *---------------------------------------------------------------------
 * log_16_plotled --
 *---------------------------------------------------------------------
 */

static void
log_16_plotled(log_action *lact, short x, short y, log_16_value v)
{
    char text[256];

    if (v == log_none)
	return;
    switch (v)
    {
	case log_zero:
	    strlist_append(&lact->actstrlist, "color offled");
	    break;

	case log_one:
	    strlist_append(&lact->actstrlist, "color onled");
	    break;
    }
    (*lact->hook2->plainxform)(lact->actgate, &x, &y);
    sprintf(text, "fillbox %ld %ld %ld %ld", x - 3L, y - 3L, x + 3L, y + 3L);
    strlist_append(&lact->actstrlist, text);
}


/* The following routines control LOG's standard non-GDL gates.  They keep
   their state in the gate's registers (REG_A to REG_P in def.h), where
   the gate's definition in chipmunk.text can also use it. */


/* Log_16_ledgate and Log_16_ledgate2: the value of the pin, as a number
   for log_16_iv[], and below it the value that is on the screen */
#define LED_VALUE(g) ((g)->vars & 3)
#define LED_SHOWN(g) ((g)->vars >> 2 & 3)

/*
 *---------------------------------------------------------------------
 * showledgate --
 *
 *	Draw, plot, etc. either kind of LED gate.
 *---------------------------------------------------------------------
 */

static void
showledgate(log_16_action *act)
{
    log_action *lact = act->lact;
    log_grec *actgate = lact->actgate;

    switch (act->action)
    {
	case act_16_draw:
	    if (lact->refrflag || LED_VALUE(actgate) != LED_SHOWN(actgate))
	    {
		log_16_led(lact, 0, 0, log_16_iv[LED_VALUE(actgate)]);
		actgate->vars &= ~(3L << 2);
		actgate->vars |= LED_VALUE(actgate) << 2;
	    }
	    break;

	case act_16_erase:
	    log_16_eraled(lact, 0, 0);
	    break;

	case act_16_gengate:
	    if (!strcmp(lact->genfunc, "INERT"))
		lact->actflag = true;
	    else if (!strcmp(lact->genfunc, "PLOT"))
		log_16_plotled(lact, 0, 0, log_16_iv[LED_VALUE(actgate)]);
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * Log_16_ledgate --
 *---------------------------------------------------------------------
 */

void
Log_16_ledgate(log_16_action *act)
{
    nodeinfo *pin1;
    log_grec *actgate = act->lact->actgate;

    if (act->action == act_16_sim)
    {
	pin1 = (nodeinfo *)actgate->pin[0]->info;
	actgate->vars = (actgate->vars & ~3L) |
			log_16_vi[(long)pin1->v - (long)log_none];
    }
    else
	showledgate(act);
}


/*
 *---------------------------------------------------------------------
 * Log_16_ledgate2 --
 *
 *	An LED whose pins are separate nodes: it shows a value only if
 *	all pins that have one agree.
 *---------------------------------------------------------------------
 */

void
Log_16_ledgate2(log_16_action *act)
{
    int i;
    boolean zero, one;
    log_grec *actgate = act->lact->actgate;

    if (act->action == act_16_sim)
    {
	zero = false;
	one = false;
	for (i = 0; i < actgate->kind->numpins; i++)
	{
	    switch (((nodeinfo *)actgate->pin[i]->info)->v)
	    {
		case log_zero:
		    zero = true;
		    break;

		case log_one:
		    one = true;
		    break;
	    }
	}
	actgate->vars &= ~3L;
	if (zero && !one)
	    actgate->vars |= 1;
	else if (one && !zero)
	    actgate->vars |= 2;
    }
    else
	showledgate(act);
}


/* Registers of Log_16_clock */
#define CLOCK_OUT1 REG_P            /* output on pin 1 */
#define CLOCK_SHOWN1 REG_O          /* its state on the screen */
#define CLOCK_OUT2 REG_N            /* output on pin 2 */
#define CLOCK_SHOWN2 REG_M          /* its state on the screen */
#define CLOCK_PHASE (REG_L | REG_K) /* 0..3, for a four-phase clock */
#define CLOCK_PHASE_SHIFT 4

/*
 *---------------------------------------------------------------------
 * Log_16_clock --
 *---------------------------------------------------------------------
 */

void
Log_16_clock(log_16_action *act)
{
    log_action *lact;
    log_grec *actgate;
    long attrnum;
    boolean on;
    int phase;

    lact = act->lact;
    actgate = lact->actgate;
    switch (act->action)
    {
	case act_16_sim:
	    if (resetcounter > 0)
		actgate->info = (na_long)0;
	    if ((isstable || actgate->attr[0].nv != 2) &&
		(long)actgate->info < 1)
	    {
		switch (actgate->attr[0].nv)
		{
		    case 0:
			if (actgate->attr[1].i1 == 0)
			    actgate->info = (na_long)0;
			else
			    actgate->info =
				    (na_long)(100 / actgate->attr[1].i1);
			break;

		    case 1:
			actgate->info = (na_long)actgate->attr[2].i1;
			break;

		    case 2:
			actgate->info = (na_long)actgate->attr[3].i1;
			break;
		}
		if (resetcounter > 0)
		{
		    actgate->vars &= ~(CLOCK_OUT1 | CLOCK_PHASE);
		    /* a four-phase clock starts with both outputs off */
		    setflag(&actgate->vars, CLOCK_OUT2,
			    actgate->attr[4].nv == 0);
		}
		else
		{
		    switch (actgate->attr[4].nv)
		    {
			case 0: /* two phases */
			    on = !(actgate->vars & CLOCK_OUT1);
			    setflag(&actgate->vars, CLOCK_OUT1, on);
			    setflag(&actgate->vars, CLOCK_OUT2, !on);
			    if (on)
				actgate->info =
					(na_long)((long)actgate->info / 2);
			    else
				actgate->info =
					(na_long)((long)actgate->info -
						  (long)actgate->info / 2);
			    break;

			case 1: /* four phases: off, output 2, off, output 1 */
			    phase = (actgate->vars & CLOCK_PHASE) >>
				    CLOCK_PHASE_SHIFT;
			    phase = (phase + 1) % 4;
			    actgate->vars &= ~CLOCK_PHASE;
			    actgate->vars |= phase << CLOCK_PHASE_SHIFT;
			    setflag(&actgate->vars, CLOCK_OUT1, phase == 3);
			    setflag(&actgate->vars, CLOCK_OUT2, phase == 1);
			    if (phase > 0 || (long)actgate->info < 4)
				actgate->info =
					(na_long)((long)actgate->info / 4);
			    else
				actgate->info =
					(na_long)((long)actgate->info -
						  (long)actgate->info / 4 * 3);
			    break;
		    }
		}
	    }
	    switch (actgate->attr[0].nv)
	    {
		case 0:
		    if (newsystime > oldsystime &&
			newsystime < oldsystime + 10000)
			actgate->info = (na_long)((long)actgate->info +
						  oldsystime - newsystime);
		    break;

		case 1:
		case 2:
		    actgate->info = (na_long)((long)actgate->info - 1);
		    break;
	    }
	    break;

	case act_16_draw:
	    on = (actgate->vars & CLOCK_OUT1) != 0;
	    if (lact->refrflag || on != ((actgate->vars & CLOCK_SHOWN1) != 0))
	    {
		log_16_led(lact, 5, -5, log_16_bv[on]);
		setflag(&actgate->vars, CLOCK_SHOWN1, on);
	    }
	    on = (actgate->vars & CLOCK_OUT2) != 0;
	    if (lact->refrflag || on != ((actgate->vars & CLOCK_SHOWN2) != 0))
	    {
		log_16_led(lact, 5, 5, log_16_bv[on]);
		setflag(&actgate->vars, CLOCK_SHOWN2, on);
	    }
	    break;

	case act_16_erase:
	    log_16_eraled(act->lact, 5, -5);
	    log_16_eraled(act->lact, 5, 5);
	    break;

	case act_16_configchgate:
	    attrnum = lact->actx - 1; /* actx counts from 1 */
	    switch (attrnum)
	    {
		case 1: /* the frequency and the two counts */
		case 2:
		case 3:
		    if (actgate->attr[attrnum].i1 <= 0 ||
			actgate->attr[attrnum].i1 > 32767)
			lact->actflag = false;
		    break;
	    }
	    actgate->info = (na_long)10;
	    break;

	case act_16_gengate:
	    if (!strcmp(lact->genfunc, "INERT"))
		lact->actflag = true;
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * makeconstpin --
 *---------------------------------------------------------------------
 */

static void
makeconstpin(log_16_action *act, long num, boolean val)
{
    na_strlistrec *l1;
    char text[256];

    if (act->lact->actgate->pin[num - 1]->ref <= 1)
	return;
    sprintf(text, "%ld", num);
    l1 = strlist_append(&act->lact->actstrlist, text);
    if (val)
	l1->value = (void *)vddsig->np;
    else
	l1->value = (void *)gndsig->np;
}


/* Registers of Log_16_switch */
#define SWITCH_ON REG_P
#define SWITCH_SHOWN REG_O /* state on the screen */

/*
 *---------------------------------------------------------------------
 * Log_16_switch --
 *---------------------------------------------------------------------
 */

void
Log_16_switch(log_16_action *act)
{
    short xx, yy;
    log_action *lact;
    log_grec *actgate;
    boolean on;

    lact = act->lact;
    actgate = lact->actgate;
    on = (actgate->vars & SWITCH_ON) != 0;
    switch (act->action)
    {
	case act_16_draw:
	    if (lact->refrflag || on != ((actgate->vars & SWITCH_SHOWN) != 0))
	    {
		getpointmark(1, 0, 0, &xx, &yy);
		log_16_led(lact, xx, yy, log_16_bv[on]);
		setflag(&actgate->vars, SWITCH_SHOWN, on);
	    }
	    break;

	case act_16_erase:
	    getpointmark(1, 0, 0, &xx, &yy);
	    log_16_eraled(act->lact, xx, yy);
	    break;

	case act_16_touch:
	    actgate->vars ^= SWITCH_ON;
	    lact->actflag = true;
	    break;

	case act_16_gengate:
	    if (!strcmp(lact->genfunc, "INERT"))
	    {
		lact->actflag = true;
		strcpy(lact->actstr, "P");
	    }
	    else if (!strcmp(lact->genfunc, "PLOT"))
	    {
		getpointmark(1, 0, 0, &xx, &yy);
		log_16_plotled(lact, xx, yy, log_16_bv[on]);
	    }
	    else if (!strcmp(lact->genfunc, "CONSTPINS"))
		makeconstpin(act, 1L, on);
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * Log_16_pulse --
 *
 *	When register P is set, clear it again after six time steps.
 *---------------------------------------------------------------------
 */

void
Log_16_pulse(log_16_action *act)
{
    log_action *lact;
    log_grec *actgate;

    lact = act->lact;
    actgate = lact->actgate;
    if (act->action != act_16_sim)
	return;
    if ((long)actgate->info <= 0)
    {
	if (actgate->vars & REG_P)
	    actgate->info = (na_long)6;
	return;
    }
    actgate->info = (na_long)((long)actgate->info - 1);
    if ((long)actgate->info <= 0)
	actgate->vars &= ~REG_P;
}


/*
 *---------------------------------------------------------------------
 * Log_16_break --
 *---------------------------------------------------------------------
 */

void
Log_16_break(log_16_action *act)
{
    log_action *lact;
    log_grec *actgate;

    lact = act->lact;
    actgate = lact->actgate;
    switch (act->action)
    {
	case act_16_sim:
	    if (actgate->vars & REG_P)
	    {
		lact->pwrflag = false;
		(*lact->hook.vmessage)(
			"Simulation is OFF (triggered BREAK gate)");
	    }
	    break;

	case act_16_gengate:
	    if (!strcmp(lact->genfunc, "INERT"))
		lact->actflag = true;
	    break;
    }
}


/* Registers of Log_16_scope */
#define SCOPE_EDGE REG_P    /* signal changed since the last column */
#define SCOPE_LAST REG_O    /* previous value of the signal */
#define SCOPE_TRIGGER REG_N /* previous value of the trigger */
#define SCOPE_COUNT (REG_H | REG_G | REG_F) /* counts samples, 0..7 */
#define SCOPE_COUNT_SHIFT 8
#define SCOPE_DIVIDE (REG_E | REG_D | REG_C) /* set by the definition: */
#define SCOPE_DIVIDE_SHIFT 11 /*   draw when these bits of the count are 0 */
#define SCOPE_STABLE REG_B    /*   sample only when the circuit is stable */

/*
 *---------------------------------------------------------------------
 * Log_16_scope --
 *---------------------------------------------------------------------
 */

void
Log_16_scope(log_16_action *act)
{
    boolean signal, trigger, newtrigger;
    int count, divide;
    short tx, ty;
    log_action *lact;
    log_grec *actgate;

    lact = act->lact;
    actgate = lact->actgate;
    switch (act->action)
    {
	case act_16_draw:
	    if (lact->pwrflag && diggattr[digonoff].nv != 0)
	    {
		signal = (((nodeinfo *)actgate->pin[0]->info)->v == log_one);
		trigger = (((nodeinfo *)actgate->pin[1]->info)->v == log_one);
		newtrigger = !(actgate->vars & SCOPE_TRIGGER);
		if (!(actgate->vars & SCOPE_STABLE) || isstable)
		{
		    count = (actgate->vars & SCOPE_COUNT) >> SCOPE_COUNT_SHIFT;
		    count = (count + 1) % 8;
		    /*need to look at gate attributes*/
		    if (trigger && newtrigger)
			count = 0;
		    actgate->vars &= ~SCOPE_COUNT;
		    actgate->vars |= count << SCOPE_COUNT_SHIFT;
		    if (signal != ((actgate->vars & SCOPE_LAST) != 0))
			actgate->vars |= SCOPE_EDGE;
		    divide = (actgate->vars & SCOPE_DIVIDE) >>
			     SCOPE_DIVIDE_SHIFT;
		    if ((count & divide) == 0 &&
			((long)actgate->info > 0 ||
			 (((nodeinfo *)actgate->pin[1]->info)->v != log_zero &&
			  newtrigger)))
		    {
			tx = 0;
			ty = 0;
			(*lact->hook.xform)(lact->actgate, &tx, &ty);
			tx += (long)actgate->info * 2 - 7;
			(*lact->hook.hidecursor)();
			m_color((long)lact->color.backgr);
			m_drawline((long)tx, ty - 7L, (long)tx, ty + 6L);
			m_drawline(tx + 1L, ty - 7L, tx + 1L, ty + 4L);
			if (actgate->vars & SCOPE_EDGE)
			    m_color((long)scopecolor);
			else
			    m_color((long)lact->color.backgr);
			m_drawline((long)tx, ty - 6L, (long)tx, ty + 3L);
			if (signal)
			    m_color((long)scopecolor);
			else
			    m_color((long)lact->color.backgr);
			m_drawline((long)tx, ty - 7L, tx + 2L, ty - 7L);
			if (signal)
			    m_color((long)lact->color.backgr);
			else
			    m_color((long)scopecolor);
			m_drawline((long)tx, ty + 4L, tx + 2L, ty + 4L);
			actgate->info =
				(na_long)(((long)actgate->info + 1) % 13);
			tx = 0;
			ty = 0;
			(*lact->hook.xform)(lact->actgate, &tx, &ty);
			tx += (long)actgate->info * 2 - 7;
			m_color((long)scopescancolor);
			m_drawline((long)tx, ty + 5L, (long)tx, ty + 6L);
			(*lact->hook.unhidecursor)();
			actgate->vars &= ~SCOPE_EDGE;
		    }
		}
		setflag(&actgate->vars, SCOPE_LAST, signal);
		setflag(&actgate->vars, SCOPE_TRIGGER, trigger);
	    }
	    break;

	case act_16_erase:
	    m_color((long)lact->color.backgr);
	    tx = 0;
	    ty = 0;
	    (*lact->hook.xform)(lact->actgate, &tx, &ty);
	    m_fillrect(tx - 7L, ty - 7L, tx + 19L, ty + 6L);
	    break;

	case act_16_reset:
	    actgate->info = (na_long)0;
	    break;

	case act_16_gengate:
	    if (!strcmp(lact->genfunc, "INERT"))
		lact->actflag = true;
	    break;
    }
}


/* Registers of Log_16_7seg.  The digit's bits are in the order 8, 4, 2, 1
   from the lowest register up. */
#define SEG_CHANGED REG_P
#define SEG_DIGIT (REG_N | REG_M | REG_L | REG_K) /* from the pins */
#define SEG_DIGIT_SHIFT 2
#define SEG_SHOWN (REG_J | REG_I | REG_H | REG_G) /* digit on the screen */
#define SEG_SHOWN_SHIFT 6

/* The ends of the segments, named as usual:      a
                                                f   b
                                                  g
                                                e   c
                                                  d     */
static const struct
{
    signed char x1, y1, x2, y2;
} segments[7] = {
    { -5, -10, 5, -10 }, /* a */
    { 5, -10, 5, 0 },    /* b */
    { 5, 0, 5, 10 },     /* c */
    { -5, 10, 5, 10 },   /* d */
    { -5, 0, -5, 10 },   /* e */
    { -5, -10, -5, 0 },  /* f */
    { -5, 0, 5, 0 }      /* g */
};

/* The segments that are lit for each digit */
static const char *const litsegments[16] = {
    "abcdef",  /* 0 */
    "bc",      /* 1 */
    "abdeg",   /* 2 */
    "abcdg",   /* 3 */
    "bcfg",    /* 4 */
    "acdfg",   /* 5 */
    "acdefg",  /* 6 */
    "abc",     /* 7 */
    "abcdefg", /* 8 */
    "abcdfg",  /* 9 */
    "abcefg",  /* 10 */
    "cdefg",   /* 11 */
    "adef",    /* 12 */
    "bcdeg",   /* 13 */
    "adefg",   /* 14 */
    "aefg"     /* 15 */
};

/*
 *---------------------------------------------------------------------
 * shownsegments --
 *
 *	The segments that are lit for the digit on the screen.
 *---------------------------------------------------------------------
 */

static const char *
shownsegments(log_grec *g)
{
    int digit = 0;

    if (g->vars & REG_J)
	digit += 8;
    if (g->vars & REG_I)
	digit += 4;
    if (g->vars & REG_H)
	digit += 2;
    if (g->vars & REG_G)
	digit += 1;
    return litsegments[digit];
}


/*
 *---------------------------------------------------------------------
 * drawsegment --
 *---------------------------------------------------------------------
 */

static void
drawsegment(int n, int x, int y)
{
    m_drawline(x + segments[n].x1, y + segments[n].y1, x + segments[n].x2,
	       y + segments[n].y2);
}


/*
 *---------------------------------------------------------------------
 * Log_16_7seg --
 *---------------------------------------------------------------------
 */

void
Log_16_7seg(log_16_action *act)
{
    short tx, ty;
    int i;
    unsigned long digit;
    const char *lit;
    log_action *lact;
    log_grec *actgate;
    char text[256];

    lact = act->lact;
    actgate = lact->actgate;
    switch (act->action)
    {
	case act_16_sim:
	    digit = (actgate->vars & SEG_DIGIT) >> SEG_DIGIT_SHIFT;
	    if (digit != (actgate->vars & SEG_SHOWN) >> SEG_SHOWN_SHIFT)
	    {
		actgate->vars &= ~SEG_SHOWN;
		actgate->vars |= digit << SEG_SHOWN_SHIFT | SEG_CHANGED;
	    }
	    break;

	case act_16_draw:
	    if (lact->refrflag || (actgate->vars & SEG_CHANGED))
	    {
		(*lact->hook.hidecursor)();
		tx = 0;
		ty = 0;
		(*lact->hook.xform)(lact->actgate, &tx, &ty);
		m_color((long)lact->color.backgr);
		for (i = 0; i < 7; i++)
		    drawsegment(i, tx, ty);
		m_color((long)ledoncolor);
		for (lit = shownsegments(actgate); *lit != '\0'; lit++)
		    drawsegment(*lit - 'a', tx, ty);
		actgate->vars &= ~SEG_CHANGED;
		(*lact->hook.unhidecursor)();
	    }
	    break;

	case act_16_erase:
	    tx = 0;
	    ty = 0;
	    (*lact->hook.xform)(lact->actgate, &tx, &ty);
	    m_color((long)lact->color.backgr);
	    for (i = 0; i < 7; i++)
		drawsegment(i, tx, ty);
	    break;

	case act_16_gengate:
	    if (!strcmp(lact->genfunc, "INERT"))
		lact->actflag = true;
	    else if (!strcmp(lact->genfunc, "PLOT"))
	    {
		strlist_append(&lact->actstrlist, "color onled");
		tx = 0;
		ty = 0;
		(*lact->hook2->plainxform)(lact->actgate, &tx, &ty);
		for (lit = shownsegments(actgate); *lit != '\0'; lit++)
		{
		    i = *lit - 'a';
		    sprintf(text, "line %d %d %d %d", tx + segments[i].x1,
			    ty + segments[i].y1, tx + segments[i].x2,
			    ty + segments[i].y2);
		    strlist_append(&lact->actstrlist, text);
		}
	    }
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * Log_16_keypad --
 *---------------------------------------------------------------------
 */

void
Log_16_keypad(log_16_action *act)
{
    short x1, y1, n;
    log_action *lact;
    log_grec *actgate;

    lact = act->lact;
    actgate = lact->actgate;
    switch (act->action)
    {
	case act_16_touch:
	    x1 = (lact->actx + 4) / 2;
	    y1 = (lact->acty + 4) / 2;
	    switch (y1 * 10 + x1)
	    {
		case 0:
		    n = 7;
		    break;

		case 1:
		    n = 8;
		    break;

		case 2:
		    n = 9;
		    break;

		case 3:
		    n = 15;
		    break;

		case 10:
		    n = 4;
		    break;

		case 11:
		    n = 5;
		    break;

		case 12:
		    n = 6;
		    break;

		case 13:
		    n = 14;
		    break;

		case 20:
		    n = 1;
		    break;

		case 21:
		    n = 2;
		    break;

		case 22:
		    n = 3;
		    break;

		case 23:
		    n = 13;
		    break;

		case 30:
		    n = 0;
		    break;

		case 31:
		    n = 10;
		    break;

		case 32:
		    n = 11;
		    break;

		case 33:
		    n = 12;
		    break;

		default:
		    n = 0;
		    break;
	    }
	    setflag(&actgate->vars, REG_N, n & 8);
	    setflag(&actgate->vars, REG_M, n & 4);
	    setflag(&actgate->vars, REG_L, n & 2);
	    setflag(&actgate->vars, REG_K, n & 1);
	    actgate->vars |= REG_P; /* strobe; see Log_16_pulse */
	    lact->actflag = true;
	    break;

	case act_16_gengate:
	    if (!strcmp(lact->genfunc, "INERT"))
	    {
		lact->actflag = true;
		strcpy(lact->actstr, "KLMNP");
	    }
	    else if (!strcmp(lact->genfunc, "CONSTPINS"))
	    {
		makeconstpin(act, 1L, (actgate->vars & REG_K) != 0);
		makeconstpin(act, 2L, (actgate->vars & REG_L) != 0);
		makeconstpin(act, 3L, (actgate->vars & REG_M) != 0);
		makeconstpin(act, 4L, (actgate->vars & REG_N) != 0);
		makeconstpin(act, 5L, (actgate->vars & REG_P) != 0);
	    }
	    break;
    }
}


/* The following routines run the digital simulation. */


/*
 *---------------------------------------------------------------------
 * digglowcol --
 *---------------------------------------------------------------------
 */

static short
digglowcol(log_nrec *n, short nonecolor)
{
    short Result;
    nodeinfo *ni;

    ni = (nodeinfo *)n->info;
    switch (ni->v)
    {
	case log_none:
	    Result = nonecolor;
	    break;

	case log_zero:
	    Result = ledoffcolor;
	    break;

	case log_one:
	    Result = ledoncolor;
	    break;
    }
    return Result;
}


/*
 *---------------------------------------------------------------------
 * digtrigger --
 *---------------------------------------------------------------------
 */

static boolean
digtrigger(log_nrec *n)
{
    boolean Result;
    nodeinfo *ni;

    ni = (nodeinfo *)n->info;
    Result = false;
    if ((ni->v00 == log_zero) && (ni->v == log_one))
	Result = true;
    return Result;
}


/*
 *---------------------------------------------------------------------
 * callallgates --
 *---------------------------------------------------------------------
 */

static void
callallgates(log_16_actionkinds kind)
{
    short pg;
    log_grec *g, *saveactgate;
    log_action *lact;
    short numpages;
    log_krec *krec;

    lact = logsima_action.lact;
    saveactgate = lact->actgate;
    numpages = lact->numpages;
    for (pg = 0; pg < numpages; pg++)
    {
	g = lact->gbase[pg];
	while (g != NULL)
	{
	    krec = g->kind;
	    if (krec->simtype == logsima_tool_16 &&
		((kindinfo *)krec->info)->hasproc)
	    {
		lact->actgate = g;
		callgate(kind);
	    }
	    g = g->next;
	}
    }
    lact->actgate = saveactgate;
}


/*
 *---------------------------------------------------------------------
 * callkind --
 *---------------------------------------------------------------------
 */

static void
callkind(log_16_actionkinds kind)
{
    kindinfo *ki;
    log_grec *saveactgate;
    log_action *lact;
    log_krec *actkind;

    lact = logsima_action.lact;
    actkind = lact->actkind;
    saveactgate = lact->actgate;
    lact->actgate = (log_grec *)lact->actkind;
    /*just to satisfy "with actgate^" statements*/
    logsima_action.action = kind;
    ki = (kindinfo *)actkind->info;
    (*ki->kindproc)(&logsima_action);
    lact->actgate = saveactgate;
}


/*
 *---------------------------------------------------------------------
 * callallkinds --
 *---------------------------------------------------------------------
 */

static void
callallkinds(log_16_actionkinds kind)
{
    kindinfo *ki;
    log_krec *k;
    log_action *lact;

    lact = logsima_action.lact;
    k = kbase_16;
    while (k != NULL)
    {
	ki = (kindinfo *)k->info;
	if (ki->hasproc)
	{
	    lact->actkind = k;
	    callkind(kind);
	}
	k = ki->knext;
    }
}


/*
 *---------------------------------------------------------------------
 * pass_16 --
 *---------------------------------------------------------------------
 */

static void
pass_16(log_16_action *act)
{
    short pg;
    log_grec *g;
    log_action *lact;
    short numpages;
    log_krec *kind;

    lact = act->lact;
    oldsystime = newsystime;
    newsystime = timers_sysclock();
    if (!passready || lact->resetflag)
    {
	if (vddsig == NULL)
	    (*lact->hook.getsig)("Vdd", &vddsig);
	if (gndsig == NULL)
	    (*lact->hook.getsig)("Gnd", &gndsig);
	if (resetsig == NULL)
	    (*lact->hook.getsig)("Reset", &resetsig);
	if (lact->resetflag)
	{
	    callallgates(act_16_reset);
	    resetcounter = 10;
	}
	if (lact->pwrflag)
	{
	    maketimebid = false;
	    if (diggattr[digonoff].nv != 0)
	    {
		(*lact->hook.clearconflicts)(logsima_tool_16);
		clearnodes(lact->nbase);
		if (vddsig->np->simtype == logsima_tool_16)
		    log_16_output(act->lact, vddsig->np, log_one);
		if (gndsig->np->simtype == logsima_tool_16)
		    log_16_output(act->lact, gndsig->np, log_zero);
		if (resetsig->np->simtype == logsima_tool_16)
		    log_16_output(act->lact, resetsig->np,
				  log_16_bv[(resetcounter > 0) - false]);
		numpages = lact->numpages;
		for (pg = 0; pg < numpages; pg++)
		    executegates(&maketimebid, lact->gbase[pg]);
		nexttimebid = diggattr[digtimestep].r;
	    }
	    passready = maketimebid;
	}
    }
    if (lact->pwrflag && maketimebid)
	lact->busyflag = true;
    if (maketimebid)
	logsima_tool_16->nexttstep = nexttimebid;
    if (stabilizing && (isstable || timers_sysclock() > stabtime))
	stabilizing = false;
    if (lact->showpage > 0)
    {
	g = lact->gbase[lact->showpage - 1];
	while (g != NULL)
	{
	    kind = g->kind;
	    if (kind->simtype == logsima_tool_16 &&
		((kindinfo *)kind->info)->hasproc)
	    {
		lact->actgate = g;
		callgate(act_16_draw);
	    }
	    g = g->next;
	}
    }
    if (lact->probenode != NULL && lact->probenode->simtype == logsima_tool_16)
	lact->baselinecolor = digglowcol(lact->probenode, lact->color.wire[0]);
}


/*
 *---------------------------------------------------------------------
 * tstep_16 --
 *---------------------------------------------------------------------
 */

static void
tstep_16(log_16_action *act)
{
    log_nrec *n;
    nodeinfo *ni;
    boolean stable;
    log_action *lact;

    lact = act->lact;
    if (!lact->actflag)
	return;
    stable = true;
    copynodes(lact->nbase, &stable);
    if (stabilizing)
    {
	n = lact->nbase;
	while (n != NULL)
	{
	    if (n->simtype == logsima_tool_16 &&
		P_rand(&lact->rndseed, 5L) == 0)
	    {
		ni = (nodeinfo *)n->info;
		ni->v = ni->v00;
	    }
	    n = n->next;
	}
    }
    isstable = stable;
    passready = false;
    if (resetcounter > 0)
	resetcounter--;
}


/* The following procedures are exported for the LOGSIMA module to use. */


/*
 *---------------------------------------------------------------------
 * log_16_noprog --
 *---------------------------------------------------------------------
 */

void
log_16_noprog(log_16_action *act)
{
    char msg[44];

    if (!noprogloaded)
    {
	sprintf(msg, "No program loaded for digital gate %s",
		act->lact->actkind->name);
	(*act->lact->hook.message)(msg);
	noprogloaded = true;
    }
}


/*
 *---------------------------------------------------------------------
 * nullkindproc --
 *---------------------------------------------------------------------
 */

static void
nullkindproc(log_16_action *act)
{
    /* ignore all calls */
}


/* This procedure runs the "status" screen. */


/*
 *---------------------------------------------------------------------
 * status_16 --
 *---------------------------------------------------------------------
 */

static void
status_16(boolean *flag)
{
    char s[256];
    log_action *lact;

    lact = logsima_action.lact;
    nk_gotoxy(0, 4);
    (*lact->hook.realunit)(nexttimebid, 4, "s", s);
    printf("Next time bid: %s\t\n", s);
    printf("Pass ready:    %5s\n", passready ? "TRUE" : "FALSE");
    printf("Stabilizing:   %5s\n", stabilizing ? "TRUE" : "FALSE");
    lact->actflag = false;
}


/* These routines handle the simtype 16 interface to LOG. */


/*
 *---------------------------------------------------------------------
 * parseicommand --
 *---------------------------------------------------------------------
 */

static void
parseicommand(log_action *lact)
{
    boolean flag;

    if (!strcmp(lact->func, "DIGON"))
    {
	(*lact->hook.clearfunc)();
	diggattr[digonoff].nv = 1;
	(*lact->hook.vmessage)("Digital simulation is ON");
	return;
    }
    if (!strcmp(lact->func, "DIGOFF"))
    {
	(*lact->hook.clearfunc)();
	diggattr[digonoff].nv = 0;
	(*lact->hook.vmessage)("Digital simulation is OFF");
	return;
    }
    if (!strcmp(lact->func, "DIGONOFF"))
    {
	flag = (diggattr[digonoff].nv != 0);
	(*lact->hook.getbool)(lact->funcarg, &flag);
	diggattr[digonoff].nv = flag;
	(*lact->hook.clearfunc)();
	(*lact->hook.vmessageflag)("Digital simulation is ",
				   diggattr[digonoff].nv != 0);
	return;
    }
    if (!strcmp(lact->func, "STABILIZE"))
    {
	(*lact->hook.clearfunc)();
	stabtime = timers_sysclock() +
		   (long)floor(diggattr[stabdelay].r * 100 + 0.5);
	stabilizing = true;
	return;
    }
    if (!strcmp(lact->func, "DIGSTEP"))
    {
	(*lact->hook.getreal)(lact->funcarg, &diggattr[digtimestep].r, 1e-8);
	(*lact->hook.clearfunc)();
    }
}


/*
 *---------------------------------------------------------------------
 * parsecommand --
 *---------------------------------------------------------------------
 */

static void
parsecommand(log_action *lact)
{
    if (!strcmp(lact->func, "STABDELAY"))
    {
	(*lact->hook.getreal)(lact->funcarg, &diggattr[stabdelay].r, 5.0);
	(*lact->hook.clearfunc)();
    }
}


static char *log_actionkinds_NAMES[] = {
    "ACT_INIT",          "ACT_ENDINIT",
    "ACT_EXIT",          "ACT_CLEARMSG",
    "ACT_STATUS",        "ACT_CNF",
    "ACT_IMMED",         "ACT_FUNC",
    "ACT_COLOR",         "ACT_SELECT",
    "ACT_CLEAR",         "ACT_EDIT",
    "ACT_PASS",          "ACT_TSTEP",
    "ACT_ERASEGATE",     "ACT_TOUCHGATE",
    "ACT_HISTORY",       "ACT_HISTVAL",
    "ACT_HISTSTR",       "ACT_TRIGGER",
    "ACT_GLOWCOL",       "ACT_NEWGATE",
    "ACT_DISPOSEGATE",   "ACT_COPYGATE",
    "ACT_WRITEGATE",     "ACT_READGATE",
    "ACT_CONNECTGATE",   "ACT_DISCONNECTGATE",
    "ACT_CONFIGGATE",    "ACT_CONFIGCHGATE",
    "ACT_CONFIGRELGATE", "ACT_CONFIGNODE",
    "ACT_CONFIGCHNODE",  "ACT_CONFIGRELNODE",
    "ACT_CONFIGHIST",    "ACT_CONFIGCHHIST",
    "ACT_CONFIGRELHIST", "ACT_NEWKIND",
    "ACT_DISPOSEKIND",   "ACT_NEWNODE",
    "ACT_DISPOSENODE",   "ACT_COPYNODE",
    "ACT_COMBINENODES",  "ACT_COMBINEINTONODE",
    "ACT_WRITENODE",     "ACT_READNODE",
    "ACT_REFNODES",      "ACT_NODEVAL",
    "ACT_GENERAL",       "ACT_GENNODE",
    "ACT_GENKIND",       "ACT_GENGATE"
};


/*
 *---------------------------------------------------------------------
 * actionname --
 *---------------------------------------------------------------------
 */

static char *
actionname(char *Result, log_actionkinds action)
{
    return strcpy(Result, log_actionkinds_NAMES[(long)action]);
}


/*
 *---------------------------------------------------------------------
 * showgatepins --
 *---------------------------------------------------------------------
 */

static void
showgatepins(log_grec *g)
{
    short i, numpins;
    char text[256];

    numpins = g->kind->numpins;
    for (i = 1; i <= numpins; i++)
    {
	sprintf(text, "%d", i);
	(*logsima_action.lact->hook2->showpinname)(
		g, i, logsima_action.lact->color.backgr, text);
    }
    numpins = g->kind->numpins;
    for (i = 1; i <= numpins; i++)
    {
	sprintf(text, "%d", i);
	(*logsima_action.lact->hook2->showpinname)(
		g, i, logsima_action.lact->color.pinnum, text);
    }
}


/*
 *---------------------------------------------------------------------
 * newnode_16 --
 *---------------------------------------------------------------------
 */

static void
newnode_16(log_action *lact, log_nrec **n)
{
    (*lact->hook.newnode)(n, log_16_simtype);
    (*n)->keep = true;
    (*n)->ref = 1;
}


/*
 *---------------------------------------------------------------------
 * disposenode_16 --
 *---------------------------------------------------------------------
 */

static void
disposenode_16(log_action *lact, log_nrec **n)
{
    (*n)->keep = false;
    (*lact->hook.switchnode)(n, NULL);
}


/*
 *---------------------------------------------------------------------
 * digproc1 --
 *---------------------------------------------------------------------
 */

static void
digproc1(void)
{
}


/*
 *---------------------------------------------------------------------
 * digproc2 --
 *---------------------------------------------------------------------
 */

static void
digproc2(void)
{
    log_gattrrec *gattr;
    long attrnum;

    attrnum = logsima_action.lact->actx - 1; /* actx counts from 1 */
    gattr = &diggattr[attrnum];
    switch (attrnum)
    {
	case digtimestep:
	case stabdelay:
	    if (gattr->r <= 0)
		logsima_action.lact->actflag = false;
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * digproc3 --
 *---------------------------------------------------------------------
 */

static void
digproc3(void)
{
}


/*
 *---------------------------------------------------------------------
 * setupkindproc --
 *---------------------------------------------------------------------
 */

static void
setupkindproc(kindinfo *ki)
{
    short pc, i, len;
    char procname[256];
    log_krec *krec;

    krec = logsima_action.lact->actkind;
    pc = 0;
    while (krec->proc[pc] != '\0' && krec->proc[pc] != '\022')
	pc++;
    if (krec->proc[pc] != '\022')
    {
	ki->hasproc = false;
	ki->kindproc = nullkindproc;
	return;
    }
    pc += 2;
    len = krec->proc[pc] - 128;
    procname[len] = '\0';
    for (i = 0; i < len; i++)
	procname[i] = krec->proc[pc + 1 + i];
    ki->hasproc =
	    newci_findprocedure(procname, (void (**)(void))(&ki->kindproc));
    if (!ki->hasproc)
	ki->kindproc = log_16_noprog;
}


/*
 *---------------------------------------------------------------------
 * Log_16_proc --
 *---------------------------------------------------------------------
 */

void
Log_16_proc(log_action *lact)
{
    kindinfo *ki;
    nodeinfo *ni, *ni2;
    log_krec *k2;
    gateinfo *gi, *gi2;
    na_strlistrec *l1;
    short i;
    double val1, val2;
    char text[33];
    char text2[46];
    char text3[40];
    void (*TEMP)(void);
    void (*TEMP1)(void);
    void (*TEMP2)(void);
    short numppins;

    logsima_action.lact = lact;
    if (lact->traceflag && traceactions &&
	(lact->action != act_pass && lact->action != act_tstep))
    {
	sprintf(text2, "log_16 gets %s", actionname(text, lact->action));
	(*lact->hook.trace)(text2);
    }
    switch (lact->action)
    {
	case act_init:
	    logsima_tool_16 = lact->acttool;
	    lact->acttool->ready = true;
	    lact->acttool->simulator = true;
	    strcpy(lact->acttool->shortname, "Digital");
	    if (*lact->acttool->comment == '\0')
		strcpy(lact->acttool->comment, "Digital simulator");
	    logsima_init();
	    lact->rndseed = timers_sysclock();
	    newsystime = 0;
	    vddsig = NULL;
	    gndsig = NULL;
	    resetsig = NULL;
	    resetcounter = 0;
	    isstable = false;
	    stabilizing = false;
	    passready = false;
	    maketimebid = false;
	    noprogloaded = false;
	    kbase_16 = NULL;
	    logsima_action.hook_input = log_16_input;
	    logsima_action.hook_output = log_16_output;
	    logsima_action.hook_ocoutput = log_16_ocoutput;
	    logsima_action.hook_led = log_16_led;
	    logsima_action.hook_eraled = log_16_eraled;
	    logsima_action.hook_plotled = log_16_plotled;
	    l1 = strlist_append(&lact->acttool->hlbl, "Digital signal trace");
	    l1 = strlist_append(&lact->acttool->hlbl, "");
	    l1 = strlist_append(
		    &lact->acttool->hlbl,
		    "2VCyan,Orange,Yellow,Pink,Green,Red,White,Medium "
		    "Red,Light Gray,Dark Cyan,Dark Yellow,Dark Red:Color:");
	    l1 = strlist_append(&lact->acttool->hlbl, "BY:Phosphor visible:");
	    l1 = strlist_append(&lact->acttool->hlbl, "");
	    l1 = strlist_append(&lact->acttool->hlbl, "R.8:Signal height:");
	    strlist_init(&diglbl);
	    l1 = strlist_append(&diglbl, "Digital simulator");
	    l1 = strlist_append(&diglbl, "");
	    l1 = strlist_append(&diglbl, "Us,10ns:Timestep:");
	    l1 = strlist_append(&diglbl, "");
	    l1 = strlist_append(&diglbl, "2R5:Stabilize time:");
	    l1 = strlist_append(&diglbl, "");
	    l1 = strlist_append(&diglbl, "1VOff,On:Digital simulation:");
	    (*lact->hook.parselabel)(&diglbl, &dignumattrs, &digkattr);
	    (*lact->hook.newattrs)(&diggattr, dignumattrs, digkattr);
	    break;

	case act_clearmsg:
	    noprogloaded = false;
	    break;

	case act_immed:
	    parseicommand(lact);
	    if (*lact->func != '\0')
		callallkinds(act_16_immed);
	    break;

	case act_func:
	    parsecommand(lact);
	    if (*lact->func != '\0')
		callallkinds(act_16_func);
	    break;

	case act_cnf:
	    parsecommand(lact);
	    if (*lact->func != '\0')
		callallkinds(act_16_cnf);
	    break;

	case act_select:
	    TEMP = digproc1;
	    TEMP1 = digproc2;
	    TEMP2 = digproc3;
	    (*lact->hook.editattrs)(diggattr, dignumattrs, digkattr, diglbl,
				    "Digital", TEMP, TEMP1, TEMP2);
	    break;

	case act_status:
	    status_16(&lact->actflag);
	    break;

	case act_color:
	    backgrcolor = lact->color.backgr;
	    (*lact->hook.getcolor)("ONLED", &ledoncolor, log_red);
	    (*lact->hook.getcolor)("OFFLED", &ledoffcolor, log_black);
	    (*lact->hook.getcolor)("SCOPE", &scopecolor, log_yellow);
	    (*lact->hook.getcolor)("SCOPESCAN", &scopescancolor, log_white);
	    break;

	case act_newkind:
	    ki = (kindinfo *)Malloc(sizeof(kindinfo));
	    ki->info = NULL;
	    ki->numppins = 0;
	    ki->numpvars = 0;
	    if (lact->actkind->proc[0] == '\027')
	    {
		ki->instance = true;
		if (lact->actkind->proc[1] > '"')
		    ki->numppins = (lact->actkind->proc[3] - 32) * 128 +
				   lact->actkind->proc[2] - 64;
		if (lact->actkind->proc[1] > '$')
		    ki->numpvars = (lact->actkind->proc[5] - 32) * 128 +
				   lact->actkind->proc[4] - 64;
	    }
	    else
		ki->instance = false;
	    setupkindproc(ki);
	    ki->knext = kbase_16;
	    kbase_16 = lact->actkind;
	    lact->actkind->info = (void *)ki;
	    callkind(act_16_newkind);
	    break;

	case act_disposekind:
	    ki = (kindinfo *)lact->actkind->info;
	    if (lact->actkind == kbase_16)
		kbase_16 = ((kindinfo *)kbase_16->info)->knext;
	    else
	    {
		k2 = kbase_16;
		while (k2 != NULL &&
		       ((kindinfo *)k2->info)->knext != lact->actkind)
		    k2 = ((kindinfo *)k2->info)->knext;
		if (k2 != NULL)
		    ((kindinfo *)k2->info)->knext = ki->knext;
	    }
	    callkind(act_16_disposekind);
	    Free(ki);
	    break;

	case act_edit:
	    switch (lact->acty)
	    {
		case 0:
		    edit_16(&lact->actproc, &lact->actx, lact->actstr);
		    break;

		case 1:
		case 2:
		    dump_16(&lact->actproc, &lact->actstrlist, lact->acty == 1);
		    break;

		case 3:
		    read_16(&lact->actproc, &lact->actx, lact->actstrlist);
		    break;
	    }
	    break;

	case act_pass:
	    pass_16(&logsima_action);
	    break;

	case act_tstep:
	    tstep_16(&logsima_action);
	    break;

	case act_erasegate:
	    callgate(act_16_erase);
	    break;

	case act_glowcol:
	    lact->actx = digglowcol(lact->actnode, (int)lact->actx);
	    break;

	case act_trigger:
	    lact->actflag = digtrigger(lact->actnode);
	    break;

	case act_history:
	case act_nodeval:
	    ni = (nodeinfo *)lact->actnode->info;
	    if (ni->v == ni->v00 || logsima_tool_16->deltatime == 0.0 ||
		!lact->pwrflag)
	    {
		switch (ni->v00)
		{
		    case log_none:
			lact->actval = 0.0;
			break;

		    case log_zero:
			lact->actval = -0.5;
			break;

		    case log_one:
			lact->actval = 0.5;
			break;
		}
	    }
	    else
	    {
		switch (ni->v)
		{
		    case log_none:
			val1 = 0.0;
			break;

		    case log_zero:
			val1 = -0.5;
			break;

		    case log_one:
			val1 = 0.5;
			break;
		}
		switch (ni->v00)
		{
		    case log_none:
			val2 = 0.0;
			break;

		    case log_zero:
			val2 = -0.5;
			break;

		    case log_one:
			val2 = 0.5;
			break;
		}
		lact->actval = val2 + (val1 - val2) *
					      logsima_tool_16->deltatime /
					      nexttimebid;
	    }
	    if (lact->action == act_nodeval)
		lact->actval += 0.5;
	    break;

	case act_histval:
	    lact->actval *= lact->actgattr[histsize].r;
	    if (!lact->actgattr[histvis].b)
		lact->acty = -1;
	    else
		lact->acty = histcolortable[lact->actgattr[histcolor].nv];
	    break;

	case act_histstr:
	    if ((lact->acty == 1 || lact->acty == 2) && lact->actval > -1 &&
		lact->actval < 1)
	    {
		if (lact->actval > 0.2)
		    strcpy(lact->actstr, "One");
		else if (lact->actval < -0.2)
		    strcpy(lact->actstr, "Zero");
		else
		    strcpy(lact->actstr, "Not driven");
	    }
	    break;

	case act_touchgate:
	    callgate(act_16_touch);
	    break;

	case act_newgate:
	    ki = (kindinfo *)lact->actgate->kind->info;
	    if (ki->instance)
	    {
		gi = (gateinfo *)Malloc(sizeof(gateinfo));
		gi->ppins =
			(log_nrec **)Malloc(ki->numppins * sizeof(log_nrec *));

		/* code initializing ppins should go here */

		gi->pvars = (char *)Malloc((long)ki->numpvars);
		if (ki->numpvars != 0)
		    memset((void *)gi->pvars, 0, (long)ki->numpvars);
		lact->actgate->info = (void *)gi;
	    }
	    callgate(act_16_new);
	    break;

	case act_disposegate:
	    ki = (kindinfo *)lact->actgate->kind->info;
	    if (ki->instance)
	    {
		gi = (gateinfo *)lact->actgate->info;

		/* code disposing ppins should go here */

		Free(gi->ppins);
		Free(gi->pvars);
		Free(gi);
	    }
	    callgate(act_16_dispose);
	    break;

	case act_copygate:
	    ki = (kindinfo *)lact->actgate->kind->info;
	    if (ki->instance)
	    {
		gi = (gateinfo *)Malloc(sizeof(gateinfo));
		gi2 = (gateinfo *)lact->actgate2->info;
		gi->ppins =
			(log_nrec **)Malloc(ki->numppins * sizeof(log_nrec *));

		/* code initializing ppins should go here */

		gi->pvars = (char *)Malloc((long)ki->numpvars);
		if (ki->numpvars != 0)
		    memmove((void *)gi2->pvars, (void *)gi->pvars,
			    (long)ki->numpvars);
		lact->actgate->info = (void *)gi;
	    }
	    callgate(act_16_copy);
	    break;

	case act_writegate:
	    callgate(act_16_write);
	    break;

	case act_readgate:
	    callgate(act_16_read);
	    break;

	case act_connectgate:
	    callgate(act_16_connect);
	    ki = (kindinfo *)lact->actgate->kind->info;
	    if (ki->instance)
	    {
		gi = (gateinfo *)lact->actgate->info;
		numppins = ki->numppins;
		for (i = 0; i < numppins;
		     i++) /*this calls Log_16_proc recursively*/
		    newnode_16(lact, &gi->ppins[i]);
	    }
	    break;

	case act_disconnectgate:
	    callgate(act_16_disconnect);
	    ki = (kindinfo *)lact->actgate->kind->info;
	    if (ki->instance)
	    {
		gi = (gateinfo *)lact->actgate->info;
		numppins = ki->numppins;
		for (i = 0; i < numppins;
		     i++) /*this calls Log_16_proc recursively*/
		    disposenode_16(lact, &gi->ppins[i]);
	    }
	    break;

	case act_configgate:
	    callgate(act_16_configgate);
	    break;

	case act_configchgate:
	    callgate(act_16_configchgate);
	    break;

	case act_configrelgate:
	    callgate(act_16_configrelgate);
	    break;

	case act_configchhist:
	    /* blank case */
	    break;

	case act_newnode:
	    ni = (nodeinfo *)Malloc(sizeof(nodeinfo));
	    lact->actnode->info = (void *)ni;
	    ni->v = log_none;
	    ni->v0 = log_none;
	    ni->v00 = log_none;
	    ni->defv = log_none;
	    ni->truev = log_none;
	    break;

	case act_disposenode:
	    ni = (nodeinfo *)lact->actnode->info;
	    Free(ni);
	    break;

	case act_copynode:
	    ni = (nodeinfo *)Malloc(sizeof(nodeinfo));
	    ni2 = (nodeinfo *)lact->actnode2->info;
	    *ni = *ni2;
	    lact->actnode->info = (void *)ni;
	    break;

	case act_combineintonode:
	    /* blank case */
	    break;

	case act_combinenodes:
	    ni = (nodeinfo *)lact->actnode->info;
	    ni2 = (nodeinfo *)lact->actnode2->info;
	    ni->v = bcomb[(long)ni->v - (long)log_none]
			 [(long)ni2->v - (long)log_none];
	    ni->v00 = ni->v;
	    break;

	case act_writenode:
	    ni = (nodeinfo *)lact->actnode->info;
	    fprintf(*lact->actfile, "%d\n", (int)ni->v);
	    break;

	case act_readnode:
	    ni = (nodeinfo *)lact->actnode->info;
	    fscanf(*lact->actfile, "%hd%*[^\n]", &i);
	    getc(*lact->actfile);
	    ni->v = log_16_iv[i];
	    ni->v00 = ni->v;
	    break;

	case act_refnodes:
	    callallgates(act_16_refnodes);
	    break;

	case act_general:
	    /* blank case */
	    break;

	/* nothing to do */
	case act_gennode:
	    break;

	/* nothing to do */
	case act_genkind:
	    if (lact->actkind == NULL)
		callallkinds(act_16_genkind);
	    else if (!strcmp(lact->genfunc, "DUMPKIND"))
	    {
		callkind(act_16_genkind);
		if (lact->actstrlist == NULL)
		{
		    sprintf(text3, "Definition for digital gate %s:",
			    lact->actkind->name);
		    l1 = strlist_insert(&lact->actstrlist, text3);
		    dump_16(&lact->actkind->proc, &l1->next, true);
		}
	    }
	    else
		callkind(act_16_genkind);
	    break;

	case act_gengate: /*ignore*/
	    if (lact->actgate == NULL)
		callallgates(act_16_gengate);
	    else if (!strcmp(lact->genfunc, "SHOWPINS"))
	    {
		callgate(act_16_gengate);
		if (!lact->actflag)
		{
		    showgatepins(lact->actgate);
		    lact->actflag = true;
		}
	    }
	    else
		callgate(act_16_gengate);
	    break;
    }
}


/* End. */
