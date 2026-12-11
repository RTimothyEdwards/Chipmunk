/* Output from p2c, the Pascal-to-C translator */
/* From input file "logntk.text" */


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

/* LOG-to-NTK converter           David Gillespie 2/14/86 */
/* version for LOG 4.1 */

/* Modified 11/13/86 to fix case-sensitivity problems */
/* Modified 12/16/86 to fix mossim problems */
/* Modified  7/27/88 to support digital hierarchy */


#include <p2c/p2c.h>


#include "ntk.h"


extern char *my_strdup(char *s);
#undef strdup
#define strdup my_strdup


#define main_name "-Main-"


typedef enum
{
    top_yes,
    top_maybe,
    top_no
} topnesskind;


typedef struct transrec
{
    char name[82];
    char kind;
    signed char strength;
    struct transrec *next;
} transrec;

typedef struct cellrec
{
    char name[82], cname[82];
    char fname[256];
    na_strlist *port;
    long ccount;
    unsigned loaded : 1, complain1 : 1;
    struct cellrec *next;
} cellrec;

typedef struct primrec
{
    char name[82], cname[82];
    long ccount;
    struct primrec *next;
} primrec;


static transrec *transbase, *savetransbase;
static cellrec *cellbase, *savecellbase;
static primrec *primbase, *saveprimbase;
static na_strlist *filebase, *filecellbase;
static boolean autotop, maincell;
static long default_size, default_strength;
static na_strlist *saveglobals, *saveorphans, *saveignored, *saveprims,
	*savetrans, *savelibdirs, *ports, *globals, *orphans, *ignored, *prims,
	*trans, *libdirs, *notfoundlist, *wignlist;
static log_grec *gtempl;
static log_brec *mybox;
static topnesskind topness, savetopness;
static boolean john_L_mode, savejohn;
static short identifycolor, nodecount;
static char *filename, *cellname;
static char nodeprefix[11];


/*
 *---------------------------------------------------------------------
 * strlist_find_r --
 *---------------------------------------------------------------------
 */

static na_strlist *
strlist_find_r(na_strlist *l1, char *wrd_)
{
    char wrd[256];

    strcpy(wrd, wrd_);
    while (l1 != NULL && !re_compare(wrd, l1->s))
	l1 = l1->next;
    return l1;
}


/*
 *---------------------------------------------------------------------
 * tryreset --
 *---------------------------------------------------------------------
 */

static boolean
tryreset(FILE **f, char *fn)
{
    na_strlist *l1;
    char buf[256];
    boolean found;

    if (strlist_find(notfoundlist, fn) != NULL)
    {
	found = false;
	return found;
    }
    if (*f != NULL)
	*f = freopen(fn, "r", *f);
    else
	*f = fopen(fn, "r");
    _SETIO(*f != NULL, FileNotFound);
    found = (P_ioresult == 0);
    l1 = libdirs;
    while (!found && l1 != NULL)
    {
	strcpy(buf, l1->s);
	if (!strends(buf, ":") && !strends(buf, "/"))
	    strcat(buf, "/");
	strcat(buf, fn);
	if (*f != NULL)
	    *f = freopen(buf, "r", *f);
	else
	    *f = fopen(buf, "r");
	_SETIO(*f != NULL, FileNotFound);
	if (P_ioresult == 0)
	{
	    found = true;
	    strcpy(fn, buf);
	}
	l1 = l1->next;
    }
    if (!found)
	l1 = strlist_add(&notfoundlist, fn);
    return found;
}


/* Context shared by Log_logntk_proc() and its nested helper functions */
struct Log_logntk_proc_ctx
{
    log_action *act;
    boolean errflag;
};


/*
 *---------------------------------------------------------------------
 * message --
 *---------------------------------------------------------------------
 */

static void
message(char *s_, struct Log_logntk_proc_ctx *ctx)
{
    char s[256];
    char STR1[256];

    strcpy(s, s_);
    sprintf(STR1, "LOGNTK:  %s", s);
    (*ctx->act->hook.message)(STR1);
}


/*
 *---------------------------------------------------------------------
 * emessage --
 *---------------------------------------------------------------------
 */

static void
emessage(char *s_, struct Log_logntk_proc_ctx *ctx)
{
    char s[256];
    char STR1[256];

    strcpy(s, s_);
    sprintf(STR1, "LOGNTK:  %s", s);
    (*ctx->act->hook.message)(STR1);
    ctx->errflag = true;
}


/*
 *---------------------------------------------------------------------
 * vmessage --
 *---------------------------------------------------------------------
 */

static void
vmessage(char *s_, struct Log_logntk_proc_ctx *ctx)
{
    char s[256];
    char STR1[256];

    strcpy(s, s_);
    sprintf(STR1, "LOGNTK:  %s", s);
    (*ctx->act->hook.vmessage)(STR1);
}


/*
 *---------------------------------------------------------------------
 * addlabel --
 *---------------------------------------------------------------------
 */

static void
addlabel(char *s_, struct Log_logntk_proc_ctx *ctx)
{
    char s[256];
    log_lrec *l1;

    strcpy(s, s_);
    (*ctx->act->hook.addlabel)(&l1, s);
}


/*
 *---------------------------------------------------------------------
 * getword --
 *---------------------------------------------------------------------
 */

static void
getword(char *buf, char *w, struct Log_logntk_proc_ctx *ctx)
{
    (*ctx->act->hook.getword)(buf, w); /*converts to upper case*/
}


/*
 *---------------------------------------------------------------------
 * getint --
 *---------------------------------------------------------------------
 */

static void
getint(char *buf, long *i, long def, struct Log_logntk_proc_ctx *ctx)
{
    (*ctx->act->hook.getint)(buf, i, def);
}


/*
 *---------------------------------------------------------------------
 * readstrlist --
 *---------------------------------------------------------------------
 */

static void
readstrlist(char *buf, na_strlist **l1, struct Log_logntk_proc_ctx *ctx)
{
    na_strlist *l2;
    char arg[256];

    do
    {
	strword(buf, arg);
	if (*arg != '\0')
	    l2 = strlist_append(l1, arg);
    } while (*buf != '\0');
}


/*
 *---------------------------------------------------------------------
 * readstrlista --
 *---------------------------------------------------------------------
 */

static void
readstrlista(char *buf, na_strlist **l1, struct Log_logntk_proc_ctx *ctx)
{
    na_strlist *l2;
    char arg[256];

    do
    {
	strword(buf, arg);
	if (*arg != '\0')
	{
	    if (strlist_find(*l1, arg) == NULL)
		l2 = strlist_append(l1, arg);
	}
    } while (*buf != '\0');
}


/*
 *---------------------------------------------------------------------
 * readstrlistr --
 *---------------------------------------------------------------------
 */

static void
readstrlistr(char *buf, na_strlist **l1, boolean named,
	     struct Log_logntk_proc_ctx *ctx)
{
    na_strlist *l2;
    char arg[256], rex[256];

    do
    {
	strword(buf, arg);
	if (*arg != '\0')
	{
	    re_cicompile(arg, rex, re_shellchars);
	    if (strlist_find(*l1, rex) == NULL)
	    {
		l2 = strlist_append(l1, rex);
		if (named)
		    *(char **)((char **)(&l2->value)) = strdup(arg);
	    }
	}
    } while (*buf != '\0');
}


/*
 *---------------------------------------------------------------------
 * addcell --
 *---------------------------------------------------------------------
 */

static void
addcell(cellrec **c1, char *name, char *cname, char *fname,
	struct Log_logntk_proc_ctx *ctx)
{
    *c1 = (cellrec *)Malloc(sizeof(cellrec));
    strcpy((*c1)->name, name);
    strcpy((*c1)->cname, cname);
    strcpy((*c1)->fname, fname);
    (*c1)->port = NULL;
    (*c1)->loaded = false;
    (*c1)->complain1 = false;
    (*c1)->ccount = 0;
    (*c1)->next = cellbase;
    cellbase = *c1;
}

/*
 *---------------------------------------------------------------------
 * docommand --
 *---------------------------------------------------------------------
 */

static void
docommand(char *buf1_, char *buf_, boolean complain,
	  struct Log_logntk_proc_ctx *ctx)
{
    char buf1[256], buf[256], buf2[256], buf3[256];
    cellrec *c1;
    transrec *t1;
    primrec *p1;
    na_strlist *l1;
    long i;
    char STR1[256];
    char STR3[256];

    strcpy(buf1, buf1_);
    strcpy(buf, buf_);
    if (*buf1 == '\0')
	getword(buf, buf1, ctx);
    if (strends(buf1, ":"))
	buf1[strlen(buf1) - 1] = '\0';
    if (!strcmp(buf1, "PORT") || !strcmp(buf1, "PORTS"))
    {
	do
	{
	    strword(buf, buf2);
	    if (*buf2 != '\0')
	    {
		if (strlist_cifind(ports, buf2) != NULL)
		{
		    sprintf(STR3,
			    "Warning: %s appears more than once on port list",
			    strupper(STR1, buf2));
		    message(STR3, ctx);
		}
		else
		    l1 = strlist_append(&ports, buf2);
	    }
	} while (*buf2 != '\0');
	return;
    }
    if (!strcmp(buf1, "GLOBAL") || !strcmp(buf1, "GLOBALS"))
    {
	readstrlistr(buf, &globals, false, ctx);
	return;
    }
    if (!strcmp(buf1, "ORPHAN") || !strcmp(buf1, "ORPHANS"))
    {
	readstrlistr(buf, &orphans, false, ctx);
	return;
    }
    if (!strcmp(buf1, "IGNORE"))
    {
	readstrlistr(buf, &ignored, false, ctx);
	return;
    }
    if (!strcmp(buf1, "LIB"))
    {
	readstrlista(buf, &libdirs, ctx);
	return;
    }
    if (!strcmp(buf1, "FILE"))
    {
	strword2(buf, filename);
	return;
    }
    if (!strcmp(buf1, "NAME"))
	return;
    /*handled elsewhere*/
    if (!strcmp(buf1, "SIZE"))
    {
	getint(buf, &default_size, default_size, ctx);
	return;
    }
    if (!strcmp(buf1, "STRENGTH"))
    {
	getint(buf, &default_strength, default_strength, ctx);
	return;
    }
    if (!strcmp(buf1, "CELL"))
    {
	strword2(buf, buf1);
	strword2(buf, buf2);
	strword2(buf, buf3);
	if (*buf1 == '\0')
	    return;
	if (*buf2 == '\0')
	    strcpy(buf2, buf1);
	if (*buf3 == '\0')
	    strcpy(buf3, buf2);
	newci_fixfname(buf3, "ntk", "");
	addcell(&c1, buf1, buf2, buf3, ctx);
	return;
    }
    if (!strcmp(buf1, "TRANS"))
    {
	getword(buf, buf1, ctx);
	getword(buf, buf2, ctx);
	if (strlen(buf2) != 1 ||
	    buf2[0] != 'D' && buf2[0] != 'P' && buf2[0] != 'N')
	{
	    message("Syntax error in TRANS command", ctx);
	    return;
	}
	t1 = (transrec *)Malloc(sizeof(transrec));
	strcpy(t1->name, buf1);
	t1->kind = buf2[0];
	getint(buf, &i, 0L, ctx);
	t1->strength = i;
	t1->next = transbase;
	transbase = t1;
	l1 = strlist_add(&trans, buf1);
	return;
    }
    if (!strcmp(buf1, "PRIM") || !strcmp(buf1, "PRIMITIVE"))
    {
	getword(buf, buf1, ctx);
	getword(buf, buf2, ctx);
	if (*buf1 == '\0')
	    return;
	p1 = (primrec *)Malloc(sizeof(primrec));
	re_cicompile(buf1, buf3, re_shellchars);
	strcpy(p1->name, buf3);
	l1 = strlist_add(&prims, buf3);
	if (*buf2 != '\0')
	{
	    re_cicompile(buf2, buf3, re_shellchars);
	    strcpy(p1->cname, buf3);
	}
	else
	    *p1->cname = '\0';
	p1->ccount = 0;
	p1->next = primbase;
	primbase = p1;
	return;
    }
    if (!strcmp(buf1, "DIGITAL"))
	return;
    /* ignore -- obsolete */
    if (!strcmp(buf1, "TOP"))
    {
	topness = top_yes;
	john_L_mode = false;
	return;
    }
    if (!strcmp(buf1, "LEAF"))
    {
	topness = top_no;
	return;
    }
    if (!strcmp(buf1, "NOTOP"))
	john_L_mode = true;
    else if (complain)
    {
	sprintf(STR3, "Can't understand command: %s", buf1);
	message(STR3, ctx);
    }
}


/*
 *---------------------------------------------------------------------
 * namenode --
 *---------------------------------------------------------------------
 */

static void
namenode(log_nrec *n, struct Log_logntk_proc_ctx *ctx)
{
    char buf[256], buf2[256];
    na_strlist *l1;
    long i, lastsignal;

    if ((char *)n->temp != NULL)
	return;
    *buf = '\0';
    *buf2 = '\0';
    lastsignal = ctx->act->lastsignal;
    for (i = 0; i < lastsignal; i++)
    {
	if (ctx->act->signaltab[i].np == n)
	{
	    strcpy(buf, ctx->act->signaltab[i].name);
	    l1 = strlist_cifind(ports, buf);
	    if (l1 != NULL)
		strcpy(buf2, l1->s);
	}
    }
    if (*buf2 != '\0')
    {
	*(char **)((char **)(&n->temp)) = strdup(buf2);
	return;
    }
    if (*buf != '\0')
    {
	*(char **)((char **)(&n->temp)) = strdup(buf);
	return;
    }
    nodecount++;
    if (!strcmp(nodeprefix, "node"))
	sprintf(buf, "%s%d", nodeprefix, nodecount);
    else if (nodecount <= 26)
	sprintf(buf, "%s%c", nodeprefix, nodecount + 64);
    else
    {
	sprintf(buf, "%s%c%c", nodeprefix, (nodecount - 1) / 26 + 65,
		(nodecount - 1) % 26 + 65);
	/* p2c: Note: Using % for possibly-negative arguments */
    }
    *(char **)((char **)(&n->temp)) = strdup(buf);
}


/*
 *---------------------------------------------------------------------
 * trynamegate --
 *---------------------------------------------------------------------
 */

static boolean
trynamegate(log_grec *g, struct Log_logntk_proc_ctx *ctx)
{
    char name[256];

    if ((char *)g->temp != NULL)
	return true;
    else
    {
	gateinstname(name, g);
	if (*name != '\0')
	{
	    *(char **)((char **)(&g->temp)) = strdup(name);
	    return true;
	}
	else
	    return false;
    }
}


/*
 *---------------------------------------------------------------------
 * namecellgates --
 *---------------------------------------------------------------------
 */

static void
namecellgates(cellrec *c, struct Log_logntk_proc_ctx *ctx)
{
    log_grec *g;
    log_nrec **portlist;
    long lastn, laste, lasts, lastw;
    short *pnumlist;
    short i;
    char STR1[256];
    char STR3[256];

    g = ctx->act->gbase[ctx->act->curpage - 1];
    while (g != NULL)
    {
	if (gateinbox(mybox, g) && strcicmp(c->name, gateinstof(STR1, g)) == 0)
	{
	    if (!trynamegate(g, ctx))
	    {
		c->ccount++;
		sprintf(STR3, "%s%ld", c->cname, c->ccount);
		*(char **)((char **)(&g->temp)) = strdup(STR3);
	    }
	    portlist =
		    (log_nrec **)Malloc(g->kind->numpins * sizeof(log_nrec *));
	    pnumlist = NULL;
	    examinetemplate(g, portlist, (long)g->kind->numpins,
			    isgenericinstgate(g), &pnumlist, &lastn, &laste,
			    &lasts, &lastw);
	    for (i = 0; i < lastw; i++)
		namenode(portlist[i], ctx);
	    Free(portlist);
	    Free(pnumlist);
	}
	g = g->next;
    }
}


/*
 *---------------------------------------------------------------------
 * nameprimgates --
 *---------------------------------------------------------------------
 */

static void
nameprimgates(primrec *p, struct Log_logntk_proc_ctx *ctx)
{
    char buf[256];
    log_grec *g;
    short i;
    long pos, last;
    char STR3[256];
    short numpins;

    g = ctx->act->gbase[ctx->act->curpage - 1];
    while (g != NULL)
    {
	if (gateinbox(mybox, g) && re_compare(g->kind->name, p->name))
	{
	    if (!trynamegate(g, ctx))
	    {
		strcpy(buf, g->kind->name);
		if (*p->cname != '\0')
		{
		    pos = 1;
		    re_replace(buf, p->name, p->cname, &pos, &last);
		}
		p->ccount++;
		sprintf(STR3, "%s_%ld", buf, p->ccount);
		*(char **)((char **)(&g->temp)) = strdup(STR3);
	    }
	    numpins = g->kind->numpins;
	    for (i = 0; i < numpins; i++)
		namenode(g->pin[i], ctx);
	}
	g = g->next;
    }
}


/*
 *---------------------------------------------------------------------
 * prolog --
 *---------------------------------------------------------------------
 */

static void
prolog(char *args_, log_brec *bp, struct Log_logntk_proc_ctx *ctx)
{
    char args[256];
    log_lrec *lb1;
    cellrec *c;
    transrec *t;
    primrec *p;
    char buf[256], buf2[256];
    log_nrec **portlist;
    na_strlist *l1;
    long i, tcount, lastn, laste, lasts, lastw;
    short pnum;
    short *pnumlist;
    log_nrec *n;
    log_grec *g;
    char STR1[256];
    char STR3[256];
    long lastsignal, numpins;

    strcpy(args, args_);
    strlist_empty(&ports);
    strlist_copy(&saveglobals, globals);
    strlist_copy(&saveorphans, orphans);
    strlist_copy(&saveignored, ignored);
    strlist_copy(&saveprims, prims);
    strlist_copy(&savetrans, trans);
    strlist_copy(&savelibdirs, libdirs);
    savetopness = topness;
    savejohn = john_L_mode;
    *filename = '\0';
    strcpy(cellname, args);
    mybox = bp;
    c = cellbase;
    while (c != NULL)
    {
	c->port = NULL;
	c->ccount = 0;
	c->loaded = false;
	c->complain1 = false;
	c = c->next;
    }
    p = primbase;
    while (p != NULL)
    {
	p->ccount = 0;
	p = p->next;
    }
    g = ctx->act->gbase[ctx->act->curpage - 1];
    while (g != NULL)
    {
	g->temp = (na_long)NULL;
	g = g->next;
    }
    n = ctx->act->nbase;
    while (n != NULL)
    {
	n->temp = (na_long)NULL;
	n = n->next;
    }
    savecellbase = cellbase;
    savetransbase = transbase;
    saveprimbase = primbase;
    filebase = NULL;
    filecellbase = NULL;
    notfoundlist = NULL;
    wignlist = NULL;
    maincell = (strcmp(cellname, main_name) == 0);
    lb1 = ctx->act->lbase[ctx->act->curpage - 1];
    while (lb1 != NULL)
    {
	if (labelinbox(mybox, lb1) && commandlabel(lb1, buf, buf2))
	    docommand(buf, buf2, false, ctx);
	lb1 = lb1->next;
    }
    tcount = 0;
    nodecount = 0;
    strcpy(nodeprefix, "port");
    gtempl = NULL;
    g = ctx->act->gbase[ctx->act->curpage - 1];
    if (!maincell)
    {
	while (g != NULL)
	{
	    if (gateinbox(mybox, g))
	    {
		if (strcicmp(gateinstof(STR1, g), cellname) == 0)
		{
		    if (gtempl != NULL || ports != NULL)
		    {
			sprintf(STR3, "Cell %s is recursively defined!",
				cellname);
			emessage(STR3, ctx);
		    }
		    else
		    {
			gtempl = g;
			portlist = (log_nrec **)Malloc(g->kind->numpins *
						       sizeof(log_nrec *));
			pnumlist = NULL;
			examinetemplate(g, portlist, (long)g->kind->numpins,
					true, &pnumlist, &lastn, &laste, &lasts,
					&lastw);
			for (i = 0; i < lastw; i++)
			{
			    if ((char *)portlist[i]->temp != NULL)
				emessage("Template has pins shorted together",
					 ctx);
			    else
			    {
				namenode(portlist[i], ctx);
				l1 = strlist_append(&ports,
						    (char *)portlist[i]->temp);
			    }
			}
			Free(portlist);
			Free(pnumlist);
		    }
		}
	    }
	    g = g->next;
	}
    }
    if (gtempl != NULL && ports == NULL)
    {
	vmessage("Warning: Template gate has no connections", ctx);
	/*  gtempl := nil;  */
    }
    if (maincell && ports != NULL)
    {
	vmessage("Port list ignored for top-level NTK file", ctx);
	strlist_empty(&ports);
    }
    nodecount = 0;
    strcpy(nodeprefix, "node");
    lastsignal = ctx->act->lastsignal;
    for (i = 0; i < lastsignal; i++)
    {
	if (ctx->act->signaltab[i].name != NULL &&
	    strlist_cifind(ports, ctx->act->signaltab[i].name) != NULL)
	    namenode(ctx->act->signaltab[i].np, ctx);
    }
    g = ctx->act->gbase[ctx->act->curpage - 1];
    while (g != NULL)
    {
	if (gateinbox(mybox, g))
	{
	    t = transbase;
	    while (t != NULL && strcicmp(t->name, g->kind->name) != 0)
		t = t->next;
	    if (t != NULL)
	    {
		tcount++;
		sprintf(STR3, "Transistor-#%ld", tcount);
		*(char **)((char **)(&g->temp)) = strdup(STR3);
		numpins = g->kind->numpins;
		for (i = 0; i < numpins; i++)
		    namenode(g->pin[i], ctx);
	    }
	}
	g = g->next;
    }
    c = cellbase;
    while (c != NULL)
    {
	namecellgates(c, ctx);
	c = c->next;
    }
    p = primbase;
    while (p != NULL)
    {
	nameprimgates(p, ctx);
	p = p->next;
    }
    g = ctx->act->gbase[ctx->act->curpage - 1];
    while (g != NULL)
    {
	if (gateinbox(mybox, g))
	{
	    ctx->act->actstrlist = NULL;
	    ctx->act->actflag = false;
	    (*ctx->act->hook2->send_gengate)(g, "CONSTPINS");
	    if (ctx->act->actstrlist != NULL || ctx->act->actflag)
	    {
		if ((char *)g->temp == NULL &&
		    strlist_find_r(orphans, g->kind->name) == NULL &&
		    strlist_find_r(ignored, g->kind->name) == NULL)
		    /*suppress "gate was ignored" message*/
		    l1 = strlist_add(&wignlist, g->kind->name);
		l1 = ctx->act->actstrlist;
		while (l1 != NULL)
		{
		    (*ctx->act->hook2->findpinnum)(g->kind, l1->s, &pnum);
		    if (pnum != 0)
		    {
			n = (log_nrec *)l1->value;
			namenode(n, ctx);
			*(char **)((char **)(&g->pin[pnum - 1]->temp)) =
				strdup((char *)n->temp);
		    }
		    l1 = l1->next;
		}
		strlist_empty(&ctx->act->actstrlist);
	    }
	}
	g = g->next;
    }
    if (gtempl == NULL)
	return;
    n = ctx->act->nbase;
    while (n != NULL)
    {
	if ((char *)n->temp != NULL &&
	    strlist_find_r(globals, (char *)n->temp) != NULL &&
	    strlist_cifind(ports, (char *)n->temp) == NULL)
	    l1 = strlist_append(&ports, (char *)n->temp);
	n = n->next;
    }
}


/*
 *---------------------------------------------------------------------
 * epilog --
 *---------------------------------------------------------------------
 */

static void
epilog(struct Log_logntk_proc_ctx *ctx)
{
    cellrec *c;
    transrec *t;
    primrec *p;
    log_nrec *n;
    log_grec *g;

    n = ctx->act->nbase;
    while (n != NULL)
    {
	strdispose((char **)((char **)(&n->temp)));
	n = n->next;
    }
    g = ctx->act->gbase[ctx->act->curpage - 1];
    while (g != NULL)
    {
	strdispose((char **)((char **)(&g->temp)));
	g = g->next;
    }
    c = cellbase;
    while (c != NULL)
    {
	strlist_empty(&c->port);
	c = c->next;
    }
    strlist_empty(&ports);
    strlist_empty(&globals);
    strlist_empty(&orphans);
    strlist_empty(&ignored);
    strlist_empty(&prims);
    strlist_empty(&trans);
    strlist_empty(&libdirs);
    strlist_empty(&filebase);
    strlist_empty(&filecellbase);
    strlist_empty(&notfoundlist);
    strlist_empty(&wignlist);
    while (cellbase != savecellbase)
    {
	c = cellbase->next;
	Free(cellbase);
	cellbase = c;
    }
    while (transbase != savetransbase)
    {
	t = transbase->next;
	Free(transbase);
	transbase = t;
    }
    while (primbase != saveprimbase)
    {
	p = primbase->next;
	Free(primbase);
	primbase = p;
    }
    globals = saveglobals;
    orphans = saveorphans;
    ignored = saveignored;
    prims = saveprims;
    trans = savetrans;
    libdirs = savelibdirs;
    topness = savetopness;
    john_L_mode = savejohn;
}


/*
 *---------------------------------------------------------------------
 * addbogusname --
 *---------------------------------------------------------------------
 */

static void
addbogusname(char *newcmd, char *newthing, struct Log_logntk_proc_ctx *ctx)
{
    log_lrec *l1;
    char cmd[256], args[256];
    char STR2[256];

    l1 = ctx->act->lbase[ctx->act->curpage - 1];
    while (l1 != NULL && !(commandlabel(l1, cmd, args) &&
			   strcicmp(cmd, newcmd) == 0 && *args == '('))
	l1 = l1->next;
    if (l1 == NULL)
    {
	sprintf(STR2, "<%s: (place %s here)>", newcmd, newthing);
	addlabel(STR2, ctx);
    }
}


/*
 *---------------------------------------------------------------------
 * mydefndirectory --
 *---------------------------------------------------------------------
 */

static na_strlist *
mydefndirectory(short pg, struct Log_logntk_proc_ctx *ctx)
{
    na_strlist *l1;

    l1 = defndirectory(pg);
    if (l1 != NULL)
	return l1;
    if (john_L_mode)
    {
	vmessage("No cell name!", ctx);
	addbogusname("name", "cell name", ctx);
    }
    else
	l1 = strlist_append(&l1, main_name);
    return l1;
}

/* Context shared by dologntk() and its nested helper functions */
struct dologntk_ctx
{
    struct Log_logntk_proc_ctx *outer;
    FILE *outf;
};

/* Context shared by readcells() and its nested helper functions */
struct readcells_ctx
{
    struct dologntk_ctx *outer;
    FILE *f2;
    char s[256], s2[256], name[256];
};

/*
 *---------------------------------------------------------------------
 * readcellfile --
 *---------------------------------------------------------------------
 */

static void
readcellfile(char *fn, struct readcells_ctx *ctx)
{
    na_strlist *l1;
    boolean done, copying;
    char *TEMP;

    if (strlist_find(filebase, fn) != NULL)
	return;
    l1 = strlist_add(&filebase, fn);
    fprintf(ctx->outer->outf, "| LOGNTK copying from file %s ;\n", fn);
    if (ctx->f2 != NULL)
	ctx->f2 = freopen(fn, "r", ctx->f2);
    else
	ctx->f2 = fopen(fn, "r");
    if (ctx->f2 == NULL)
	_EscIO(FileNotFound);
    done = false;
    copying = true;
    while (!P_eof(ctx->f2) && !done)
    {
	do
	{
	    fgets(ctx->s, 256, ctx->f2);
	    TEMP = (char *)strchr(ctx->s, '\n');
	    if (TEMP != NULL)
		*TEMP = 0;
	    if (*ctx->s == '|')
		fprintf(ctx->outer->outf, "|%s\n", ctx->s);
	} while (*ctx->s == '|');
	if (*ctx->s != 'c')
	{
	    done = true;
	    break;
	}
	strcpy(ctx->s2, ctx->s);
	getword(ctx->s2, ctx->name, ctx->outer->outer);
	getword(ctx->s2, ctx->name, ctx->outer->outer);
	if (strlist_find(filecellbase, ctx->name) == NULL)
	{
	    copying = true;
	    fprintf(ctx->outer->outf, "%s\n", ctx->s);
	    l1 = strlist_add(&filecellbase, ctx->name);
	}
	else
	    copying = false;
	do
	{
	    fgets(ctx->s, 256, ctx->f2);
	    TEMP = (char *)strchr(ctx->s, '\n');
	    if (TEMP != NULL)
		*TEMP = 0;
	    if (copying)
	    {
		if (*ctx->s == '|')
		    putc('|', ctx->outer->outf);
		fprintf(ctx->outer->outf, "%s\n", ctx->s);
	    }
	} while (strcmp(ctx->s, "."));
    }
}

/*
 *---------------------------------------------------------------------
 * readcells --
 *---------------------------------------------------------------------
 */

static void
readcells(struct dologntk_ctx *outer)
{
    struct readcells_ctx ctx;
    log_grec *g;
    cellrec *c;
    na_strlist *p, *l1;
    boolean found;
    char STR1[256];
    char STR2[256];
    char STR3[256];
    char STR4[256];
    char *TEMP;

    ctx.outer = outer;
    ctx.f2 = NULL;
    g = outer->outer->act->gbase[outer->outer->act->curpage - 1];
    while (g != NULL)
    {
	if (gateinbox(mybox, g))
	{
	    gateinstof(ctx.s, g);
	    c = cellbase;
	    while (c != NULL && strcicmp(c->name, ctx.s) != 0)
		c = c->next;
	    found = false;
	    if (c != NULL)
	    {
		if (c->loaded)
		    found = true;
		else
		{
		    if (tryreset(&ctx.f2, c->fname))
			found = true;
		    else
		    {
			sprintf(STR2, "Cell file %s not found", c->fname);
			message(STR2, outer->outer);
		    }
		}
	    }
	    if (!found && g != gtempl &&
		strlist_find_r(ignored, g->kind->name) == NULL &&
		strlist_find_r(orphans, g->kind->name) == NULL &&
		strlist_find_r(prims, g->kind->name) == NULL &&
		strlist_find(trans, g->kind->name) == NULL)
	    {
		newci_fixfname(ctx.s, "ntk", "");
		if (tryreset(&ctx.f2, ctx.s))
		    found = true;
		if (found)
		{
		    if (c != NULL)
		    {
			sprintf(STR2, "Using file %s instead of %s", ctx.s,
				c->fname);
			message(STR2, outer->outer);
			strcpy(c->fname, ctx.s);
		    }
		    else
		    {
			addcell(&c, gateinstof(STR1, g), gateinstof(STR3, g),
				ctx.s, outer->outer);
			namecellgates(c, outer->outer);
			sprintf(STR4, "<cell: %s>", gateinstof(STR1, g));
			addlabel(STR4, outer->outer);
		    }
		}
	    }
	    if (c != NULL && !found)
		outer->outer->errflag = true;
	    if (found && !c->loaded)
	    {
		autotop = true;
		c->loaded = true;
		found = false;
		while (!found && !P_eof(ctx.f2))
		{
		    fgets(ctx.s, 256, ctx.f2);
		    TEMP = (char *)strchr(ctx.s, '\n');
		    if (TEMP != NULL)
			*TEMP = 0;
		    if (*ctx.s != 'c')
			continue;
		    strcpy(ctx.s2, ctx.s);
		    strword(ctx.s2, ctx.name);
		    strword(ctx.s2, ctx.name);
		    if (strcicmp(ctx.name, c->cname) != 0)
			continue;
		    strcpy(c->cname, ctx.name);
		    do
		    {
			strword(ctx.s2, ctx.name);
			if (*ctx.name == '\0')
			{
			    do
			    {
				fgets(ctx.s2, 256, ctx.f2);
				TEMP = (char *)strchr(ctx.s2, '\n');
				if (TEMP != NULL)
				    *TEMP = 0;
			    } while (*ctx.s == '\0' || ctx.s[0] == '|');
			    strword(ctx.s2, ctx.name);
			}
			if (strcmp(ctx.name, ";"))
			{
			    p = strlist_append(&c->port, ctx.name);
			    if (strlist_find_r(globals, ctx.name) != NULL &&
				strlist_cifind(ports, ctx.name) == NULL)
				l1 = strlist_append(&ports, ctx.name);
			}
		    } while (strcmp(ctx.name, ";") && *ctx.name != '\0');
		    found = true;
		}
		if (ctx.f2 != NULL)
		    fclose(ctx.f2);
		ctx.f2 = NULL;
		if (found)
		    readcellfile(c->fname, &ctx);
	    }
	}
	g = g->next;
    }
    if (ctx.f2 != NULL)
	fclose(ctx.f2);
}

/* Context shared by writefile() and its nested helper functions */
struct writefile_ctx
{
    struct dologntk_ctx *outer;
    long linelen;
};

/*
 *---------------------------------------------------------------------
 * writeword --
 *---------------------------------------------------------------------
 */

static void
writeword(char *w, struct writefile_ctx *ctx)
{
    if (ctx->linelen + strlen(w) > 78)
    {
	fprintf(ctx->outer->outf, "\n  ");
	ctx->linelen = 2;
    }
    fprintf(ctx->outer->outf, " %s", w);
    ctx->linelen += strlen(w) + 1;
}

/*
 *---------------------------------------------------------------------
 * writefile --
 *---------------------------------------------------------------------
 */

static void
writefile(struct dologntk_ctx *outer)
{
    struct writefile_ctx ctx;
    log_grec *g;
    log_nrec *n;
    transrec *t;
    cellrec *c;
    primrec *p;
    na_strlist *havedone, *l1;
    char s[256], w[256], ginstname[256];
    log_nrec **portlist;
    long lastn, laste, lasts, lastw;
    short *pnumlist;
    boolean handled;
    long i, j;
    char STR1[256], STR2[256];
    char STR3[110];
    char STR4[112];
    long numpins;

    ctx.outer = outer;
    if (ports != NULL)
    {
	if (gtempl == NULL)
	{
	    l1 = ports;
	    while (l1 != NULL)
	    {
		g = outer->outer->act->gbase[outer->outer->act->curpage - 1];
		while (g != NULL &&
		       (g->sig == 0 || !gateinbox(mybox, g) ||
			strcicmp(outer->outer->act->signaltab[g->sig - 1].name,
				 l1->s) != 0))
		    g = g->next;
		if (g == NULL)
		{
		    sprintf(STR2,
			    "Warning: Port %s does not appear in the circuit",
			    l1->s);
		    vmessage(STR2, outer->outer);
		}
		l1 = l1->next;
	    }
	}
    }
    else
    {
	g = outer->outer->act->gbase[outer->outer->act->curpage - 1];
	while (g != NULL)
	{
	    if (gateinbox(mybox, g) && g->sig != 0)
	    {
		strcpy(w, outer->outer->act->signaltab[g->sig - 1].name);
		l1 = strlist_add(&ports, w);
	    }
	    g = g->next;
	}
	if (!maincell)
	{
	    strcpy(s, "<port:");
	    l1 = ports;
	    while (l1 != NULL)
	    {
		sprintf(STR2, " %s", l1->s);
		strsafeappend(s, STR2);
		l1 = l1->next;
	    }
	    strsafeappend(s, ">");
	    addlabel(s, outer->outer);
	}
    }
    if (!maincell)
    {
	putc('c', outer->outf);
	ctx.linelen = 1;
	writeword(cellname, &ctx);
	l1 = ports;
	while (l1 != NULL)
	{
	    writeword(l1->s, &ctx);
	    l1 = l1->next;
	}
	fprintf(outer->outf, " ;\n");
    }
    havedone = NULL;
    n = outer->outer->act->nbase;
    while (n != NULL)
    {
	if ((char *)n->temp != NULL &&
	    strlist_cifind(havedone, (char *)n->temp) == NULL &&
	    (maincell || strlist_cifind(ports, (char *)n->temp) == NULL))
	    l1 = strlist_add(&havedone, (char *)n->temp);
	n = n->next;
    }
    l1 = havedone;
    while (l1 != NULL)
    {
	if (strlist_find_r(globals, l1->s) != NULL)
	{
	    sprintf(STR1, "Warning: Global node %s is not a port", l1->s);
	    vmessage(STR1, outer->outer);
	}
	else
	    fprintf(outer->outf, "s %ld %s ;\n", default_size, l1->s);
	l1 = l1->next;
    }
    strlist_empty(&havedone);
    j = 0;
    g = outer->outer->act->gbase[outer->outer->act->curpage - 1];
    while (g != NULL)
    {
	if (gateinbox(mybox, g) &&
	    strlist_find_r(orphans, g->kind->name) != NULL)
	{
	    j++;
	    fprintf(outer->outf, "s %ld orphan%ld ;\n", default_size, j);
	}
	g = g->next;
    }
    g = outer->outer->act->gbase[outer->outer->act->curpage - 1];
    while (g != NULL)
    {
	if (gateinbox(mybox, g))
	{
	    gateinstof(ginstname, g);
	    handled = (strlist_find_r(orphans, g->kind->name) != NULL ||
		       strlist_find_r(ignored, g->kind->name) != NULL ||
		       g == gtempl);
	    t = transbase;
	    while (t != NULL && strcicmp(t->name, g->kind->name) != 0)
		t = t->next;
	    if (t != NULL && !handled)
	    {
		i = default_strength;
		if (t->strength > 0)
		    i = t->strength;
		else if (t->strength < 0)
		{
		    if (-t->strength <= g->kind->numattrs &&
			g->kind->attr[-t->strength - 1].dtype == 'I')
			i = g->attr[-t->strength - 1].i1;
		}
		if (g->kind->numpins == 3)
		{
		    fprintf(outer->outf, "%c %ld %s %s %s ;\n",
			    tolower(t->kind), i, (char *)g->pin[0]->temp,
			    (char *)g->pin[2]->temp, (char *)g->pin[1]->temp);
		    handled = true;
		}
		else
		{
		    fprintf(outer->outf, "%c %ld %s %s %s %s ;\n",
			    tolower(t->kind), i, (char *)g->pin[0]->temp,
			    (char *)g->pin[2]->temp, (char *)g->pin[1]->temp,
			    (char *)g->pin[3]->temp);
		    handled = true;
		}
		handled = true;
	    }
	    c = cellbase;
	    while (c != NULL && strcicmp(c->name, ginstname) != 0)
		c = c->next;
	    if (c != NULL && !handled)
	    {
		putc('h', outer->outf);
		ctx.linelen = 1;
		writeword(c->cname, &ctx);
		writeword((char *)g->temp, &ctx);
		portlist = (log_nrec **)Malloc(g->kind->numpins *
					       sizeof(log_nrec *));
		pnumlist = NULL;
		examinetemplate(g, portlist, (long)g->kind->numpins,
				isgenericinstgate(g), &pnumlist, &lastn, &laste,
				&lasts, &lastw);
		l1 = c->port;
		i = 0;
		while (l1 != NULL)
		{
		    if (strlist_find_r(globals, l1->s) == NULL)
		    {
			i++;
			if (i <= lastw)
			{
			    if ((char *)portlist[i - 1]->temp == NULL)
			    {
				sprintf(STR1,
					"Internal error: node on %s was never "
					"named",
					(char *)g->temp);
				emessage(STR1, outer->outer);
			    }
			    else
				writeword((char *)portlist[i - 1]->temp, &ctx);
			}
		    }
		    else
		    {
			j = 1;
			while (j <= outer->outer->act->lastsignal &&
			       (outer->outer->act->signaltab[j - 1].name ==
					NULL ||
				strcicmp(outer->outer->act->signaltab[j - 1]
						 .name,
					 l1->s) != 0))
			    j++;
			if (j <= outer->outer->act->lastsignal &&
			    (char *)outer->outer->act->signaltab[j - 1]
					    .np->temp != NULL)
			    writeword(
				    (char *)outer->outer->act->signaltab[j - 1]
					    .np->temp,
				    &ctx);
			else
			    writeword(l1->s, &ctx);
			if (strlist_cifind(ports, l1->s) == NULL)
			{
			    sprintf(STR2,
				    "Global signal %s is missing from the port "
				    "list",
				    l1->s);
			    emessage(STR2, outer->outer);
			}
		    }
		    l1 = l1->next;
		}
		Free(portlist);
		Free(pnumlist);
		fprintf(outer->outf, " ;\n");
		if (!c->complain1 && i != lastw)
		{
		    if (isinstgate(g))
		    {
			if (i > lastw)
			{
			    sprintf(STR3, "Too few connections in cell %s",
				    c->cname);
			    emessage(STR3, outer->outer);
			}
			else
			{
			    sprintf(STR4, "Too many connections in cell %s",
				    c->cname);
			    emessage(STR4, outer->outer);
			}
		    }
		    else
		    {
			c->complain1 = true;
			if (i > lastw)
			{
			    sprintf(STR4, "More ports than pins in cell %s",
				    c->cname);
			    emessage(STR4, outer->outer);
			}
			else
			{
			    sprintf(STR4, "More pins than ports in cell %s",
				    c->cname);
			    emessage(STR4, outer->outer);
			}
		    }
		}
		handled = true;
	    }
	    p = primbase;
	    while (p != NULL && !re_compare(g->kind->name, p->name))
		p = p->next;
	    if (p != NULL && !handled)
	    {
		strcpy(s, g->kind->name);
		if (*p->cname != '\0')
		{
		    i = 1;
		    re_replace(s, p->name, p->cname, &i, &j);
		}
		putc('h', outer->outf);
		ctx.linelen = 1;
		writeword(s, &ctx);
		writeword((char *)g->temp, &ctx);
		numpins = g->kind->numpins;
		for (i = 0; i < numpins; i++)
		    writeword((char *)g->pin[i]->temp, &ctx);
		fprintf(outer->outf, " ;\n");
		handled = true;
	    }
	    outer->outer->act->actfile = &outer->outf;
	    outer->outer->act->actstrlist = globals;
	    outer->outer->act->actflag = handled;
	    (*outer->outer->act->hook2->send_gengate)(g, "LOGNTK");
	    if (outer->outer->act->actflag)
		handled = true;
	    if (!handled && strlist_find(wignlist, ginstname) == NULL)
	    {
		l1 = strlist_add(&wignlist, ginstname);
		sprintf(STR1, "Warning: Gate %s was ignored", ginstname);
		vmessage(STR1, outer->outer);
	    }
	}
	g = g->next;
    }
    if (!(topness == top_yes || topness == top_maybe && autotop) || maincell)
	return;
    fprintf(outer->outf, ".\n");
    i = 0;
    l1 = ports;
    while (l1 != NULL)
    {
	i++;
	fprintf(outer->outf, "s %ld %s #%ld ;\n", default_size, l1->s, i);
	l1 = l1->next;
    }
    fprintf(outer->outf, "h %s %s", cellname, cellname);
    l1 = ports;
    while (l1 != NULL)
    {
	fprintf(outer->outf, " %s", l1->s);
	l1 = l1->next;
    }
    fprintf(outer->outf, " ;\n");
}

/*
 *---------------------------------------------------------------------
 * showports --
 *---------------------------------------------------------------------
 */

static void
showports(struct dologntk_ctx *ctx)
{
    char buf[256];
    na_strlist *l1;
    char STR1[256];

    strcpy(buf, "Using port list:");
    l1 = ports;
    while (l1 != NULL)
    {
	sprintf(STR1, " %s", l1->s);
	strsafeappend(buf, STR1);
	l1 = l1->next;
    }
    vmessage(buf, ctx->outer);
}


/*
 *---------------------------------------------------------------------
 * dologntk --
 *---------------------------------------------------------------------
 */

static void
dologntk(char *args_, struct Log_logntk_proc_ctx *outer)
{
    struct dologntk_ctx ctx;
    char args[256];
    na_strlist *l1, *defndir, *argslist;
    log_nrec *n1; /*pointer to "node" record*/
    log_grec *g1; /*pointer to "gate instance" record*/
    log_krec *k1; /*pointer to "gate kind" record*/
    char STR1[256], STR2[256];
    char STR3[256];

    ctx.outer = outer;
    strcpy(args, args_);
    ctx.outf = NULL;
    argslist = NULL;
    readstrlistr(args, &argslist, true, outer);
    defndir = mydefndirectory((int)outer->act->curpage, outer);
    while (defndir != NULL)
    {
	l1 = strlist_find_r(argslist, defndir->s);
	if (argslist == NULL || l1 != NULL)
	{
	    if (l1 != NULL)
		strdispose((char **)((char **)(&l1->value)));
	    prolog(defndir->s, (log_brec *)defndir->value, outer);
	    autotop = false;
	    if (*filename == '\0' && strcmp(cellname, main_name))
	    {
		sprintf(filename, "%s.ntk", cellname);
		sprintf(STR2, "<file: %s>", filename);
		addlabel(STR2, outer);
	    }
	    if (*filename == '\0' || filename[0] == '(')
	    {
		if (!strcmp(cellname, main_name))
		{
		    emessage("No cell or file name!", outer);
		    vmessage("To create a top-level NTK file, fill in the "
			     "<file> command below;",
			     outer);
		    vmessage("To create an NTK cell, make a label of the form: "
			     " \"cellname\"",
			     outer);
		    vmessage("   (If you delete the <file> label, LOGNTK will "
			     "use cellname.NTK)",
			     outer);
		    addbogusname("file", "file name", outer);
		}
		else
		{
		    sprintf(STR1,
			    "Please fill in the <file> label, or delete it to "
			    "use the default of %s.ntk",
			    cellname);
		    vmessage(STR1, outer);
		}
	    }
	    else if (strciends(filename, ".LGF"))
		emessage("Output file should be .NTK, not .LGF", outer);
	    else
	    {
		newci_fixfname(filename, "ntk", "");
		if (maincell)
		{
		    sprintf(STR1, "Writing top-level file %s", filename);
		    vmessage(STR1, outer);
		}
		else
		{
		    sprintf(STR1, "Writing cell %s to file %s", cellname,
			    filename);
		    vmessage(STR1, outer);
		}
		if (ctx.outf != NULL)
		    ctx.outf = freopen(filename, "w", ctx.outf);
		else
		    ctx.outf = fopen(filename, "w");
		if (ctx.outf == NULL)
		    _EscIO(FileNotFound);
		readcells(&ctx);
		if (gtempl != NULL)
		    showports(&ctx);
		fprintf(ctx.outf, "| LOGNTK output to file %s on %s ;\n",
			filename, strdate(STR3, ""));
		writefile(&ctx);
		if (outer->errflag)
		{
		    vmessage("Warning: Output file may be bad or incomplete",
			     outer);
		    fprintf(ctx.outf, "| LOGNTK errors occurred while writing "
				      "this file ;\n");
		    outer->errflag = false;
		}
		fprintf(ctx.outf, ".\n");
		if (ctx.outf != NULL)
		    fclose(ctx.outf);
		ctx.outf = NULL;
		vmessage("Done.", outer);
	    }
	    epilog(outer);
	}
	strlist_delete(&defndir, defndir);
    }
    l1 = argslist;
    while (l1 != NULL)
    {
	if ((char *)l1->value != NULL)
	{
	    sprintf(STR2, "Unable to find cell %s", (char *)l1->value);
	    message(STR2, outer);
	    strdispose((char **)((char **)(&l1->value)));
	}
	l1 = l1->next;
    }
    strlist_empty(&argslist);
    if (ctx.outf != NULL)
	fclose(ctx.outf);
}


/*
 *---------------------------------------------------------------------
 * probecommand --
 *---------------------------------------------------------------------
 */

static void
probecommand(struct Log_logntk_proc_ctx *ctx)
{
    na_strlist *defndir, *l1, *curdef;
    boolean exitflag, boxed;
    char buf[256], obuf[256], temp[256];
    log_grec *probegate, *redgate, *g;
    log_nrec *probenode, *rednode;
    log_brec *curbox;
    long i, xpos, ypos, numpins;

    (*ctx->act->hook.clearfunc)();
    defndir = mydefndirectory((int)ctx->act->curpage, ctx);
    curdef = NULL;
    curbox = NULL;
    if (defndir != NULL)
    {
	boxed = (defndir->value != NULL);
	if (!boxed)
	{
	    curdef = defndir;
	    prolog(curdef->s, NULL, ctx);
	}
	(*ctx->act->hook.beginbottom)();
	m_alpha_on();
	printf("Move to a gate/node to see its name; press left button to "
	       "finish.\n");
	nc_getXY(&xpos, &ypos);
	exitflag = true;
	*buf = '\0';
	redgate = NULL;
	rednode = NULL;
	do
	{
	    (*ctx->act->hook.pass)();
	    (*ctx->act->hook.pen)();
	    (*ctx->act->hook.trykbd)();
	    if (!strcmp(ctx->act->func, "REFR"))
	    {
		redgate = NULL;
		rednode = NULL;
		(*ctx->act->hook.scroll)();
	    }
	    m_alpha_on();
	    probegate = NULL;
	    probenode = NULL;
	    if (ctx->act->t.near_)
	    {
		if (curdef == NULL ||
		    !pointinbox(curbox, ctx->act->gridx, ctx->act->gridy))
		{
		    if (curdef != NULL)
			epilog(ctx);
		    l1 = defndir;
		    while (l1 != NULL &&
			   !pointinbox((log_brec *)l1->value, ctx->act->gridx,
				       ctx->act->gridy))
			l1 = l1->next;
		    curdef = l1;
		    if (curdef != NULL)
		    {
			curbox = (log_brec *)curdef->value;
			prolog(curdef->s, curbox, ctx);
		    }
		    else
			curbox = NULL;
		}
		if (curdef != NULL)
		{
		    (*ctx->act->hook.findobject)(ctx->act->gridx,
						 ctx->act->gridy);
		    (*ctx->act->hook.findwire)(ctx->act->gridx,
					       ctx->act->gridy);
		    if (ctx->act->nearhw != NULL)
		    {
			probenode = ctx->act->nearhw->node;
		    }
		    else if (ctx->act->nearvw != NULL)
		    {
			probenode = ctx->act->nearvw->node;
		    }
		    if (ctx->act->neargate != NULL)
		    {
			probegate = ctx->act->neargate;
		    }
		    g = ctx->act->gbase[ctx->act->curpage - 1];
		    while (g != NULL && probenode == NULL)
		    {
			if (gateinbox(mybox, g))
			{
			    numpins = g->kind->numpins;
			    for (i = 0; i < numpins; i++)
			    {
				if (g->pinpos[i].x == ctx->act->gridx &&
				    g->pinpos[i].y == ctx->act->gridy)
				{
				    probenode = g->pin[i];
				}
			    }
			}
			g = g->next;
		    }
		}
	    }
	    if (probegate != redgate)
	    {
		(*ctx->act->hook.clip)();
		if (redgate != NULL)
		    (*ctx->act->hook.drawgate)(redgate);
		if (probegate != NULL)
		    (*ctx->act->hook.gdrawgate)(probegate->x, probegate->y,
						probegate->g, identifycolor);
		(*ctx->act->hook.noclip)();
		redgate = probegate;
	    }
	    if (probenode != rednode)
	    {
		(*ctx->act->hook.clip)();
		if (rednode != NULL)
		    (*ctx->act->hook.drawnode)(rednode, -1);
		if (probenode != NULL)
		    (*ctx->act->hook.drawnode)(probenode, identifycolor);
		(*ctx->act->hook.noclip)();
		rednode = probenode;
	    }
	    strcpy(obuf, buf);
	    if (curdef == NULL)
		strcpy(buf, "(not in a definition)                             "
			    "                            ");
	    else
	    {
		strcpy(buf, "Gate:                                   Node:     "
			    "                            ");
		strcpy(temp, "---");
		if (probegate != NULL)
		{
		    if ((char *)probegate->temp == NULL)
		    {
			if (probegate == gtempl)
			    strcpy(temp, "(template)");
			else
			    strcpy(temp, "(unnamed)");
		    }
		    else
			strcpy(temp, (char *)(probegate->temp));
		}
		if (strlen(temp) > 30)
		    temp[30] = '\0';
		strmove(strlen(temp), temp, 1, buf, 7);
		strcpy(temp, "---");
		if (probenode != NULL)
		{
		    if ((char *)probenode->temp == NULL)
			strcpy(temp, "(unnamed)");
		    else
			strcpy(temp, (char *)(probenode->temp));
		}
		if (strlen(temp) > 30)
		    temp[30] = '\0';
		strmove(strlen(temp), temp, 1, buf, 47);
	    }
	    if (strcmp(buf, obuf))
	    {
		nc_gotoXY((int)xpos, (int)ypos);
		fputs(buf, stdout);
	    }
	} while (!(*ctx->act->func != '\0' || ctx->act->t.dn));
	(*ctx->act->hook.endbottom)();
	if (curdef != NULL)
	    epilog(ctx);
    }
    strlist_empty(&defndir);
}


/*
 *---------------------------------------------------------------------
 * identifycommand --
 *---------------------------------------------------------------------
 */

static void
identifycommand(char *args_, struct Log_logntk_proc_ctx *ctx)
{
    char args[256];
    na_strlist *defndir, *arglist, *argl;
    char buf[256];
    log_grec *g;
    log_nrec *n;
    boolean first;
    char STR1[256];

    strcpy(args, args_);
    (*ctx->act->hook.clearfunc)();
    defndir = mydefndirectory((int)ctx->act->curpage, ctx);
    first = true;
    arglist = NULL;
    do
    {
	getword(args, buf, ctx);
	if (*buf != '\0')
	    argl = strlist_append(&arglist, buf);
    } while (*buf != '\0');
    while (defndir != NULL)
    {
	prolog(defndir->s, (log_brec *)defndir->value, ctx);
	argl = arglist;
	while (argl != NULL)
	{
	    strcpy(buf, argl->s);
	    g = ctx->act->gbase[ctx->act->curpage - 1];
	    while (g != NULL &&
		   (!gateinbox(mybox, g) || (char *)g->temp == NULL ||
		    strcicmp((char *)g->temp, buf) != 0))
		g = g->next;
	    if (g != NULL)
	    {
		sprintf(STR1, "Identifying gate %s", (char *)g->temp);
		vmessage(STR1, ctx);
		argl->value = (na_long)1;
		(*ctx->act->hook.clip)();
		(*ctx->act->hook.gdrawgate)(g->x, g->y, g->g, identifycolor);
		(*ctx->act->hook.noclip)();
	    }
	    else
	    {
		n = ctx->act->nbase;
		while (n != NULL && ((char *)n->temp == NULL ||
				     strcicmp((char *)n->temp, buf) != 0))
		    n = n->next;
		if (n != NULL)
		{
		    sprintf(STR1, "Identifying node %s", (char *)n->temp);
		    vmessage(STR1, ctx);
		    argl->value = (na_long)1;
		    (*ctx->act->hook.clip)();
		    (*ctx->act->hook.drawnode)(n, identifycolor);
		    (*ctx->act->hook.noclip)();
		}
	    }
	    argl = argl->next;
	}
	epilog(ctx);
	first = false;
	strlist_delete(&defndir, defndir);
    }
    while (arglist != NULL)
    {
	if ((long)arglist->value == 0)
	{
	    sprintf(STR1, "No nodes or gates called %s", arglist->s);
	    message(STR1, ctx);
	}
	strlist_delete(&arglist, arglist);
    }
}


/*
 *---------------------------------------------------------------------
 * Log_logntk_proc --
 *---------------------------------------------------------------------
 */

void
Log_logntk_proc(log_action *act_)
{
    struct Log_logntk_proc_ctx ctx;
    long esc, ior;
    log_action *act;
    char STR1[256];


    ctx.act = act_;
    act = ctx.act;
    switch (act->action)
    {
	case act_init:
	    act->acttool->ready = true; /*yes, I am here*/
	    act->acttool->keep = true;  /*initialize me permanently*/
	    strcpy(act->acttool->shortname, "LOGNTK"); /*this is my brief name*/
	    if (*act->acttool->comment == '\0')        /*this is my long name*/
		strcpy(act->acttool->comment, "LOG-to-NTK converter");
	    filename = (char *)Malloc(256);
	    *filename = '\0';
	    cellname = (char *)Malloc(256);
	    *cellname = '\0';
	    ports = NULL;
	    globals = NULL;
	    orphans = NULL;
	    ignored = NULL;
	    prims = NULL;
	    trans = NULL;
	    libdirs = NULL;
	    transbase = NULL;
	    cellbase = NULL;
	    primbase = NULL;
	    default_size = 1;
	    default_strength = 2;
	    /* topness := top_maybe; */
	    topness = top_yes;
	    john_L_mode = false;
	    hier_init(ctx.act);
	    break;

	case act_color:
	    (*act->hook.getcolor)("IDENTIFY", &identifycolor, log_red);
	    break;

	case act_cnf:
	    docommand(act->func, act->funcarg, true, &ctx);
	    (*act->hook.clearfunc)();
	    break;

	case act_func: /*ignore actions we don't care about*/
	    if (!strcmp(act->func, "LOGNTK"))
	    {
		ctx.errflag = false;
		m_graphics_on();
		TRY(try1);
		    dologntk(act->funcarg, &ctx);
		RECOVER(try1);
		    if (P_escapecode == -20)
			_Escape(P_escapecode);
		    if (P_escapecode != 1)
		    {
			esc = P_escapecode;
			ior = P_ioresult;
			(*act->hook.beginerror)();
			puts(_ShowEscape(STR1, esc, ior,
					 "Error during LOGNTK"));
			(*act->hook.enderror)();
		    }
		ENDTRY(try1);
		(*act->hook.clearfunc)();
	    }
	    else if (!strcmp(act->func, "IDENTIFY"))
	    {
		ctx.errflag = false;
		if (*act->funcarg == '\0')
		    probecommand(&ctx);
		else
		    identifycommand(act->funcarg, &ctx);
	    }
	    else if (!strcmp(act->func, "LOGNTK:"))
	    {
		ctx.errflag = false;
		docommand("", act->funcarg, true, &ctx);
		(*act->hook.clearfunc)();
	    }
	    break;
    }

    /*else let someone else handle it*/
}


/* End. */
