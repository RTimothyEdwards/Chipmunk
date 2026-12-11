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


#define LOGHIER_G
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
hier_init(act)
    log_action *act;
{
    lact = act;
    attrkind = NULL;
}


/*
 *---------------------------------------------------------------------
 * commandlabel --
 *---------------------------------------------------------------------
 */

boolean
commandlabel(lp, cmd, args)
    log_lrec *lp;
    char *cmd, *args;
{
    boolean Result;
    long i, j;

    Result = false;
    i = 1;
    j = strlen(lp->name);
    while (i < j && lp->name[i - 1] == ' ')
	i++;
    if (i >= j)
	return Result;
    while (j > i && lp->name[j - 1] == ' ')
	j--;
    if (lp->name[i - 1] == '"')
    {
	if (j <= i || lp->name[j - 1] != '"')
	    return Result;
	strpart(args, lp->name, (int)(i + 1), (int)(j - 1));
	if (((char *)strpbrk(args, " \"")) == NULL)
	{
	    strcpy(cmd, "NAME");
	    return true;
	}
	return Result;
    }
    else
    {
	if (lp->name[i - 1] != '<' || lp->name[j - 1] != '>')
	    return Result;
	do
	{
	    i++;
	} while (lp->name[i - 1] == ' ');
	do
	{
	    j--;
	} while (lp->name[j - 1] == ' ');
	strpart(args, lp->name, (int)i, (int)j);
	i = 1;
	while (i <= strlen(args) && args[i - 1] != ':' && args[i - 1] != ' ')
	    i++;
	if (i <= strlen(args))
	    args[i - 1] = ' ';
	strword(args, cmd);
	strupper(cmd, cmd);
	return true;
    }
    return Result;
}


/*
 *---------------------------------------------------------------------
 * labelbox --
 *---------------------------------------------------------------------
 */

log_brec *
labelbox(lp, pg)
    log_lrec *lp;
    short pg;
{
    log_brec *bp, *bp2;
    char STR2[256];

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
		sprintf(STR2, "Warning: Label %s appears in more than one box",
			lp->name);
		(*lact->hook.vmessage)(STR2);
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
pointinbox(bp, x, y)
    log_brec *bp;
    short x, y;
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
gateinbox(bp, g)
    log_brec *bp;
    log_grec *g;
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
labelinbox(bp, l)
    log_brec *bp;
    log_lrec *l;
{
    return (bp == NULL ||
	    (P_ibetween((long)bp->x1, (long)l->x, (long)(bp->x2 - l->w)) &&
	     P_ibetween((long)bp->y1, (long)l->y, (long)bp->y2)));
}


/*
 *---------------------------------------------------------------------
 * boxinbox --
 *---------------------------------------------------------------------
 */

boolean
boxinbox(bp, bp2)
    log_brec *bp, *bp2;
{
    return (bp == NULL || (bp->x1 <= bp2->x1 && bp2->x2 <= bp->x2 &&
			   bp->y1 <= bp2->y1 && bp2->y2 <= bp->y2));
}


/*
 *---------------------------------------------------------------------
 * boxtouchbox --
 *---------------------------------------------------------------------
 */

boolean
boxtouchbox(bp, bp2)
    log_brec *bp, *bp2;
{
    return (bp != NULL && bp2 != NULL &&
	    (P_ibetween((long)bp->x1, (long)bp2->x1, (long)bp->x2) ||
	     P_ibetween((long)bp->x1, (long)bp2->x2, (long)bp->x2)) &&
	    (P_ibetween((long)bp->y1, (long)bp2->y1, (long)bp->y2) ||
	     P_ibetween((long)bp->y1, (long)bp2->y2, (long)bp->y2)));
}


/*
 *---------------------------------------------------------------------
 * isinstgate --
 *---------------------------------------------------------------------
 */

boolean
isinstgate(g)
    log_grec *g;
{
    if (g->kind == attrkind)
	return (attrinstof != 0 && *g->attr[attrinstof - 1].c != '\0');
    attrkind = g->kind;
    (*lact->hook2->findattrnum)(g->kind, "inst-of", "CA", &attrinstof);
    (*lact->hook2->findattrnum)(g->kind, "gate-name", "CA", &attrinstname);
    return (attrinstof != 0 && *g->attr[attrinstof - 1].c != '\0');
}


/*
 *---------------------------------------------------------------------
 * isgenericinstgate --
 *---------------------------------------------------------------------
 */

boolean
isgenericinstgate(g)
    log_grec *g;
{
    short num;
    if (isinstgate(g))
    {
	(*lact->hook2->findattrnum)(g->kind, "is-generic", "V", &num);
	if (num == 0 || g->attr[num - 1].nv != 0)
	    return true;
    }
    return false;
}


/*
 *---------------------------------------------------------------------
 * gateinstof --
 *---------------------------------------------------------------------
 */

char *
gateinstof(Result, g)
    char *Result;
    log_grec *g;
{
    log_gattrrec *gattr;

    if (isinstgate(g))
    {
	gattr = &g->attr[attrinstof - 1];
	if (strlen(gattr->c) > 2 && *gattr->c == '"' && strends(gattr->c, "\""))
	    return (strpart(Result, gattr->c, 2, (int)(strlen(gattr->c) - 1L)));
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
gateinstname(Result, g)
    char *Result;
    log_grec *g;
{
    if (g->kind != attrkind)
    {
	attrkind = g->kind;
	(*lact->hook2->findattrnum)(g->kind, "inst-of", "CA", &attrinstof);
	(*lact->hook2->findattrnum)(g->kind, "gate-name", "CA", &attrinstname);
    }
    if (attrinstname > 0)
	return strcpy(Result, g->attr[attrinstname - 1].c);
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
defndirectory(pg)
    short pg;
{
    char buf[256], buf2[256];
    na_strlist *dir, *l1, *l2, **lprev;
    log_lrec *lp;
    log_brec *bp;
    log_grec *g;
    boolean boxed, boxless, errors;
    long numdefs;
    char STR1[256];
    char STR3[256];

    dir = NULL;
    errors = false;
    boxed = false;
    boxless = false;
    numdefs = 0;
    lp = lact->lbase[pg - 1];
    while (lp != NULL)
    {
	if (commandlabel(lp, buf, buf2) && !strcmp(buf, "NAME") &&
	    *strcpy(STR1, strltrim(buf2)) != '\0' && *buf2 != '(')
	{
	    if (strlist_cifind(dir, buf2) != NULL)
	    {
		sprintf(STR3, "More than one cell-name label for \"%s\"", buf2);
		(*lact->hook.message)(STR3);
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


/*
 *---------------------------------------------------------------------
 * examinetemplate --
 *---------------------------------------------------------------------
 */

void
examinetemplate(g, pp, ppsize, isgeneric, pnum, lastnorth, lasteast, lastsouth,
		lastwest)
    log_grec *g;
    log_nrec **pp;
    long ppsize;
    boolean isgeneric;
    short **pnum;
    long *lastnorth, *lasteast, *lastsouth, *lastwest;
{
    long i, j;
    short xx1, xx2;
    short *numrefs;
    log_krec *kind;
    long FORLIM;

    kind = g->kind;
    xx1 = (kind->x1 + 1) / log_scale0;
    xx2 = P_imax2((kind->x2 - 1L) / log_scale0, (long)xx1);
    if (*pnum == NULL)
	*pnum = Malloc(kind->numpins * 2);
    numrefs = (short *)Malloc(kind->numpins * 2);
    FORLIM = kind->numpins;
    for (i = 0; i < FORLIM; i++)
	numrefs[i] = 1;
    FORLIM = kind->numpins;
    for (i = 0; i < FORLIM; i++)
    {
	if (numrefs[i] == 1)
	{
	    j = kind->pin[i].c;
	    while (j != 0 && j != i + 1)
	    {
		numrefs[i]++;
		numrefs[j - 1] = 32767;
		j = kind->pin[j - 1].c;
	    }
	}
    }
    if (isgeneric)
    {
	*lastnorth = 0;
	FORLIM = kind->numpins;
	for (i = 1; i <= FORLIM; i++)
	{
	    if (g->pin[i - 1]->ref > numrefs[i - 1] &&
		P_ibetween((long)xx1, (long)kind->pin[i - 1].x, (long)xx2) &&
		kind->pin[i - 1].y <= 0)
	    {
		(*lastnorth)++;
		j = *lastnorth;
		while (j > 1 &&
		       kind->pin[(*pnum)[j - 2] - 1].x > kind->pin[i - 1].x)
		{
		    (*pnum)[j - 1] = (*pnum)[j - 2];
		    j--;
		}
		(*pnum)[j - 1] = i;
	    }
	}
	*lasteast = *lastnorth;
	FORLIM = kind->numpins;
	for (i = 1; i <= FORLIM; i++)
	{
	    if (g->pin[i - 1]->ref > numrefs[i - 1] && kind->pin[i - 1].x > xx2)
	    {
		(*lasteast)++;
		j = *lasteast;
		while (j > *lastnorth + 1 &&
		       kind->pin[(*pnum)[j - 2] - 1].y > kind->pin[i - 1].y)
		{
		    (*pnum)[j - 1] = (*pnum)[j - 2];
		    j--;
		}
		(*pnum)[j - 1] = i;
	    }
	}
	*lastsouth = *lasteast;
	FORLIM = kind->numpins;
	for (i = 1; i <= FORLIM; i++)
	{
	    if (g->pin[i - 1]->ref > numrefs[i - 1] &&
		P_ibetween((long)xx1, (long)kind->pin[i - 1].x, (long)xx2) &&
		kind->pin[i - 1].y > 0)
	    {
		(*lastsouth)++;
		j = *lastsouth;
		while (j > *lasteast + 1 &&
		       kind->pin[(*pnum)[j - 2] - 1].x < kind->pin[i - 1].x)
		{
		    (*pnum)[j - 1] = (*pnum)[j - 2];
		    j--;
		}
		(*pnum)[j - 1] = i;
	    }
	}
	*lastwest = *lastsouth;
	FORLIM = kind->numpins;
	for (i = 1; i <= FORLIM; i++)
	{
	    if (g->pin[i - 1]->ref > numrefs[i - 1] && kind->pin[i - 1].x < xx1)
	    {
		(*lastwest)++;
		j = *lastwest;
		while (j > *lastsouth + 1 &&
		       kind->pin[(*pnum)[j - 2] - 1].y < kind->pin[i - 1].y)
		{
		    (*pnum)[j - 1] = (*pnum)[j - 2];
		    j--;
		}
		(*pnum)[j - 1] = i;
	    }
	}
    }
    else
    {
	j = 0;
	for (i = 1; i <= ppsize; i++)
	{
	    if (numrefs[i - 1] < 32767)
	    {
		j++;
		(*pnum)[j - 1] = i;
	    }
	}
	*lastnorth = 0;
	*lasteast = 0;
	*lastsouth = 0;
	*lastwest = j;
    }
    if (pp != NULL)
    {
	FORLIM = P_imin2(*lastwest, ppsize);
	for (i = 0; i < FORLIM; i++)
	    pp[i] = g->pin[(*pnum)[i] - 1];
    }
    Free(numrefs);
}


typedef struct ginstinfo
{
    short instattr, nameattr, dispattr;
    long oldgattrstamp;
    char *wasdrawn;
} ginstinfo;


/*
 *---------------------------------------------------------------------
 * Log_7_ginst --
 *---------------------------------------------------------------------
 */

void
Log_7_ginst(act)
    log_action *act;
{
    ginstinfo *ii;
    char newname[256];
    boolean drawflag;
    short drawx, drawy;
    na_strlist *sl1;
    log_gattrrec *gattr;
    char STR2[256];
    log_grec *actgate;
    ginstinfo *info;
    char STR3[256];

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
	    gattr = &act->actgate->attr[act->actx - 1];
	    ii = (ginstinfo *)act->actgate->info;
	    if (act->actx == ii->instattr)
	    {
		if (*gattr->c != '\0' && *gattr->c != '"' &&
		    !strends(gattr->c, "\""))
		{
		    sprintf(STR2, "\"%s\"", gattr->c);
		    (*act->hook2->setgattr)(act->actgate, (int)act->actx, STR2);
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
		    if (info->nameattr > 0 &&
			*actgate->attr[info->nameattr - 1].c != '\0')
			strcpy(newname, actgate->attr[info->nameattr - 1].c);
		    else if (info->instattr > 0 &&
			     *actgate->attr[info->instattr - 1].c != '\0')
			strpart(newname, actgate->attr[info->instattr - 1].c, 2,
				(int)(strlen(actgate->attr[info->instattr - 1]
						     .c) -
				      1L));
		    else
			*newname = '\0';
		    if (*newname != '\0')
		    {
			if (info->dispattr == 0 ||
			    actgate->attr[info->dispattr - 1].blnk)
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
			else if (!actgate->attr[info->dispattr - 1].b)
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
		    sl1 = strlist_append(&act->actstrlist, "color gate");
		    drawx = 0;
		    drawy = 0;
		    (*act->hook2->plainxform)(act->actgate, &drawx, &drawy);
		    sprintf(STR3, "text %d %d 60 CC \"%s\"", drawx, drawy,
			    ii->wasdrawn);
		    sl1 = strlist_append(&act->actstrlist, STR3);
		}
	    }
	    break;
    }
}


/* End. */
