/* Output from p2c, the Pascal-to-C translator */
/* From input file "loghier.text" */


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


/*caged_process='newcom -g $F$M'*/

/* LOG hierarchy module           David Gillespie 1/7/89 */
/* version for LOG 4.1 */


#include <p2c/p2c.h>


#include "hier.h"


static log_action *lact;

static log_krec *attrkind;
static short attrinstof, attrinstname;


/*
 *---------------------------------------------------------------------
 * hier_init --
 *---------------------------------------------------------------------
 */

void
hier_init(log_action *act)
{
    lact = act;
    attrkind = NULL;
}


/*
 *---------------------------------------------------------------------
 * commandlabel --
 *
 *	Take apart a label of the form "name" or <command: args>.  Returns
 *	false for any other label.
 *---------------------------------------------------------------------
 */

boolean
commandlabel(log_lrec *lp, char *cmd, char *args)
{
    int first, last; /* first and last nonblank character */
    char *separator;

    first = 0;
    last = strlen(lp->name) - 1;
    while (first < last && lp->name[first] == ' ')
	first++;
    while (last > first && lp->name[last] == ' ')
	last--;
    if (last <= first)
	return false;
    if (lp->name[first] == '"' && lp->name[last] == '"')
    {
	substring(args, lp->name, first + 1, last);
	if (strpbrk(args, " \"") != NULL)
	    return false;
	strcpy(cmd, "NAME");
	return true;
    }
    else if (lp->name[first] == '<' && lp->name[last] == '>')
    {
	do
	{
	    first++;
	} while (lp->name[first] == ' ');
	do
	{
	    last--;
	} while (lp->name[last] == ' ');
	substring(args, lp->name, first, last + 1);
	separator = strpbrk(args, ": ");
	if (separator != NULL)
	    *separator = ' ';
	strword(args, cmd);
	strupper(cmd, cmd);
	return true;
    }
    return false;
}


/*
 *---------------------------------------------------------------------
 * labelbox --
 *---------------------------------------------------------------------
 */

log_brec *
labelbox(log_lrec *lp, short pg)
{
    log_brec *bp, *bp2;
    char msg[256];

    bp2 = NULL;
    bp = lact->bbase[pg - 1];
    while (bp != NULL)
    { /*find smallest box containing the label*/
	if (P_ibetween((long)bp->x1, (long)lp->x, (long)(bp->x2 - lp->w)) &&
	    P_ibetween((long)bp->y1, (long)lp->y, (long)bp->y2))
	{
	    if (bp2 == NULL || (bp2->x1 <= bp->x1 && bp->x2 <= bp2->x2 &&
				bp2->y1 <= bp->y1 && bp->y2 <= bp2->y2))
		bp2 = bp;
	    else if (bp->x1 > bp2->x1 || bp2->x2 > bp->x2 || bp->y1 > bp2->y1 ||
		     bp2->y2 > bp->y2)
	    {
		sprintf(msg, "Warning: Label %s appears in more than one box",
			lp->name);
		(*lact->hook.vmessage)(msg);
	    }
	}
	bp = bp->next;
    }
    return bp2;
}


/*
 *---------------------------------------------------------------------
 * pointinbox --
 *---------------------------------------------------------------------
 */

boolean
pointinbox(log_brec *bp, short x, short y)
{
    return (bp == NULL || (P_ibetween((long)bp->x1, (long)x, (long)bp->x2) &&
			   P_ibetween((long)bp->y1, (long)y, (long)bp->y2)));
}


/*
 *---------------------------------------------------------------------
 * gateinbox --
 *---------------------------------------------------------------------
 */

boolean
gateinbox(log_brec *bp, log_grec *g)
{
    return (bp == NULL || (P_ibetween((long)bp->x1, (long)g->x, (long)bp->x2) &&
			   P_ibetween((long)bp->y1, (long)g->y, (long)bp->y2)));
}


/*
 *---------------------------------------------------------------------
 * labelinbox --
 *---------------------------------------------------------------------
 */

boolean
labelinbox(log_brec *bp, log_lrec *l)
{
    return (bp == NULL ||
	    (P_ibetween((long)bp->x1, (long)l->x, (long)(bp->x2 - l->w)) &&
	     P_ibetween((long)bp->y1, (long)l->y, (long)bp->y2)));
}


/*
 *---------------------------------------------------------------------
 * boxtouchbox --
 *---------------------------------------------------------------------
 */

boolean
boxtouchbox(log_brec *bp, log_brec *bp2)
{
    return (bp != NULL && bp2 != NULL &&
	    (P_ibetween((long)bp->x1, (long)bp2->x1, (long)bp->x2) ||
	     P_ibetween((long)bp->x1, (long)bp2->x2, (long)bp->x2)) &&
	    (P_ibetween((long)bp->y1, (long)bp2->y1, (long)bp->y2) ||
	     P_ibetween((long)bp->y1, (long)bp2->y2, (long)bp->y2)));
}


/*
 *---------------------------------------------------------------------
 * attrbynum --
 *
 *	The attribute with the given number, as found by findattrnum().
 *	The first one is number 1; 0 means there is none, and gives NULL.
 *---------------------------------------------------------------------
 */

static log_gattrrec *
attrbynum(log_grec *g, int num)
{
    return (num > 0) ? &g->attr[num - 1] : NULL;
}


/*
 *---------------------------------------------------------------------
 * findinstattrs --
 *
 *	Set attrinstof and attrinstname for this kind of gate.
 *---------------------------------------------------------------------
 */

static void
findinstattrs(log_krec *kind)
{
    if (kind == attrkind)
	return;
    attrkind = kind;
    (*lact->hook2->findattrnum)(kind, "inst-of", "CA", &attrinstof);
    (*lact->hook2->findattrnum)(kind, "gate-name", "CA", &attrinstname);
}


/*
 *---------------------------------------------------------------------
 * isinstgate --
 *---------------------------------------------------------------------
 */

boolean
isinstgate(log_grec *g)
{
    log_gattrrec *instof;

    findinstattrs(g->kind);
    instof = attrbynum(g, attrinstof);
    return (instof != NULL && *instof->c != '\0');
}


/*
 *---------------------------------------------------------------------
 * isgenericinstgate --
 *---------------------------------------------------------------------
 */

boolean
isgenericinstgate(log_grec *g)
{
    short num;

    if (!isinstgate(g))
	return false;
    (*lact->hook2->findattrnum)(g->kind, "is-generic", "V", &num);
    return (num == 0 || attrbynum(g, num)->nv != 0);
}


/*
 *---------------------------------------------------------------------
 * gateinstof --
 *---------------------------------------------------------------------
 */

char *
gateinstof(char *Result, log_grec *g)
{
    log_gattrrec *gattr;

    if (isinstgate(g))
    {
	gattr = attrbynum(g, attrinstof);
	if (strlen(gattr->c) > 2 && *gattr->c == '"' && strends(gattr->c, "\""))
	    return substring(Result, gattr->c, 1, strlen(gattr->c) - 1);
	else
	    return strcpy(Result, gattr->c);
    }
    else
	return strcpy(Result, g->kind->name);
}


/*
 *---------------------------------------------------------------------
 * gateinstname --
 *---------------------------------------------------------------------
 */

char *
gateinstname(char *Result, log_grec *g)
{
    findinstattrs(g->kind);
    if (attrinstname > 0)
	return strcpy(Result, attrbynum(g, attrinstname)->c);
    else
	return strcpy(Result, "");
}


/*
 *---------------------------------------------------------------------
 * defndirectory --
 *---------------------------------------------------------------------
 */

/* Find a list of all definitions on the page, sorted according to dependencies */
na_strlist *
defndirectory(short pg)
{
    char buf[256], buf2[256];
    na_strlist *dir, *l1, *l2, **lprev;
    log_lrec *lp;
    log_brec *bp;
    log_grec *g;
    boolean boxed, boxless, errors;
    long numdefs;
    char msg[256];

    dir = NULL;
    errors = false;
    boxed = false;
    boxless = false;
    numdefs = 0;
    lp = lact->lbase[pg - 1];
    while (lp != NULL)
    {
	if (commandlabel(lp, buf, buf2) && !strcmp(buf, "NAME") &&
	    *strltrim(buf2) != '\0' && *buf2 != '(')
	{
	    if (strlist_cifind(dir, buf2) != NULL)
	    {
		sprintf(msg, "More than one cell-name label for \"%s\"", buf2);
		(*lact->hook.message)(msg);
		errors = true;
	    }
	    else
	    {
		bp = labelbox(lp, pg);
		if (bp != NULL)
		    boxed = true;
		else
		    boxless = true;
		lprev = &dir;
		g = lact->gbase[pg - 1];
		while (g != NULL)
		{ /*check inter-dependencies of definitions*/
		    if (gateinbox(bp, g))
		    {
			gateinstof(buf, g);
			do
			{
			    l1 = strlist_cifind(*lprev, buf);
			    if (l1 != NULL)
				lprev = &l1->next;
			} while (l1 != NULL);
		    }
		    g = g->next;
		}
		l1 = strlist_insert(lprev, buf2);
		l1->value = (void *)bp;
		numdefs++;
	    }
	}
	lp = lp->next;
    }
    if (boxless && numdefs > 1)
    {
	if (boxed)
	    (*lact->hook.message)("Not all definitions have boxes!");
	else
	    (*lact->hook.message)(
		    "More than one <name: xxx> or \"xxx\" label on the page!");
	errors = true;
    }
    if (!boxless)
    {
	l1 = dir;
	l2 = NULL;
	while (l1 != NULL && l2 == NULL)
	{
	    l2 = l1->next;
	    while (l2 != NULL &&
		   !boxtouchbox((log_brec *)l1->value, (log_brec *)l2->value))
		l2 = l2->next;
	    l1 = l1->next;
	}
	if (l2 != NULL)
	{
	    (*lact->hook.message)("Definition boxes intersect!");
	    errors = true;
	}
    }
    if (errors)
	strlist_empty(&dir);
    return dir;
}


/* Sides of an instance gate, in the order in which its pins are numbered */
typedef enum
{
    side_north,
    side_east,
    side_south,
    side_west
} side;

/*
 *---------------------------------------------------------------------
 * pinside --
 *
 *	The side of the gate that a pin is on.
 *---------------------------------------------------------------------
 */

static side
pinside(log_krec *kind, int pin)
{
    int left, right, x, y;

    left = (kind->x1 + 1) / log_scale0;
    right = (kind->x2 - 1) / log_scale0;
    if (right < left)
	right = left;
    x = kind->pin[pin].x;
    y = kind->pin[pin].y;
    if (x > right)
	return side_east;
    else if (x < left)
	return side_west;
    else
	return (y <= 0) ? side_north : side_south;
}


/*
 *---------------------------------------------------------------------
 * pinorder --
 *
 *	Position of a pin along its side.  Pins are numbered from left to
 *	right at the north side, and so on clockwise around the gate.
 *---------------------------------------------------------------------
 */

static int
pinorder(log_krec *kind, int pin, side s)
{
    switch (s)
    {
	case side_north:
	    return kind->pin[pin].x;

	case side_east:
	    return kind->pin[pin].y;

	case side_south:
	    return -kind->pin[pin].x;

	default:
	    return -kind->pin[pin].y;
    }
}


/*
 *---------------------------------------------------------------------
 * examinetemplate --
 *
 *	Find the pins of an instance gate that count as its ports, in the
 *	order of the ports.  Pins that are connected to each other inside
 *	the gate count as one.
 *
 *	pnum[i] is set to the index in g->pin[] of port i, and pp[i] to its
 *	node, for at most ppsize ports.  *pnum is allocated if it is NULL;
 *	pp may be NULL.  For a generic gate only pins that have a wire
 *	count, and *lastnorth, *lasteast, *lastsouth and *lastwest are set to
 *	the number of ports up to and including that side.  For others the
 *	ports are in the order of the pins, and all are counted as west.
 *---------------------------------------------------------------------
 */

void
examinetemplate(log_grec *g, log_nrec **pp, long ppsize, boolean isgeneric,
		short **pnum, long *lastnorth, long *lasteast, long *lastsouth,
		long *lastwest)
{
    int i, j, count, start;
    side s;
    short *numrefs; /* references to the pin's node from this gate itself */
    log_krec *kind = g->kind;
    int numpins = kind->numpins;
    const int notfirst = 32767; /* numrefs of a pin connected to another */
    long *last[4];

    if (*pnum == NULL)
	*pnum = (short *)Malloc(numpins * sizeof(short));
    numrefs = (short *)Malloc(numpins * sizeof(short));
    for (i = 0; i < numpins; i++)
	numrefs[i] = 1;
    for (i = 0; i < numpins; i++)
    {
	if (numrefs[i] == 1)
	{
	    /* c is the number of the next connected pin, or 0 */
	    for (j = kind->pin[i].c - 1; j >= 0 && j != i;
		 j = kind->pin[j].c - 1)
	    {
		numrefs[i]++;
		numrefs[j] = notfirst;
	    }
	}
    }
    count = 0;
    if (isgeneric)
    {
	last[side_north] = lastnorth;
	last[side_east] = lasteast;
	last[side_south] = lastsouth;
	last[side_west] = lastwest;
	for (s = side_north; s <= side_west; s++)
	{
	    start = count;
	    for (i = 0; i < numpins; i++)
	    {
		if (g->pin[i]->ref <= numrefs[i] || pinside(kind, i) != s)
		    continue;
		/* insert it in order among the pins of this side */
		for (j = count; j > start; j--)
		{
		    if (pinorder(kind, (*pnum)[j - 1], s) <=
			pinorder(kind, i, s))
			break;
		    (*pnum)[j] = (*pnum)[j - 1];
		}
		(*pnum)[j] = i;
		count++;
	    }
	    *last[s] = count;
	}
    }
    else
    {
	for (i = 0; i < numpins && i < ppsize; i++)
	{
	    if (numrefs[i] != notfirst)
	    {
		(*pnum)[count] = i;
		count++;
	    }
	}
	*lastnorth = 0;
	*lasteast = 0;
	*lastsouth = 0;
	*lastwest = count;
    }
    if (pp != NULL)
    {
	for (i = 0; i < count && i < ppsize; i++)
	    pp[i] = g->pin[(*pnum)[i]];
    }
    Free(numrefs);
}


typedef struct ginstinfo
{
    short instattr, nameattr, dispattr; /* attribute numbers, or 0 */
    long oldgattrstamp;
    char *wasdrawn;
} ginstinfo;


/*
 *---------------------------------------------------------------------
 * Log_7_ginst --
 *---------------------------------------------------------------------
 */

void
Log_7_ginst(log_action *act)
{
    ginstinfo *ii;
    char newname[256];
    boolean drawflag;
    short drawx, drawy;
    log_gattrrec *gattr;
    char text[256];
    log_grec *actgate;
    ginstinfo *info;
    char text2[256];

    switch (act->action)
    {
	case act_newgate:
	case act_copygate:
	    ii = (ginstinfo *)Malloc(sizeof(ginstinfo));
	    (*act->hook2->findattrnum)(act->actgate->kind, "inst-of", "CA",
				       &ii->instattr);
	    (*act->hook2->findattrnum)(act->actgate->kind, "gate-name", "CA",
				       &ii->nameattr);
	    (*act->hook2->findattrnum)(act->actgate->kind, "disp-inst-name",
				       "B", &ii->dispattr);
	    ii->wasdrawn = NULL;
	    ii->oldgattrstamp = 0;
	    act->actgate->info = (void *)ii;
	    break;

	case act_disposegate:
	    ii = (ginstinfo *)act->actgate->info;
	    strdispose(&ii->wasdrawn);
	    Free(ii);
	    break;

	case act_configchgate:
	    gattr = attrbynum(act->actgate, act->actx);
	    ii = (ginstinfo *)act->actgate->info;
	    if (act->actx == ii->instattr)
	    {
		if (*gattr->c != '\0' && *gattr->c != '"' &&
		    !strends(gattr->c, "\""))
		{
		    sprintf(text, "\"%s\"", gattr->c);
		    (*act->hook2->setgattr)(act->actgate, (int)act->actx, text);
		}
	    }
	    break;

	case act_pass:
	    if (act->actgate != NULL && act->actflag)
	    {
		ii = (ginstinfo *)act->actgate->info;
		actgate = act->actgate;
		info = ii;
		if (act->gattrstamp != info->oldgattrstamp)
		{
		    info->oldgattrstamp = act->gattrstamp;
		    gattr = attrbynum(actgate, info->nameattr);
		    if (gattr != NULL && *gattr->c != '\0')
			strcpy(newname, gattr->c);
		    else
		    {
			/* the name without its quotes */
			gattr = attrbynum(actgate, info->instattr);
			if (gattr != NULL && *gattr->c != '\0')
			    substring(newname, gattr->c, 1,
				      strlen(gattr->c) - 1);
			else
			    *newname = '\0';
		    }
		    if (*newname != '\0')
		    {
			gattr = attrbynum(actgate, info->dispattr);
			if (gattr == NULL || gattr->blnk)
			{
			    if (actgate->rot & 1)
			    {
				if (m_strwidth(NULL, newname) >
				    actgate->kind->y2 - actgate->kind->y1 - 3)
				    *newname = '\0';
			    }
			    else
			    {
				if (m_strwidth(NULL, newname) >
				    actgate->kind->x2 - actgate->kind->x1 - 3)
				    *newname = '\0';
			    }
			}
			else if (!gattr->b)
			    *newname = '\0';
		    }
		    if (*newname == '\0')
			drawflag = (info->wasdrawn != NULL);
		    else
			drawflag = (info->wasdrawn == NULL ||
				    strcmp(info->wasdrawn, newname));
		    if (drawflag && info->wasdrawn != NULL)
		    {
			drawx = 0;
			drawy = 0;
			(*act->hook.xform)(act->actgate, &drawx, &drawy);
			(*act->hook.hidecursor)();
			m_color((long)act->color.backgr);
			m_centerstr((long)drawx, drawy - 4L, NULL,
				    info->wasdrawn);
			(*act->hook.unhidecursor)();
		    }
		    if (drawflag)
		    {
			if (*newname == '\0')
			    strdispose(&info->wasdrawn);
			else
			    strchange(&info->wasdrawn, newname);
		    }
		}
		else
		    drawflag = false;
		if ((drawflag || act->refrflag) && info->wasdrawn != NULL)
		{
		    drawx = 0;
		    drawy = 0;
		    (*act->hook.xform)(act->actgate, &drawx, &drawy);
		    (*act->hook.hidecursor)();
		    m_color((long)act->color.labeltext);
		    m_centerstr((long)drawx, drawy - 4L, NULL, info->wasdrawn);
		    (*act->hook.unhidecursor)();
		}
	    }
	    break;

	case act_erasegate:
	    ii = (ginstinfo *)act->actgate->info;
	    if (ii->wasdrawn != NULL)
	    {
		drawx = 0;
		drawy = 0;
		(*act->hook.xform)(act->actgate, &drawx, &drawy);
		(*act->hook.hidecursor)();
		m_color((long)act->color.backgr);
		m_centerstr((long)drawx, drawy - 4L, NULL, ii->wasdrawn);
		(*act->hook.unhidecursor)();
	    }
	    break;

	case act_gengate:
	    if (!strcmp(act->genfunc, "PLOT") && act->actgate != NULL)
	    {
		ii = (ginstinfo *)act->actgate->info;
		if (ii->wasdrawn != NULL)
		{
		    strlist_append(&act->actstrlist, "color gate");
		    drawx = 0;
		    drawy = 0;
		    (*act->hook2->plainxform)(act->actgate, &drawx, &drawy);
		    sprintf(text2, "text %d %d 60 CC \"%s\"", drawx, drawy,
			    ii->wasdrawn);
		    strlist_append(&act->actstrlist, text2);
		}
	    }
	    break;
    }
}


/* End. */
