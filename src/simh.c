/* Output from p2c, the Pascal-to-C translator */
/* From input file "logsimh.text" */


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


/* caged_process='newcom -g $B$M'

      LOG 4.1   Hierarchical digital logic simulation routines

      David Gillespie  7/18/88

      The following module is subject to change at any time.
*/


#include <p2c/p2c.h>


#include "simh.h"


char *my_strdup(char *s);
#undef strdup
#define strdup my_strdup


/* caged_date="R   lastmoddate = '$X by $U';" */

#define lastmoddate "Apr 21, 1989 5:23 pm by dave"


typedef enum
{
    dump_none,
    dump_dump,
    dump_big,
    dump_write
} dumpmodes;
typedef enum
{
    opt_always,
    opt_dump,
    opt_request
} optmodes;

typedef struct instinfo
{
    boolean attrchg, okay, wasokay;
    struct hdefrec *hdef;
    long hdefstamp, clearstamp, oldnetstamp, numpins, numppins, numpvars;
    log_nrec **pins;
    gateinfo ginfo;
    long recstamp, oldattrstamp;
    short instattr, nameattr, dispattr;
    char *wasdrawn;
} instinfo;

typedef struct controlinfo
{
    struct hdefrec *hdef;
    short pgnum;
    char message[81], oldmessage[81], message2[81], oldmessage2[81];
    boolean welcomeflag;
    short oldoptcolor, olddumpcolor;
    dumpmodes olddumpmode;
} controlinfo;

typedef struct pdrec
{
    boolean isinput, isoutput;
} pdrec;

typedef pdrec pdarray[log_million];

typedef struct hdefrec
{
    char *name;
    struct hdefrec *next;
    short pgnum;
    long oldlabelstamp, oldboxstamp, oldpagestamp, curstamp, clearstamp,
	    oldshowstamp;
    boolean defined_;
    log_brec *defbox;
    log_regrec *defreg;
    log_grec *gtempl, *gcontrol;
    struct dependrec *depends;
    uchar *proc;
    long proclen;
    pdrec *pindata;
    long lastnorth, lasteast, lastsouth, numports;
    /*north<=south<=west<=numports*/
    long numppins, numpvars;
    boolean wantnote, wantstats;
    short optlevel;
    boolean optflag, nextoptflag, dumphighlight, optdelay;
    dumpmodes dumpmode;
    optmodes optmode;
    char *writefile;
} hdefrec;

typedef struct dependrec
{
    hdefrec *hdef;
    long hdefstamp;
    struct dependrec *next;
} dependrec;

/*if(cond,then,else)*/
/*pineq(val)*/
/*pullup(val)*/
/*for internal use*/
/*and(v1,v2)*/
/*rise(val)*/
/*zero()*/
typedef enum
{
    op_if,
    op_ifnone,
    op_ifzero,
    op_ifone,
    op_ifconn,
    op_ifzn,
    op_pineq,
    op_pinoc,
    op_vareq,
    op_pullup,
    op_pulldn,
    op_iftrue,
    op_iffalse,
    op_and,
    op_nand,
    op_or,
    op_nor,
    op_xor,
    op_same,
    op_rise,
    op_fall,
    op_not,
    op_fix0,
    op_strong,
    op_zero,
    op_one,
    op_pin,
    op_pinref,
    op_var,
    op_none,
    op_fix1,
    op_alwaysconn
} instrops; /*for internal use*/

typedef struct instrrec
{
    instrops opcode;
    short ival;
    union
    {
	struct
	{
	    struct instrrec *arg1, *arg2, *arg3, *next;
	};
	struct instrrec *args[4];
    };
} instrrec;

typedef log_16_value unarytype[3];


static const unarytype unarynot = { log_none, log_one, log_zero };


static long currunstamp;

static log_sigrec *vddsig, *gndsig;
static long curstamp, currecstamp, viserrorstamp;
static na_strlist *viserrors;
static long oldcolorstamp, showstamp;

static short templatecolor, kindcolor, darkwordcolor;

static hdefrec *hdefbase;


/*
 *---------------------------------------------------------------------
 * findgattr --
 *---------------------------------------------------------------------
 */

static short
findgattr(log_grec *g, char *name, char *kinds, short def)
{
    na_strlist *l1;

    l1 = g->kind->lbl;
    while (l1 != NULL && l1->kind != '\001')
	l1 = l1->next;
    if (l1 != NULL)
	l1 = strlist_find((na_strlist *)l1->value, name);
    if (l1 != NULL &&
	strposc(kinds, g->kind->attr[(long)l1->value - 1].dtype, 1L) != 0)
	return ((long)l1->value);
    else if (def >= 1 && def <= g->kind->numattrs &&
	     strposc(kinds, g->kind->attr[def - 1].dtype, 1L) != 0)
	return def;
    else
	return 0;
}


/*
 *---------------------------------------------------------------------
 * namegattr --
 *---------------------------------------------------------------------
 */

static char *
namegattr(char *Result, log_grec *g, short i)
{
    na_strlist *l1;

    l1 = g->kind->lbl;
    while (l1 != NULL && l1->kind != '\001')
	l1 = l1->next;
    if (l1 != NULL)
    {
	l1 = (na_strlist *)l1->value;
	while (l1 != NULL && (long)l1->value != i)
	    l1 = l1->next;
    }
    if (l1 != NULL)
	return strcpy(Result, l1->s);
    else
	return strcpy(Result, "");
}


#define optlevely (-6)
#define dumpmodey 7
#define messagey 28
#define messagespc 9


/*
 *---------------------------------------------------------------------
 * refrcontrol --
 *---------------------------------------------------------------------
 */

static void
refrcontrol(log_grec *g, short force)
{
    hdefrec *hdef;
    short showx, showy;
    controlinfo *cip;
    dumpmodes newdumpmode;
    short newoptcolor, newdumpcolor;
    log_action *lact;
    controlinfo *ctl;

    lact = logsima_action.lact;
    if (g == NULL)
	return;
    cip = (controlinfo *)g->info;
    hdef = cip->hdef;
    ctl = cip;
    if (ctl->pgnum != lact->showpage)
	return;
    if (ctl->hdef == NULL || !ctl->hdef->defined_)
    {
	newoptcolor = darkwordcolor;
	newdumpcolor = darkwordcolor;
	newdumpmode = dump_none;
    }
    else
    {
	if (ctl->hdef->optflag)
	    newoptcolor = lact->color.selword;
	else
	    newoptcolor = lact->color.menuword;
	if (ctl->hdef->dumphighlight)
	    newdumpcolor = lact->color.selword;
	else if ((long)ctl->hdef->dumpmode >= (long)dump_dump &&
		 (ctl->hdef->dumpmode != dump_write ||
		  *ctl->hdef->writefile != '\0'))
	    newdumpcolor = lact->color.menuword;
	else
	    newdumpcolor = darkwordcolor;
	newdumpmode = ctl->hdef->dumpmode;
    }
    if (ctl->hdef == NULL)
    {
	if (ctl->welcomeflag)
	    strcpy(ctl->message, "Welcome to Digital LOG");
	else
	    strcpy(ctl->message, "Not in a definition");
	*ctl->message2 = '\0';
    }
    else
	ctl->welcomeflag = false;
    if (newoptcolor != ctl->oldoptcolor || force != 0)
    {
	showx = 0;
	showy = optlevely;
	(*lact->hook.xform)(g, &showx, &showy);
	(*lact->hook.hidecursor)();
	if (force < 0)
	    m_color((long)lact->color.backgr);
	else
	    m_color((long)newoptcolor);
	m_centerstr((long)showx, showy - 4L, NULL, "Optimize");
	(*lact->hook.unhidecursor)();
	ctl->oldoptcolor = newoptcolor;
    }
    if (newdumpmode != ctl->olddumpmode || newdumpcolor != ctl->olddumpcolor ||
	force != 0)
    {
	showx = 0;
	showy = dumpmodey;
	(*lact->hook.xform)(g, &showx, &showy);
	(*lact->hook.hidecursor)();
	m_color((long)lact->color.backgr);
	if (ctl->olddumpmode == dump_write)
	    m_centerstr((long)showx, showy - 4L, NULL, "Write");
	else
	    m_centerstr((long)showx, showy - 4L, NULL, "Dump");
	if (force >= 0)
	{
	    m_color((long)newdumpcolor);
	    if (newdumpmode == dump_write)
		m_centerstr((long)showx, showy - 4L, NULL, "Write");
	    else
		m_centerstr((long)showx, showy - 4L, NULL, "Dump");
	}
	(*lact->hook.unhidecursor)();
	ctl->olddumpmode = newdumpmode;
	ctl->olddumpcolor = newdumpcolor;
    }
    if (!strcmp(ctl->message, ctl->oldmessage) &&
	!strcmp(ctl->message2, ctl->oldmessage2) && force == 0)
	return;
    showx = 0;
    showy = messagey;
    (*lact->hook.xform)(g, &showx, &showy);
    (*lact->hook.hidecursor)();
    m_color((long)lact->color.backgr);
    m_centerstr((long)showx, showy - 4L, NULL, ctl->oldmessage);
    m_centerstr((long)showx, showy + messagespc - 4L, NULL, ctl->oldmessage2);
    if (force >= 0)
    {
	m_color((long)lact->color.message);
	m_centerstr((long)showx, showy - 4L, NULL, ctl->message);
	m_centerstr((long)showx, showy + messagespc - 4L, NULL, ctl->message2);
    }
    (*lact->hook.unhidecursor)();
    strcpy(ctl->oldmessage, ctl->message);
    strcpy(ctl->oldmessage2, ctl->message2);
}

#undef optlevely
#undef dumpmodey
#undef messagey
#undef messagespc


/*
 *---------------------------------------------------------------------
 * showcontrol --
 *---------------------------------------------------------------------
 */

static void
showcontrol(hdefrec *hdef, char *msg)
{
    controlinfo *cip;
    long i, j, limit;
    log_action *lact;

    lact = logsima_action.lact;
    if (hdef->gcontrol == NULL)
	return;
    cip = (controlinfo *)hdef->gcontrol->info;
    if (strlen(msg) > 30)
    {
	limit = strlen(msg) / 2;
	i = strposb(msg, " ", limit);
	j = strposc(msg, ' ', limit);
	if (i == 0)
	    i = j;
	else if (i > 0 && limit - i > j - limit)
	    i = j;
	if (i == 0 || i > 80)
	{
	    sprintf(cip->message, "%.80s", msg);
	    strsub(cip->message2, msg, 81, 80);
	}
	else
	{
	    sprintf(cip->message, "%.*s", (int)(i - 1), msg);
	    strsub(cip->message2, msg, (int)(i + 1), 80);
	}
    }
    else
    {
	strcpy(cip->message, msg);
	*cip->message2 = '\0';
    }
    /*    call(hook.message, 'Showcontrol of "' + msg + '"');   {****/
    /*    call(hook.message, 'Broken into "' + cip^.message + '" and "' +     {****/
    /*                                         cip^.message2 + '"');          {****/
    refrcontrol(hdef->gcontrol, 0);
}


/*
 *---------------------------------------------------------------------
 * showerrormsg --
 *---------------------------------------------------------------------
 */

static void
showerrormsg(hdefrec *hdef, char *msg_)
{
    char msg[256];
    na_strlist *l1;

    strcpy(msg, msg_);
    if (logsima_action.lact->msgstamp != viserrorstamp)
    {
	viserrorstamp = logsima_action.lact->msgstamp;
	strlist_empty(&viserrors);
    }
    if (strlist_find(viserrors, msg) == NULL)
    {
	l1 = strlist_append(&viserrors, msg);
	(*logsima_action.lact->hook.message)(msg);
    }
    /* and (act.lact^.showpage > 0) */
    if (hdef != NULL)
	showcontrol(hdef, msg);
}


/*
 *---------------------------------------------------------------------
 * dasmhdef --
 *---------------------------------------------------------------------
 */

static void
dasmhdef(FILE *f, hdefrec *hdef, boolean incldef)
{
    char *buf;
    long pc, indent;

    pc = 1;
    indent = 0;
    while (pc < hdef->proclen)
    {
	if (incldef)
	    fprintf(f, "DEF ");
	if (hdef->proc[pc - 1] < 32 &&
	    ((1L << hdef->proc[pc - 1]) & 0x8004L) != 0)
	    indent -= 3;
	if (indent > 0)
	    fprintf(f, "%*s", (int)indent, "");
	if (hdef->proc[pc - 1] < 32 &&
	    ((1L << hdef->proc[pc - 1]) & 0xfff8L) != 0)
	    indent += 3;
	buf = dasm_16(hdef->proc, &pc);
	fprintf(f, "%s\n", buf);
	Free(buf);
    }
    if (hdef->proc[pc - 1] != '\0')
	fprintf(f, "# Warning: terminator is not #0\n");
    if (indent != 0)
	fprintf(f, "# Warning: final indentation level was %ld\n", indent / 3);
}


/*
 *---------------------------------------------------------------------
 * findhdef --
 *---------------------------------------------------------------------
 */

static hdefrec *
findhdef(char *name, boolean make)
{
    hdefrec *hdef;

    if (*name == '\0')
	return NULL;
    else
    {
	hdef = hdefbase;
	while (hdef != NULL && strcicmp(name, hdef->name) != 0)
	    hdef = hdef->next;
	if (!(hdef == NULL && make))
	    return hdef;
	hdef = (hdefrec *)Malloc(sizeof(hdefrec));
	hdef->name = strdup(name);
	hdef->pgnum = 0;
	hdef->oldlabelstamp = 0;
	hdef->oldboxstamp = 0;
	hdef->oldpagestamp = 0;
	hdef->curstamp = 0;
	hdef->clearstamp = 0;
	hdef->oldshowstamp = showstamp;
	hdef->defined_ = false;
	hdef->defreg = NULL;
	hdef->depends = NULL;
	hdef->proc = NULL;
	hdef->proclen = 0;
	hdef->pindata = NULL;
	hdef->gcontrol = NULL;
	hdef->optlevel = 1000;
	hdef->optflag = true;
	hdef->nextoptflag = false;
	hdef->dumphighlight = false;
	hdef->dumpmode = dump_none;
	hdef->optmode = opt_always;
	hdef->optdelay = true;
	hdef->writefile = strdup("");
	hdef->wantnote = 1;
	hdef->wantstats = false;
	hdef->next = hdefbase;
	hdefbase = hdef;
	return hdef;
    }
}


/*
 *---------------------------------------------------------------------
 * grabcontrolattrs --
 *---------------------------------------------------------------------
 */

static void
grabcontrolattrs(hdefrec *hdef, log_grec *g)
{
    long num;

    num = findgattr(g, "opt", "I", 0);
    if (num != 0)
    {
	if (g->attr[num - 1].blnk)
	    hdef->optlevel = 1000;
	else
	    hdef->optlevel = g->attr[num - 1].i1;
    }
    num = findgattr(g, "opt-when", "V", 0);
    if (num != 0)
    {
	switch (g->attr[num - 1].nv)
	{
	    case 1:
		hdef->optmode = opt_dump;
		break;

	    case 2:
		hdef->optmode = opt_request;
		break;

	    default:
		hdef->optmode = opt_always;
		break;
	}
    }
    num = findgattr(g, "opt-delay", "B", 0);
    if (num != 0)
	hdef->optdelay = g->attr[num - 1].b;
    num = findgattr(g, "disp", "B", 0);
    if (num != 0)
	hdef->wantnote = g->attr[num - 1].b;
    num = findgattr(g, "stats", "B", 0);
    if (num != 0)
	hdef->wantstats = g->attr[num - 1].b;
    num = findgattr(g, "dump", "V", 0);
    if (num != 0)
    {
	switch (g->attr[num - 1].nv)
	{
	    case 1:
		hdef->dumpmode = dump_dump;
		break;

	    case 2:
		hdef->dumpmode = dump_big;
		break;

	    case 3:
		hdef->dumpmode = dump_write;
		break;

	    default:
		hdef->dumpmode = dump_none;
		break;
	}
    }
    num = findgattr(g, "write-file", "A", 0);
    if (num != 0 && g->attr[num - 1].sp != NULL)
	strchange(&hdef->writefile, g->attr[num - 1].sp);
}


/*
 *---------------------------------------------------------------------
 * storecontrolattrs --
 *---------------------------------------------------------------------
 */

static void
storecontrolattrs(hdefrec *hdef, log_grec *g)
{
    long num;
    log_gattrrec *gattr;

    num = findgattr(g, "opt", "I", 0);
    if (num != 0)
    {
	gattr = &g->attr[num - 1];
	if (hdef == NULL)
	    gattr->i1 = 1000;
	else
	    gattr->i1 = hdef->optlevel;
	gattr->blnk = (gattr->i1 == 1000);
    }
    num = findgattr(g, "opt-when", "V", 0);
    if (num != 0)
    {
	if (hdef == NULL)
	    g->attr[num - 1].nv = 0;
	else
	{
	    switch (hdef->optmode)
	    {
		case opt_dump:
		    g->attr[num - 1].nv = 1;
		    break;

		case opt_request:
		    g->attr[num - 1].nv = 2;
		    break;

		default:
		    g->attr[num - 1].nv = 0;
		    break;
	    }
	}
    }
    num = findgattr(g, "opt-delay", "B", 0);
    if (num != 0)
	g->attr[num - 1].b = (hdef != NULL && hdef->optdelay);
    num = findgattr(g, "disp", "B", 0);
    if (num != 0)
	g->attr[num - 1].b = (hdef != NULL && hdef->wantnote);
    num = findgattr(g, "stats", "B", 0);
    if (num != 0)
	g->attr[num - 1].b = (hdef != NULL && hdef->wantstats);
    num = findgattr(g, "dump", "V", 0);
    if (num != 0)
    {
	if (hdef == NULL)
	    g->attr[num - 1].nv = 0;
	else
	{
	    switch (hdef->dumpmode)
	    {
		case dump_dump:
		    g->attr[num - 1].nv = 1;
		    break;

		case dump_big:
		    g->attr[num - 1].nv = 2;
		    break;

		case dump_write:
		    g->attr[num - 1].nv = 3;
		    break;

		default:
		    g->attr[num - 1].nv = 0;
		    break;
	    }
	}
    }
    num = findgattr(g, "write-file", "A", 0);
    if (num != 0)
    {
	if (hdef != NULL)
	    strchange(&g->attr[num - 1].sp, hdef->writefile);
    }
}


#define want "LOGSIMH_LOG_16_INST"


/*
 *---------------------------------------------------------------------
 * isinstance --
 *---------------------------------------------------------------------
 */

static hdefrec *
isinstance(log_grec *g)
{
    long i;
    char STR2[12];

    if (g->kind->simtype != logsima_tool_16 || g->kind->proc[0] != '\022' ||
	g->kind->proc[2] != strlen(want) + 128)
	return NULL;
    else
    {
	i = 1;
	while (i <= strlen(want) && g->kind->proc[i + 2] == want[i - 1])
	    i++;
	if (i <= strlen(want) || g->kind->proc[i + 2] != '\0')
	    return NULL;
	else
	{
	    i = findgattr(g, "inst-of", "CA", 0);
	    if (i > 0)
		return (findhdef(g->attr[i - 1].c, true));
	    else
	    {
		sprintf(STR2, "\"%s\"", g->kind->name);
		return (findhdef(STR2, true));
	    }
	}
    }
}

#undef want


static void updateinstance(log_grec *g);


#define setmax 200000L /*was 8000*/


typedef struct noderec
{
    long poss, nextposs;
    short isused, wasused, isdef, wasdef;
    boolean alwaysconn, strong, wasstrong, loopflag;
    instrrec *defn;
    long level;
    short truenum;
} noderec;

typedef noderec nodearr[log_million + 1];

typedef struct trailrec
{
    struct trailrec *next;
    long num;
    long oldposs;
    boolean oldstrong;
    long oldlevel;
} trailrec;


static char *instrops_NAMES[] = {
    "OP_IF",     "OP_IFNONE",    "OP_IFZERO",  "OP_IFONE",  "OP_IFCONN",
    "OP_IFZN",   "OP_PINEQ",     "OP_PINOC",   "OP_VAREQ",  "OP_PULLUP",
    "OP_PULLDN", "OP_IFTRUE",    "OP_IFFALSE", "OP_AND",    "OP_NAND",
    "OP_OR",     "OP_NOR",       "OP_XOR",     "OP_SAME",   "OP_RISE",
    "OP_FALL",   "OP_NOT",       "OP_FIX0",    "OP_STRONG", "OP_ZERO",
    "OP_ONE",    "OP_PIN",       "OP_PINREF",  "OP_VAR",    "OP_NONE",
    "OP_FIX1",   "OP_ALWAYSCONN"
};


typedef struct gaterec
{
    log_grec *gp;
    pdrec *pd;
    log_nrec **pins;
    uchar *pproc;
    short numpins;
    long *ins, *outs;
} gaterec;

typedef gaterec gatearray[log_million];


/* Context shared by compilepage() and its nested helper functions */
struct compilepage_ctx
{
    hdefrec *hdef;
    long starttime;
    instrrec *ip1, *ipbase;
    log_grec *g, *gtempl, *gcontrol;
    log_nrec *n;
    boolean okay, truevars, hasstats, isverbose, bigdump;
    long optlevel;
    boolean optdelay;
    long pc, simppasscount, gatecount, subcount, inertcount, forcecount,
	    instrcount, oldinstrcount, curppin, curpvar, savecurpvar, baseppin,
	    basepvar, numvar, numports, numthings, thingnodes, thingvars;
    noderec *things;
    na_strlist *inertlist;
    log_brec *mybox;
    uchar *proc;
    log_nrec **gpins;
    boolean changed;
};

static instrrec *parseterm(struct compilepage_ctx *outer);

/*
 *---------------------------------------------------------------------
 * error --
 *---------------------------------------------------------------------
 */

static void
error(char *msg, struct compilepage_ctx *ctx)
{
    /* if act.lact^.curpage = act.lact^.showpage then */
    showerrormsg(ctx->hdef, msg);
    ctx->okay = false;
}

/*
 *---------------------------------------------------------------------
 * newinstr --
 *---------------------------------------------------------------------
 */

static void
newinstr(instrrec **ip, struct compilepage_ctx *ctx)
{
    *ip = (instrrec *)Malloc(sizeof(instrrec));
    (*ip)->opcode = op_zero;
    (*ip)->arg1 = NULL;
    (*ip)->arg2 = NULL;
    (*ip)->arg3 = NULL;
    (*ip)->next = NULL;
}

/*
 *---------------------------------------------------------------------
 * disposetree --
 *---------------------------------------------------------------------
 */

static void
disposetree(instrrec **ip, struct compilepage_ctx *ctx)
{
    if (*ip == NULL)
	return;
    disposetree(&(*ip)->arg1, ctx);
    disposetree(&(*ip)->arg2, ctx);
    disposetree(&(*ip)->arg3, ctx);
    disposetree(&(*ip)->next, ctx);
    Free(*ip);
}

/* Context shared by dumptree() and its nested helper functions */
struct dumptree_ctx
{
    struct compilepage_ctx *outer;
    FILE *f;
    instrrec *iphigh;
    char buf[256];
    long i;
};

/*
 *---------------------------------------------------------------------
 * dump --
 *---------------------------------------------------------------------
 */

static void
dump(instrrec *ip, long indent, struct dumptree_ctx *ctx)
{
    long ind2;

    while (ip != NULL)
    {
	if (ip == ctx->iphigh)
	{
	    putc(140, ctx->f);
	}
	strcpy(ctx->buf, instrops_NAMES[(long)ip->opcode]);
	ctx->i = strlen(ctx->buf) + 1;
	fputs(ctx->buf + 3, ctx->f);
	ind2 = indent + strlen(ctx->buf) - 3;
	if (((1L << ((long)ip->opcode)) &
	     ((1L << ((long)op_pineq)) | (1L << ((long)op_pinoc)) |
	      (1L << ((long)op_vareq)) | (1L << ((long)op_pin)) |
	      (1L << ((long)op_pinref)) | (1L << ((long)op_var)) |
	      (1L << ((long)op_alwaysconn)))) != 0)
	{
	    sprintf(ctx->buf, "%d", ip->ival);
	    fprintf(ctx->f, "[%s]", ctx->buf);
	    ind2 += strlen(ctx->buf) + 2;
	}
	if (ip->arg1 != NULL || ip->arg2 != NULL || ip->arg3 != NULL)
	{
	    putc('(', ctx->f);
	    ind2++;
	    if (ip->arg1 != NULL)
		dump(ip->arg1, ind2, ctx);
	    if (ip->arg2 != NULL || ip->arg3 != NULL)
	    {
		fprintf(ctx->f, ",\n");
		fprintf(ctx->f, "%*s", (int)ind2, "");
		if (ip->arg2 != NULL)
		    dump(ip->arg2, ind2, ctx);
		if (ip->arg3 != NULL)
		{
		    fprintf(ctx->f, ",\n");
		    fprintf(ctx->f, "%*s", (int)ind2, "");
		    dump(ip->arg3, ind2, ctx);
		}
	    }
	    putc(')', ctx->f);
	}
	if (ip->next != NULL)
	{
	    fprintf(ctx->f, ";\n");
	    fprintf(ctx->f, "%*s", (int)indent, "");
	}
	if (ip == ctx->iphigh)
	    putc(136, ctx->f);
	ip = ip->next;
    }
}

/*
 *---------------------------------------------------------------------
 * dumptree --
 *---------------------------------------------------------------------
 */

static void
dumptree(FILE *f_, instrrec *ip, instrrec *iphigh_,
	 struct compilepage_ctx *outer)
{
    struct dumptree_ctx ctx;

    ctx.outer = outer;
    ctx.f = f_;
    ctx.iphigh = iphigh_;
    dump(ip, 0L, &ctx);
    putc('\n', ctx.f);
}

/*
 *---------------------------------------------------------------------
 * debugtree --
 *---------------------------------------------------------------------
 */

static void
debugtree(instrrec *ip, instrrec *iphigh, struct compilepage_ctx *ctx)
{
    if (ip == NULL)
	ip = ctx->ipbase;
    dumptree(stdout, ip, iphigh, ctx);
}


/*
 *---------------------------------------------------------------------
 * isinert --
 *---------------------------------------------------------------------
 */

static boolean
isinert(log_grec *g, struct compilepage_ctx *ctx)
{
    return (!strcmp(g->kind->name, "LED") || !strcmp(g->kind->name, "7SEG") ||
	    strlist_find(ctx->inertlist, g->kind->name) != NULL);
}

/* Context shared by parseterm() and its nested helper functions */
struct parseterm_ctx
{
    struct compilepage_ctx *outer;
    instrrec *ip;
    long ins;
    boolean done;
};

/*
 *---------------------------------------------------------------------
 * badop --
 *---------------------------------------------------------------------
 */

static void
badop(struct parseterm_ctx *ctx)
{
    char STR2[256];

    sprintf(STR2, "%s: bad opcode (%.2lX)", ctx->outer->g->kind->name,
	    ctx->ins & 0xff);
    error(STR2, ctx->outer);
}

/*
 *---------------------------------------------------------------------
 * parsepin --
 *---------------------------------------------------------------------
 */

static instrrec *
parsepin(struct parseterm_ctx *ctx)
{
    instrrec *ip;

    ip = parseterm(ctx->outer);
    if (ip->opcode == op_pin)
	ip->opcode = op_pinref;
    else
	badop(ctx);
    return ip;
}

/*
 *---------------------------------------------------------------------
 * getpnum --
 *---------------------------------------------------------------------
 */

static long
getpnum(struct parseterm_ctx *ctx)
{
    long Result;

    if (ctx->outer->proc[ctx->outer->pc - 1] < 128)
    {
	Result = ctx->outer->proc[ctx->outer->pc - 1] - 64;
	ctx->outer->pc++;
    }
    else
    {
	Result = ctx->outer->proc[ctx->outer->pc - 1] +
		 (ctx->outer->proc[ctx->outer->pc] - 32) * 128 - 64;
	ctx->outer->pc += 2;
    }
    return Result;
}

/*
 *---------------------------------------------------------------------
 * findpin --
 *---------------------------------------------------------------------
 */

static long
findpin(long i, struct parseterm_ctx *ctx)
{
    return ((long)ctx->outer->gpins[i - 1]->temp);
}

/*
 *---------------------------------------------------------------------
 * findvar --
 *---------------------------------------------------------------------
 */

static long
findvar(long i, struct parseterm_ctx *ctx)
{
    long Result;

    Result = ctx->outer->curpvar + i;
    if (i >= ctx->outer->numvar)
	ctx->outer->numvar = i + 1;
    return Result;
}

/*
 *---------------------------------------------------------------------
 * checkcomment --
 *---------------------------------------------------------------------
 */

static void
checkcomment(struct parseterm_ctx *ctx)
{
    char s[256];
    long i, len;
    char STR1[256], STR2[256];

    s[ctx->outer->proc[ctx->outer->pc - 1] - 32] = '\0';
    len = strlen(s);
    /* p2c: Note: Modification of string length may translate incorrectly */
    for (i = 0; i < len; i++)
	s[i] = ctx->outer->proc[ctx->outer->pc + i];
    ctx->done = false;
    if (strncmp(s, "FORCE_DRIVEN ", 13L) || strlen(s) <= 13 ||
	!strsubset(strcpy(STR1, s + 13), "0123456789"))
	return;
    ctx->ip->opcode = op_alwaysconn;
    ctx->ip->ival = findpin(strtol(strcpy(STR2, s + 13), NULL, 0), ctx);
    ctx->outer->forcecount++;
    ctx->done = true;
}


/* Parse a GDL definition into a tree */

/*
 *---------------------------------------------------------------------
 * parseterm --
 *---------------------------------------------------------------------
 */

static instrrec *
parseterm(struct compilepage_ctx *outer)
{
    struct parseterm_ctx ctx;
    instrrec *ip1, **ipp;
    long i;
    na_long tempvars;
    char STR1[54];

    ctx.outer = outer;
    newinstr(&ctx.ip, outer);
    do
    {
	ctx.done = true;
	ctx.ins = outer->proc[outer->pc - 1];
	outer->pc++;
	switch (ctx.ins / 16)
	{
	    case 0:
		switch (ctx.ins)
		{
		    case 0: /*stray end-of-program*/
			ctx.ip->opcode =
				op_iffalse; /*closest thing to a real "nop"*/
			break;

		    case 1:
		    case 2:
		    case 15: /*NOP, stray END and ELSE*/
			ctx.done = false;
			break;

		    case 3:
		    case 4:
		    case 5:
		    case 6:
		    case 7:
		    case 8: /*IF's*/
			outer->oldinstrcount++;
			switch (ctx.ins)
			{
			    case 3:
				ctx.ip->opcode = op_if;
				break;

			    case 4:
				ctx.ip->opcode = op_ifnone;
				break;

			    case 5:
				ctx.ip->opcode = op_ifzero;
				break;

			    case 6:
				ctx.ip->opcode = op_ifone;
				break;

			    case 7:
				ctx.ip->opcode = op_ifconn;
				break;

			    case 8:
				ctx.ip->opcode = op_ifzn;
				break;
			}
			ctx.ip->arg1 = parseterm(outer);
			ctx.ip->arg2 = NULL;
			ctx.ip->arg3 = NULL;
			ipp = &ctx.ip->arg2;
			while (outer->proc[outer->pc - 1] >= 32 ||
			       ((1L << outer->proc[outer->pc - 1]) & 0x8005L) ==
				       0)
			{
			    ip1 = parseterm(outer);
			    *ipp = ip1;
			    ipp = &ip1->next;
			}
			if (outer->proc[outer->pc - 1] == '\017')
			{
			    outer->pc++;
			    ipp = &ctx.ip->arg3;
			    while (outer->proc[outer->pc - 1] >= 32 ||
				   ((1L << outer->proc[outer->pc - 1]) & 0x5) ==
					   0)
			    {
				ip1 = parseterm(outer);
				*ipp = ip1;
				ipp = &ip1->next;
			    }
			}
			if (outer->proc[outer->pc - 1] == '\002')
			    outer->pc++;
			break;

		    default:
			badop(&ctx);
			break;
		}
		break;

	    case 1:
		switch (ctx.ins & 15)
		{
		    case 0: /*ppin=x*/
			outer->oldinstrcount++;
			ctx.ip->opcode = op_pineq;
			ctx.ip->ival = outer->baseppin + getpnum(&ctx);
			ctx.ip->arg1 = parseterm(outer);
			break;

		    case 1: /*ppin<x*/
			outer->oldinstrcount++;
			ctx.ip->opcode = op_pinoc;
			ctx.ip->ival = outer->baseppin + getpnum(&ctx);
			ctx.ip->arg1 = parseterm(outer);
			break;

		    case 2: /*CALL*/
			logsima_action.lact->actflag = false;
			*logsima_action.lact->actstr = '\0';
			logsima_action.lact->actx = 0;
			(*logsima_action.lact->hook2->send_gengate)(outer->g,
								    "INERT");
			if (logsima_action.lact->actflag)
			{
			    if (*logsima_action.lact->actstr != '\0')
			    {
				tempvars = outer->g->vars;
				ctx.ip->opcode = op_iftrue;
				ipp = &ctx.ip->arg2;
				for (i = 0; i <= 15; i++)
				{ /*ord('P') - i*/
				    if (strposc(logsima_action.lact->actstr,
						(char)(i + 'A'), 1L) != 0)
				    {
					outer->oldinstrcount++;
					newinstr(ipp, outer);
					(*ipp)->opcode = op_vareq;
					(*ipp)->ival = outer->basepvar + i;
					newinstr(&(*ipp)->arg1, outer);
					if ((((unsigned long)tempvars) &
					     (1L << (15 - i))) != 0)
					    (*ipp)->arg1->opcode = op_one;
					else
					    (*ipp)->arg1->opcode = op_zero;
					ipp = &(*ipp)->next;
				    }
				}
			    }
			    else
				ctx.done = false;
			}
			else if (logsima_action.lact->actx == -42)
			{
			    outer->gcontrol = outer->g;
			    outer->inertcount--;
			    ctx.done = false;
			}
			else
			{
			    sprintf(STR1,
				    "Instance cannot contain Pascal-defined "
				    "gate %s",
				    outer->g->kind->name);
			    error(STR1, outer);
			}
			outer->pc += outer->proc[outer->pc] - 126;
			break;

		    case 6: /*comment*/
			checkcomment(&ctx);
			outer->pc += outer->proc[outer->pc - 1] - 31;
			break;

		    case 7: /*INST*/
			if (outer->proc[outer->pc - 1] > '"')
			    outer->curppin +=
				    (outer->proc[outer->pc + 1] - 32) * 128 +
				    outer->proc[outer->pc] - 64;
			if (outer->proc[outer->pc - 1] > '$')
			    outer->curpvar +=
				    (outer->proc[outer->pc + 3] - 32) * 128 +
				    outer->proc[outer->pc + 2] - 64;
			outer->pc += outer->proc[outer->pc - 1] - 33;
			ctx.done = false;
			break;

		    case 8: /*pvar=x*/
			outer->oldinstrcount++;
			ctx.ip->opcode = op_vareq;
			ctx.ip->ival = outer->basepvar + getpnum(&ctx);
			ctx.ip->arg1 = parseterm(outer);
			break;

		    case 9: /*pvar=not pvar*/
			outer->oldinstrcount++;
			ctx.ip->opcode = op_vareq;
			ctx.ip->ival = outer->basepvar + getpnum(&ctx);
			newinstr(&ctx.ip->arg1, outer);
			ctx.ip->arg1->opcode = op_not;
			newinstr(&ctx.ip->arg1->arg1, outer);
			ctx.ip->arg1->arg1->opcode = op_var;
			ctx.ip->arg1->arg1->ival = ctx.ip->ival;
			break;

		    case 10: /*pvar=zero*/
			outer->oldinstrcount++;
			ctx.ip->opcode = op_vareq;
			ctx.ip->ival = outer->basepvar + getpnum(&ctx);
			newinstr(&ctx.ip->arg1, outer);
			ctx.ip->arg1->opcode = op_zero;
			break;

		    case 11: /*pvar=one*/
			outer->oldinstrcount++;
			ctx.ip->opcode = op_vareq;
			ctx.ip->ival = outer->basepvar + getpnum(&ctx);
			newinstr(&ctx.ip->arg1, outer);
			ctx.ip->arg1->opcode = op_one;
			break;

		    case 12: /*pin=PULLDN*/
			outer->oldinstrcount++;
			ctx.ip->opcode = op_pulldn;
			ctx.ip->arg1 = parsepin(&ctx);
			break;

		    case 13: /*pin=PULLUP*/
			outer->oldinstrcount++;
			ctx.ip->opcode = op_pullup;
			ctx.ip->arg1 = parsepin(&ctx);
			break;

		    case 14: /*high pin=x*/
			outer->oldinstrcount++;
			ctx.ip->opcode = op_pineq;
			ctx.ip->ival =
				findpin(outer->proc[outer->pc - 1] + 1L, &ctx);
			outer->pc++;
			ctx.ip->arg1 = parseterm(outer);
			break;

		    case 15: /*high pin<x*/
			outer->oldinstrcount++;
			ctx.ip->opcode = op_pinoc;
			ctx.ip->ival =
				findpin(outer->proc[outer->pc - 1] + 1L, &ctx);
			outer->pc++;
			ctx.ip->arg1 = parseterm(outer);
			break;

		    default:
			badop(&ctx);
			break;
		}
		break;

	    case 2:
	    case 3: /*pin=x*/
		outer->oldinstrcount++;
		ctx.ip->opcode = op_pineq;
		ctx.ip->ival = findpin(ctx.ins - 31, &ctx);
		ctx.ip->arg1 = parseterm(outer);
		break;

	    case 4:
	    case 5: /*pin<x*/
		outer->oldinstrcount++;
		ctx.ip->opcode = op_pinoc;
		ctx.ip->ival = findpin(ctx.ins - 63, &ctx);
		ctx.ip->arg1 = parseterm(outer);
		break;

	    case 6: /*var=x*/
		outer->oldinstrcount++;
		ctx.ip->opcode = op_vareq;
		ctx.ip->ival = findvar(ctx.ins & 15, &ctx);
		ctx.ip->arg1 = parseterm(outer);
		break;

	    case 7: /*var=not var*/
		outer->oldinstrcount++;
		ctx.ip->opcode = op_vareq;
		ctx.ip->ival = findvar(ctx.ins & 15, &ctx);
		newinstr(&ctx.ip->arg1, outer);
		ctx.ip->arg1->opcode = op_not;
		newinstr(&ctx.ip->arg1->arg1, outer);
		ctx.ip->arg1->arg1->opcode = op_var;
		ctx.ip->arg1->arg1->ival = ctx.ip->ival;
		break;

	    case 8: /*var=zero*/
		outer->oldinstrcount++;
		ctx.ip->opcode = op_vareq;
		ctx.ip->ival = findvar(ctx.ins & 15, &ctx);
		newinstr(&ctx.ip->arg1, outer);
		ctx.ip->arg1->opcode = op_zero;
		break;

	    case 9: /*var=one*/
		outer->oldinstrcount++;
		ctx.ip->opcode = op_vareq;
		ctx.ip->ival = findvar(ctx.ins & 15, &ctx);
		newinstr(&ctx.ip->arg1, outer);
		ctx.ip->arg1->opcode = op_one;
		break;

	    case 10:
	    case 11:
		switch (ctx.ins & 31)
		{
		    case 0: /*AND*/
			ctx.ip->opcode = op_and;
			ctx.ip->arg1 = parseterm(outer);
			ctx.ip->arg2 = parseterm(outer);
			break;

		    case 1: /*NAND*/
			ctx.ip->opcode = op_nand;
			ctx.ip->arg1 = parseterm(outer);
			ctx.ip->arg2 = parseterm(outer);
			break;

		    case 2: /*OR*/
			ctx.ip->opcode = op_or;
			ctx.ip->arg1 = parseterm(outer);
			ctx.ip->arg2 = parseterm(outer);
			break;

		    case 3: /*NOR*/
			ctx.ip->opcode = op_nor;
			ctx.ip->arg1 = parseterm(outer);
			ctx.ip->arg2 = parseterm(outer);
			break;

		    case 4: /*XOR*/
			ctx.ip->opcode = op_xor;
			ctx.ip->arg1 = parseterm(outer);
			ctx.ip->arg2 = parseterm(outer);
			break;

		    case 5: /*NOT*/
			ctx.ip->opcode = op_not;
			ctx.ip->arg1 = parseterm(outer);
			break;

		    case 6: /*RISE*/
			ctx.ip->opcode = op_rise;
			ctx.ip->arg1 = parsepin(&ctx);
			break;

		    case 7: /*FALL*/
			ctx.ip->opcode = op_fall;
			ctx.ip->arg1 = parsepin(&ctx);
			break;

		    case 8: /*ZERO*/
			ctx.ip->opcode = op_zero;
			break;

		    case 9:
		    case 15: /*ONE*/
			ctx.ip->opcode = op_one;
			break;

		    case 10: /*SAME*/
			ctx.ip->opcode = op_same;
			ctx.ip->arg1 = parsepin(&ctx);
			ctx.ip->arg2 = parsepin(&ctx);
			break;

		    case 11: /*ppin*/
			ctx.ip->opcode = op_pin;
			ctx.ip->ival = outer->baseppin + getpnum(&ctx);
			break;

		    case 12: /*pvar*/
			ctx.ip->opcode = op_var;
			ctx.ip->ival = outer->basepvar + getpnum(&ctx);
			break;

		    case 13: /*FIX*/
			ctx.ip->opcode = op_fix0;
			ctx.ip->arg1 = parseterm(outer);
			break;

		    case 14: /*AMP*/
			ctx.done = false;
			break;

		    case 16: /*high pin*/
			ctx.ip->opcode = op_pin;
			ctx.ip->ival =
				findpin(outer->proc[outer->pc - 1] + 1L, &ctx);
			outer->pc++;
			break;

		    case 17: /*STRONG*/
			ctx.ip->opcode = op_strong;
			ctx.ip->arg1 = parsepin(&ctx);
			break;

		    default:
			badop(&ctx);
			break;
		}
		break;

	    case 12:
	    case 13: /*pin*/
		ctx.ip->opcode = op_pin;
		ctx.ip->ival = findpin(ctx.ins - 191, &ctx);
		break;

	    case 14: /*var*/
		ctx.ip->opcode = op_var;
		ctx.ip->ival = findvar(ctx.ins & 15, &ctx);
		break;

	    case 15: /*NOT var*/
		ctx.ip->opcode = op_not;
		newinstr(&ctx.ip->arg1, outer);
		ctx.ip->arg1->opcode = op_var;
		ctx.ip->arg1->ival = findvar(ctx.ins & 15, &ctx);
		break;

	    default:
		badop(&ctx);
		break;
	}
    } while (!ctx.done);
    return ctx.ip;
}


/*
 *---------------------------------------------------------------------
 * getpindata --
 *---------------------------------------------------------------------
 */

/* Find out which pins are inputs and which are outputs */
static void
getpindata(pdrec **pindata, long numpins, uchar *proc,
	   struct compilepage_ctx *ctx)
{
    long i, pc;
    pdrec *pd;

    if (*pindata != NULL)
	return;
    *pindata = (pdrec *)Malloc(numpins * sizeof(pdrec));
    for (i = 0; i < numpins; i++)
    {
	pd = &(*pindata)[i];
	pd->isinput = false;
	pd->isoutput = false;
    }
    pc = 1;
    while (proc[pc - 1] != '\0')
    {
	switch (proc[pc - 1])
	{
	    case 30:
	    case 31: /*output to high-numbered pin*/
		(*pindata)[proc[pc]].isoutput = true;
		pc += 2;
		break;

	    case 176: /*input from high-numbered pin*/
		(*pindata)[proc[pc]].isinput = true;
		pc += 2;
		break;

	    case 28:
	    case 29: /*pull-up or pull-down*/
		pc++;
		if (proc[pc - 1] == 176)
		{
		    (*pindata)[proc[pc]].isoutput = true;
		    pc += 2;
		}
		else if (proc[pc - 1] >= 192 && proc[pc - 1] <= 223)
		{
		    (*pindata)[proc[pc - 1] & 31].isoutput = true;
		    pc++;
		}
		break;

	    case 16:
	    case 17:
	    case 24:
	    case 25:
	    case 26:
	    case 27:
	    case 171:
	    case 172:
		pc += (proc[pc] >= 128) + 2;
		break;

	    case 18:
	    case 22:
	    case 23:
	    case 170:
		pc += length_16(proc, pc);
		break;

	    default:
		if (proc[pc - 1] >= 32 && proc[pc - 1] <= 95)
		{
		    /*output to low-numbered pin*/
		    (*pindata)[proc[pc - 1] & 31].isoutput = true;
		    pc++;
		}
		else if (proc[pc - 1] >= 192 && proc[pc - 1] <= 223)
		{
		    /*input from low-numbered pin*/
		    (*pindata)[proc[pc - 1] & 31].isinput = true;
		    pc++;
		}
		else
		    pc++;
		break;
	}
    }
}


/*
 *---------------------------------------------------------------------
 * setbytes --
 *---------------------------------------------------------------------
 */

static long
setbytes(long bits, struct compilepage_ctx *ctx)
{
    return ((bits + 63) / 32 * 4);
}

/* Context shared by parsegates() and its nested helper functions */
struct parsegates_ctx
{
    struct compilepage_ctx *outer;
};

/*
 *---------------------------------------------------------------------
 * subupdate --
 *---------------------------------------------------------------------
 */

static void
subupdate(log_grec *g1, struct parsegates_ctx *ctx)
{
    log_nrec **ports;
    long i;
    log_action *lact;
    long numports;

    lact = logsima_action.lact;
    ports = (log_nrec **)Malloc(ctx->outer->numports * sizeof(log_nrec *));
    ctx->outer->n = lact->nbase;
    while (ctx->outer->n != NULL)
    { /*save global "node^.temp.i" for reentrant code*/
	if ((long)ctx->outer->n->temp != LONG_MIN)
	    ports[-(long)ctx->outer->n->temp - 1] = ctx->outer->n;
	ctx->outer->n = ctx->outer->n->next;
    }
    updateinstance(g1);
    ctx->outer->n = lact->nbase;
    while (ctx->outer->n != NULL)
    { /*restore "node^.temp.i" information*/
	ctx->outer->n->temp = (na_long)LONG_MIN;
	ctx->outer->n = ctx->outer->n->next;
    }
    numports = ctx->outer->numports;
    for (i = 1; i <= numports; i++)
	ports[i - 1]->temp = (na_long)(-i);
}


/*
 *---------------------------------------------------------------------
 * parsegates --
 *---------------------------------------------------------------------
 */

static void
parsegates(struct compilepage_ctx *outer)
{
    struct parsegates_ctx ctx;
    long i, j, num, best, setsize, first, numg, previnstrcount;
    long *defs, *tdefs;
    log_grec *g1;
    gaterec *glist;
    instinfo *instii;
    dependrec *dep;
    instrrec *ip, **ipp;
    log_16_kindinfo *ki;
    boolean any;
    gaterec *gate;
    char STR2[256];
    long numpins2, numpins;
    long SET[257];
    long SET1[257];
    long SET2[257];
    pdrec *pd;
    long SET3[257];
    long SET4[257];


    ctx.outer = outer;
    /* Collect a list of all gates in the definition */
    g1 = logsima_action.lact->gbase[outer->hdef->pgnum - 1];
    i = 0;
    while (g1 != NULL)
    {
	if (gateinbox(outer->mybox, g1) && g1 != outer->gtempl)
	{
	    if (g1->kind->simtype == logsima_tool_16)
		i++;
	    outer->inertcount++;
	}
	g1 = g1->next;
    }
    glist = (gaterec *)Malloc(i * sizeof(gaterec));
    numg = 0;
    g1 = logsima_action.lact->gbase[outer->hdef->pgnum - 1];
    while (g1 != NULL && outer->okay)
    {
	if (g1 != outer->gtempl && g1->kind->simtype == logsima_tool_16 &&
	    gateinbox(outer->mybox, g1) && !isinert(g1, outer))
	{
	    if (isinstance(g1) != NULL)
	    { /* a sub-instance gate */
		subupdate(g1, &ctx);
		instii = (instinfo *)g1->info;
		if (instii->hdef->gtempl != g1)
		{ /* not a template gate */
		    dep = outer->hdef->depends;
		    while (dep != NULL && dep->hdef != instii->hdef)
			dep = dep->next;
		    if (dep == NULL)
		    {
			dep = (dependrec *)Malloc(sizeof(dependrec));
			dep->hdef = instii->hdef;
			dep->hdefstamp = instii->hdef->curstamp;
			dep->next = outer->hdef->depends;
			outer->hdef->depends = dep;
		    }
		    if (instii->okay)
		    {
			numg++;
			gate = &glist[numg - 1];
			gate->gp = g1;
			gate->numpins = instii->hdef->numports;
			gate->pins = instii->pins;
			gate->pproc = instii->hdef->proc;
			if (outer->optlevel >= 2)
			    getpindata(&instii->hdef->pindata,
				       (long)gate->numpins, gate->pproc, outer);
			gate->pd = instii->hdef->pindata;
			outer->subcount++;
		    }
		    else
		    {
			if (instii->hdef != outer->hdef)
			{
			    sprintf(STR2, "Sub-instance %s is not complete",
				    instii->hdef->name);
			    showcontrol(outer->hdef, STR2);
			}
			outer->okay = false;
		    }
		}
	    }
	    else
	    {
		numg++;
		gate = &glist[numg - 1];
		gate->gp = g1;
		gate->numpins = g1->kind->numpins;
		gate->pins = g1->pin;
		gate->pproc = g1->kind->proc;
		ki = (log_16_kindinfo *)g1->kind->info;
		if (outer->optlevel >= 2)
		    getpindata((pdrec **)(&ki->info), (long)gate->numpins,
			       gate->pproc, outer);
		gate->pd = (pdrec *)ki->info;
	    }
	}
	g1 = g1->next;
    }

    /* Assign numbers for internal nodes */
    if (outer->okay)
    {
	for (i = 0; i < numg; i++)
	{
	    gate = &glist[i];
	    numpins = gate->numpins;
	    for (j = 0; j < numpins; j++)
	    {
		if ((long)gate->pins[j]->temp == LONG_MIN)
		{
		    gate->pins[j]->temp = (na_long)outer->curppin;
		    outer->curppin++;
		}
	    }
	}
    }

    /* Sort gates into mostly "causal" order */
    if (outer->optlevel >= 2 && outer->okay)
    {
	setsize = setbytes(outer->curppin + outer->numports, outer);
	defs = (long *)Malloc(setsize);
	P_addsetr(P_expset(defs, 0L), 0, (int)(outer->numports - 1));
	if (vddsig->np->simtype == logsima_tool_16 &&
	    (long)vddsig->np->temp != LONG_MIN)
	    P_addset(defs, (int)((long)vddsig->np->temp + outer->numports));
	if (gndsig->np->simtype == logsima_tool_16 &&
	    (long)gndsig->np->temp != LONG_MIN)
	    P_addset(defs, (int)((long)gndsig->np->temp + outer->numports));
	tdefs = (long *)Malloc(setsize);
	for (i = 0; i < numg; i++)
	{
	    gate = &glist[i];
	    gate->ins = (long *)Malloc(setsize);
	    P_expset(gate->ins, 0L);
	    gate->outs = (long *)Malloc(setsize);
	    P_expset(gate->outs, 0L);
	    numpins2 = gate->numpins;
	    for (j = 0; j < numpins2; j++)
	    {
		pd = &gate->pd[j];
		num = (long)gate->pins[j]->temp + outer->numports;
		if (num <= setmax)
		{
		    if (pd->isinput)
			P_addset(gate->ins, (int)num);
		    if (pd->isoutput)
		    {
			P_addset(gate->outs, (int)num);
			if (num < outer->numports)
			    P_remset(defs, (int)num);
		    }
		}
	    }
	}
	first = 1;
	while (first < numg)
	{
	    any = false;
	    i = first;
	    while (i <= numg)
	    {
		if (!P_subset(glist[i - 1].ins, defs))
		{
		    i++;
		    continue;
		}
		if (i == first)
		    i++;
		else
		    na_exch((void *)(&glist[i - 1]),
			    (void *)(&glist[first - 1]), sizeof(gaterec));
		P_setunion(defs, defs, glist[first - 1].outs);
		first++;
		any = true;
	    }
	    if (any)
		continue;
	    best = LONG_MAX;
	    for (i = first; i <= numg; i++)
	    {
		P_setdiff(tdefs, glist[i - 1].ins, defs);
		num = na_setcard(tdefs);
		if (num < best)
		{
		    best = num;
		    j = i;
		}
	    }
	    na_exch((void *)(&glist[j - 1]), (void *)(&glist[first - 1]),
		    sizeof(gaterec));
	    P_setunion(defs, defs, glist[first - 1].outs);
	    first++;
	}
    }

    /* Parse the GDL definitions of the gates */
    ipp = &outer->ipbase;
    if (outer->okay)
    {
	for (i = 0; i < numg; i++)
	{
	    gate = &glist[i];
	    outer->g = gate->gp;
	    outer->proc = gate->pproc;
	    outer->gpins = gate->pins;
	    outer->baseppin = outer->curppin;
	    outer->basepvar = outer->curpvar;
	    outer->numvar = 0;
	    outer->pc = 1;
	    while (outer->okay && outer->proc[outer->pc - 1] != '\0')
	    {
		previnstrcount = outer->oldinstrcount;
		outer->ip1 = parseterm(outer);
		if (outer->oldinstrcount > previnstrcount)
		    outer->gatecount++;
		if (outer->ip1->opcode == op_zero) /*more suitable "null" stmt*/
		    outer->ip1->opcode = op_iffalse;
		if (outer->isverbose)
		{
		    printf("parsed: ");
		    dumptree(stdout, outer->ip1, NULL, outer);
		}
		*ipp = outer->ip1;
		ipp = &outer->ip1->next;
	    }
	    outer->curpvar += outer->numvar;
	}
    }
    outer->inertcount -= outer->gatecount;
    outer->gatecount -= outer->subcount;

    /* Create bogus instrs to handle Vdd and Gnd */
    if (!outer->okay)
	return;
    if (vddsig->np->simtype == logsima_tool_16 &&
	(long)vddsig->np->temp != LONG_MIN)
    {
	newinstr(&ip, outer);
	ip->next = outer->ipbase;
	ip->opcode = op_pineq;
	ip->ival = (long)vddsig->np->temp;
	newinstr(&ip->arg1, outer);
	ip->arg1->opcode = op_one;
	outer->ipbase = ip;
	outer->oldinstrcount++;
    }
    if (gndsig->np->simtype != logsima_tool_16 ||
	(long)gndsig->np->temp == LONG_MIN)
	return;
    newinstr(&ip, outer);
    ip->next = outer->ipbase;
    ip->opcode = op_pineq;
    ip->ival = (long)gndsig->np->temp;
    newinstr(&ip->arg1, outer);
    ip->arg1->opcode = op_zero;
    outer->ipbase = ip;
    outer->oldinstrcount++;
} /*parsegates*/


/* Simplify a procedure tree */

/*
 *---------------------------------------------------------------------
 * checkconn --
 *---------------------------------------------------------------------
 */

static boolean
checkconn(instrrec *ip, struct compilepage_ctx *ctx)
{
    boolean Result;

    switch (ip->opcode)
    {
	case op_and:
	case op_nand:
	case op_or:
	case op_nor:
	case op_xor:
	    Result = (checkconn(ip->arg1, ctx) || checkconn(ip->arg2, ctx));
	    break;

	case op_not:
	    Result = checkconn(ip->arg1, ctx);
	    break;

	case op_same:
	case op_var:
	case op_fix0:
	case op_fix1:
	case op_rise:
	case op_fall:
	    Result = true;
	    break;

	case op_pin:
	case op_pinref:
	    Result = (((1L << ((long)log_none)) &
		       ctx->things[ip->ival + ctx->thingnodes].poss) == 0);
	    break;

	default:
	    Result = false;
	    break;
    }
    return Result;
}

/*
 *---------------------------------------------------------------------
 * cmptrees --
 *---------------------------------------------------------------------
 */

static boolean
cmptrees(instrrec *ip1, instrrec *ip2, struct compilepage_ctx *ctx)
{
    if (ip1 == NULL)
	return (ip2 == NULL);
    else if (ip2 == NULL)
	return false;
    else if (ip1->opcode != ip2->opcode)
	return false;
    else if (ip1->ival != ip2->ival &&
	     ((1L << ((long)ip1->opcode)) &
	      ((1L << ((long)op_pineq)) | (1L << ((long)op_pinoc)) |
	       (1L << ((long)op_vareq)) | (1L << ((long)op_pin)) |
	       (1L << ((long)op_pinref)) | (1L << ((long)op_var)))) != 0)
	return false;
    else if (!cmptrees(ip1->arg1, ip2->arg1, ctx))
	return false;
    else if (!cmptrees(ip1->arg2, ip2->arg2, ctx))
	return false;
    else if (!cmptrees(ip1->arg3, ip2->arg3, ctx))
	return false;
    else
	return true;
}

/*
 *---------------------------------------------------------------------
 * treecontains --
 *---------------------------------------------------------------------
 */

static boolean
treecontains(instrrec *ip1, instrrec *ip2, struct compilepage_ctx *ctx)
{
    if (ip1 == NULL)
	return false;
    else
	return (cmptrees(ip1, ip2, ctx) || treecontains(ip1->arg1, ip2, ctx) ||
		treecontains(ip1->arg2, ip2, ctx) ||
		treecontains(ip1->arg3, ip2, ctx));
}

/*
 *---------------------------------------------------------------------
 * treerefers --
 *---------------------------------------------------------------------
 */

static boolean
treerefers(instrrec *ip, long num, struct compilepage_ctx *ctx)
{
    boolean Result;

    if (ip == NULL)
	return false;
    if (treerefers(ip->arg1, num, ctx) || treerefers(ip->arg2, num, ctx) ||
	treerefers(ip->arg3, num, ctx))
	return true;
    switch (ip->opcode)
    {
	case op_pin:
	case op_pinref:
	case op_pineq:
	case op_pinoc:
	    Result = (num == ip->ival + ctx->thingnodes);
	    break;

	/*$if false$
               op_pin:
                  if (num = ip^.ival + thingnodes) then
                     treerefers := true
                  else
                     begin
                        treerefers := false;
                        with things^[ip^.ival + thingnodes] do
                           if hasstats and (defn <> nil) and
                              optdelay and (wasdef = 1) and
                              (defn^.opcode = op_pineq) then
                              begin
                                 wasdef := 2;   {avoid recursion}
                                 if treerefers(defn^.arg1, num) then
                                    treerefers := true;
                                 wasdef := 1;
                              end;
                     end;
$end$*/
	case op_var:
	case op_vareq:
	    Result = (num == ip->ival + ctx->thingvars);
	    break;

	default:
	    Result = false;
	    break;
    }
    return Result;
}

/*
 *---------------------------------------------------------------------
 * cyclicdefn --
 *---------------------------------------------------------------------
 */

static boolean
cyclicdefn(instrrec *ip, long num, boolean inside, struct compilepage_ctx *ctx)
{
    boolean Result;
    noderec *node;

    if (ip == NULL)
	return false;
    if (cyclicdefn(ip->arg1, num, inside, ctx) ||
	cyclicdefn(ip->arg2, num, inside, ctx) ||
	cyclicdefn(ip->arg3, num, inside, ctx))
	return true;
    switch (ip->opcode)
    {
	case op_pin:
	    if (ip->ival + ctx->thingnodes == num && inside)
		Result = true;
	    else
	    {
		node = &ctx->things[ip->ival + ctx->thingnodes];
		if (ctx->hasstats && node->defn != NULL && ctx->optdelay &&
		    node->wasdef == 1 && node->defn->opcode == op_pineq)
		{
		    node->wasdef = 2; /*avoid recursion*/
		    Result = cyclicdefn(node->defn->arg1, num, true, ctx);
		    node->wasdef = 1;
		}
		else
		    Result = false;
	    }
	    break;

	default:
	    Result = false;
	    break;
    }
    return Result;
}

/*
 *---------------------------------------------------------------------
 * swapinstrs --
 *---------------------------------------------------------------------
 */

static void
swapinstrs(instrrec **ip1, instrrec **ip2, struct compilepage_ctx *ctx)
{
    instrrec *iptemp;

    iptemp = *ip1;
    *ip1 = *ip2;
    *ip2 = iptemp;
    ctx->changed = true;
}

/*
 *---------------------------------------------------------------------
 * makeinstr0 --
 *---------------------------------------------------------------------
 */

static instrrec *
makeinstr0(instrops code, struct compilepage_ctx *ctx)
{
    instrrec *ip;

    ip = (instrrec *)Malloc(sizeof(instrrec));
    ip->opcode = code;
    ip->arg1 = NULL;
    ip->arg2 = NULL;
    ip->arg3 = NULL;
    ip->next = NULL;
    ctx->changed = true;
    return ip;
}

/*
 *---------------------------------------------------------------------
 * makeinstr1 --
 *---------------------------------------------------------------------
 */

static instrrec *
makeinstr1(instrops code, instrrec *a1, struct compilepage_ctx *ctx)
{
    instrrec *ip;

    ip = (instrrec *)Malloc(sizeof(instrrec));
    ip->opcode = code;
    ip->arg1 = a1;
    ip->arg2 = NULL;
    ip->arg3 = NULL;
    ip->next = NULL;
    ctx->changed = true;
    return ip;
}

/*
 *---------------------------------------------------------------------
 * makeinstr2 --
 *---------------------------------------------------------------------
 */

static instrrec *
makeinstr2(instrops code, instrrec *a1, instrrec *a2,
	   struct compilepage_ctx *ctx)
{
    instrrec *ip;

    ip = (instrrec *)Malloc(sizeof(instrrec));
    ip->opcode = code;
    ip->arg1 = a1;
    ip->arg2 = a2;
    ip->arg3 = NULL;
    ip->next = NULL;
    ctx->changed = true;
    return ip;
}

/*
 *---------------------------------------------------------------------
 * makeinstr3 --
 *---------------------------------------------------------------------
 */

static instrrec *
makeinstr3(instrops code, instrrec *a1, instrrec *a2, instrrec *a3,
	   struct compilepage_ctx *ctx)
{
    instrrec *ip;

    ip = (instrrec *)Malloc(sizeof(instrrec));
    ip->opcode = code;
    ip->arg1 = a1;
    ip->arg2 = a2;
    ip->arg3 = a3;
    ip->next = NULL;
    ctx->changed = true;
    return ip;
}

/*
 *---------------------------------------------------------------------
 * makefix0 --
 *---------------------------------------------------------------------
 */

static instrrec *
makefix0(instrrec *arg, struct compilepage_ctx *ctx)
{
    return (makeinstr1(op_fix0, arg, ctx));
}

/*
 *---------------------------------------------------------------------
 * makefix1 --
 *---------------------------------------------------------------------
 */

static instrrec *
makefix1(instrrec *arg, struct compilepage_ctx *ctx)
{
    return (makeinstr1(op_fix1, arg, ctx));
}

/*
 *---------------------------------------------------------------------
 * copytree --
 *---------------------------------------------------------------------
 */

static instrrec *
copytree(instrrec *ip, struct compilepage_ctx *ctx)
{
    instrrec *Result, *ip2;
    noderec *node;

    if (ip == NULL)
	return NULL;
    ip2 = (instrrec *)Malloc(sizeof(instrrec));
    ip2->opcode = ip->opcode;
    ip2->ival = ip->ival;
    ip2->arg1 = copytree(ip->arg1, ctx);
    ip2->arg2 = copytree(ip->arg2, ctx);
    ip2->arg3 = copytree(ip->arg3, ctx);
    ip2->next = copytree(ip->next, ctx);
    Result = ip2;
    switch (ip2->opcode)
    {
	case op_pin:
	case op_pinref:
	    node = &ctx->things[ip->ival + ctx->thingnodes];
	    node->wasused++;
	    break;

	case op_var:
	    node = &ctx->things[ip->ival + ctx->thingvars];
	    node->wasused++;
	    break;
    }
    return Result;
}

/*
 *---------------------------------------------------------------------
 * replacetree --
 *---------------------------------------------------------------------
 */

static void
replacetree(instrrec **ip, instrrec *ip2, struct compilepage_ctx *ctx)
{
    disposetree(ip, ctx);
    *ip = ip2;
    ctx->changed = true;
}

/*
 *---------------------------------------------------------------------
 * chgop --
 *---------------------------------------------------------------------
 */

static void
chgop(instrrec *ip, instrops opc, struct compilepage_ctx *ctx)
{
    if (ip->opcode != opc)
    {
	ip->opcode = opc;
	ctx->changed = true;
    }
}

/*
 *---------------------------------------------------------------------
 * killstmt --
 *---------------------------------------------------------------------
 */

static void
killstmt(instrrec *ip, struct compilepage_ctx *ctx)
{
    ip->opcode = op_iffalse;
    ctx->changed = true;
    disposetree(&ip->arg1, ctx);
    disposetree(&ip->arg2, ctx);
    disposetree(&ip->arg3, ctx);
}

/*
 *---------------------------------------------------------------------
 * invertable --
 *---------------------------------------------------------------------
 */

/* Change in "goodness" if we did makenot(arg) */
static long
invertable(instrrec *arg, struct compilepage_ctx *ctx)
{
    long Result;

    switch (arg->opcode)
    {
	case op_and:
	case op_nand:
	case op_or:
	case op_nor:
	case op_one:
	case op_zero:
	case op_none:
	    Result = 0;
	    break;

	case op_xor:
	    Result = invertable(arg->arg1, ctx) + invertable(arg->arg2, ctx);
	    break;

	case op_not:
	    if (ctx->truevars && arg->arg1->opcode == op_var &&
		arg->arg1->ival < 16)
		Result = 0; /*doesn't help since NOT V is primitive*/
	    else
		Result = 1;
	    break;

	case op_var:
	    if (ctx->truevars && arg->ival < 16)
		Result = 0;
	    else
		Result = -1;
	    break;

	default:
	    Result = -1;
	    break;
    }
    return Result;
}

/*
 *---------------------------------------------------------------------
 * makenot --
 *---------------------------------------------------------------------
 */

static instrrec *
makenot(instrrec *arg, struct compilepage_ctx *ctx)
{
    instrrec *Result;

    switch (arg->opcode)
    {
	case op_not:
	    Result = arg->arg1;
	    Free(arg);
	    break;

	case op_xor:
	    if (invertable(arg->arg1, ctx) >= 0)
	    {
		arg->arg1 = makenot(arg->arg1, ctx);
		Result = arg;
	    }
	    else if (invertable(arg->arg2, ctx) >= 0)
	    {
		arg->arg2 = makenot(arg->arg2, ctx);
		Result = arg;
	    }
	    else
		Result = makeinstr1(op_not, arg, ctx);
	    break;

	default:
	    Result = makeinstr1(op_not, arg, ctx);
	    break;
    }
    ctx->changed = true;
    return Result;
}

/*
 *---------------------------------------------------------------------
 * exprcost --
 *---------------------------------------------------------------------
 */

static long
exprcost(instrrec *ip, struct compilepage_ctx *ctx)
{
    long Result;

    if (ip == NULL)
	return 0;
    switch (ip->opcode)
    {
	case op_var:
	    Result = 20000;
	    break;

	default:
	    Result = exprcost(ip->arg1, ctx) + exprcost(ip->arg2, ctx) + 1;
	    break;
    }
    return Result;
}

/*
 *---------------------------------------------------------------------
 * expansioncost --
 *---------------------------------------------------------------------
 */

static long
expansioncost(instrrec *ip, struct compilepage_ctx *ctx)
{
    long Result, c;

    c = exprcost(ip, ctx);
    switch (c)
    {
	case 0:
	case 1:
	    Result = 10000;
	    break;

	case 2:
	case 3:
	    Result = 20;
	    break;

	case 4:
	case 5:
	    Result = 2;
	    break;

	default:
	    Result = (c < 10000);
	    break;
    }
    return Result;
}

/* Context shared by simplify() and its nested helper functions */
struct simplify_ctx
{
    struct compilepage_ctx *outer;
    long simplevel;
    trailrec *tbase;
};

/*
 *---------------------------------------------------------------------
 * chgposs2 --
 *---------------------------------------------------------------------
 */

static void
chgposs2(long i, long newposs, boolean newstrong, struct simplify_ctx *ctx)
{
    trailrec *t, **tp;
    noderec *node;

    node = &ctx->outer->things[i];
    if (node->poss == newposs && node->strong == newstrong)
	return;
    if (node->level != ctx->simplevel)
    {
	tp = &ctx->tbase;
	while (*tp != NULL && (*tp)->num < i)
	    tp = &(*tp)->next;
	t = (trailrec *)Malloc(sizeof(trailrec));
	t->num = i;
	t->oldposs = node->poss;
	t->oldstrong = node->strong;
	t->oldlevel = node->level;
	t->next = *tp;
	*tp = t;
	node->level = ctx->simplevel;
    }
    node->poss = newposs;
    node->strong = newstrong;
}

/*
 *---------------------------------------------------------------------
 * chgposs --
 *---------------------------------------------------------------------
 */

static void
chgposs(long i, long newposs, struct simplify_ctx *ctx)
{
    chgposs2(i, newposs, ctx->outer->things[i].strong, ctx);
}

/*
 *---------------------------------------------------------------------
 * arith --
 *---------------------------------------------------------------------
 */

static void
arith(instrrec **ip, instrops ident, struct simplify_ctx *ctx)
{
    /* Move more complicated argument to arg2 */
    if ((*ip)->arg1->arg1 != NULL && (*ip)->arg2->arg1 == NULL)
	swapinstrs(&(*ip)->arg1, &(*ip)->arg2, ctx->outer);
}

/*
 *---------------------------------------------------------------------
 * simplexpr --
 *---------------------------------------------------------------------
 */

static void
simplexpr(instrrec **ip, log_16_value nonelike, struct simplify_ctx *ctx)
{
    boolean oldch;
    long i;
    noderec *node;

    oldch = ctx->outer->changed;
    if (*ip != NULL)
    {
	do
	{
	    ctx->outer->changed = false;
	    switch ((*ip)->opcode)
	    {
		case op_and:
		    simplexpr(&(*ip)->arg1, log_none, ctx);
		    simplexpr(&(*ip)->arg2, log_none, ctx);
		    if ((*ip)->arg1->opcode == op_one)
			replacetree(ip,
				    makefix1(copytree((*ip)->arg2, ctx->outer),
					     ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg1->opcode == op_none)
			replacetree(ip, copytree((*ip)->arg2, ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg2->opcode == op_one)
			replacetree(ip,
				    makefix1(copytree((*ip)->arg1, ctx->outer),
					     ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg2->opcode == op_none)
			replacetree(ip, copytree((*ip)->arg1, ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg1->opcode == op_zero ||
			     (*ip)->arg2->opcode == op_zero)
			chgop(*ip, op_zero, ctx->outer);
		    else if (invertable((*ip)->arg1, ctx->outer) +
				     invertable((*ip)->arg2, ctx->outer) >
			     0)
			replacetree(ip,
				    makeinstr2(op_nor,
					       makenot(copytree((*ip)->arg1,
								ctx->outer),
						       ctx->outer),
					       makenot(copytree((*ip)->arg2,
								ctx->outer),
						       ctx->outer),
					       ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg1->opcode == op_fix1)
			replacetree(
				ip,
				makefix1(makeinstr2(op_and,
						    copytree((*ip)->arg1->arg1,
							     ctx->outer),
						    copytree((*ip)->arg2,
							     ctx->outer),
						    ctx->outer),
					 ctx->outer),
				ctx->outer);
		    else if ((*ip)->arg2->opcode == op_fix1)
			replacetree(
				ip,
				makefix1(makeinstr2(op_and,
						    copytree((*ip)->arg1,
							     ctx->outer),
						    copytree((*ip)->arg2->arg1,
							     ctx->outer),
						    ctx->outer),
					 ctx->outer),
				ctx->outer);
		    else if (cmptrees((*ip)->arg1, (*ip)->arg2, ctx->outer))
			replacetree(ip, copytree((*ip)->arg1, ctx->outer),
				    ctx->outer);
		    else
			arith(ip, op_one, ctx);
		    break;

		case op_nand:
		    simplexpr(&(*ip)->arg1, log_none, ctx);
		    simplexpr(&(*ip)->arg2, log_none, ctx);
		    if ((*ip)->arg1->opcode == op_one)
			replacetree(ip,
				    makenot(makefix1(copytree((*ip)->arg2,
							      ctx->outer),
						     ctx->outer),
					    ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg1->opcode == op_none)
			replacetree(ip,
				    makenot(copytree((*ip)->arg2, ctx->outer),
					    ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg2->opcode == op_one)
			replacetree(ip,
				    makenot(makefix1(copytree((*ip)->arg1,
							      ctx->outer),
						     ctx->outer),
					    ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg2->opcode == op_none)
			replacetree(ip,
				    makenot(copytree((*ip)->arg1, ctx->outer),
					    ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg1->opcode == op_zero ||
			     (*ip)->arg2->opcode == op_zero)
			chgop(*ip, op_one, ctx->outer);
		    else if (invertable((*ip)->arg1, ctx->outer) +
				     invertable((*ip)->arg2, ctx->outer) >
			     0)
			replacetree(ip,
				    makeinstr2(op_or,
					       makenot(copytree((*ip)->arg1,
								ctx->outer),
						       ctx->outer),
					       makenot(copytree((*ip)->arg2,
								ctx->outer),
						       ctx->outer),
					       ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg1->opcode == op_fix1)
			replacetree(
				ip,
				makefix0(makeinstr2(op_nand,
						    copytree((*ip)->arg1->arg1,
							     ctx->outer),
						    copytree((*ip)->arg2,
							     ctx->outer),
						    ctx->outer),
					 ctx->outer),
				ctx->outer);
		    else if ((*ip)->arg2->opcode == op_fix1)
			replacetree(
				ip,
				makefix0(makeinstr2(op_nand,
						    copytree((*ip)->arg1,
							     ctx->outer),
						    copytree((*ip)->arg2->arg1,
							     ctx->outer),
						    ctx->outer),
					 ctx->outer),
				ctx->outer);
		    else if (cmptrees((*ip)->arg1, (*ip)->arg2, ctx->outer))
			replacetree(ip,
				    makenot(copytree((*ip)->arg1, ctx->outer),
					    ctx->outer),
				    ctx->outer);
		    else
			arith(ip, op_one, ctx);
		    break;

		case op_or:
		    simplexpr(&(*ip)->arg1, log_none, ctx);
		    simplexpr(&(*ip)->arg2, log_none, ctx);
		    if ((*ip)->arg1->opcode == op_zero)
			replacetree(ip,
				    makefix0(copytree((*ip)->arg2, ctx->outer),
					     ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg1->opcode == op_none)
			replacetree(ip, copytree((*ip)->arg2, ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg2->opcode == op_zero)
			replacetree(ip,
				    makefix0(copytree((*ip)->arg1, ctx->outer),
					     ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg2->opcode == op_none)
			replacetree(ip, copytree((*ip)->arg1, ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg1->opcode == op_one ||
			     (*ip)->arg2->opcode == op_one)
			chgop(*ip, op_one, ctx->outer);
		    else if (invertable((*ip)->arg1, ctx->outer) +
				     invertable((*ip)->arg2, ctx->outer) >
			     0)
			replacetree(ip,
				    makeinstr2(op_nand,
					       makenot(copytree((*ip)->arg1,
								ctx->outer),
						       ctx->outer),
					       makenot(copytree((*ip)->arg2,
								ctx->outer),
						       ctx->outer),
					       ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg1->opcode == op_fix0)
			replacetree(
				ip,
				makefix0(makeinstr2(op_or,
						    copytree((*ip)->arg1->arg1,
							     ctx->outer),
						    copytree((*ip)->arg2,
							     ctx->outer),
						    ctx->outer),
					 ctx->outer),
				ctx->outer);
		    else if ((*ip)->arg2->opcode == op_fix0)
			replacetree(
				ip,
				makefix0(makeinstr2(op_or,
						    copytree((*ip)->arg1,
							     ctx->outer),
						    copytree((*ip)->arg2->arg1,
							     ctx->outer),
						    ctx->outer),
					 ctx->outer),
				ctx->outer);
		    else if (cmptrees((*ip)->arg1, (*ip)->arg2, ctx->outer))
			replacetree(ip, copytree((*ip)->arg1, ctx->outer),
				    ctx->outer);
		    else
			arith(ip, op_zero, ctx);
		    break;

		case op_nor:
		    simplexpr(&(*ip)->arg1, log_none, ctx);
		    simplexpr(&(*ip)->arg2, log_none, ctx);
		    if ((*ip)->arg1->opcode == op_zero)
			replacetree(ip,
				    makenot(makefix0(copytree((*ip)->arg2,
							      ctx->outer),
						     ctx->outer),
					    ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg1->opcode == op_none)
			replacetree(ip,
				    makenot(copytree((*ip)->arg2, ctx->outer),
					    ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg2->opcode == op_zero)
			replacetree(ip,
				    makenot(makefix0(copytree((*ip)->arg1,
							      ctx->outer),
						     ctx->outer),
					    ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg2->opcode == op_none)
			replacetree(ip,
				    makenot(copytree((*ip)->arg1, ctx->outer),
					    ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg1->opcode == op_one ||
			     (*ip)->arg2->opcode == op_one)
			chgop(*ip, op_zero, ctx->outer);
		    else if (invertable((*ip)->arg1, ctx->outer) +
				     invertable((*ip)->arg2, ctx->outer) >
			     0)
			replacetree(ip,
				    makeinstr2(op_and,
					       makenot(copytree((*ip)->arg1,
								ctx->outer),
						       ctx->outer),
					       makenot(copytree((*ip)->arg2,
								ctx->outer),
						       ctx->outer),
					       ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg1->opcode == op_fix0)
			replacetree(
				ip,
				makefix1(makeinstr2(op_nor,
						    copytree((*ip)->arg1->arg1,
							     ctx->outer),
						    copytree((*ip)->arg2,
							     ctx->outer),
						    ctx->outer),
					 ctx->outer),
				ctx->outer);
		    else if ((*ip)->arg2->opcode == op_fix0)
			replacetree(
				ip,
				makefix1(makeinstr2(op_nor,
						    copytree((*ip)->arg1,
							     ctx->outer),
						    copytree((*ip)->arg2->arg1,
							     ctx->outer),
						    ctx->outer),
					 ctx->outer),
				ctx->outer);
		    else if (cmptrees((*ip)->arg1, (*ip)->arg2, ctx->outer))
			replacetree(ip,
				    makenot(copytree((*ip)->arg1, ctx->outer),
					    ctx->outer),
				    ctx->outer);
		    else
			arith(ip, op_zero, ctx);
		    break;

		case op_xor:
		    simplexpr(&(*ip)->arg1, log_none, ctx);
		    simplexpr(&(*ip)->arg2, log_none, ctx);
		    if ((*ip)->arg1->opcode == op_zero)
			replacetree(ip,
				    makefix0(copytree((*ip)->arg2, ctx->outer),
					     ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg1->opcode == op_one)
			replacetree(ip,
				    makenot(makefix0(copytree((*ip)->arg2,
							      ctx->outer),
						     ctx->outer),
					    ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg1->opcode == op_none)
			replacetree(ip, copytree((*ip)->arg2, ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg2->opcode == op_zero)
			replacetree(ip,
				    makefix0(copytree((*ip)->arg1, ctx->outer),
					     ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg2->opcode == op_one)
			replacetree(ip,
				    makenot(makefix0(copytree((*ip)->arg1,
							      ctx->outer),
						     ctx->outer),
					    ctx->outer),
				    ctx->outer);
		    else if ((*ip)->arg2->opcode == op_none)
			replacetree(ip, copytree((*ip)->arg1, ctx->outer),
				    ctx->outer);
		    else if (invertable((*ip)->arg1, ctx->outer) +
				     invertable((*ip)->arg2, ctx->outer) >
			     1)
			replacetree(
				ip,
				makenot(makeinstr2(op_xor,
						   makenot(copytree((*ip)->arg1,
								    ctx->outer),
							   ctx->outer),
						   makenot(copytree((*ip)->arg2,
								    ctx->outer),
							   ctx->outer),
						   ctx->outer),
					ctx->outer),
				ctx->outer);
		    else if ((*ip)->arg1->opcode == op_fix0)
			replacetree(
				ip,
				makefix0(makeinstr2(op_xor,
						    copytree((*ip)->arg1->arg1,
							     ctx->outer),
						    copytree((*ip)->arg2,
							     ctx->outer),
						    ctx->outer),
					 ctx->outer),
				ctx->outer);
		    else if ((*ip)->arg2->opcode == op_fix0)
			replacetree(
				ip,
				makefix0(makeinstr2(op_xor,
						    copytree((*ip)->arg1,
							     ctx->outer),
						    copytree((*ip)->arg2->arg1,
							     ctx->outer),
						    ctx->outer),
					 ctx->outer),
				ctx->outer);
		    else if (cmptrees((*ip)->arg1, (*ip)->arg2, ctx->outer))
			chgop(*ip, op_zero, ctx->outer);
		    else
			arith(ip, op_zero, ctx);
		    break;

		case op_same:
		    if ((*ip)->arg1->ival == (*ip)->arg2->ival)
			chgop(*ip, op_one, ctx->outer);
		    else if ((*ip)->arg1->ival >= 0 || (*ip)->arg2->ival >= 0)
			chgop(*ip, op_zero, ctx->outer);
		    break;

		case op_rise:
		case op_fall:
		    node = &ctx->outer->things[(*ip)->arg1->ival +
					       ctx->outer->thingnodes];
		    if ((((1L << ((long)log_zero)) | (1L << ((long)log_one))) &
			 (~node->poss)) != 0)
			chgop(*ip, op_zero, ctx->outer);
		    break;

		case op_not:
		    simplexpr(&(*ip)->arg1, unarynot[(long)nonelike], ctx);
		    switch ((*ip)->arg1->opcode)
		    {
			case op_and:
			    replacetree(ip,
					makeinstr2(op_nand,
						   copytree((*ip)->arg1->arg1,
							    ctx->outer),
						   copytree((*ip)->arg1->arg2,
							    ctx->outer),
						   ctx->outer),
					ctx->outer);
			    break;

			case op_nand:
			    replacetree(ip,
					makeinstr2(op_and,
						   copytree((*ip)->arg1->arg1,
							    ctx->outer),
						   copytree((*ip)->arg1->arg2,
							    ctx->outer),
						   ctx->outer),
					ctx->outer);
			    break;

			case op_or:
			    replacetree(ip,
					makeinstr2(op_nor,
						   copytree((*ip)->arg1->arg1,
							    ctx->outer),
						   copytree((*ip)->arg1->arg2,
							    ctx->outer),
						   ctx->outer),
					ctx->outer);
			    break;

			case op_nor:
			    replacetree(ip,
					makeinstr2(op_or,
						   copytree((*ip)->arg1->arg1,
							    ctx->outer),
						   copytree((*ip)->arg1->arg2,
							    ctx->outer),
						   ctx->outer),
					ctx->outer);
			    break;

			case op_not:
			    replacetree(ip,
					copytree((*ip)->arg1->arg1, ctx->outer),
					ctx->outer);
			    break;

			case op_fix0:
			    replacetree(
				    ip,
				    makefix1(makenot(copytree((*ip)->arg1->arg1,
							      ctx->outer),
						     ctx->outer),
					     ctx->outer),
				    ctx->outer);
			    break;

			case op_fix1:
			    replacetree(
				    ip,
				    makefix0(makenot(copytree((*ip)->arg1->arg1,
							      ctx->outer),
						     ctx->outer),
					     ctx->outer),
				    ctx->outer);
			    break;

			case op_one:
			    chgop(*ip, op_zero, ctx->outer);
			    break;

			case op_zero:
			    chgop(*ip, op_one, ctx->outer);
			    break;

			case op_none:
			    chgop(*ip, op_none, ctx->outer);
			    break;
		    }
		    break;

		case op_fix0:
		    simplexpr(&(*ip)->arg1, log_zero, ctx);
		    if ((*ip)->arg1->opcode == op_none)
			chgop(*ip, op_zero, ctx->outer);
		    else if (((1L << ((long)(*ip)->arg1->opcode)) &
			      ((1L << ((long)op_zero)) |
			       (1L << ((long)op_one)))) != 0)
			chgop(*ip, (*ip)->arg1->opcode, ctx->outer);
		    else if (checkconn((*ip)->arg1, ctx->outer) ||
			     nonelike == log_zero)
			replacetree(ip, copytree((*ip)->arg1, ctx->outer),
				    ctx->outer);
		    break;

		case op_fix1:
		    simplexpr(&(*ip)->arg1, log_one, ctx);
		    if ((*ip)->arg1->opcode == op_none)
			chgop(*ip, op_one, ctx->outer);
		    else if (((1L << ((long)(*ip)->arg1->opcode)) &
			      ((1L << ((long)op_zero)) |
			       (1L << ((long)op_one)))) != 0)
			chgop(*ip, (*ip)->arg1->opcode, ctx->outer);
		    else if (checkconn((*ip)->arg1, ctx->outer) ||
			     nonelike == log_one)
			replacetree(ip, copytree((*ip)->arg1, ctx->outer),
				    ctx->outer);
		    break;

		case op_strong:
		    node = &ctx->outer->things[(*ip)->arg1->ival +
					       ctx->outer->thingnodes];
		    if (node->wasstrong)
		    {
			replacetree(ip, copytree((*ip)->arg1, ctx->outer),
				    ctx->outer);
			chgop(*ip, op_pin, ctx->outer); /*from op_pinref*/
		    }
		    break;

		case op_zero:
		case op_one:
		case op_none:
		    if ((*ip)->opcode == op_none)
		    {
			switch (nonelike)
			{
			    case log_none:
				/* blank case */
				break;

			    case log_one:
				chgop(*ip, op_one, ctx->outer);
				break;

			    case log_zero:
				chgop(*ip, op_zero, ctx->outer);
				break;
			}
		    }
		    disposetree(&(*ip)->arg1, ctx->outer);
		    disposetree(&(*ip)->arg2, ctx->outer);
		    disposetree(&(*ip)->arg3, ctx->outer);
		    break;

		case op_pin:
		    i = (*ip)->ival + ctx->outer->thingnodes;
		    node = &ctx->outer->things[i];
		    if (node->poss == 1L << ((long)log_zero))
			chgop(*ip, op_zero, ctx->outer);
		    else if (node->poss == 1L << ((long)log_one))
			chgop(*ip, op_one, ctx->outer);
		    else if (node->poss == 1L << ((long)log_none))
			chgop(*ip, op_none, ctx->outer);
		    else if (ctx->outer->hasstats && node->defn != NULL &&
			     ctx->outer->optdelay && node->wasdef == 1 &&
			     node->wasused <= expansioncost(node->defn->arg1,
							    ctx->outer) &&
			     node->defn->opcode == op_pineq &&
			     (node->wasused == 1 && i >= ctx->outer->numports ||
			      !cyclicdefn(node->defn->arg1, i, true,
					  ctx->outer)))
			replacetree(ip, copytree(node->defn->arg1, ctx->outer),
				    ctx->outer);
		    break;

		case op_var:
		    node = &ctx->outer->things[(*ip)->ival +
					       ctx->outer->thingvars];
		    if (node->poss == 1L << ((long)log_zero))
			chgop(*ip, op_zero, ctx->outer);
		    else if (node->poss == 1L << ((long)log_one))
			chgop(*ip, op_one, ctx->outer);
		    else if (ctx->outer->hasstats && node->defn != NULL &&
			     ctx->outer->optlevel >= 3 && node->wasdef == 1 &&
			     node->wasused <= expansioncost(node->defn->arg1,
							    ctx->outer) &&
			     node->defn->opcode == op_vareq)
			replacetree(
				ip,
				makefix1(copytree(node->defn->arg1, ctx->outer),
					 ctx->outer),
				ctx->outer);
		    break;
	    }
	    if (ctx->outer->changed)
		oldch = true;
	} while (ctx->outer->changed);
    }
    ctx->outer->changed = oldch;
}

/* Context shared by simplstmt() and its nested helper functions */
struct simplstmt_ctx
{
    struct simplify_ctx *outer;
    instrrec **ipbase, *ip, **ipp;
};

/*
 *---------------------------------------------------------------------
 * iftonumber --
 *---------------------------------------------------------------------
 */

static long
iftonumber(instrrec *ip, struct simplstmt_ctx *ctx)
{
    long Result;

    switch (ip->opcode)
    {
	case op_iffalse:
	    Result = 0;
	    break;

	case op_ifnone:
	    Result = 1;
	    break;

	case op_ifzero:
	    Result = 2;
	    break;

	case op_ifzn:
	    Result = 3;
	    break;

	case op_ifone:
	    Result = 4;
	    break;

	case op_if:
	    Result = 5;
	    break;

	case op_ifconn:
	    Result = 6;
	    break;

	case op_iftrue:
	    Result = 7;
	    break;
    }
    return Result;
}

/*
 *---------------------------------------------------------------------
 * numbertoif --
 *---------------------------------------------------------------------
 */

static instrops
numbertoif(long i, struct simplstmt_ctx *ctx)
{
    instrops Result;

    switch (i & 7)
    {
	case 0:
	    Result = op_iffalse;
	    break;

	case 1:
	    Result = op_ifnone;
	    break;

	case 2:
	    Result = op_ifzero;
	    break;

	case 3:
	    Result = op_ifzn;
	    break;

	case 4:
	    Result = op_ifone;
	    break;

	case 5:
	    Result = op_if;
	    break;

	case 6:
	    Result = op_ifconn;
	    break;

	case 7:
	    Result = op_iftrue;
	    break;
    }
    return Result;
}

/*
 *---------------------------------------------------------------------
 * untrail --
 *---------------------------------------------------------------------
 */

static void
untrail(trailrec *tp, struct simplstmt_ctx *ctx)
{
    boolean tflag;
    noderec *node;

    while (tp != NULL)
    {
	node = &ctx->outer->outer->things[tp->num];
	na_exch((void *)(&node->poss), (void *)(&tp->oldposs), sizeof(long));
	tflag = node->strong;
	node->strong = tp->oldstrong;
	tp->oldstrong = tflag;
	P_iswap2(&node->level, &tp->oldlevel);
	node->defn = NULL;
	tp = tp->next;
    }
}

/*
 *---------------------------------------------------------------------
 * eattrail --
 *---------------------------------------------------------------------
 */

static void
eattrail(trailrec **tb, struct simplstmt_ctx *ctx)
{
    trailrec *tp;

    tp = (*tb)->next;
    Free(*tb);
    *tb = tp;
}

/*
 *---------------------------------------------------------------------
 * appendlist --
 *---------------------------------------------------------------------
 */

/* Append list ip2 to end of list ip */
static void
appendlist(instrrec **ip, instrrec *ip2, struct simplstmt_ctx *ctx)
{
    instrrec *ip3;

    if (ip2 == NULL)
	return;
    if (*ip == NULL)
    {
	*ip = ip2;
	return;
    }
    ip3 = *ip;
    while (ip3->next != NULL)
	ip3 = ip3->next;
    ip3->next = ip2;
}

/*
 *---------------------------------------------------------------------
 * insertlist --
 *---------------------------------------------------------------------
 */

/* Insert list ip2 at front of list ip */
static void
insertlist(instrrec **ip, instrrec *ip2, struct simplstmt_ctx *ctx)
{
    instrrec *ip3;

    if (ip2 == NULL)
	return;
    ip3 = ip2;
    while (ip3->next != NULL)
	ip3 = ip3->next;
    ip3->next = *ip;
    *ip = ip2;
}

/*
 *---------------------------------------------------------------------
 * cleanpineq --
 *---------------------------------------------------------------------
 */

static void
cleanpineq(instrrec *ip, long ival, struct simplstmt_ctx *ctx)
{
    while (ip != NULL)
    {
	if (ip->opcode == op_pineq && ip->ival == ival)
	    killstmt(ip, ctx->outer->outer);
	ip = ip->next;
    }
}

/*
 *---------------------------------------------------------------------
 * builddefvusev --
 *---------------------------------------------------------------------
 */

static void
builddefvusev(instrrec *ip, long *defv, long *usev, struct simplstmt_ctx *ctx)
{
    instrrec *ip2;
    long i;
    long SET[257];
    long SET1[257];

    for (i = 0; i <= 2; i++)
    {
	ip2 = ip->args[i];
	while (ip2 != NULL)
	{
	    builddefvusev(ip2, defv, usev, ctx);
	    ip2 = ip2->next;
	}
    }
    switch (ip->opcode)
    {
	case op_var:
	    P_addset(usev, ip->ival);
	    break;

	case op_vareq:
	    P_addset(defv, ip->ival);
	    break;
    }
}

/*
 *---------------------------------------------------------------------
 * checkdefvusev --
 *---------------------------------------------------------------------
 */

static void
checkdefvusev(instrrec *ip, long *defv, long *usev, boolean *good,
	      struct simplstmt_ctx *ctx)
{
    instrrec *ip2;
    long i;

    if (!*good)
	return;
    for (i = 0; i <= 2; i++)
    {
	ip2 = ip->args[i];
	while (ip2 != NULL)
	{
	    checkdefvusev(ip2, defv, usev, good, ctx);
	    ip2 = ip2->next;
	}
    }
    switch (ip->opcode)
    {
	case op_var:
	    if (P_inset(ip->ival, defv))
		*good = false;
	    break;

	case op_vareq:
	    if (P_inset(ip->ival, defv) || P_inset(ip->ival, usev))
		*good = false;
	    break;
    }
}

/*
 *---------------------------------------------------------------------
 * trymoveif --
 *---------------------------------------------------------------------
 */

/*try to combine two "if x"'s into one*/
static void
trymoveif(struct simplstmt_ctx *ctx)
{
    instrrec *ip2, *ip3, **ipp2;
    long *defv1, *usev1, *defv2, *usev2;
    boolean good1, good2, localchg;
    instrops otherif;
    long i;

    otherif = numbertoif(~iftonumber(ctx->ip, ctx), ctx);
    defv1 = NULL;
    ipp2 = ctx->ipbase;
    while (*ipp2 != ctx->ip)
    {
	ip2 = *ipp2;
	localchg = false;
	if ((ip2->opcode == ctx->ip->opcode || ip2->opcode == otherif) &&
	    cmptrees(ip2->arg1, ctx->ip->arg1, ctx->outer->outer))
	{ /*possible candidate for combination*/
	    if (defv1 == NULL)
	    {
		i = setbytes(ctx->outer->outer->savecurpvar, ctx->outer->outer);
		defv1 = (long *)Malloc(i);
		usev1 = (long *)Malloc(i);
		defv2 = (long *)Malloc(i);
		usev2 = (long *)Malloc(i);
		P_expset(defv2, 0L);
		P_expset(usev2, 0L);
		builddefvusev(ctx->ip, defv2, usev2, ctx);
	    }
	    P_expset(defv1, 0L);
	    P_expset(usev1, 0L);
	    builddefvusev(ip2, defv1, usev1, ctx);
	    ip3 = ip2->next;
	    good1 = true;
	    good2 = true;
	    while (ip3 != ctx->ip && (good1 || good2))
	    {
		checkdefvusev(ip3, defv1, usev1, &good1, ctx);
		checkdefvusev(ip3, defv2, usev2, &good2, ctx);
		ip3 = ip3->next;
	    }
	    if (good1)
	    { /*move earlier one later*/
		*ipp2 = ip2->next;
		if (ip2->opcode == otherif)
		{
		    insertlist(&ctx->ip->arg2, ip2->arg3, ctx);
		    insertlist(&ctx->ip->arg3, ip2->arg2, ctx);
		}
		else
		{
		    insertlist(&ctx->ip->arg2, ip2->arg2, ctx);
		    insertlist(&ctx->ip->arg3, ip2->arg3, ctx);
		}
		if (ip2->next == ctx->ip)
		    ctx->ipp = ipp2;
		disposetree(&ip2->arg1, ctx->outer->outer);
		Free(ip2);
		ctx->outer->outer->changed = true;
		localchg = true;
	    }
	    else if (good2)
	    {
		*ctx->ipp = ctx->ip->next;
		if (ip2->opcode == otherif)
		{
		    appendlist(&ip2->arg2, ctx->ip->arg3, ctx);
		    appendlist(&ip2->arg3, ctx->ip->arg2, ctx);
		}
		else
		{
		    appendlist(&ip2->arg2, ctx->ip->arg2, ctx);
		    appendlist(&ip2->arg3, ctx->ip->arg3, ctx);
		}
		disposetree(&ctx->ip->arg1, ctx->outer->outer);
		Free(ctx->ip);
		ctx->ipp = ipp2;
		ctx->ip = ip2;
		ctx->outer->outer->changed = true;
		localchg = true;
	    }
	}
	if (!localchg)
	    ipp2 = &ip2->next;
    }

    /*move later one earlier*/
}

/*
 *---------------------------------------------------------------------
 * tryfactorif --
 *---------------------------------------------------------------------
 */

/*try to factor common statements out of "if" and "else" branches*/
static void
tryfactorif(struct simplstmt_ctx *ctx)
{
    instrrec *ip2, *ip3, *ip4;

    ip2 = ctx->ip->arg2;
    ip3 = ctx->ip->arg3;
    if (ip2 == NULL || ip3 == NULL)
	return;
    /*for now, we examine only the final stmts of the branches,*/
    /*thus avoiding all variable-side-effect problems*/
    while (ip2->next != NULL)
	ip2 = ip2->next;
    while (ip3->next != NULL)
	ip3 = ip3->next;
    if (!(cmptrees(ip2, ip3, ctx->outer->outer) && ip2->opcode != op_iffalse))
	return;
    ip4 = copytree(ip3, ctx->outer->outer);
    ip4->next = ctx->ip->next;
    ctx->ip->next = ip4;
    killstmt(ip2, ctx->outer->outer);
    killstmt(ip3, ctx->outer->outer);
}

/*
 *---------------------------------------------------------------------
 * simplstmt --
 *---------------------------------------------------------------------
 */

static void
simplstmt(instrrec **ipbase_, struct simplify_ctx *outer)
{
    struct simplstmt_ctx ctx;
    boolean oldch;
    instrrec *ip1;
    trailrec *oldtrail, *thentrail, *elsetrail;
    long num, ifnum;
    noderec *node;

    ctx.outer = outer;
    ctx.ipbase = ipbase_;
    oldch = outer->outer->changed;
    ctx.ipp = ctx.ipbase;
    while (*ctx.ipp != NULL)
    {
	outer->outer->changed = false;
	ctx.ip = *ctx.ipp;
	switch (ctx.ip->opcode)
	{
	    case op_if:
	    case op_ifnone:
	    case op_ifzero:
	    case op_ifone:
	    case op_ifconn:
	    case op_ifzn:
		ifnum = iftonumber(ctx.ip, &ctx);
		switch (ctx.ip->opcode)
		{
		    case op_if:
		    case op_ifzero:
			simplexpr(&ctx.ip->arg1, log_one, outer);
			break;

		    case op_ifzn:
		    case op_ifone:
			simplexpr(&ctx.ip->arg1, log_zero, outer);
			break;

		    default:
			simplexpr(&ctx.ip->arg1, log_none, outer);
			break;
		}
		oldtrail = outer->tbase;
		outer->simplevel++;

		outer->tbase = NULL; /*simplify the "then" part*/
		simplstmt(&ctx.ip->arg2, outer);
		thentrail = outer->tbase;
		untrail(thentrail, &ctx);

		outer->tbase = NULL; /*simplify the "else" part*/
		simplstmt(&ctx.ip->arg3, outer);
		elsetrail = outer->tbase;
		untrail(elsetrail, &ctx);

		outer->simplevel--;
		outer->tbase = oldtrail;
		while (thentrail != NULL || elsetrail != NULL)
		{
		    if (thentrail != NULL &&
			(elsetrail == NULL || thentrail->num < elsetrail->num))
		    { /*"then" part only*/
			num = thentrail->num;
			/* if num < thingvars then
	      chgposs(num, things^[num].poss * thentrail^.oldposs)
	   else */
			chgposs(num,
				outer->outer->things[num].poss |
					thentrail->oldposs,
				outer);
			eattrail(&thentrail, &ctx);
			continue;
		    }
		    if (thentrail == NULL || thentrail->num > elsetrail->num)
		    { /*"else" part only*/
			num = elsetrail->num;
			/* if num < thingvars then
	      chgposs(num, things^[num].poss * elsetrail^.oldposs)
	   else */
			chgposs(num,
				outer->outer->things[num].poss |
					elsetrail->oldposs,
				outer);
			eattrail(&elsetrail, &ctx);
			continue;
		    }
		    num = thentrail->num;
		    if (num < outer->outer->thingvars &&
			((1L << ((long)ctx.ip->opcode)) &
			 ((1L << ((long)op_if)) | (1L << ((long)op_ifone)) |
			  (1L << ((long)op_ifzn)) |
			  (1L << ((long)op_ifzero)))) != 0 &&
			((thentrail->oldposs == 1L << ((long)log_zero) &&
			  elsetrail->oldposs == 1L << ((long)log_one)) ||
			 (thentrail->oldposs == 1L << ((long)log_one) &&
			  elsetrail->oldposs == 1L << ((long)log_zero))))
		    { /*found an inverter or buffer*/
			ip1 = copytree(ctx.ip->arg1, outer->outer);
			switch (ctx.ip->opcode)
			{
			    case op_if:
				ip1 = makefix1(ip1, outer->outer);
				break;

			    case op_ifone:
				ip1 = makefix0(ip1, outer->outer);
				break;

			    case op_ifzn:
				ip1 = makenot(makefix0(ip1, outer->outer),
					      outer->outer);
				break;

			    case op_ifzero:
				ip1 = makenot(makefix1(ip1, outer->outer),
					      outer->outer);
				break;
			}
			if (thentrail->oldposs == 1L << ((long)log_zero))
			    ip1 = makenot(ip1, outer->outer);
			ip1 = makeinstr1(op_pineq, ip1, outer->outer);
			ip1->ival = num - outer->outer->thingnodes;
			cleanpineq(ctx.ip->arg2, (long)ip1->ival, &ctx);
			cleanpineq(ctx.ip->arg3, (long)ip1->ival, &ctx);
			insertlist(ctx.ipp, ip1, &ctx);
			ctx.ipp = &ip1->next;
		    }
		    chgposs(num, thentrail->oldposs | elsetrail->oldposs,
			    outer);
		    if (thentrail->oldstrong && elsetrail->oldstrong)
			outer->outer->things[num].strong = true;
		    eattrail(&thentrail, &ctx);
		    eattrail(&elsetrail, &ctx);
		}
		if (ctx.ip->arg2 == NULL)
		{                             /*THEN part is empty*/
		    if (ctx.ip->arg3 == NULL) /*both parts are empty!*/
			killstmt(ctx.ip, outer->outer);
		    else
		    {
			chgop(ctx.ip, numbertoif(~ifnum, &ctx), outer->outer);
			swapinstrs(&ctx.ip->arg2, &ctx.ip->arg3, outer->outer);
		    }
		}
		else
		{
		    ip1 = ctx.ip->arg1;
		    switch (ip1->opcode)
		    {
			case op_not:
			case op_nand:
			case op_nor:
			    replacetree(&ctx.ip->arg1,
					makenot(copytree(ctx.ip->arg1,
							 outer->outer),
						outer->outer),
					outer->outer);
			    switch (ctx.ip->opcode)
			    {
				case op_if:
				    chgop(ctx.ip, op_ifzn, outer->outer);
				    break;

				case op_ifzero:
				    chgop(ctx.ip, op_ifone, outer->outer);
				    break;

				case op_ifone:
				    chgop(ctx.ip, op_ifzero, outer->outer);
				    break;

				case op_ifzn:
				    chgop(ctx.ip, op_if, outer->outer);
				    break;

				case op_ifnone:
				case op_ifconn:
				    /* blank case */
				    break;
			    }
			    break;

			case op_fix0:
			    replacetree(&ctx.ip->arg1,
					copytree(ip1->arg1, outer->outer),
					outer->outer);
			    switch (ctx.ip->opcode)
			    {
				case op_if:
				    chgop(ctx.ip, op_ifone, outer->outer);
				    break;

				case op_ifzero:
				    chgop(ctx.ip, op_ifzn, outer->outer);
				    break;

				case op_ifnone:
				    chgop(ctx.ip, op_iffalse, outer->outer);
				    break;

				case op_ifconn:
				    chgop(ctx.ip, op_iftrue, outer->outer);
				    break;

				case op_ifone:
				case op_ifzn:
				    /* blank case */
				    break;
			    }
			    break;

			case op_fix1:
			    replacetree(&ctx.ip->arg1,
					copytree(ip1->arg1, outer->outer),
					outer->outer);
			    switch (ctx.ip->opcode)
			    {
				case op_ifone:
				    chgop(ctx.ip, op_if, outer->outer);
				    break;

				case op_ifzn:
				    chgop(ctx.ip, op_ifzero, outer->outer);
				    break;

				case op_ifnone:
				    chgop(ctx.ip, op_iffalse, outer->outer);
				    break;

				case op_ifconn:
				    chgop(ctx.ip, op_iftrue, outer->outer);
				    break;

				case op_if:
				case op_ifzero:
				    /* blank case */
				    break;
			    }
			    break;

			case op_one:
			    if ((ifnum & (1L << 2)) != 0)
				chgop(ctx.ip, op_iftrue, outer->outer);
			    else
				chgop(ctx.ip, op_iffalse, outer->outer);
			    break;

			case op_zero:
			    if ((ifnum & (1L << 1)) != 0)
				chgop(ctx.ip, op_iftrue, outer->outer);
			    else
				chgop(ctx.ip, op_iffalse, outer->outer);
			    break;

			case op_none:
			    if ((ifnum & (1L << 0)) != 0)
				chgop(ctx.ip, op_iftrue, outer->outer);
			    else
				chgop(ctx.ip, op_iffalse, outer->outer);
			    break;
		    }
		    if (!outer->outer->changed &&
			checkconn(ctx.ip->arg1, outer->outer))
		    {
			switch (ctx.ip->opcode)
			{
			    case op_ifone:
				chgop(ctx.ip, op_if, outer->outer);
				break;

			    case op_ifzn:
				chgop(ctx.ip, op_ifzero, outer->outer);
				break;

			    case op_ifconn:
				chgop(ctx.ip, op_iftrue, outer->outer);
				break;

			    case op_ifnone:
				chgop(ctx.ip, op_iffalse, outer->outer);
				break;
			}
		    }
		    if (!outer->outer->changed && outer->outer->optlevel >= 3)
		    {
			trymoveif(&ctx);
			if (!outer->outer->changed)
			    tryfactorif(&ctx);
		    }
		}
		break;

	    case op_iftrue:
	    case op_iffalse:
		disposetree(&ctx.ip->arg1, outer->outer);
		if (ctx.ip->opcode == op_iftrue)
		{
		    disposetree(&ctx.ip->arg3, outer->outer);
		    ip1 = ctx.ip->arg2;
		}
		else
		{
		    disposetree(&ctx.ip->arg2, outer->outer);
		    ip1 = ctx.ip->arg3;
		}
		*ctx.ipp = ctx.ip->next;
		insertlist(ctx.ipp, ip1, &ctx);
		Free(ctx.ip);
		outer->outer->changed = true;
		break;

	    case op_pineq:
		num = ctx.ip->ival + outer->outer->thingnodes;
		node = &outer->outer->things[num];
		if (!outer->outer->hasstats || num < outer->outer->numports ||
		    (node->wasused > 0 &&
		     !(node->wasused == 1 &&
		       treerefers(ctx.ip->arg1, num, outer->outer))))
		{
		    ip1 = node->defn;
		    node->defn = NULL; /*don't recursively expand!*/
		    simplexpr(&ctx.ip->arg1, log_none, outer);
		    if (ip1 != NULL &&
			!treerefers(ctx.ip->arg1, num, outer->outer))
			node->defn = ctx.ip;
		    if (ctx.ip->arg1->opcode == op_one)
			chgposs2(num, 1L << ((long)log_one), true, outer);
		    else if (ctx.ip->arg1->opcode == op_zero)
			chgposs2(num, 1L << ((long)log_zero), true, outer);
		    else if (ctx.ip->arg1->opcode == op_none)
		    {
			node->defn = NULL;
			killstmt(ctx.ip, outer->outer);
		    }
		    else if (checkconn(ctx.ip->arg1, outer->outer))
			chgposs2(num,
				 (1L << ((long)log_zero)) |
					 (1L << ((long)log_one)),
				 true, outer);
		}
		else
		    killstmt(ctx.ip, outer->outer);
		break;

	    case op_pinoc:
		num = ctx.ip->ival + outer->outer->thingnodes;
		node = &outer->outer->things[num];
		if (!outer->outer->hasstats || node->wasused > 0 ||
		    num < outer->outer->numports)
		{
		    ip1 = node->defn;
		    node->defn = NULL; /*don't recursively expand!*/
		    simplexpr(&ctx.ip->arg1, log_one, outer);
		    if (ip1 != NULL &&
			!treerefers(ctx.ip->arg1, num, outer->outer))
			node->defn = ctx.ip;
		    if (ctx.ip->arg1->opcode == op_one ||
			ctx.ip->arg1->opcode == op_none)
		    {
			node->defn = NULL;
			killstmt(ctx.ip, outer->outer);
		    }
		    else if (ctx.ip->arg1->opcode == op_zero)
			chgposs(num, 1L << ((long)log_zero), outer);
		}
		else
		    killstmt(ctx.ip, outer->outer);
		break;

	    case op_pullup:
		num = ctx.ip->arg1->ival + outer->outer->thingnodes;
		node = &outer->outer->things[num];
		if ((!outer->outer->hasstats || node->wasused > 0 ||
		     num < outer->outer->numports) &&
		    !node->wasstrong)
		{
		    /*true*/
		    /**/
		    if (outer->outer->hasstats && node->wasdef == 1)
		    {
			chgop(ctx.ip, op_pineq, outer->outer);
			ctx.ip->ival = ctx.ip->arg1->ival;
			chgop(ctx.ip->arg1, op_one, outer->outer);
		    }
		    else
		    {
			chgposs(num, node->poss & (~(1L << ((long)log_none))),
				outer);
			ip1 = ctx.ip->next;
			while (ip1 != NULL) /*eliminate redundant pullup's*/
			{ /* (useful for compiling transistors) */
			    if (ip1->opcode == op_pullup &&
				cmptrees(ctx.ip, ip1, outer->outer))
				/*optimized for speed*/
				killstmt(ip1, outer->outer);
			    ip1 = ip1->next;
			}
		    }
		}
		else
		    killstmt(ctx.ip, outer->outer);
		break;

	    case op_pulldn:
		num = ctx.ip->arg1->ival + outer->outer->thingnodes;
		node = &outer->outer->things[num];
		if ((!outer->outer->hasstats || node->wasused > 0 ||
		     num < outer->outer->numports) &&
		    !node->wasstrong)
		{
		    /*true*/
		    /**/
		    if (outer->outer->hasstats && node->wasdef == 1)
		    {
			chgop(ctx.ip, op_pineq, outer->outer);
			ctx.ip->ival = ctx.ip->arg1->ival;
			chgop(ctx.ip->arg1, op_zero, outer->outer);
		    }
		    else
		    {
			chgposs(num, node->poss & (~(1L << ((long)log_none))),
				outer);
			ip1 = ctx.ip->next;
			while (ip1 != NULL) /*eliminate redundant pulldn's*/
			{ /* (useful for compiling transistors) */
			    if (ip1->opcode == op_pulldn &&
				cmptrees(ctx.ip, ip1, outer->outer))
				/*optimized for speed*/
				killstmt(ip1, outer->outer);
			    ip1 = ip1->next;
			}
		    }
		}
		else
		    killstmt(ctx.ip, outer->outer);
		break;

	    case op_vareq:
		num = ctx.ip->ival + outer->outer->thingvars;
		node = &outer->outer->things[num];
		if (!outer->outer->hasstats ||
		    (node->wasused > 0 &&
		     !(node->wasused == 1 &&
		       treerefers(ctx.ip->arg1, num, outer->outer))))
		{
		    simplexpr(&ctx.ip->arg1, log_one, outer);
		    if (ctx.ip->arg1->opcode == op_one)
			chgposs(num, 1L << ((long)log_one), outer);
		    else if (ctx.ip->arg1->opcode == op_zero)
			chgposs(num, 1L << ((long)log_zero), outer);
		    else
			chgposs(num,
				(1L << ((long)log_zero)) |
					(1L << ((long)log_one)),
				outer);
		}
		else
		    killstmt(ctx.ip, outer->outer);
		break;

	    case op_alwaysconn:
		num = ctx.ip->ival + outer->outer->thingnodes;
		outer->outer->things[num].alwaysconn = true;
		*ctx.ipp = ctx.ip->next;
		Free(ctx.ip);
		outer->outer->changed = true;
		break;
	}
	if (outer->outer->changed)
	    oldch = true;
	else
	    ctx.ipp = &ctx.ip->next;
    }
    outer->outer->changed = oldch;

    /*both parts*/
}

/*
 *---------------------------------------------------------------------
 * simplify --
 *---------------------------------------------------------------------
 */

static void
simplify(instrrec **ipbase, struct compilepage_ctx *outer)
{
    struct simplify_ctx ctx;
    char STR2[256];

    ctx.outer = outer;
    outer->simppasscount++;
    sprintf(STR2, "Optimization pass #%ld", outer->simppasscount);
    showcontrol(outer->hdef, STR2);
    outer->changed = false;
    ctx.tbase = NULL;
    ctx.simplevel = 1;
    simplstmt(ipbase, &ctx);
}


/*
 *---------------------------------------------------------------------
 * scan --
 *---------------------------------------------------------------------
 */

/* Scan to find usage of variables and nodes */
static void
scan(instrrec *ip, long scanlevel, struct compilepage_ctx *ctx)
{
    noderec *node;

    while (ip != NULL)
    {
	if (ip->arg1 != NULL)
	    scan(ip->arg1, scanlevel + 1, ctx);
	if (ip->arg2 != NULL)
	    scan(ip->arg2, scanlevel + 1, ctx);
	if (ip->arg3 != NULL)
	    scan(ip->arg3, scanlevel + 1, ctx);
	switch (ip->opcode)
	{
	    case op_pin:
	    case op_pinref:
		node = &ctx->things[ip->ival + ctx->thingnodes];
		node->isused++;
		break;

	    case op_var:
		node = &ctx->things[ip->ival + ctx->thingvars];
		node->isused++;
		break;

	    case op_pineq:
	    case op_pinoc:
		node = &ctx->things[ip->ival + ctx->thingnodes];
		node->isdef++;
		if (ip->arg1->opcode == op_one)
		    node->nextposs |= 1L << ((long)log_one);
		else if (ip->arg1->opcode == op_zero)
		    node->nextposs |= 1L << ((long)log_zero);
		else
		    node->nextposs |=
			    (1L << ((long)log_zero)) | (1L << ((long)log_one));
		if (scanlevel == 1 &&
		    !treerefers(ip->arg1, ip->ival + ctx->thingnodes, ctx))
		    node->defn = ip;
		else
		    node->defn = NULL;
		break;

	    case op_pullup:
	    case op_pulldn:
		node = &ctx->things[ip->arg1->ival + ctx->thingnodes];
		node->isused--; /*counteract recursive call*/
		node->isdef++;
		node->nextposs |=
			(1L << ((long)log_zero)) | (1L << ((long)log_one));
		if (scanlevel == 1)
		{
		    node->defn = ip;
		    node->alwaysconn = true;
		}
		else
		    node->defn = NULL;
		break;

	    case op_vareq:
		node = &ctx->things[ip->ival + ctx->thingvars];
		node->isdef++;
		if (ip->arg1->opcode == op_one)
		    node->nextposs |= 1L << ((long)log_one);
		else if (ip->arg1->opcode == op_zero)
		    node->nextposs |= 1L << ((long)log_zero);
		else
		    node->nextposs =
			    (1L << ((long)log_zero)) | (1L << ((long)log_one));
		if (scanlevel == 1 &&
		    !treerefers(ip->arg1, ip->ival + ctx->thingvars, ctx))
		    node->defn = ip;
		else
		    node->defn = NULL;
		break;
	}
	ip = ip->next;
    }
}


/* Assign optimal variable names; also assign internal node numbers */
/*
 *---------------------------------------------------------------------
 * assignvars --
 *---------------------------------------------------------------------
 */

/* Concentrates most often-used variables in the faster A through P */
static void
assignvars(struct compilepage_ctx *ctx)
{
    long i, max, done, thingvars, numthings;
    noderec *node;

    ctx->curppin = 0;
    ctx->curpvar = 0;
    thingvars = ctx->thingvars;
    for (i = ctx->thingnodes; i < thingvars; i++)
    {
	node = &ctx->things[i];
	if (node->wasused > 0 || node->wasdef > 0)
	{
	    node->truenum = ctx->curppin;
	    ctx->curppin++;
	}
    }
    numthings = ctx->numthings;
    for (i = ctx->thingvars; i < numthings; i++)
    {
	node = &ctx->things[i];
	if (node->wasused > 0 || node->wasdef > 0)
	{
	    node->truenum = -1;
	    ctx->curpvar++;
	}
	else
	    node->truenum = 0;
    }
    done = 0;
    while (done < ctx->curpvar)
    {
	max = 0;
	numthings = ctx->numthings;
	for (i = ctx->thingvars; i < numthings; i++)
	{
	    node = &ctx->things[i];
	    if (node->truenum < 0 && node->wasused > max)
		max = node->wasused;
	}
	numthings = ctx->numthings;
	for (i = ctx->thingvars; i < numthings; i++)
	{
	    node = &ctx->things[i];
	    if (node->truenum < 0 && node->wasused >= max)
	    {
		node->truenum = done;
		done++;
	    }
	}
    }
}


/* Clean up node and variable numbers */

/*
 *---------------------------------------------------------------------
 * clean --
 *---------------------------------------------------------------------
 */

static void
clean(instrrec *ip, struct compilepage_ctx *ctx)
{
    while (ip != NULL)
    {
	if (ip->arg1 != NULL)
	    clean(ip->arg1, ctx);
	if (ip->arg2 != NULL)
	    clean(ip->arg2, ctx);
	if (ip->arg3 != NULL)
	    clean(ip->arg3, ctx);
	switch (ip->opcode)
	{
	    case op_pin:
	    case op_pinref:
	    case op_pineq:
	    case op_pinoc:
		ip->ival = ctx->things[ip->ival + ctx->thingnodes].truenum;
		break;

	    case op_var:
	    case op_vareq:
		ip->ival = ctx->things[ip->ival + ctx->thingvars].truenum;
		break;

	    case op_fix1:
		ip->opcode = op_not;
		ip->arg1 = makeinstr1(op_fix0, makenot(ip->arg1, ctx), ctx);
		break;

	    case op_none: /*should never occur*/
		ip->opcode = op_one;
		break;
	}
	ip = ip->next;
    }
}

/* Context shared by codegen() and its nested helper functions */
struct codegen_ctx
{
    struct compilepage_ctx *outer;
    boolean genflag;
    uchar *proc;
};

/*
 *---------------------------------------------------------------------
 * store --
 *---------------------------------------------------------------------
 */

static void
store(long b, struct codegen_ctx *ctx)
{
    ctx->outer->pc++;
    if (ctx->genflag)
	ctx->proc[ctx->outer->pc - 1] = (char)b;
}

/*
 *---------------------------------------------------------------------
 * storepnum --
 *---------------------------------------------------------------------
 */

static void
storepnum(long i, boolean twobytes, struct codegen_ctx *ctx)
{
    if (i >= 64)
    {
	store(((i - 64) & 127) + 128, ctx);
	store((i - 64) / 128 + 32, ctx);
	return;
    }
    store(i + 64, ctx);
    if (twobytes)
	store(32L, ctx);
}

/*
 *---------------------------------------------------------------------
 * genlist --
 *---------------------------------------------------------------------
 */

static void
genlist(instrrec *ip, struct codegen_ctx *ctx)
{
    char STR2[256];

    while (ip != NULL)
    {
	switch (ip->opcode)
	{
	    case op_if:
	    case op_ifnone:
	    case op_ifzero:
	    case op_ifone:
	    case op_ifconn:
	    case op_ifzn:
		ctx->outer->instrcount++;
		switch (ip->opcode)
		{
		    case op_if:
			store(3L, ctx);
			break;

		    case op_ifnone:
			store(4L, ctx);
			break;

		    case op_ifzero:
			store(5L, ctx);
			break;

		    case op_ifone:
			store(6L, ctx);
			break;

		    case op_ifconn:
			store(7L, ctx);
			break;

		    case op_ifzn:
			store(8L, ctx);
			break;
		}
		genlist(ip->arg1, ctx);
		genlist(ip->arg2, ctx);
		if (ip->arg3 != NULL)
		{
		    store(15L, ctx); /*ELSE*/
		    genlist(ip->arg3, ctx);
		}
		store(2L, ctx); /*END*/
		break;

	    case op_iftrue: /*if simplify was not called enough times*/
		genlist(ip->arg2, ctx);
		break;

	    case op_iffalse:
		genlist(ip->arg3, ctx);
		break;

	    case op_pineq:
		ctx->outer->instrcount++;
		if (ip->ival >= 0)
		{
		    store(16L, ctx);
		    storepnum((long)ip->ival, false, ctx);
		}
		else if (ip->ival < -32)
		{
		    store(30L, ctx);
		    store(-ip->ival - 1L, ctx);
		}
		else
		    store(31L - ip->ival, ctx);
		genlist(ip->arg1, ctx);
		break;

	    case op_pinoc:
		ctx->outer->instrcount++;
		if (ip->ival >= 0)
		{
		    store(17L, ctx);
		    storepnum((long)ip->ival, false, ctx);
		}
		else if (ip->ival < -32)
		{
		    store(31L, ctx);
		    store(-ip->ival - 1L, ctx);
		}
		else
		    store(63L - ip->ival, ctx);
		genlist(ip->arg1, ctx);
		break;

	    case op_vareq:
		ctx->outer->instrcount++;
		if (ip->ival < 16)
		{
		    if (ip->arg1->opcode == op_not &&
			ip->arg1->arg1->opcode == op_var &&
			ip->arg1->arg1->ival == ip->ival)
			store(ip->ival + 112L, ctx);
		    else if (ip->arg1->opcode == op_zero)
			store(ip->ival + 128L, ctx);
		    else if (ip->arg1->opcode == op_one)
			store(ip->ival + 144L, ctx);
		    else
		    {
			store(ip->ival + 96L, ctx);
			genlist(ip->arg1, ctx);
		    }
		}
		else
		{
		    if (ip->arg1->opcode == op_not &&
			ip->arg1->arg1->opcode == op_var &&
			ip->arg1->arg1->ival == ip->ival)
		    {
			store(25L, ctx);
			storepnum(ip->ival - 16L, false, ctx);
		    }
		    else if (ip->arg1->opcode == op_zero)
		    {
			store(26L, ctx);
			storepnum(ip->ival - 16L, false, ctx);
		    }
		    else if (ip->arg1->opcode == op_one)
		    {
			store(27L, ctx);
			storepnum(ip->ival - 16L, false, ctx);
		    }
		    else
		    {
			store(24L, ctx);
			storepnum(ip->ival - 16L, false, ctx);
			genlist(ip->arg1, ctx);
		    }
		}
		break;

	    case op_pulldn:
		ctx->outer->instrcount++;
		store(28L, ctx);
		genlist(ip->arg1, ctx);
		break;

	    case op_pullup:
		ctx->outer->instrcount++;
		store(29L, ctx);
		genlist(ip->arg1, ctx);
		break;

	    case op_and:
		store(160L, ctx);
		genlist(ip->arg1, ctx);
		genlist(ip->arg2, ctx);
		break;

	    case op_nand:
		store(161L, ctx);
		genlist(ip->arg1, ctx);
		genlist(ip->arg2, ctx);
		break;

	    case op_or:
		store(162L, ctx);
		genlist(ip->arg1, ctx);
		genlist(ip->arg2, ctx);
		break;

	    case op_nor:
		store(163L, ctx);
		genlist(ip->arg1, ctx);
		genlist(ip->arg2, ctx);
		break;

	    case op_xor:
		store(164L, ctx);
		genlist(ip->arg1, ctx);
		genlist(ip->arg2, ctx);
		break;

	    case op_not:
		if (ip->arg1->opcode == op_var && ip->arg1->ival < 16)
		    store(ip->arg1->ival + 240L, ctx);
		else
		{
		    store(165L, ctx);
		    genlist(ip->arg1, ctx);
		}
		break;

	    case op_rise:
		store(166L, ctx);
		genlist(ip->arg1, ctx);
		break;

	    case op_fall:
		store(167L, ctx);
		genlist(ip->arg1, ctx);
		break;

	    case op_zero:
		store(168L, ctx);
		break;

	    case op_one:
		store(169L, ctx);
		break;

	    case op_same:
		store(170L, ctx);
		genlist(ip->arg1, ctx);
		genlist(ip->arg2, ctx);
		break;

	    case op_fix0:
		store(173L, ctx);
		genlist(ip->arg1, ctx);
		break;

	    case op_strong:
		store(177L, ctx);
		genlist(ip->arg1, ctx);
		break;

	    case op_pin:
	    case op_pinref:
		if (ip->ival >= 0)
		{
		    store(171L, ctx);
		    storepnum((long)ip->ival, false, ctx);
		}
		else if (ip->ival < -32)
		{
		    store(176L, ctx);
		    store(-ip->ival - 1L, ctx);
		}
		else
		    store(191L - ip->ival, ctx);
		break;

	    case op_var:
		if (ip->ival < 16)
		    store(ip->ival + 224L, ctx);
		else
		{
		    store(172L, ctx);
		    storepnum(ip->ival - 16L, false, ctx);
		}
		break;

	    case op_alwaysconn:
		/* blank case */
		break;

	    default:
		sprintf(STR2, "Internal error in code generator, opcode=%ld",
			(long)ip->opcode);
		/*nothing to store*/
		error(STR2, ctx->outer);
		break;
	}
	ip = ip->next;
    }
}


/* Generate a GDL definition from a tree */

/*
 *---------------------------------------------------------------------
 * codegen --
 *---------------------------------------------------------------------
 */

static void
codegen(boolean genflag_, struct compilepage_ctx *outer)
{
    struct codegen_ctx ctx;

    ctx.outer = outer;
    ctx.genflag = genflag_;
    ctx.proc = outer->hdef->proc;
    if (outer->hdef->numpvars > 0)
    {
	store(23L, &ctx); /*INST*/
	store(38L, &ctx);
	storepnum(outer->hdef->numppins, true, &ctx);
	storepnum(outer->hdef->numpvars, true, &ctx);
    }
    else if (outer->hdef->numppins > 0)
    {
	store(23L, &ctx); /*INST*/
	store(36L, &ctx);
	storepnum(outer->hdef->numppins, true, &ctx);
    }
    genlist(outer->ipbase, &ctx);
    if (outer->pc == 0)
    {
	store(23L, &ctx); /*INST*/
	store(34L, &ctx);
    }
    store(0L, &ctx);

    /*  store(23);  {INST*/
    /*  store(34);  {*/
} /*codegen*/


/*
 *---------------------------------------------------------------------
 * writestats --
 *---------------------------------------------------------------------
 */

static void
writestats(FILE *f, char *pref, struct compilepage_ctx *ctx)
{
    char STR2[256];

    fprintf(f, "%sDump of %s on %s by %s\n", pref, ctx->hdef->name,
	    strdate(STR2, "$X"), P_citinfo->username);
    fprintf(f, "%sLOG digital hierarchy compiler version of %s\n\n", pref,
	    lastmoddate);
    fprintf(f, "%sCompilation time:     %1.2f sec\n", pref,
	    ctx->starttime / 100.0);
    fprintf(f, "%sOptimization steps:   %ld\n", pref, ctx->simppasscount);
    fprintf(f, "%sOptimization limit:   ", pref);
    if (ctx->optlevel < 1000)
	fprintf(f, "%ld\n", ctx->optlevel);
    else
	fprintf(f, "Infinite\n");
    fprintf(f,
	    "\n%sDefinition gates:     %ld active, %ld instance, %ld inert\n",
	    pref, ctx->gatecount, ctx->subcount, ctx->inertcount);
    if (ctx->forcecount > 0)
	fprintf(f, "%sForce-driven nodes:   %ld\n", pref, ctx->forcecount);
    fprintf(f, "%sTotal instructions:   %ld", pref, ctx->instrcount);
    if (ctx->simppasscount > 0)
	fprintf(f, " (from %ld)", ctx->oldinstrcount);
    fprintf(f, "\n%sProgram bytes:        %ld\n", pref, ctx->pc);
    fprintf(f, "%sState variables:      ", pref);
    if (ctx->curpvar > 16)
    {
	fprintf(f, "A-P, V0");
	if (ctx->curpvar > 17)
	    fprintf(f, "-V%ld", ctx->curpvar - 17);
    }
    else if (ctx->curpvar > 1)
	fprintf(f, "A-%c", (char)(ctx->curpvar + 64));
    else if (ctx->curpvar == 1)
	putc('A', f);
    else
	fprintf(f, "None");
    fprintf(f, "\n%sInternal nodes:       ", pref);
    if (ctx->curppin > 1)
	fprintf(f, "##0-##%ld", ctx->curppin - 1);
    else if (ctx->curppin == 1)
	fprintf(f, "##0");
    else
	fprintf(f, "None");
    putc('\n', f);
    fprintf(f, "%sExternal pins:        %d\n", pref, ctx->numports);
}


/*
 *---------------------------------------------------------------------
 * dodump --
 *---------------------------------------------------------------------
 */

static void
dodump(struct compilepage_ctx *ctx)
{
    FILE *f;
    char buf[256];
    char STR2[256];

    f = NULL;
    sprintf(buf, "/spool/apple.text/dig%ld", ma_rand2(1000L, 9999L));
    sprintf(STR2, "Writing to dump file %s", buf);
    (*logsima_action.lact->hook.vmessage)(STR2);
    if (f != NULL)
	f = freopen(buf, "w", f);
    else
	f = fopen(buf, "w");
    if (f == NULL)
	_EscIO(FileNotFound);
    writestats(f, "", ctx);
    fprintf(f, "\n\n");
    if (ctx->bigdump)
    {
	dumptree(f, ctx->ipbase, NULL, ctx);
	putc('\n', f);
    }
    dasmhdef(f, ctx->hdef, false);
    if (f != NULL)
	fclose(f);
    f = NULL;
    if (f != NULL)
	fclose(f);
}


/*
 *---------------------------------------------------------------------
 * dowritefile --
 *---------------------------------------------------------------------
 */

static void
dowritefile(char *fn_, struct compilepage_ctx *ctx)
{
    char fn[256];
    FILE *f;
    char STR1[256];

    strcpy(fn, fn_);
    f = NULL;
    sprintf(STR1, "Writing definition to file %s", fn);
    (*logsima_action.lact->hook.vmessage)(STR1);
    if (f != NULL)
	f = freopen(fn, "w", f);
    else
	f = fopen(fn, "w");
    if (f == NULL)
	_EscIO(FileNotFound);
    writestats(f, "# ", ctx);
    fprintf(f, "\nUPDATEKIND\n");
    fprintf(f, "SIMTYPE 16\n\n");
    dasmhdef(f, ctx->hdef, true);
    putc('\n', f);
    if (f != NULL)
	fclose(f);
    f = NULL;
    if (f != NULL)
	fclose(f);
}


/*
 *---------------------------------------------------------------------
 * showstats --
 *---------------------------------------------------------------------
 */

static void
showstats(struct compilepage_ctx *ctx)
{
    char buf[256];
    log_action *lact;
    char STR1[256];
    char STR2[256];

    lact = logsima_action.lact;
    sprintf(buf, "Compilation of %s took %s seconds", ctx->hdef->name,
	    ma_strfmtreal(STR1, ctx->starttime / 100.0, -1L, 2L));
    if (ctx->simppasscount > 0)
	sprintf(buf + strlen(buf), " in %ld optimization steps",
		ctx->simppasscount);
    sprintf(STR2, "%s.", buf);
    (*lact->hook.message)(STR2);
    sprintf(buf, "Gate program is %ld bytes = %ld instructions long", ctx->pc,
	    ctx->instrcount);
    (*lact->hook.message)(buf);
    sprintf(buf, "Program uses %ld state variable", ctx->curpvar);
    if (ctx->curpvar != 1)
	strcat(buf, "s");
    sprintf(buf + strlen(buf), " and %ld internal node", ctx->curppin);
    if (ctx->curppin != 1)
	strcat(buf, "s");
    sprintf(STR2, "%s.", buf);
    (*lact->hook.message)(STR2);
}


/* The following procedure compiles a page into a single gate definition.
   It works by converting each GDL procedure into tree form, combining the
   trees, simplifying, then converting the resulting tree back into GDL. */

/*
 *---------------------------------------------------------------------
 * compilepage --
 *---------------------------------------------------------------------
 */

static void
compilepage(hdefrec *hdef_)
{
    struct compilepage_ctx ctx;
    controlinfo *cip;
    boolean wantstats, dumpflag;
    char writefile[256];
    long i, extrarpt;
    log_nrec **templs;
    short *pnumlist;
    na_strlist *l1;
    dependrec *dep;
    log_lrec *lp;
    char buf[256], wrd[256];
    log_sigrec *sig;
    log_action *lact;
    char STR1[256];
    char STR2[256];
    char STR3[256];
    long numports, thingnodes, thingvars, numthings;
    noderec *node;


    ctx.instrcount = 0;
    ctx.pc = 0;
    ctx.hdef = hdef_;
    lact = logsima_action.lact;
    if (ctx.hdef->gcontrol != NULL)
	cip = (controlinfo *)ctx.hdef->gcontrol->info;
    else
	cip = NULL;
    ctx.starttime = timers_sysclock();
    if (ctx.hdef->wantnote)
    {
	if (ctx.hdef->proclen == 0)
	{ /*****/
	    sprintf(STR1, "Compiling %s", ctx.hdef->name);
	    (*lact->hook.vmessage)(STR1);
	}
	else
	{ /*****/
	    sprintf(STR1, "Recompiling %s", ctx.hdef->name);
	    (*lact->hook.vmessage)(STR1);
	}
	/*****/
	/*****/
    }
    if (ctx.hdef->pindata != NULL)
	Free(ctx.hdef->pindata);
    ctx.okay = true;
    ctx.numports = -1;
    if (vddsig == NULL)
	(*lact->hook.getsig)("Vdd", &vddsig);
    if (gndsig == NULL)
	(*lact->hook.getsig)("Gnd", &gndsig);
    ctx.n = lact->nbase;
    while (ctx.n != NULL)
    {
	ctx.n->temp = (na_long)LONG_MIN;
	ctx.n = ctx.n->next;
    }
    while (ctx.hdef->depends != NULL)
    {
	dep = ctx.hdef->depends;
	ctx.hdef->depends = dep->next;
	Free(dep);
    }
    ctx.inertlist = NULL;
    ctx.isverbose = false;
    wantstats = ctx.hdef->wantstats;
    dumpflag = false;
    *writefile = '\0';
    ctx.bigdump = (ctx.hdef->dumpmode == dump_big);
    if (ctx.hdef->dumphighlight)
    {
	if (ctx.hdef->dumpmode == dump_write)
	    strcpy(writefile, ctx.hdef->writefile);
	else
	    dumpflag = true;
    }
    ctx.hdef->optflag =
	    (ctx.hdef->nextoptflag || ctx.hdef->optmode == opt_always);
    if (ctx.hdef->optflag)
	ctx.optlevel = ctx.hdef->optlevel;
    else
	ctx.optlevel = 0;
    ctx.optdelay = (ctx.hdef->optdelay && ctx.optlevel >= 3);
    ctx.hdef->nextoptflag = false;
    ctx.mybox = ctx.hdef->defbox;
    lp = lact->lbase[ctx.hdef->pgnum - 1];
    while (lp != NULL && ctx.okay)
    {
	if (labelinbox(ctx.mybox, lp) && commandlabel(lp, wrd, buf))
	{
	    if (!strcmp(wrd, "INERT"))
	    {
		while (*buf != '\0')
		{
		    strword(buf, wrd);
		    l1 = strlist_add(&ctx.inertlist, strupper(STR2, wrd));
		}
	    }
	    else if (!strcmp(wrd, "VERBOSE"))
		ctx.isverbose = true;
	    else if (!strcmp(wrd, "TIMING"))
		wantstats = true;
	    else if (!strcmp(wrd, "DUMP"))
	    {
		dumpflag = true;
		if (strcicmp(buf, "BIG") == 0)
		    ctx.bigdump = true;
	    }
	    else if (!strcmp(wrd, "WRITEDEF"))
	    {
		if (*buf == '\0')
		    strpart(writefile, ctx.hdef->name, 2,
			    (int)(strlen(ctx.hdef->name) - 1L));
		else
		    strcpy(writefile, buf);
		newci_fixfname(writefile, "def", "");
	    }
	    else if (!strcmp(wrd, "OPT") || !strcmp(wrd, "OPTIMIZE"))
	    {
		if (*buf != '\0' && strsubset(buf, "0123456789"))
		    ctx.optlevel = strtol(buf, NULL, 0);
		else
		    error("Syntax error in <OPTIMIZE>", &ctx);
	    }
	    else if (!strcmp(wrd, "PORT") || !strcmp(wrd, "PORTS"))
	    {
		if (ctx.numports >= 0)
		{
		    sprintf(STR1,
			    "More than one <port> declaration exists for %s",
			    ctx.hdef->name);
		    error(STR1, &ctx);
		}
		else
		{
		    i = 0;
		    while (*buf != '\0')
		    {
			strword(buf, wrd);
			if (strcicmp(wrd, "VDD") == 0 ||
			    strcicmp(wrd, "GND") == 0)
			    continue;
			i++;
			(*lact->hook.getsig)(wrd, &sig);
			if ((long)sig->np->temp == LONG_MIN ||
			    (long)sig->np->temp == 0)
			    /*newly created*/
			    sig->np->temp = (na_long)(-i);
			else
			{
			    sprintf(STR3,
				    "Node %s appears as more than one port",
				    wrd);
			    error(STR3, &ctx);
			}
		    }
		    ctx.numports = i;
		}
	    }
	}
	lp = lp->next;
    }
    if (ctx.okay)
    {
	if (ctx.numports >= 0)
	{
	    ctx.hdef->lastnorth = -1;
	    ctx.hdef->lasteast = -1;
	    ctx.hdef->lastsouth = -1;
	    ctx.hdef->gtempl = NULL;
	}
	else
	{
	    ctx.gtempl = lact->gbase[ctx.hdef->pgnum - 1];
	    while (ctx.gtempl != NULL && (isinstance(ctx.gtempl) != ctx.hdef ||
					  !gateinbox(ctx.mybox, ctx.gtempl)))
		ctx.gtempl = ctx.gtempl->next;
	    ctx.hdef->gtempl = ctx.gtempl;
	    if (ctx.gtempl != NULL)
	    {
		templs = (log_nrec **)Malloc(ctx.gtempl->kind->numpins *
					     sizeof(log_nrec *));
		pnumlist = NULL;
		examinetemplate(ctx.gtempl, templs,
				(long)ctx.gtempl->kind->numpins,
				isgenericinstgate(ctx.gtempl), &pnumlist,
				&ctx.hdef->lastnorth, &ctx.hdef->lasteast,
				&ctx.hdef->lastsouth, &ctx.numports);
		Free(pnumlist);
		numports = ctx.numports;
		for (i = 1; i <= numports; i++)
		{
		    if ((long)templs[i - 1]->temp == LONG_MIN)
			templs[i - 1]->temp = (na_long)(-i);
		    else
		    {
			sprintf(STR3, "Template \"%s\" pin %d is shorted",
				ctx.hdef->name, i);
			error(STR3, &ctx);
		    }
		}
		Free(templs);
	    }
	    else
	    {
		sprintf(STR3, "No port list or template gate for %s",
			ctx.hdef->name);
		error(STR3, &ctx);
	    }
	}
	ctx.hdef->numports = ctx.numports;
	ctx.curppin = 0;
	ctx.curpvar = 0;
	ctx.oldinstrcount = 0;
	ctx.gatecount = 0;
	ctx.subcount = 0;
	ctx.inertcount = 0;
	ctx.forcecount = 0;
    }
    ctx.gcontrol = NULL;
    if (ctx.isverbose)
	printf("\f");
    ctx.ipbase = NULL;
    if (ctx.okay)
    {
	sprintf(STR3, "Compiling %s", ctx.hdef->name);
	showcontrol(ctx.hdef, STR3);
	parsegates(&ctx);
    }
    if (ctx.gcontrol != ctx.hdef->gcontrol &&
	(ctx.okay || ctx.gcontrol != NULL))
    {
	if (ctx.hdef->gcontrol != NULL)
	{
	    cip->hdef = NULL; /*disconnect old gate*/
	    refrcontrol(ctx.hdef->gcontrol, 0);
	}
	ctx.hdef->gcontrol = ctx.gcontrol;
	if (ctx.gcontrol != NULL)
	{
	    cip = (controlinfo *)ctx.gcontrol->info;
	    cip->hdef = ctx.hdef; /*connect new one*/
	    if ((((unsigned long)ctx.gcontrol->vars) & (1L << 0)) != 0)
		grabcontrolattrs(ctx.hdef, ctx.gcontrol);
	    else
		storecontrolattrs(ctx.hdef, ctx.gcontrol);
	    ctx.gcontrol->vars = (na_long)(((unsigned long)ctx.gcontrol->vars) &
					   (~(1L << 0)));
	    refrcontrol(ctx.gcontrol, 0);
	}
	else
	    cip = NULL;
    }
    if (ctx.okay)
    {
	/* "things" array consists of NUMPORTS external nodes, */
	/*                followed by CURPPIN internal nodes, */
	/*                followed by CURPVAR state variables */
	ctx.savecurpvar = ctx.curpvar;
	ctx.numthings = ctx.curppin + ctx.numports + ctx.curpvar;
	ctx.thingnodes = ctx.numports;
	ctx.thingvars = ctx.curppin + ctx.numports;
	ctx.things = (noderec *)Malloc(ctx.numthings * sizeof(noderec));
	thingnodes = ctx.thingnodes;
	for (i = 0; i < thingnodes; i++)
	{ /*external nodes*/
	    node = &ctx.things[i];
	    node->poss = (1L << ((long)log_none)) | (1L << ((long)log_zero)) |
			 (1L << ((long)log_one));
	    node->nextposs = (1L << ((long)log_none)) |
			     (1L << ((long)log_zero)) | (1L << ((long)log_one));
	    node->alwaysconn = false;
	    node->strong = false;
	    node->wasstrong = false;
	    node->isdef = 0;
	    node->isused = 0;
	    node->level = 1;
	    node->truenum = i - ctx.thingnodes;
	    node->defn = NULL;
	    node->loopflag = false;
	}
	thingvars = ctx.thingvars;
	for (i = ctx.thingnodes; i < thingvars; i++)
	{ /*internal nodes*/
	    node = &ctx.things[i];
	    node->poss = (1L << ((long)log_none)) | (1L << ((long)log_zero)) |
			 (1L << ((long)log_one));
	    node->nextposs = 1L << ((long)log_none);
	    node->alwaysconn = false;
	    node->strong = false;
	    node->wasstrong = false;
	    node->isdef = 0;
	    node->isused = 0;
	    node->level = 1;
	    node->truenum = i - ctx.thingnodes;
	    node->defn = NULL;
	    node->loopflag = false;
	}
	numthings = ctx.numthings;
	for (i = ctx.thingvars; i < numthings; i++)
	{ /*state variables*/
	    node = &ctx.things[i];
	    node->poss = (1L << ((long)log_zero)) | (1L << ((long)log_one));
	    node->nextposs = 0;
	    node->strong = true;
	    node->wasstrong = true;
	    node->isdef = 0;
	    node->isused = 0;
	    node->level = 1;
	    node->truenum = i - ctx.thingvars;
	    node->defn = NULL;
	    node->loopflag = false;
	}
    }
    ctx.simppasscount = 0;
    if (ctx.optlevel >= 1 && ctx.okay)
    {
	ctx.truevars = false;
	ctx.hasstats = false;
	simplify(&ctx.ipbase, &ctx);
	scan(ctx.ipbase, 1L, &ctx);
	if (ctx.isverbose)
	{
	    printf("after simplify:\n");
	    dumptree(stdout, ctx.ipbase, NULL, &ctx);
	    putchar('\n');
	}
    }
    if (ctx.optlevel >= 2 && ctx.okay)
    {
	thingnodes = ctx.thingnodes;
	for (i = 0; i < thingnodes; i++)
	{
	    node = &ctx.things[i];
	    node->nextposs = (1L << ((long)log_none)) |
			     (1L << ((long)log_zero)) | (1L << ((long)log_one));
	    node->wasdef = node->isdef;
	    node->isdef = 0;
	    node->wasused = node->isused;
	    node->isused = 0;
	    node->wasstrong = node->strong;
	    node->strong = false;
	}
	thingvars = ctx.thingvars;
	for (i = ctx.thingnodes; i < thingvars; i++)
	{
	    node = &ctx.things[i];
	    node->poss &= node->nextposs;
	    /*   if (isdef = 0) then
            poss := [log_none];   */
	    node->nextposs = 1L << ((long)log_none);
	    node->wasdef = node->isdef;
	    node->isdef = 0;
	    node->wasused = node->isused;
	    node->isused = 0;
	    node->wasstrong = node->strong;
	    node->strong = false;
	}
	numthings = ctx.numthings;
	for (i = ctx.thingvars; i < numthings; i++)
	{
	    node = &ctx.things[i];
	    if (node->isdef == 0 ||
		((1L << ((long)log_one)) & node->nextposs) == 0)
		node->poss = 1L << ((long)log_zero);
	    else if (node->nextposs == 1L << ((long)log_one))
		node->poss = 1L << ((long)log_one);
	    node->nextposs = 0;
	    node->wasdef = node->isdef;
	    node->isdef = 0;
	    node->wasused = node->isused;
	    node->isused = 0;
	}
	ctx.hasstats = true;
	extrarpt = 2;
	do
	{
	    simplify(&ctx.ipbase, &ctx);
	    scan(ctx.ipbase, 1L, &ctx);
	    thingnodes = ctx.thingnodes;
	    for (i = 0; i < thingnodes; i++)
	    {
		node = &ctx.things[i];
		if (node->alwaysconn)
		{
		    if (node->poss != 1L << ((long)log_none))
			node->poss &= ~(1L << ((long)log_none));
		    node->nextposs =
			    (1L << ((long)log_zero)) | (1L << ((long)log_one));
		}
		else
		    node->nextposs = (1L << ((long)log_none)) |
				     (1L << ((long)log_zero)) |
				     (1L << ((long)log_one));
		node->wasdef = node->isdef;
		node->isdef = 0;
		node->wasused = node->isused;
		node->isused = 0;
		node->wasstrong = node->strong;
		node->strong = false;
	    }
	    thingvars = ctx.thingvars;
	    for (i = ctx.thingnodes; i < thingvars; i++)
	    {
		node = &ctx.things[i];
		node->poss &= node->nextposs;
		if (node->alwaysconn && node->poss != 1L << ((long)log_none))
		    node->poss &= ~(1L << ((long)log_none));
		node->nextposs = 1L << ((long)log_none);
		node->wasdef = node->isdef;
		node->isdef = 0;
		node->wasused = node->isused;
		node->isused = 0;
		node->wasstrong = node->strong;
		node->strong = false;
	    }
	    numthings = ctx.numthings;
	    for (i = ctx.thingvars; i < numthings; i++)
	    {
		node = &ctx.things[i];
		node->poss &= node->nextposs;
		if (node->poss == 0)
		    node->poss = 1L << ((long)log_zero);
		node->nextposs = 0;
		node->wasdef = node->isdef;
		node->isdef = 0;
		node->wasused = node->isused;
		node->isused = 0;
	    }
	    if (ctx.changed)
		extrarpt = 2;
	    else if (extrarpt > 0)
		extrarpt--;
	} while (ctx.okay && extrarpt > 0 && ctx.simppasscount < ctx.optlevel);
	/*   until not okay or ((curppin = oldcurppin) and
                          (curpvar = oldcurpvar) and
                          ((not changed and
                            (rptcount >= optlevel div 2)) or
                           (rptcount >= optlevel)));    */
	if (ctx.okay)
	    assignvars(&ctx);
	if (ctx.optlevel >= 3 && ctx.simppasscount < ctx.optlevel)
	{
	    ctx.truevars = true;
	    simplify(&ctx.ipbase, &ctx);
	}
    }
    if (ctx.okay)
    {
	clean(ctx.ipbase, &ctx);
	ctx.hdef->numppins = ctx.curppin;
	ctx.hdef->numpvars = P_imax2((long)(ctx.curpvar - 16), 0L);
	ctx.pc = 0;
	ctx.instrcount = 0;
	codegen(false, &ctx); /*find out how long it will be*/
	if (ctx.pc != ctx.hdef->proclen)
	{
	    if (ctx.hdef->proc != NULL)
		Free(ctx.hdef->proc);
	    ctx.hdef->proc = (uchar *)Malloc(ctx.pc);
	    ctx.hdef->proclen = ctx.pc;
	}
	ctx.pc = 0;
	ctx.instrcount = 0;
	codegen(true, &ctx); /*actually generate the code*/
    }
    ctx.starttime = timers_sysclock() - ctx.starttime;
    if (wantstats)
	showstats(&ctx);
    if (ctx.okay)
    {
	if (dumpflag)
	{
	    showcontrol(ctx.hdef, "Dumping...");
	    if (ctx.hdef->oldshowstamp != showstamp)
	    {
		ctx.hdef->oldshowstamp = showstamp;
		dodump(&ctx);
	    }
	}
	else
	    ctx.hdef->oldshowstamp = 0;
	if (ctx.isverbose)
	    dasmhdef(stdout, ctx.hdef, false);
	if (*writefile != '\0')
	{
	    sprintf(STR1, "Writing to \"%s\"", writefile);
	    showcontrol(ctx.hdef, STR1);
	    dowritefile(writefile, &ctx);
	}
    }
    disposetree(&ctx.ipbase, &ctx);
    strlist_empty(&ctx.inertlist);
    ctx.hdef->defined_ = ctx.okay;
    ctx.hdef->dumphighlight = false;
    if (ctx.optlevel > 0)
    {
	lact->curstamp++;
	ctx.hdef->clearstamp = lact->curstamp;
    }
    refrcontrol(ctx.hdef->gcontrol, 0);
} /*compilepage*/

#undef setmax


/* Make sure hdef's compiled information is up-to-date */

/*
 *---------------------------------------------------------------------
 * updatehdef --
 *---------------------------------------------------------------------
 */

static void
updatehdef(hdefrec *hdef)
{
    char buf[256], wrd[256];
    long i, j, newstamp;
    dependrec *dep;
    log_lrec *lp, *mylabel;
    log_brec *mybox;
    boolean chglabels, wasdefined;
    log_grec *g1;
    instinfo *ii1;
    log_action *lact;
    long numpages;
    char STR1[256], STR2[256];

    lact = logsima_action.lact;
    chglabels = (lact->labelstamp != hdef->oldlabelstamp ||
		 lact->boxstamp != hdef->oldboxstamp);
    if (chglabels)
    {
	hdef->oldlabelstamp = lact->labelstamp;
	hdef->oldboxstamp = lact->boxstamp;
	j = 0;
	numpages = lact->numpages;
	for (i = 0; i < numpages; i++)
	{
	    lp = lact->lbase[i];
	    while (lp != NULL)
	    {
		if (commandlabel(lp, wrd, buf) && !strcmp(wrd, "NAME") &&
		    strcicmp((sprintf(STR2, "\"%s\"", buf), STR2),
			     hdef->name) == 0)
		{
		    if (j != 0)
		    {
			sprintf(STR1, "%s defined in more than one place",
				hdef->name);
			showerrormsg(hdef, STR1);
		    }
		    else
		    {
			mylabel = lp;
			j = i + 1;
		    }
		}
		lp = lp->next;
	    }
	}
	if (j != 0)
	{
	    if (commandlabel(mylabel, wrd, buf) &&
		strcmp((sprintf(STR1, "\"%s\"", buf), STR1), hdef->name))
	    {
		sprintf(hdef->name, "\"%s\"", buf); /*fix capitalization*/
		numpages = lact->numpages;
		for (i = 0; i < numpages; i++)
		{
		    g1 = lact->gbase[i];
		    while (g1 != NULL)
		    {
			if (isinstance(g1) == hdef)
			{
			    ii1 = (instinfo *)g1->info;
			    ii1->attrchg = true;
			}
			g1 = g1->next;
		    }
		}
	    }
	    mybox = labelbox(mylabel, (int)j);
	    hdef->defbox = mybox;
	    if (j != 0)
	    {
		if (mybox == NULL)
		{
		    if (hdef->defreg != NULL)
			(*lact->hook.setupregion)(&hdef->defreg, 0);
		}
		else
		{
		    if (hdef->defreg == NULL)
			(*lact->hook.setupregion)(&hdef->defreg, (int)j);
		    hdef->defreg->x1 = mybox->x1;
		    hdef->defreg->y1 = mybox->y1;
		    hdef->defreg->x2 = mybox->x2;
		    hdef->defreg->y2 = mybox->y2;
		}
	    }
	}
    }
    else
	j = hdef->pgnum;
    if (j == 0)
    {
	hdef->pgnum = 0;
	hdef->defined_ = false;
	if (hdef->defreg != NULL)
	    (*lact->hook.setupregion)(&hdef->defreg, 0);
	return;
    }
    if (hdef->defreg != NULL)
	newstamp = hdef->defreg->regstamp;
    else
	newstamp = lact->pagestamp[j - 1];
    dep = hdef->depends;
    while (dep != NULL && dep->hdefstamp == dep->hdef->curstamp)
	dep = dep->next;
    if (hdef->pgnum == j && newstamp == hdef->oldpagestamp && dep == NULL)
	/*definition moved to a new page?*/
	return;
    /*has definition been edited?*/
    /*depends on an hdef which has changed?*/
    hdef->pgnum = j;
    hdef->oldpagestamp = newstamp;
    wasdefined = hdef->defined_;
    compilepage(hdef);
    if (hdef->defined_ || wasdefined)
    {
	lact->curstamp++;
	hdef->curstamp = lact->curstamp;
    }
}


/* Reallocate if necessary a gate's ports, internal nodes, and internal variables */

/*
 *---------------------------------------------------------------------
 * instname --
 *---------------------------------------------------------------------
 */

static char *
instname(char *Result, log_grec *g)
{
    short i;

    i = findgattr(g, "gate-name", "CA", 0);
    if (i == 0 || *g->attr[i - 1].c == '\0')
	i = findgattr(g, "inst-of", "CA", 0);
    if (i == 0 || *g->attr[i - 1].c == '\0')
	return strcpy(Result, g->kind->name);
    else
	return strcpy(Result, g->attr[i - 1].c);
}


/*
 *---------------------------------------------------------------------
 * reallocgate --
 *---------------------------------------------------------------------
 */

static void
reallocgate(log_grec *g, boolean clearit)
{
    instinfo *ii;
    hdefrec *hdef;
    long i;
    log_nrec **newpins;
    log_action *lact;
    long numppins, limit;
    char STR1[256];
    char STR4[256];

    lact = logsima_action.lact;
    ii = (instinfo *)g->info;
    hdef = ii->hdef;
    if (clearit)
	g->vars = (na_long)0;
    if (hdef->numppins != ii->numppins)
    {
	if (hdef->numppins > 0)
	{
	    newpins = (log_nrec **)Malloc(hdef->numppins * sizeof(log_nrec *));
	    numppins = hdef->numppins;
	    for (i = ii->numppins; i < numppins; i++)
	    {
		(*lact->hook.newnode)(&newpins[i], log_16_simtype);
		newpins[i]->ref = 1;
	    }
	}
	else
	    newpins = NULL;
	if (ii->numppins > 0)
	{
	    limit = P_imin2((long)hdef->numppins, (long)ii->numppins);
	    for (i = 0; i < limit; i++)
		newpins[i] = ii->ginfo.ppins[i];
	    numppins = ii->numppins;
	    for (i = hdef->numppins; i < numppins; i++)
		(*lact->hook.switchnode)(&ii->ginfo.ppins[i], NULL);
	    Free(ii->ginfo.ppins);
	}
	ii->ginfo.ppins = newpins;
	ii->numppins = hdef->numppins;
    }
    if (hdef->numpvars != ii->numpvars)
    {
	if (ii->numpvars > 0)
	    Free(ii->ginfo.pvars);
	if (hdef->numpvars > 0)
	{
	    ii->ginfo.pvars = (char *)Malloc(hdef->numpvars);
	    clearit = true;
	}
	ii->numpvars = hdef->numpvars;
	g->vars = (na_long)0; /*just to be consistent*/
    }
    if (clearit && hdef->numpvars > 0)
	memset((void *)ii->ginfo.pvars, 0, hdef->numpvars);
    if (hdef->gtempl == NULL)
    { /*defined by port list*/
	if (ii->numpins > 0)
	    Free(ii->pins);
	ii->numpins = 0;
	if (hdef->numports != g->kind->numpins)
	{
	    sprintf(STR4, "Gate %s has %d pins but %ld ports",
		    instname(STR1, g), g->kind->numpins, hdef->numports);
	    /* if curpage = showpage then */
	    showerrormsg(hdef, STR4);
	    ii->okay = false;
	}
	return;
    }
    if (hdef->numports == ii->numpins)
	return;
    if (ii->numpins > 0)
	Free(ii->pins);
    if (hdef->numports > 0)
	ii->pins = (log_nrec **)Malloc(hdef->numports * sizeof(log_nrec *));
    ii->numpins = hdef->numports;
    ii->oldnetstamp = 0; /*force re-connection*/

    /*defined by template*/
}


/*
 *---------------------------------------------------------------------
 * check --
 *---------------------------------------------------------------------
 */

static void
check(char *dir, long conn, long port, log_grec *g, instinfo *ii, long lastwest)
{
    char buf[256], STR1[256];

    if (conn == port)
	return;
    if (lastwest != 0)
    { /*and*/
	/* (act.lact^.curpage = act.lact^.showpage) */
	sprintf(buf, "Gate %s has %ld %s connection", instname(STR1, g), conn,
		dir);
	if (conn != 1)
	    strcat(buf, "s");
	sprintf(buf + strlen(buf), " but %ld %s port", port, dir);
	if (port != 1)
	    strcat(buf, "s");
	showerrormsg(NULL, buf); /*nil to prevent flashing message in hdef*/
    }
    /*no message if totally unconnected*/
    ii->okay = false;
}


/* Reconnect a gate's ports to its pins */

/*
 *---------------------------------------------------------------------
 * reconnectgate --
 *---------------------------------------------------------------------
 */

static void
reconnectgate(log_grec *g_)
{
    log_grec *g;
    instinfo *ii;
    long lastwest;
    hdefrec *hdef;
    long lastnorth, lasteast, lastsouth;
    short *pnum;
    log_action *lact;

    g = g_;
    lact = logsima_action.lact;
    ii = (instinfo *)g->info;
    hdef = ii->hdef;
    if (hdef->gtempl == NULL)
    {
	ii->pins = g->pin; /*easy one-to-one mapping*/
	return;
    }
    pnum = NULL;
    examinetemplate(g, ii->pins, hdef->numports, isgenericinstgate(g), &pnum,
		    &lastnorth, &lasteast, &lastsouth, &lastwest);
    check("north", lastnorth, hdef->lastnorth, g, ii, lastwest);
    check("east", lasteast - lastnorth, hdef->lasteast - hdef->lastnorth, g, ii,
	  lastwest);
    check("south", lastsouth - lasteast, hdef->lastsouth - hdef->lasteast, g,
	  ii, lastwest);
    check("west", lastwest - lastsouth, hdef->numports - hdef->lastsouth, g, ii,
	  lastwest);
    Free(pnum);
}


/* Make sure an instance gate is up-to-date */

/*
 *---------------------------------------------------------------------
 * updateinstance --
 *---------------------------------------------------------------------
 */

static void
updateinstance(log_grec *g)
{
    instinfo *ii;
    hdefrec *hdef;
    long i;
    log_action *lact;
    char STR2[12];
    char STR3[38];

    lact = logsima_action.lact;
    ii = (instinfo *)g->info;
    if (ii->recstamp == currecstamp)
    {
	sprintf(STR3, "Gate %s is recursively defined", g->kind->name);
	/* if curpage = showpage then */
	showerrormsg(ii->hdef, STR3);
	ii->okay = false;
	return;
    }
    ii->recstamp = currecstamp;
    if (ii->attrchg)
    { /*circuit has changed*/
	i = findgattr(g, "inst-of", "CA", 0);
	if (i == 0)
	{
	    sprintf(STR2, "\"%s\"", g->kind->name);
	    ii->hdef = findhdef(STR2, true);
	}
	else
	{
	    ii->hdef = findhdef(g->attr[i - 1].c, true);
	    if (ii->hdef != NULL && strcmp(ii->hdef->name, g->attr[i - 1].c))
	    {
		strcpy(g->attr[i - 1].c, ii->hdef->name);
		g->attr[i - 1].changed = true;
		ii->oldattrstamp = 0;
	    }
	}
	ii->attrchg = false;
    }
    hdef = ii->hdef;
    if (hdef != NULL)
    {
	updatehdef(hdef);
	if (hdef->defined_)
	{
	    ii->okay = true;
	    if (hdef->gtempl != g)
	    { /*not the template*/
		if (ii->hdefstamp != hdef->curstamp)
		{ /*rewire the gate*/
		    reallocgate(g, ii->clearstamp != hdef->clearstamp);
		    if (ii->okay)
		    {
			ii->hdefstamp = hdef->curstamp;
			ii->clearstamp = hdef->clearstamp;
			ii->oldnetstamp = 0;
		    }
		}
		if (ii->oldnetstamp != logsima_tool_16->netstamp && ii->okay)
		{
		    reconnectgate(g);
		    if (ii->okay)
			ii->oldnetstamp = logsima_tool_16->netstamp;
		}
	    }
	}
	else
	    ii->okay = false;
    }
    else
	ii->okay = false;
    ii->recstamp = 0;
}


/*
 *---------------------------------------------------------------------
 * initcolors_h --
 *---------------------------------------------------------------------
 */

static void
initcolors_h(void)
{
    log_action *lact;

    lact = logsima_action.lact;
    if (lact->colorstamp == oldcolorstamp)
	return;
    (*lact->hook.getcolor)("TEMPLATE", &templatecolor, log_pink);
    (*lact->hook.getcolor)("INSTANCE", &kindcolor, log_dyellow);
    (*lact->hook.getcolor)("DARKWORD", &darkwordcolor, log_lgray);
    oldcolorstamp = lact->colorstamp;
}


#define nummap "0.,+123-456*789/E()^"


/*
 *---------------------------------------------------------------------
 * showinstpins --
 *---------------------------------------------------------------------
 */

static void
showinstpins(log_grec *g)
{
    instinfo *ii;
    short i;
    log_krec *k;
    short *pnum;
    long lastnorth, lasteast, lastsouth, numports;
    short limit;
    char STR1[256];

    k = g->kind;
    ii = (instinfo *)g->info;
    pnum = (short *)Malloc(k->numpins * 2);
    examinetemplate(g, NULL, (long)k->numpins, isgenericinstgate(g), &pnum,
		    &lastnorth, &lasteast, &lastsouth, &numports);
    limit = numports;
    for (i = 1; i <= limit; i++)
    {
	sprintf(STR1, "%d", i);
	(*logsima_action.lact->hook2->showpinname)(
		g, pnum[i - 1], logsima_action.lact->color.backgr, STR1);
    }
    limit = numports;
    for (i = 1; i <= limit; i++)
    {
	sprintf(STR1, "%d", i);
	(*logsima_action.lact->hook2->showpinname)(
		g, pnum[i - 1], logsima_action.lact->color.pinnum, STR1);
    }
    Free(pnum);
}

#undef nummap


/*
 *---------------------------------------------------------------------
 * Log_16_inst --
 *---------------------------------------------------------------------
 */

void
Log_16_inst(log_16_action *act)
{
    log_grec *curgate;
    instinfo *ii, *ii2;
    long i, j;
    short drawx, drawy;
    boolean drawflag, attr2;
    char attr1[256];
    hdefrec *hdef;
    na_strlist *sl1;
    log_action *lact;
    log_grec *actgate;
    log_gattrrec *gattr;
    char STR1[256];
    char STR2[256];
    long numppins;
    log_nrec *node;
    char STR3[256];

    lact = act->lact;
    actgate = lact->actgate;
    switch (act->action)
    {
	case act_16_newkind:
	    if (lact->runstamp != currunstamp)
	    {
		currunstamp = lact->runstamp;
		lact->curstamp = 0;
		currecstamp = 0;
		hdefbase = NULL;
		viserrorstamp = 0;
		viserrors = NULL;
		vddsig = NULL;
		gndsig = NULL;
		oldcolorstamp = 0;
		showstamp = 1;
		hier_init(act->lact);
	    }
	    break;

	case act_16_new:
	case act_16_copy:
	    ii = (instinfo *)Malloc(sizeof(instinfo));
	    ii->attrchg = true;
	    ii->okay = false;
	    ii->wasokay = true;
	    ii->hdef = NULL;
	    ii->hdefstamp = 0;
	    ii->clearstamp = 0;
	    ii->oldnetstamp = 0;
	    ii->numppins = 0;
	    ii->numpins = 0;
	    ii->wasdrawn = NULL;
	    ii->oldattrstamp = 0;
	    ii->instattr = findgattr(lact->actgate, "inst-of", "CA", 0);
	    ii->nameattr = findgattr(lact->actgate, "gate-name", "CA", 0);
	    ii->dispattr = findgattr(lact->actgate, "disp-inst-name", "B", 0);
	    if (act->action == act_16_copy)
	    {
		ii2 = (instinfo *)lact->actgate2->info;
		ii->numpvars = ii2->numpvars;
		if (ii->numpvars > 0)
		{
		    ii->ginfo.pvars = (char *)Malloc(ii->numpvars);
		    memmove((void *)ii->ginfo.pvars, (void *)ii2->ginfo.pvars,
			    ii->numpvars);
		}
	    }
	    else
		ii->numpvars = 0;
	    ii->recstamp = 0;
	    actgate->info = (void *)ii;
	    initcolors_h();
	    break;

	case act_16_dispose:
	    ii = (instinfo *)actgate->info;
	    if (ii->numppins > 0)
		Free(ii->ginfo.ppins);
	    if (ii->numpvars > 0)
		Free(ii->ginfo.pvars);
	    if (ii->numpins > 0)
		Free(ii->pins);
	    Free(ii);
	    break;

	case act_16_configgate:
	    break;
	    /*first pass only*/
	    /* update display of attributes */

	case act_16_configchgate:
	    gattr = &actgate->attr[lact->actx - 1];
	    ii = (instinfo *)actgate->info;
	    ii->attrchg = true;
	    if (lact->actx == ii->instattr)
	    {
		if (*gattr->c != '\0' && *gattr->c != '"' &&
		    !strends(gattr->c, "\""))
		{
		    sprintf(STR2, "\"%s\"", gattr->c);
		    (*lact->hook2->setgattr)(lact->actgate, (int)lact->actx,
					     STR2);
		}
	    }
	    break;

	case act_16_configrelgate:
	    /* blank case */
	    break;

	/* nothing to do */
	case act_16_sim:
	    curgate = lact->actgate; /*save because of reentrancy*/
	    currecstamp++;
	    updateinstance(curgate);
	    ii = (instinfo *)actgate->info;
	    if (ii->okay && ii->hdef->gtempl != curgate)
		executeprog(ii->hdef->proc, ii->pins, &ii->ginfo,
			    &actgate->vars);
	    if (ii->okay != ii->wasokay)
	    {
		(*lact->hook.setdimgate)(curgate, !ii->okay);
		ii->wasokay = ii->okay;
		ii->oldattrstamp = 0;
	    }
	    break;

	case act_16_draw:
	    ii = (instinfo *)actgate->info;
	    if (ii->instattr > 0 || ii->nameattr > 0)
	    {
		if (lact->gattrstamp != ii->oldattrstamp)
		{
		    ii->oldattrstamp = lact->gattrstamp;
		    j = ii->nameattr;
		    if (j > 0 && *actgate->attr[j - 1].c != '\0')
			strcpy(attr1, actgate->attr[j - 1].c);
		    else
		    {
			j = ii->instattr;
			if (j > 0 && *actgate->attr[j - 1].c != '\0')
			{
			    strcpy(attr1, actgate->attr[j - 1].c);
			    if (*attr1 == '"' && strends(attr1, "\""))
				strcpy(attr1,
				       strpart(STR1, attr1, 2,
					       (int)(strlen(attr1) - 1L)));
			}
			else
			    *attr1 = '\0';
		    }
		    if (*attr1 == '\0')
			attr2 = false;
		    else
		    {
			j = ii->dispattr;
			if (j == 0 || actgate->attr[j - 1].blnk)
			{
			    if (actgate->rot & 1)
				attr2 = (m_strwidth(NULL, attr1) <=
					 actgate->kind->y2 - actgate->kind->y1 -
						 3);
			    else
				attr2 = (m_strwidth(NULL, attr1) <=
					 actgate->kind->x2 - actgate->kind->x1 -
						 3);
			}
			else
			    attr2 = actgate->attr[j - 1].b;
		    }
		    if (!attr2)
			drawflag = (ii->wasdrawn != NULL);
		    else
			drawflag = (ii->wasdrawn == NULL ||
				    strcmp(ii->wasdrawn, attr1));
		    if (drawflag && ii->wasdrawn != NULL)
		    {
			drawx = 0;
			drawy = 0;
			(*lact->hook.xform)(lact->actgate, &drawx, &drawy);
			(*lact->hook.hidecursor)();
			m_color((long)lact->color.backgr);
			m_centerstr((long)drawx, drawy - 4L, NULL,
				    ii->wasdrawn);
			(*lact->hook.unhidecursor)();
		    }
		    if (attr2)
			strchange(&ii->wasdrawn, attr1);
		    else
			strdispose(&ii->wasdrawn);
		}
		else
		    drawflag = false;
		if ((lact->refrflag || drawflag) && ii->wasdrawn != NULL)
		{
		    drawx = 0;
		    drawy = 0;
		    (*lact->hook.xform)(lact->actgate, &drawx, &drawy);
		    initcolors_h();
		    (*lact->hook.hidecursor)();
		    if (ii->hdef != NULL && ii->hdef->gtempl == lact->actgate)
			m_color((long)templatecolor);
		    else
			m_color((long)kindcolor);
		    m_centerstr((long)drawx, drawy - 4L, NULL, ii->wasdrawn);
		    (*lact->hook.unhidecursor)();
		}
	    }
	    break;

	case act_16_erase:
	    ii = (instinfo *)actgate->info;
	    if (ii->wasdrawn != NULL)
	    {
		drawx = 0;
		drawy = 0;
		(*lact->hook.xform)(lact->actgate, &drawx, &drawy);
		(*lact->hook.hidecursor)();
		m_color((long)lact->color.backgr);
		m_centerstr((long)drawx, drawy - 4L, NULL, ii->wasdrawn);
		(*lact->hook.unhidecursor)();
	    }
	    break;

	case act_16_refnodes: /*garbage collection*/
	    ii = (instinfo *)actgate->info;
	    numppins = ii->numppins;
	    for (i = 0; i < numppins; i++)
	    {
		node = ii->ginfo.ppins[i];
		node->ref++;
	    }
	    break;

	case act_16_func:
	    if (!strcmp(lact->func, "DS"))
	    { /*show debugging stuff*/
		showstamp++;
		hdef = hdefbase;
		while (hdef != NULL)
		{
		    hdef->oldpagestamp = 0; /*force recompile*/
		    hdef = hdef->next;
		}
		(*lact->hook.clearfunc)();
	    }
	    break;

	case act_16_gengate:
	    if (!strcmp(lact->genfunc, "PLOT"))
	    {
		ii = (instinfo *)actgate->info;
		if (ii->wasdrawn != NULL)
		{
		    sl1 = strlist_append(&lact->actstrlist, "color gate");
		    drawx = 0;
		    drawy = 0;
		    (*lact->hook2->plainxform)(lact->actgate, &drawx, &drawy);
		    sprintf(STR3, "text %d %d 60 CC \"%s\"", drawx, drawy,
			    ii->wasdrawn);
		    sl1 = strlist_append(&lact->actstrlist, STR3);
		}
	    }
	    else if (!strcmp(lact->genfunc, "DUMPKIND"))
	    {
		ii = (instinfo *)actgate->info;
		if (ii->hdef != NULL)
		{
		    sprintf(STR2, "Digital hierarchical definition %s:",
			    ii->hdef->name);
		    sl1 = strlist_append(&lact->actstrlist, STR2);
		    if (ii->okay)
			dump_16(&ii->hdef->proc, &sl1->next, true);
		    else
			sl1 = strlist_append(&lact->actstrlist,
					     "(Definition is not complete)");
		}
	    }
	    else if (!strcmp(lact->genfunc, "SHOWPINS"))
	    {
		ii = (instinfo *)actgate->info;
		if (ii->hdef != NULL && ii->hdef->gtempl != NULL)
		{
		    showinstpins(
			    lact->actgate); /* show special pin numbering */
		    lact->actflag = true;
		}
	    }
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * Log_dig_inst --
 *---------------------------------------------------------------------
 */

void
Log_dig_inst(log_16_action *act)
{
    Log_16_inst(act);
}


/*
 *---------------------------------------------------------------------
 * Log_16_digh --
 *---------------------------------------------------------------------
 */

void
Log_16_digh(log_16_action *act)
{
    controlinfo *cip;
    char aname[256];
    log_action *lact;
    log_grec *actgate;
    log_gattrrec *gattr;
    char STR1[256];

    lact = act->lact;
    actgate = lact->actgate;
    switch (act->action)
    {
	case act_16_newkind:
	    hier_init(act->lact);
	    break;

	case act_16_new:
	case act_16_copy:
	    cip = (controlinfo *)Malloc(sizeof(controlinfo));
	    actgate->info = (void *)cip;
	    cip->hdef = NULL;
	    cip->pgnum = -99;
	    *cip->message = '\0';
	    *cip->oldmessage = '\0';
	    *cip->message2 = '\0';
	    *cip->oldmessage2 = '\0';
	    cip->oldoptcolor = -1;
	    cip->olddumpcolor = -1;
	    cip->olddumpmode = dump_none;
	    cip->welcomeflag = true;
	    actgate->vars =
		    (na_long)(((unsigned long)actgate->vars) & (~(1L << 0)));
	    break;

	case act_16_read:
	    actgate->vars =
		    (na_long)(((unsigned long)actgate->vars) | (1L << 0));
	    break;

	case act_16_dispose:
	    cip = (controlinfo *)actgate->info;
	    if (cip->hdef != NULL)
	    {
		cip->hdef->gcontrol = NULL;
		cip->hdef = NULL;
	    }
	    Free(cip);
	    break;

	case act_16_connect:
	    cip = (controlinfo *)actgate->info;
	    cip->pgnum = lact->curpage;
	    break;

	case act_16_disconnect:
	    cip = (controlinfo *)actgate->info;
	    if (cip->hdef != NULL)
	    {
		cip->hdef->gcontrol = NULL;
		cip->hdef = NULL;
	    }
	    cip->pgnum = -99;
	    break;

	case act_16_draw:
	    cip = (controlinfo *)actgate->info;
	    if (cip->hdef != NULL && cip->hdef->defined_)
	    {
		sprintf(STR1, "Definition for %s", cip->hdef->name);
		strcpy(cip->message, STR1);
		*cip->message2 = '\0';
	    }
	    if (lact->refrflag)
		refrcontrol(lact->actgate, 1);
	    else
		refrcontrol(lact->actgate, 0);
	    break;

	case act_16_erase:
	    refrcontrol(lact->actgate, -1);
	    break;

	case act_16_touch:
	    cip = (controlinfo *)actgate->info;
	    if (lact->actx >= -3 && lact->actx <= 3 && lact->acty >= -2 &&
		lact->acty <= 2)
	    {
		if (cip->hdef != NULL && cip->hdef->defined_)
		{
		    if (lact->acty <= 0)
		    {
			cip->hdef->nextoptflag = true;
			cip->hdef->optflag = true;
			refrcontrol(lact->actgate, 0);
			sprintf(STR1, "Optimizing %s", cip->hdef->name);
			(*lact->hook.vmessage)(STR1);
			cip->hdef->oldpagestamp = 0; /*force recompile*/
			/*   updatehdef(cip^.hdef);   */
		    }
		    else
		    {
			if (cip->hdef->dumpmode == dump_write &&
			    *cip->hdef->writefile == '\0')
			    (*lact->hook.message)("No file name specified");
			else if (cip->hdef->dumpmode == dump_none)
			    (*lact->hook.message)("Dumping is not enabled");
			else
			{
			    cip->hdef->dumphighlight = true;
			    cip->hdef->oldshowstamp = -1;
			    if (cip->hdef->optmode == opt_dump)
				cip->hdef->optflag = true;
			    cip->hdef->nextoptflag = cip->hdef->optflag;
			    refrcontrol(lact->actgate, 0);
			    /*  call(hook.vmessage, 'Dumping ' + cip^.hdef^.name^);  */
			    cip->hdef->oldpagestamp = 0; /*force recompile*/
			}
		    }
		}
		else
		    (*lact->hook.message)("Definition is not complete");
		lact->actflag = true;
	    }
	    break;

	case act_16_configgate:
	    cip = (controlinfo *)actgate->info;
	    if (lact->actflag) /*first pass only*/
		storecontrolattrs(cip->hdef, lact->actgate);
	    break;

	case act_16_configchgate:
	    gattr = &actgate->attr[lact->actx - 1];
	    cip = (controlinfo *)actgate->info;
	    if (cip->hdef == NULL)
		lact->actflag = false;
	    else
	    {
		namegattr(aname, lact->actgate, (int)lact->actx);
		if (!strcmp(aname, "opt"))
		{
		    if (gattr->i1 < 0)
			gattr->i1 = 0;
		    if (gattr->i1 >= 1000)
			gattr->blnk = true;
		    if (gattr->blnk)
			gattr->i1 = 1000;
		    cip->hdef->optlevel = gattr->i1;
		}
		else if (!strcmp(aname, "opt-when"))
		{
		    switch (gattr->nv)
		    {
			case 1:
			    cip->hdef->optmode = opt_dump;
			    break;

			case 2:
			    cip->hdef->optmode = opt_request;
			    break;

			default:
			    cip->hdef->optmode = opt_always;
			    break;
		    }
		}
		else if (!strcmp(aname, "opt-delay"))
		    cip->hdef->optdelay = gattr->b;
		else if (!strcmp(aname, "disp"))
		    cip->hdef->wantnote = gattr->b;
		else if (!strcmp(aname, "stats"))
		    cip->hdef->wantstats = gattr->b;
		else if (!strcmp(aname, "dump"))
		{
		    switch (gattr->nv)
		    {
			case 1:
			    cip->hdef->dumpmode = dump_dump;
			    break;

			case 2:
			    cip->hdef->dumpmode = dump_big;
			    break;

			case 3:
			    cip->hdef->dumpmode = dump_write;
			    break;

			default:
			    cip->hdef->dumpmode = dump_none;
			    break;
		    }
		}
		else if (!strcmp(aname, "write-file"))
		{
		    strcpy(aname, gattr->sp);
		    newci_fixfname(aname, "def", "");
		    strchange(&gattr->sp, aname);
		    strchange(&cip->hdef->writefile, aname);
		}
	    }
	    break;

	case act_16_gengate:
	    if (!strcmp(lact->genfunc, "INERT"))
		lact->actx = -42; /*kludge!*/
	    break;
    }
}


/* End. */
