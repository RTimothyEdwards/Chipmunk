
/* logspc.c -- logntk.c modified by Harold Levy to write spice3e2 decks */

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


/*
Version		Date	Description
^^^^^^^		^^^^	^^^^^^^^^^^
0.1 beta	3/25/92 Modified logntk.c to write spice3e2 decks.

0.2 beta	4/30/92 Added the "NBULK" and "PBULK" commands to define the
			implicit 4th terminal for 3-terminal devices, and added
			the "CHLEN" command to define the default channel length
			for 3-terminal transistors.  Also fixed the pfet6 wrong
			N_Ratio bug, and reset the x_ctr to 1 before writing
			out the instance of the main cell.

0.3 beta	5/06/92	Added support for spicy line continuations with "+".

0.4 beta	6/19/92 Re-coded the "spice_strword" routine:
			* Read/write "+" at column #1
			* Use ascii 0 and 10 for end-of-line marks with fgets

0.5 beta       11/18/92 Added vdiff support via gate class 'v'.

0.6 beta        7/20/93 Implemented Tobi Delbruck's idea:  add new gate classes
			'f' & 'g' for appending nBulk & pBulk, respectively,
			to primitive subcircuit pin-outs.

0.7 beta	9/25/93 Added support for general devices and configuration
			labeling schemes via the "strength" parameter for the
			"TRANS" command. The "strength" is now treated as an
			ASCII code for the SPICE device type.

0.8 beta	9/29/93 Finally some #include-esque action via "PRE" and "POST"
			commands.  These search . and "libdirs" for their file
			name arguments.

0.9 beta       10/18/93 Changed the PRE/POST scheme so that inclusions get
			filtered-out when subordinate spice files are included
			hierarchically.

1.0 beta       11/01/93 Switched diode terminals and fet source & drain
			terminals in spice output.
*/

/* Spice Globals */

#define LOGSPC_VERSION "1.0 Beta"

long m_ctr, x_ctr; /* spice counters */
long r_ctr, c_ctr;
long npn_ctr, pnp_ctr, d_ctr;
long i_ctr, v_ctr, s_ctr[26];

#define DEFAULT_NBULK "Vdd" /* bulk nodes for 3-terminal devices */
char nBulk[82];

#define DEFAULT_PBULK "Gnd"
char pBulk[82];

#define DEFAULT_L 1.0 /* channel length for 3-terminal     */
double default_L;     /* devices, in microns               */

#define DEFAULT_LAMBDA 1.0 /* lambda for FET7 series            */
double lambda;             /*          in microns               */

char pre_file[256] = "", post_file[256] = ""; /* for #include-esque stuff */

#define N_W 15       /* spc */
#define N_L 16       /* spc */
#define N_Number 22  /* spc */
#define N_Ratio 12   /* fets 4 and 5 */
#define N_Ratio_6 15 /* fet6 */
#define N_Res 1      /* resfloat */
#define N_Cap 1      /* capfloat */

#define N_VRes 2
#define N_Type 3 /* vdiff */
#define N_Dc 4
#define N_pVinit 5
#define N_pVpulse 6
#define N_pDelay 7
#define N_pRise 8
#define N_pFall 9
#define N_pWidth 10
#define N_pPeriod 11
#define N_pRDelay 12
#define N_sOffset 13
#define N_sAmp 14
#define N_sFreq 15
#define N_sPhase 16
#define N_sDelay 17

#define N_pIinit 5
#define N_pIpulse 6

/* End Of Spice Globals */


#include <p2c/p2c.h>

#include "spc.h"

extern double AnaVdd;

char *my_strdup(char *s);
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


/* Context shared by Log_logspc_proc() and its nested helper functions */
struct Log_logspc_proc_ctx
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
message(char *s_, struct Log_logspc_proc_ctx *ctx)
{
    char s[256];
    char STR1[256];

    strcpy(s, s_);
    sprintf(STR1, "LOGSPC:  %s", s);
    (*ctx->act->hook.message)(STR1);
}


/*
 *---------------------------------------------------------------------
 * emessage --
 *---------------------------------------------------------------------
 */

static void
emessage(char *s_, struct Log_logspc_proc_ctx *ctx)
{
    char s[256];
    char STR1[256];

    strcpy(s, s_);
    sprintf(STR1, "LOGSPC:  %s", s);
    (*ctx->act->hook.message)(STR1);
    ctx->errflag = true;
}


/*
 *---------------------------------------------------------------------
 * vmessage --
 *---------------------------------------------------------------------
 */

static void
vmessage(char *s_, struct Log_logspc_proc_ctx *ctx)
{
    char s[256];
    char STR1[256];

    strcpy(s, s_);
    sprintf(STR1, "LOGSPC:  %s", s);
    (*ctx->act->hook.vmessage)(STR1);
}


/*
 *---------------------------------------------------------------------
 * addlabel --
 *---------------------------------------------------------------------
 */

static void
addlabel(char *s_, struct Log_logspc_proc_ctx *ctx)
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
getword(char *buf, char *w, struct Log_logspc_proc_ctx *ctx)
{
    (*ctx->act->hook.getword)(buf, w); /*converts to upper case*/
}


/*
 *---------------------------------------------------------------------
 * spice_strword --
 *---------------------------------------------------------------------
 */

static void
spice_strword(register char *s, register char *word, FILE *filePtr)
{
    register char *s1 = s;
    register char *s2 = s;
    long curPos;

    while (isspace(*s1)) /* skip leading spaces */
	s1++;

    while (*s1 && !isspace(*s1))
	*word++ = *s1++; /* word[] = s1[], then advance both pointers */
    *word = 0;           /* terminate word string */

    /* *s1 will typically be 0 at the end of non-continuation lines, and 10 at
       the ends of continuation lines. */
    if ((*s1 == 0) || (*s1 == 10)) /* check for line continuation */
    {
	curPos = ftell(filePtr);
	(void)fgets(s1, 256, filePtr);
	if (*s1 == '+')
	    s1++;
	else
	{
	    (void)fseek(filePtr, curPos, 0);
	    *s1 = 0;
	}
    }

    while (isspace(*s1)) /* advance to next word(s) */
	s1++;

    while (*s1)
	*s++ = *s1++; /* s[] = s1[], then advance both pointers */
    *s = 0;           /* terminate theRest (s) string */
}


/*
 *---------------------------------------------------------------------
 * getint --
 *---------------------------------------------------------------------
 */

static void
getint(char *buf, long *i, long def, struct Log_logspc_proc_ctx *ctx)
{
    (*ctx->act->hook.getint)(buf, i, def);
}


/*
 *---------------------------------------------------------------------
 * readstrlist --
 *---------------------------------------------------------------------
 */

static void
readstrlist(char *buf, na_strlist **l1, struct Log_logspc_proc_ctx *ctx)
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
readstrlista(char *buf, na_strlist **l1, struct Log_logspc_proc_ctx *ctx)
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
	     struct Log_logspc_proc_ctx *ctx)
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
	struct Log_logspc_proc_ctx *ctx)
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
	  struct Log_logspc_proc_ctx *ctx)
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
	message("Ignoring ntk-esque SIZE command", ctx);
	return;
    }
    if (!strcmp(buf1, "STRENGTH"))
    {
	getint(buf, &default_strength, default_strength, ctx);
	message("Ignoring ntk-esque STRENGTH command", ctx);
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
	newci_fixfname(buf3, "spc", "");
	addcell(&c1, buf1, buf2, buf3, ctx);
	return;
    }
    if (!strcmp(buf1, "NBULK"))
    {
	getword(buf, buf1, ctx);
	if ((strlen(buf1) > 0) && (strlen(buf1) < 82))
	    strcpy(nBulk, buf1);
	else
	{
	    message("String length error in NBULK command", ctx);
	    strcpy(nBulk, DEFAULT_NBULK);
	}
	return;
    }
    if (!strcmp(buf1, "PBULK"))
    {
	getword(buf, buf1, ctx);
	if ((strlen(buf1) > 0) && (strlen(buf1) < 82))
	    strcpy(pBulk, buf1);
	else
	{
	    message("String length error in PBULK command", ctx);
	    strcpy(pBulk, DEFAULT_PBULK);
	}
	return;
    }
    if (!strcmp(buf1, "CHLEN"))
    {
	getword(buf, buf1, ctx);
	if ((sscanf(buf1, "%lf", &default_L) <= 0) || (default_L <= 0.0))
	{
	    message("Syntax or value error in CHLEN command", ctx);
	    default_L = DEFAULT_L;
	}
	return;
    }
    if (!strcmp(buf1, "LAMBDA"))
    {
	getword(buf, buf1, ctx);
	if ((sscanf(buf1, "%lf", &lambda) <= 0) || (lambda <= 0.0))
	{
	    message("Syntax or value error in LAMBDA command", ctx);
	    lambda = DEFAULT_LAMBDA;
	}
	return;
    }
    if (!strcmp(buf1, "PRE"))
    {
	/*getword(buf, buf1, LINK);*/
	strcpy(pre_file, buf);
	return;
    }
    if (!strcmp(buf1, "POST"))
    {
	/*getword(buf, buf1, LINK);*/
	strcpy(post_file, buf);
	return;
    }
    if (!strcmp(buf1, "TRANS"))
    {
	getword(buf, buf1, ctx);
	getword(buf, buf2, ctx);
	getword(buf, buf3, ctx); /* new in 0.7 */
	if (strlen(buf2) != 1 ||
	    buf2[0] != 'D' && buf2[0] != 'P' && buf2[0] != 'N' &&
		    buf2[0] != 'X' && buf2[0] != 'Y' && buf2[0] != 'Z' &&
		    buf2[0] != 'R' && buf2[0] != 'C' && buf2[0] != 'I' &&
		    buf2[0] != 'J' && buf2[0] != 'K' && buf2[0] != 'L' &&
		    buf2[0] != 'A' && buf2[0] != 'B' && buf2[0] != 'E' &&
		    buf2[0] != 'V' && buf2[0] != 'F' && buf2[0] != 'G' &&
		    buf2[0] != 'S' && buf2[0] != 'H')
	{
	    message("Syntax error in TRANS command", ctx);
	    return;
	}
	t1 = (transrec *)Malloc(sizeof(transrec));
	strcpy(t1->name, buf1);
	t1->kind = buf2[0];
	/*
    getint(buf, &i, 0L, LINK);
    t1->strength = i;
*/
	t1->strength = buf3[0];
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
namenode(log_nrec *n, struct Log_logspc_proc_ctx *ctx)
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
trynamegate(log_grec *g, struct Log_logspc_proc_ctx *ctx)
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
namecellgates(cellrec *c, struct Log_logspc_proc_ctx *ctx)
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
nameprimgates(primrec *p, struct Log_logspc_proc_ctx *ctx)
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
prolog(char *args_, log_brec *bp, struct Log_logspc_proc_ctx *ctx)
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
	vmessage("Port list ignored for top-level SPC file", ctx);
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
epilog(struct Log_logspc_proc_ctx *ctx)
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
addbogusname(char *newcmd, char *newthing, struct Log_logspc_proc_ctx *ctx)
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
mydefndirectory(short pg, struct Log_logspc_proc_ctx *ctx)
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


/* Context shared by dologspc() and its nested helper functions */
struct dologspc_ctx
{
    struct Log_logspc_proc_ctx *outer;
    FILE *outf;
};


/* Context shared by readcells() and its nested helper functions */
struct readcells_ctx
{
    struct dologspc_ctx *outer;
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
    boolean done, copying, prewarp;
    char *TEMP;
    char spcstring[256], spcword[256], endsubckt[256];

    if (strlist_find(filebase, fn) != NULL)
	return;
    l1 = strlist_add(&filebase, fn);
    fprintf(ctx->outer->outf, "* LOGSPC copying from file %s\n\n", fn);
    if (ctx->f2 != NULL)
	ctx->f2 = freopen(fn, "r", ctx->f2);
    else
	ctx->f2 = fopen(fn, "r");
    if (ctx->f2 == NULL)
	_EscIO(FileNotFound);
    done = false;
    copying = true;
    prewarp = false;
    while (!P_eof(ctx->f2) && !done)
    {
	do
	{
	    fgets(ctx->s, 256, ctx->f2);
	    TEMP = (char *)strchr(ctx->s, '\n');
	    if (TEMP != NULL)
		*TEMP = 0;
	    if ((!prewarp) && (*ctx->s == '*'))
	    {
		strcpy(spcstring, ctx->s);
		strword(spcstring, spcword);   /* '*' */
		strword(spcstring, spcword);   /* "LOGSPC" */
		strword(spcstring, endsubckt); /* "Version" */
		if ((!strcmp(spcword, "LOGSPC")) &&
		    (!strcmp(endsubckt, "Version")))
		    prewarp = true;
	    }
	    if (prewarp)
	    {
		if (*ctx->s == '*') /*  '*' was '|'  */
		    fprintf(ctx->outer->outf, "*%s\n",
			    ctx->s); /*  "*" was "|"  */
		else if (*ctx->s == '\0')
		    fprintf(ctx->outer->outf, "\n");
	    }
	} while (!prewarp || *ctx->s == '*' ||
		 *ctx->s == '\0'); /* '*' was '|' */

	strcpy(spcstring, ctx->s);
	strword(spcstring, spcword); /* ".SUBCKT" */
	strword(spcstring, spcword); /* subckt name */
	strcpy(endsubckt, ".ENDS ");
	strcat(endsubckt, spcword);

	if (*ctx->s != '.')
	{ /*  '.' was 'c'  */
	    done = true;
	    break;
	}
	strcpy(ctx->s2, ctx->s);
	getword(ctx->s2, ctx->name, ctx->outer->outer); /* .SUBCKT */
	getword(ctx->s2, ctx->name,
		ctx->outer->outer); /* subckt name in caps */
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
		if (*ctx->s == '*') /*  '*' was '|'  */
		    putc('*', ctx->outer->outf);
		fprintf(ctx->outer->outf, "%s\n", ctx->s);
	    }
	} while (strcmp(ctx->s, endsubckt));
    }
}


/*
 *---------------------------------------------------------------------
 * readcells --
 *---------------------------------------------------------------------
 */

static void
readcells(struct dologspc_ctx *outer)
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
		newci_fixfname(ctx.s, "spc", "");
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
		    if (strncmp(ctx.s, ".SUBCKT",
				7)) /* if not a header line, skip */
			continue;
		    strcpy(ctx.s2, ctx.s);
		    spice_strword(ctx.s2, ctx.name, ctx.f2);
		    spice_strword(ctx.s2, ctx.name, ctx.f2);
		    /* now ctx.s2 contains only the ports, and ctx.name contains only the
            cell name */
		    if (strcicmp(ctx.name, c->cname) != 0)
			continue;
		    strcpy(c->cname, ctx.name);
		    do
		    {
			spice_strword(ctx.s2, ctx.name, ctx.f2);
			/* now ctx.s2 contains the ports minus the left one, and ctx.name
            contains the left one */
			if (*ctx.name == '\0')
			{
			    /* if this is true, we're at the end of the .SUBCKT port list,
	        so we advance to the end of the ntk file, and not neccessarily
		the spc file, so we need to modify this code */
			    do
			    {
				fgets(ctx.s2, 256,
				      ctx.f2); /* ctx.s2 will be terminated by \n\0 */
				TEMP = (char *)strchr(ctx.s2, '\n');
				if (TEMP != NULL)
				    *TEMP = 0;
			    } while (strncmp(ctx.s2, "* LOGSPC end",
					     12)); /* used to be .END */

			    strcpy(STR1, ctx.s2);

			    spice_strword(ctx.s2, ctx.name, ctx.f2);
			    /* ordinarily, for example, ctx.name contains "M1" and ctx.s2
                contains the rest of the next line */
			}
			if (strcmp(ctx.name, "\0") &&
			    strncmp(ctx.s2, "LOGSPC end", 10))
			{
			    p = strlist_append(&c->port, ctx.name);
			    /*
	      if (strlist_find_r(globals, V.name) == NULL &&
		  strlist_cifind(ports, V.name) != NULL) {
		l1 = strlist_append(&ports, V.name);
	      }
*/
			}
		    } while (strncmp(ctx.s2, "LOGSPC end", 10) &&
			     *ctx.name != '\0');
		    /*
            while (strcmp(V.name, ".END") && *V.name != '\0');
*/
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
    struct dologspc_ctx *outer;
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
    if (ctx->linelen + strlen(w) > 77)
    {
	fprintf(ctx->outer->outf, "\n+ ");
	fprintf(ctx->outer->outf, "%s", w);
	ctx->linelen = strlen(w);
    }
    else
    {
	fprintf(ctx->outer->outf, " %s", w);
	ctx->linelen += strlen(w) + 1;
    }
}


/*
 *---------------------------------------------------------------------
 * writefile --
 *---------------------------------------------------------------------
 */

static void
writefile(struct dologspc_ctx *outer)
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
    short *pnumlist, pinCount, attrCount, strCount;
    na_strlistrec *na_slr;
    boolean handled;
    long i, j;
    char STR1[256], STR2[256];
    char STR3[110];
    char STR4[112];
    long numpins;

    long split; /* for numbers of transistors in parallel */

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
	/*
    putc('c', LINK->outf);
    V.linelen = 1;
*/
	fprintf(outer->outf, ".SUBCKT");
	ctx.linelen = 7;
	writeword(cellname, &ctx);
	l1 = ports;
	while (l1 != NULL)
	{
	    writeword(l1->s, &ctx);
	    l1 = l1->next;
	}
	/*
    fprintf(LINK->outf, " ;\n");
*/
	fprintf(outer->outf, "\n");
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
	/*
    else
      fprintf(LINK->outf, "s %ld %s ;\n", default_size, l1->s);
*/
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

    /* Write Voltage source for Vdd */
    fprintf(outer->outf, "V%d Vdd Gnd %g;\n", v_ctr, AnaVdd);
    v_ctr++;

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
		switch (tolower(t->kind))
		{
		    case 's': /* use strength as ASCII for SPICE device code */
			if ((t->strength < 65) || (t->strength > 90))
			{
			    sprintf(STR1, "Special TRANS \"%c\" is not A-Z",
				    (char)t->strength);
			    emessage(STR1, outer->outer);
			    fprintf(outer->outf, "* LOGSPC: %s\n", STR1);
			}
			fprintf(outer->outf, "%cs%ld", t->strength,
				s_ctr[t->strength - 65]);
			pinCount = 0;
			while (pinCount < g->kind->numpins)
			{
			    fprintf(outer->outf, " %s",
				    (char *)g->pin[pinCount]->temp);
			    pinCount++;
			}
			attrCount = 0;
			while (attrCount < g->kind->numattrs)
			{
			    if (!g->attr[attrCount].blnk)
			    {
				switch (g->kind->attr[attrCount].dtype)
				{
				    case 'I':
					fprintf(outer->outf, " %d",
						g->attr[attrCount].i1);
					break;
				    case 'H':
					fprintf(outer->outf, " %x",
						g->attr[attrCount].i1);
					break;
				    case 'R':
				    case 'U':
				    case 'F':
					fprintf(outer->outf, " %g",
						g->attr[attrCount].r);
					break;
				    case 'C':
					fprintf(outer->outf, " %s",
						g->attr[attrCount].c);
					break;
				    case 'A':
					fprintf(outer->outf, " %s",
						g->kind->attr[attrCount].sp);
					break;
				    case 'B':
					if (g->kind->attr[attrCount].prec == 2)
					    fprintf(outer->outf, " %s",
						    g->kind->attr[attrCount].b
							    ? "True"
							    : "False");
					else
					    fprintf(outer->outf, " %s",
						    g->kind->attr[attrCount].b
							    ? "Yes"
							    : "No");
					break;
				    case 'V':
					strCount = 0;
					na_slr = g->kind->attr[attrCount]
							 .v; /* na_strlistrec */
					strcpy(STR1, "");
					while (na_slr)
					{
					    if (strCount ==
						g->kind->attr[attrCount].nv)
					    {
						strcpy(STR1,
						       g->kind->attr[attrCount]
							       .v->s);
						break;
					    }
					    na_slr = na_slr->next;
					    strCount++;
					}
					fprintf(outer->outf, " %s", STR1);
					break;
				}
			    }
			    attrCount++;
			}
			fprintf(outer->outf, "\n");
			s_ctr[t->strength - 65]++;
			break;
		    case 'f': /* primitive subcircuit with NBULK appendage */
			fprintf(outer->outf, "X%ld", x_ctr);
			pinCount = 0;
			while (pinCount < g->kind->numpins)
			{
			    fprintf(outer->outf, " %s",
				    (char *)g->pin[pinCount]->temp);
			    pinCount++;
			}
			fprintf(outer->outf, " %s %s\n", nBulk,
				(char *)g->kind->name);
			x_ctr++;
			break;
		    case 'g': /* primitive subcircuit with PBULK appendage */
			fprintf(outer->outf, "X%ld", x_ctr);
			pinCount = 0;
			while (pinCount < g->kind->numpins)
			{
			    fprintf(outer->outf, " %s",
				    (char *)g->pin[pinCount]->temp);
			    pinCount++;
			}
			fprintf(outer->outf, " %s %s\n", pBulk,
				(char *)g->kind->name);
			x_ctr++;
			break;
		    case 'a': /* 3-pin NPN bipolar with implicit 4th pin */
			fprintf(outer->outf, "Q%ld %s %s %s %s NPN1\n", npn_ctr,
				(char *)g->pin[1]->temp, /* collector */
				(char *)g->pin[0]->temp, /* base */
				(char *)g->pin[2]->temp, /* emitter */
				pBulk); /* externally-defined p-bulk */
			npn_ctr++;
			break;
		    case 'b': /* 3-pin PNP bipolar with implicit 4th pin */
			fprintf(outer->outf, "Q%ld %s %s %s %s PNP1\n", pnp_ctr,
				(char *)g->pin[1]->temp, /* collector */
				(char *)g->pin[0]->temp, /* base */
				(char *)g->pin[2]->temp, /* emitter */
				nBulk); /* externally-defined n-bulk */
			pnp_ctr++;
			break;
		    case 'e': /* 2-pin diode */
			fprintf(outer->outf, "D%ld %s %s DIODE1\n", d_ctr,
				(char *)g->pin[0]->temp,  /* positive node */
				(char *)g->pin[1]->temp); /* negative node */
			d_ctr++;
			break;
		    case 'p': /* 3-pin PFET with implicit 4th pin and geometry */
			fprintf(outer->outf, "M%ld %s %s %s %s PMOS1 ", m_ctr,
				(char *)g->pin[2]->temp, /* p-source */
				(char *)g->pin[0]->temp, /* gate */
				(char *)g->pin[1]->temp, /* p-drain */
				nBulk);                  /* n-bulk */
			m_ctr++;
			fprintf(outer->outf, "L=%gUM W=%gUM\n", default_L,
				g->attr[N_Ratio - 1].r * default_L);
			break;
		    case 'j': /* 3-pin PFET7T */
			fprintf(outer->outf, "M%ld %s %s %s %s PMOS1 ", m_ctr,
				(char *)g->pin[2]->temp, /* p-source */
				(char *)g->pin[0]->temp, /* gate */
				(char *)g->pin[1]->temp, /* p-drain */
				nBulk);                  /* n-bulk */
			m_ctr++;
			fprintf(outer->outf, "L=%gUM W=%gUM\n",
				lambda * g->attr[10].r, lambda * g->attr[9].r);
			break;
		    case 'n': /* 3-pin NFET with implicit 4th pin and geometry */
			fprintf(outer->outf, "M%ld %s %s %s %s NMOS1 ", m_ctr,
				(char *)g->pin[1]->temp, /* n-source */
				(char *)g->pin[0]->temp, /* gate */
				(char *)g->pin[2]->temp, /* n-drain */
				pBulk);                  /* p-bulk */
			m_ctr++;
			fprintf(outer->outf, "L=%gUM W=%gUM\n", default_L,
				g->attr[N_Ratio - 1].r * default_L);
			break;
		    case 'i': /* 3-pin NFET7T */
			fprintf(outer->outf, "M%ld %s %s %s %s NMOS1 ", m_ctr,
				(char *)g->pin[1]->temp, /* n-source */
				(char *)g->pin[0]->temp, /* gate */
				(char *)g->pin[2]->temp, /* n-drain */
				pBulk);                  /* p-bulk */
			m_ctr++;
			fprintf(outer->outf, "L=%gUM W=%gUM\n",
				lambda * g->attr[10].r, lambda * g->attr[9].r);
			break;
		    case 'x': /* 4-pin NFET with explicit geometry (NSPC1) */
			for (split = 1; split <= (long)g->attr[N_Number - 1].r;
			     split++)
			{
			    fprintf(outer->outf, "M%ld %s %s %s %s NMOS1 ",
				    m_ctr,
				    (char *)g->pin[1]->temp,  /* n-source */
				    (char *)g->pin[0]->temp,  /* gate */
				    (char *)g->pin[2]->temp,  /* n-drain */
				    (char *)g->pin[3]->temp); /* p-bulk */
			    m_ctr++;
			    fprintf(outer->outf, "L=%gUM W=%gUM\n",
				    g->attr[N_L - 1].r,
				    g->attr[N_W - 1].r /
					    g->attr[N_Number - 1].r);
			}
			break;
		    case 'k': /* 4-pin NFET7F */
			fprintf(outer->outf, "M%ld %s %s %s %s NMOS1 ", m_ctr,
				(char *)g->pin[1]->temp,  /* n-source */
				(char *)g->pin[0]->temp,  /* gate */
				(char *)g->pin[2]->temp,  /* n-drain */
				(char *)g->pin[3]->temp); /* p-bulk */
			m_ctr++;
			fprintf(outer->outf, "L=%gUM W=%gUM\n",
				lambda * g->attr[13].r, lambda * g->attr[12].r);
			break;
		    case 'y': /* 4-pin PFET with explicit geometry (PSPC1) */
			for (split = 1; split <= (long)g->attr[N_Number - 1].r;
			     split++)
			{
			    fprintf(outer->outf, "M%ld %s %s %s %s PMOS1 ",
				    m_ctr,
				    (char *)g->pin[2]->temp,  /* p-source */
				    (char *)g->pin[0]->temp,  /* gate */
				    (char *)g->pin[1]->temp,  /* p-drain */
				    (char *)g->pin[3]->temp); /* n-bulk */
			    m_ctr++;
			    fprintf(outer->outf, "L=%gUM W=%gUM\n",
				    g->attr[N_L - 1].r,
				    g->attr[N_W - 1].r /
					    g->attr[N_Number - 1].r);
			}
			break;
		    case 'l': /* 4-pin PFET7F */
			fprintf(outer->outf, "M%ld %s %s %s %s PMOS1 ", m_ctr,
				(char *)g->pin[2]->temp,  /* p-source */
				(char *)g->pin[0]->temp,  /* gate */
				(char *)g->pin[1]->temp,  /* p-drain */
				(char *)g->pin[3]->temp); /* n-bulk */
			m_ctr++;
			fprintf(outer->outf, "L=%gUM W=%gUM\n",
				lambda * g->attr[13].r, lambda * g->attr[12].r);
			break;
		    case 'z': /* 4-pin PFET with implicit geometry */
			fprintf(outer->outf, "M%ld %s %s %s %s PMOS1 ", m_ctr,
				(char *)g->pin[2]->temp,  /* p-source */
				(char *)g->pin[0]->temp,  /* gate */
				(char *)g->pin[1]->temp,  /* p-drain */
				(char *)g->pin[3]->temp); /* n-bulk */
			m_ctr++;
			fprintf(outer->outf, "L=%gUM W=%gUM\n", default_L,
				g->attr[N_Ratio_6 - 1].r * default_L);
			break;
		    case 'r': /* 2-pin floating resistor */
			fprintf(outer->outf, "R%ld %s %s %g\n", r_ctr,
				(char *)g->pin[0]->temp,
				(char *)g->pin[1]->temp, g->attr[N_Res - 1].r);
			r_ctr++;
			break;
		    case 'c': /* 2-pin floating capacitor */
			fprintf(outer->outf, "C%ld %s %s %g\n", c_ctr,
				(char *)g->pin[0]->temp,
				(char *)g->pin[1]->temp, g->attr[N_Cap - 1].r);
			c_ctr++;
			break;
		    case 'h': /* 2-pin differential current source */
			switch (g->attr[N_Type - 1].nv)
			{
			    case 0: /* dc mode */
				fprintf(outer->outf, "I%ld %s %s %g\n", i_ctr,
					(char *)g->pin[0]->temp,
					(char *)g->pin[1]->temp,
					g->attr[N_Dc - 1].r);
				i_ctr++;
				break;
			    case 1:
				fprintf(outer->outf,
					"I%ld %s %s PULSE (%g %g %g %g %g %g "
					"%g)\n",
					i_ctr, (char *)g->pin[0]->temp,
					(char *)g->pin[1]->temp,
					g->attr[N_pIinit - 1].r,
					g->attr[N_pIpulse - 1].r,
					g->attr[N_pDelay - 1].r,
					g->attr[N_pRise - 1].r,
					g->attr[N_pFall - 1].r,
					g->attr[N_pWidth - 1].r,
					g->attr[N_pPeriod - 1].r);
				i_ctr++;
				break;
			    case 2:
				fprintf(outer->outf,
					"I%ld %s %s SIN (%g %g %g %g 0.0 %g)\n",
					i_ctr, (char *)g->pin[0]->temp,
					(char *)g->pin[1]->temp,
					g->attr[N_sOffset - 1].r,
					g->attr[N_sAmp - 1].r,
					g->attr[N_sFreq - 1].r,
					g->attr[N_sDelay - 1].r,
					g->attr[N_sPhase - 1].r);
				i_ctr++;
				break;
			}
			break;
		    case 'v': /* 2-pin differential voltage source */
			switch (g->attr[N_Type - 1].nv)
			{
			    case 0: /* dc mode */
				fprintf(outer->outf, "R%ld %s vNode%ld %g\n",
					r_ctr, (char *)g->pin[0]->temp, v_ctr,
					g->attr[N_VRes - 1].r);
				fprintf(outer->outf, "V%ld vNode%ld %s %g\n",
					v_ctr, v_ctr, (char *)g->pin[1]->temp,
					g->attr[N_Dc - 1].r);
				r_ctr++;
				v_ctr++;
				break;
			    case 1:
				fprintf(outer->outf, "R%ld %s vNode%ld %g\n",
					r_ctr, (char *)g->pin[0]->temp, v_ctr,
					g->attr[N_VRes - 1].r);
				fprintf(outer->outf,
					"V%ld vNode%ld %s PULSE (%g %g %g %g "
					"%g %g %g)\n",
					v_ctr, v_ctr, (char *)g->pin[1]->temp,
					g->attr[N_pVinit - 1].r,
					g->attr[N_pVpulse - 1].r,
					g->attr[N_pDelay - 1].r,
					g->attr[N_pRise - 1].r,
					g->attr[N_pFall - 1].r,
					g->attr[N_pWidth - 1].r,
					g->attr[N_pPeriod - 1].r);
				v_ctr++;
				r_ctr++;
				break;
			    case 2:
				fprintf(outer->outf, "R%ld %s vNode%ld %g\n",
					r_ctr, (char *)g->pin[0]->temp, v_ctr,
					g->attr[N_VRes - 1].r);
				fprintf(outer->outf,
					"V%ld vNode%ld %s SIN (%g %g %g %g 0.0 "
					"%g)\n",
					v_ctr, v_ctr, (char *)g->pin[1]->temp,
					g->attr[N_sOffset - 1].r,
					g->attr[N_sAmp - 1].r,
					g->attr[N_sFreq - 1].r,
					g->attr[N_sDelay - 1].r,
					g->attr[N_sPhase - 1].r);
				v_ctr++;
				r_ctr++;
				break;
			}
			break;
		    default:
			sprintf(STR1, "The device type %c is unknown",
				tolower(t->kind));
			emessage(STR1, outer->outer);
			break;
		}

		handled = true;
	    }
	    c = cellbase;
	    while (c != NULL && strcicmp(c->name, ginstname) != 0)
		c = c->next;
	    if (c != NULL && !handled)
	    {
		sprintf(STR1, "X%ld", x_ctr); /* Here we write all subckts */
		fprintf(outer->outf, "%s",
			STR1); /* within main cell defn.    */
		x_ctr++;
		ctx.linelen = strlen(STR1);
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
			    {
				writeword((char *)portlist[i - 1]->temp, &ctx);
			    }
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
			{
			    writeword(
				    (char *)outer->outer->act->signaltab[j - 1]
					    .np->temp,
				    &ctx);
			}
			else
			{
			    writeword(l1->s, &ctx);
			}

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
		writeword(c->cname, &ctx);
		fprintf(outer->outf, "\n");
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
		/*
	putc('h', LINK->outf);
	V.linelen = 1;
	writeword(s, &V);
	writeword((Char *)g->temp, &V);
	FORLIM = g->kind->numpins;
	for (i = 0; i < FORLIM; i++)
	  writeword((Char *)g->pin[i]->temp, &V);
	fprintf(LINK->outf, " ;\n");
*/
		sprintf(STR1, "X%ld", x_ctr);
		fprintf(outer->outf, "%s", STR1); /* primitive subcircuits */
		x_ctr++;
		ctx.linelen = strlen(STR1);
		numpins = g->kind->numpins;
		for (i = 0; i < numpins; i++)
		    writeword((char *)g->pin[i]->temp, &ctx);
		writeword(s, &ctx);
		fprintf(outer->outf, "\n");
		handled = true;
	    }
	    outer->outer->act->actfile = &outer->outf;
	    outer->outer->act->actstrlist = globals;
	    outer->outer->act->actflag = handled;
	    (*outer->outer->act->hook2->send_gengate)(g, "LOGSPC");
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

    fprintf(outer->outf, ".ENDS %s\n\n", cellname);
    i = 0;
    l1 = ports;
    /***************************************************/
    x_ctr = 1;
    sprintf(STR1, "X%ld", x_ctr); /* Instance main cell defn. */
    fprintf(outer->outf, "%s", STR1);
    x_ctr++;
    ctx.linelen = strlen(STR1);
    l1 = ports; /* from "<port: asdf>" command */
    while (l1 != NULL)
    {
	writeword(l1->s, &ctx);
	l1 = l1->next;
    }
    writeword(cellname, &ctx);
    fprintf(outer->outf, "\n");
}


/*
 *---------------------------------------------------------------------
 * showports --
 *---------------------------------------------------------------------
 */

static void
showports(struct dologspc_ctx *ctx)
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
 * dologspc --
 *---------------------------------------------------------------------
 */

static void
dologspc(char *args_, struct Log_logspc_proc_ctx *outer)
{
    struct dologspc_ctx ctx;
    char args[256];
    na_strlist *l1, *defndir, *argslist, *libpath;
    FILE *incfp;
    log_nrec *n1; /*pointer to "node" record*/
    log_grec *g1; /*pointer to "gate instance" record*/
    log_krec *k1; /*pointer to "gate kind" record*/
    char STR1[256], STR2[256];
    char STR3[256];
    int s_ctr_index;

    m_ctr = x_ctr = 1; /* initialize spice counters */
    r_ctr = c_ctr = 1;
    npn_ctr = pnp_ctr = d_ctr = i_ctr = 1;
    v_ctr = 1;
    for (s_ctr_index = 0; s_ctr_index < 26; s_ctr_index++)
	s_ctr[s_ctr_index] = 1;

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
		sprintf(filename, "%s.spc", cellname);
		sprintf(STR2, "<file: %s>", filename);
		addlabel(STR2, outer);
	    }
	    if (*filename == '\0' || filename[0] == '(')
	    {
		if (!strcmp(cellname, main_name))
		{
		    emessage("No cell or file name!", outer);
		    vmessage("To create a top-level SPC file, fill in the "
			     "<file> command below;",
			     outer);
		    vmessage("To create an SPC cell, make a label of the form: "
			     " \"cellname\"",
			     outer);
		    vmessage("   (If you delete the <file> label, LOGSPC will "
			     "use cellname.SPC)",
			     outer);
		    addbogusname("file", "file name", outer);
		}
		else
		{
		    sprintf(STR1,
			    "Please fill in the <file> label, or delete it to "
			    "use the default of %s.spc",
			    cellname);
		    vmessage(STR1, outer);
		}
	    }
	    else if (strciends(filename, ".LGF"))
		emessage("Output file should be .SPC, not .LGF", outer);
	    else
	    {
		newci_fixfname(filename, "spc", "");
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

		/* PRE goes here */
		if (strcmp(pre_file, ""))
		{
		    strcpy(STR1, "./");
		    strcat(STR1, pre_file);
		    incfp = fopen(STR1, "r");
		    if (incfp)
		    {
			/*
            fprintf(V.outf, "* LOGSPC pre-include from file %s\n", STR1);
*/
			while (fgets(STR2, 256, incfp))
			    fputs(STR2, ctx.outf);
			fclose(incfp);
		    }
		    else
		    {
			libpath = libdirs;
			while (libpath)
			{
			    strcpy(STR1, libpath->s);
			    if (!strends(STR1, ":") && !strends(STR1, "/"))
				strcat(STR1, "/");
			    strcat(STR1, pre_file);
			    incfp = fopen(STR1, "r");
			    if (incfp)
			    {
				/*
	        fprintf(V.outf, "* LOGSPC pre-include from file %s\n", STR1);
*/
				while (fgets(STR2, 256, incfp))
				    fputs(STR2, ctx.outf);
				fprintf(ctx.outf, "\n");
				fclose(incfp);
				break;
			    }
			    libpath = libpath->next;
			}
			if (!libpath)
			{
			    sprintf(STR1,
				    "Warning: Cannot find PRE-file \"%s\"",
				    pre_file);
			    vmessage(STR1, outer);
			}
		    }
		}

		fprintf(ctx.outf, "* LOGSPC Version %s\n", LOGSPC_VERSION);
		fprintf(ctx.outf, "* LOGSPC output to file %s on %s \n\n",
			filename, strdate(STR3, ""));

		readcells(&ctx);
		if (gtempl != NULL)
		    showports(&ctx);

		writefile(&ctx);
		if (outer->errflag)
		{
		    vmessage("Warning: Output file may be bad or incomplete",
			     outer);
		    fprintf(ctx.outf,
			    "\n* LOGSPC errors occurred while writing "
			    "this file\n\n");
		    outer->errflag = false;
		}

		/* End of extraction */
		fprintf(ctx.outf, "\n* LOGSPC end %s\n", filename);

		/* POST goes here */
		if (strcmp(post_file, ""))
		{
		    strcpy(STR1, "./");
		    strcat(STR1, post_file);
		    incfp = fopen(STR1, "r");
		    if (incfp)
		    {
			/*
            fprintf(V.outf, "\n* LOGSPC post-include from file %s\n", STR1);
*/
			while (fgets(STR2, 256, incfp))
			    fputs(STR2, ctx.outf);
			fclose(incfp);
		    }
		    else
		    {
			libpath = libdirs;
			while (libpath)
			{
			    strcpy(STR1, libpath->s);
			    if (!strends(STR1, ":") && !strends(STR1, "/"))
				strcat(STR1, "/");
			    strcat(STR1, post_file);
			    incfp = fopen(STR1, "r");
			    if (incfp)
			    {
				/*
	        fprintf(V.outf,"\n* LOGSPC post-include from file %s\n", STR1);
*/
				while (fgets(STR2, 256, incfp))
				    fputs(STR2, ctx.outf);
				fclose(incfp);
				break;
			    }
			    libpath = libpath->next;
			}
			if (!libpath)
			{
			    sprintf(STR1,
				    "Warning: Cannot find POST-file \"%s\"",
				    post_file);
			    vmessage(STR1, outer);
			}
		    }
		}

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
probecommand(struct Log_logspc_proc_ctx *ctx)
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
			probenode = ctx->act->nearhw->node;
		    else if (ctx->act->nearvw != NULL)
			probenode = ctx->act->nearvw->node;
		    if (ctx->act->neargate != NULL)
			probegate = ctx->act->neargate;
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
				    probenode = g->pin[i];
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
identifycommand(char *args_, struct Log_logspc_proc_ctx *ctx)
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
 * Log_logspc_proc --
 *---------------------------------------------------------------------
 */

void
Log_logspc_proc(log_action *act_)
{
    struct Log_logspc_proc_ctx ctx;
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
	    strcpy(act->acttool->shortname, "LOGSPC"); /*this is my brief name*/
	    if (*act->acttool->comment == '\0')        /*this is my long name*/
		strcpy(act->acttool->comment, "LOG-to-SPC converter");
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

	    strcpy(nBulk, DEFAULT_NBULK); /* initialize 3-terminal defaults */
	    strcpy(pBulk, DEFAULT_PBULK);
	    default_L = DEFAULT_L;
	    lambda = DEFAULT_LAMBDA;

	    break;

	case act_color:
	    (*act->hook.getcolor)("IDENTIFY", &identifycolor, log_red);
	    break;

	case act_cnf:
	    docommand(act->func, act->funcarg, true, &ctx);
	    (*act->hook.clearfunc)();
	    break;

	case act_func: /*ignore actions we don't care about*/
	    if (!strcmp(act->func, "LOGSPC"))
	    {
		ctx.errflag = false;
		TRY(try1);
		    dologspc(act->funcarg, &ctx);
		RECOVER(try1);
		    if (P_escapecode == -20)
			_Escape(P_escapecode);
		    if (P_escapecode != 1)
		    {
			esc = P_escapecode;
			ior = P_ioresult;
			(*act->hook.beginerror)();
			puts(_ShowEscape(STR1, esc, ior,
					 "Error during LOGSPC"));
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
	    else if (!strcmp(act->func, "LOGSPC:"))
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
