/* Output from p2c, the Pascal-to-C translator */
/* From input file "lplot.text" */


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


/* LOG plotting tool                        David Gillespie  12/27/85 */


/* Add a mode to suppress < > labels, and possibly to display values of
   a given attribute for a given gate (e.g., capacitance, meter value, ... */

/* 7/12/88 -- Changed newasm_ to na_ -- DAVE */


/*$debug${*/


#include <p2c/p2c.h>


#define LPLOT_G
#include "lplot.h"


#define defcolor "BLACK"

#define numscreenpens 6

#define autosize "(automatic)"

#define defsizecode 'A'


#define sizecode 1
#define fontnum 2
#define sigfontnum 3
#define prefixchar 4
#define scrorient 5
#define orientation 6
#define plotqual 7
#define showborder 8
#define clipwindow 9
#define plotaddr 10
#define plotfiletype 11
#define psfilename 12
#define hpglfilename 13
#define fffilename 14

#define sdotsize 1
#define shownums 2
#define label_font_size 3
#define signal_font_size 4
#define gate_font_size 5
#define node_font_size 6
#define border_style 7
#define box_style 8
#define ps_line_width 9
#define gate_text_limit 10

#define y_func 1
#define y_label 2
#define y_units 3
#define y_scale 4
#define y_min 5
#define y_max 6
#define x_func 7
#define x_label 8
#define x_units 9
#define x_scale 10
#define x_min 11
#define x_max 12
#define titlestring 13
#define datastyle 14
#define datasymbol 15
#define biglabels 16

#define uservar1 1


#define EXEC '\003'


typedef enum
{
    lplot_nodev,
    lplot_screen,
    lplot_plotter,
    lplot_file
} lplot_dev;

typedef struct snapplotrec
{
    double *xvec, *yvec;
    long size;
    struct snapplotrec *next;
} snapplotrec;


#define quit1pos 2
#define configpos 50

#define optionspos (configpos + 50)
#define nextpos (optionspos + 50)

#define quit2pos (m_across - 27)

#define filepos (quit2pos - 40)
#define plotpos (filepos - 40)
#define zoomoutpos (plotpos - 70)


#define sig_ofs 18          /* signal name horizontal offset */
#define com_den (12L * 21L) /* denominator common to all fontsizes */
#define dft_siz (50L)       /* default gate text size */


static log_action *lp_gg;


static ne_desc nedesc;


static na_strlist *lplotlbl;
static short lplotnumattrs;
static log_kattrrec *lplotkattr;
static log_gattrrec *lplotgattr;

static na_strlist *filelbl;
static short filenumattrs;
static log_kattrrec *filekattr;
static log_gattrrec *filegattr;

static na_strlist *datalbl;
static short datanumattrs;
static log_kattrrec *datakattr;
static log_gattrrec *datagattr;
static char xfun[256], yfun[256];

static na_strlist *varslbl;
static short varsnumattrs;
static log_kattrrec *varskattr;
static log_gattrrec *varsgattr;

static na_strlist *nosoldergates, *noplotgates;

static na_strlist *colors, *pencolors;
static short screenpen[numscreenpens];


/*
 *---------------------------------------------------------------------
 * lplotproc1 --
 *---------------------------------------------------------------------
 */

static void
lplotproc1(void)
{
}


/*
 *---------------------------------------------------------------------
 * lplotproc2 --
 *---------------------------------------------------------------------
 */

static void
lplotproc2(void)
{
    char buf[256];
    log_action *act;
    log_gattrrec *gattr;

    act = lp_gg;
    gattr = &lplotgattr[act->actx - 1];
    switch (act->actx)
    {
	case plotaddr:
	    if (gattr->i1 < 1 || gattr->i1 > 63)
		act->actflag = false;
	    break;

	case sizecode:
	    if (strlen(gattr->c) == 1)
		gattr->c[0] = toupper(gattr->c[0]);
	    else if (strcmp(gattr->c, autosize))
		strcpy(gattr->c, autosize);
	    break;

	case psfilename:
	    strcpy(buf, gattr->c);
	    newci_fixfname(buf, "ps", "");
	    if (strcmp(buf, gattr->c))
		strcpy(gattr->c, buf);
	    break;

	case hpglfilename:
	    strcpy(buf, gattr->c);
	    newci_fixfname(buf, "hpgl", "");
	    if (strcmp(buf, gattr->c))
		strcpy(gattr->c, buf);
	    break;

	case fffilename:
	    strcpy(buf, gattr->c);
	    newci_fixfname(buf, "ff", "");
	    if (strcmp(buf, gattr->c))
		strcpy(gattr->c, buf);
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * lplotproc3 --
 *---------------------------------------------------------------------
 */

static void
lplotproc3(void)
{
}


/*
 *---------------------------------------------------------------------
 * configlplot --
 *---------------------------------------------------------------------
 */

static void
configlplot(void)
{
    void (*TEMP)(void);
    void (*TEMP1)(void);
    void (*TEMP2)(void);

    TEMP = lplotproc1;
    TEMP1 = lplotproc2;
    TEMP2 = lplotproc3;
    (*lp_gg->hook.editattrs)(lplotgattr, lplotnumattrs, lplotkattr, lplotlbl,
			     "LPLOT", TEMP, TEMP1, TEMP2);
}


/*
 *---------------------------------------------------------------------
 * fileproc1 --
 *---------------------------------------------------------------------
 */

static void
fileproc1(void)
{
}


/*
 *---------------------------------------------------------------------
 * fileproc2 --
 *---------------------------------------------------------------------
 */

static void
fileproc2(void)
{
    log_action *act;
    log_gattrrec *gattr;

    act = lp_gg;
    gattr = &filegattr[act->actx - 1];
    switch (act->actx)
    {
	case sdotsize:
	    if (gattr->r <= 0)
		act->actflag = false;
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * fileproc3 --
 *---------------------------------------------------------------------
 */

static void
fileproc3(void)
{
}


/*
 *---------------------------------------------------------------------
 * configfile --
 *---------------------------------------------------------------------
 */

static void
configfile(void)
{
    void (*TEMP)(void);
    void (*TEMP1)(void);
    void (*TEMP2)(void);

    TEMP = fileproc1;
    TEMP1 = fileproc2;
    TEMP2 = fileproc3;
    (*lp_gg->hook.editattrs)(filegattr, filenumattrs, filekattr, filelbl,
			     "Circuits", TEMP, TEMP1, TEMP2);
}


/*
 *---------------------------------------------------------------------
 * dataproc1 --
 *---------------------------------------------------------------------
 */

static void
dataproc1(void)
{
}


/*
 *---------------------------------------------------------------------
 * changexfunc --
 *---------------------------------------------------------------------
 */

static void
changexfunc(void)
{
    log_gattrrec *gattr;

    gattr = &datagattr[x_label - 1];
    if (!strcmp(gattr->c, xfun) && strcmp(datagattr[x_func - 1].c, xfun) ||
	*gattr->c == '\0')
    {
	strcpy(gattr->c, datagattr[x_func - 1].c);
	gattr->blnk = (*gattr->c == '\0');
	gattr->changed = true;
    }
    strcpy(xfun, datagattr[x_func - 1].c);
}


/*
 *---------------------------------------------------------------------
 * changeyfunc --
 *---------------------------------------------------------------------
 */

static void
changeyfunc(void)
{
    log_gattrrec *gattr;

    gattr = &datagattr[y_label - 1];
    if (!strcmp(gattr->c, yfun) && strcmp(datagattr[y_func - 1].c, yfun) ||
	*gattr->c == '\0')
    {
	strcpy(gattr->c, datagattr[y_func - 1].c);
	gattr->blnk = (*gattr->c == '\0');
	gattr->changed = true;
    }
    strcpy(yfun, datagattr[y_func - 1].c);
}


/*
 *---------------------------------------------------------------------
 * swap_ --
 *---------------------------------------------------------------------
 */

static void
swap_(long i, long j)
{
    double r;

    r = datagattr[i - 1].r;
    datagattr[i - 1].r = datagattr[j - 1].r;
    datagattr[j - 1].r = r;
    datagattr[i - 1].changed = true;
    datagattr[j - 1].changed = true;
}


/*
 *---------------------------------------------------------------------
 * dataproc2 --
 *---------------------------------------------------------------------
 */

static void
dataproc2(void)
{
    log_action *act;
    log_gattrrec *gattr;

    act = lp_gg;
    gattr = &datagattr[act->actx - 1];
    switch (act->actx)
    {
	case x_func:
	    changexfunc();
	    break;

	case x_min:
	    if (!gattr->blnk && !datagattr[x_max - 1].blnk)
	    {
		if (gattr->r == datagattr[x_max - 1].r)
		    act->actflag = false;
		else if (gattr->r > datagattr[x_max - 1].r)
		    swap_((long)x_min, (long)x_max);
	    }
	    break;

	case x_max:
	    if (!gattr->blnk && !datagattr[x_min - 1].blnk)
	    {
		if (gattr->r == datagattr[x_min - 1].r)
		    act->actflag = false;
		else if (gattr->r < datagattr[x_min - 1].r)
		    swap_((long)x_min, (long)x_max);
	    }
	    break;

	case y_func:
	    changeyfunc();
	    break;

	case y_min:
	    if (!gattr->blnk && !datagattr[y_max - 1].blnk)
	    {
		if (gattr->r == datagattr[y_max - 1].r)
		    act->actflag = false;
		else if (gattr->r > datagattr[y_max - 1].r)
		    swap_((long)y_min, (long)y_max);
	    }
	    break;

	case y_max:
	    if (!gattr->blnk && !datagattr[y_min - 1].blnk)
	    {
		if (gattr->r == datagattr[y_min - 1].r)
		    act->actflag = false;
		else if (gattr->r < datagattr[y_min - 1].r)
		    swap_((long)y_min, (long)y_max);
	    }
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * dataproc3 --
 *---------------------------------------------------------------------
 */

static void
dataproc3(void)
{
}


/*
 *---------------------------------------------------------------------
 * configdata --
 *---------------------------------------------------------------------
 */

static void
configdata(void)
{
    void (*TEMP)(void);
    void (*TEMP1)(void);
    void (*TEMP2)(void);

    strcpy(xfun, datagattr[x_func - 1].c);
    strcpy(yfun, datagattr[y_func - 1].c);
    TEMP = dataproc1;
    TEMP1 = dataproc2;
    TEMP2 = dataproc3;
    (*lp_gg->hook.editattrs)(datagattr, datanumattrs, datakattr, datalbl,
			     "Data", TEMP, TEMP1, TEMP2);
}


/*
 *---------------------------------------------------------------------
 * varsproc1 --
 *---------------------------------------------------------------------
 */

static void
varsproc1(void)
{
}


/*
 *---------------------------------------------------------------------
 * varsproc2 --
 *---------------------------------------------------------------------
 */

static void
varsproc2(void)
{
    log_action *act;
    log_gattrrec *gattr;

    act = lp_gg;
    gattr = &varsgattr[act->actx - 1];
    switch (act->actx)
    {
	case 1:
	    /* blank case */
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * varsproc3 --
 *---------------------------------------------------------------------
 */

static void
varsproc3(void)
{
}


/*
 *---------------------------------------------------------------------
 * configvars --
 *---------------------------------------------------------------------
 */

static void
configvars(void)
{
    void (*TEMP)(void);
    void (*TEMP1)(void);
    void (*TEMP2)(void);

    TEMP = varsproc1;
    TEMP1 = varsproc2;
    TEMP2 = varsproc3;
    (*lp_gg->hook.editattrs)(varsgattr, varsnumattrs, varskattr, varslbl,
			     "Variables", TEMP, TEMP1, TEMP2);
}


#define baselineoff 26


#define first "0.,+123-456*789/E()^"
#define second " \002 \013       \001   \f\020\021\022\023"


#define sc0 1

#define sc_ (sc0 * 5)


typedef enum
{
    north,
    south,
    west,
    east
} directions;


#define numuvars 6

#define varspos nextpos
#define next2pos (varspos + 50)


typedef double realarray[log_million];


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


/* Context shared by Log_lplot_proc() and its nested helper functions */
struct Log_lplot_proc_ctx
{
    char pspipe[256], psfilenm[256];
    lplot_dev plotdev;
    FILE *outf;
    long quality;
    char prefstr[2];
    short baseline, menuy1, menuy2;
    boolean psfile;
};


/*
 *---------------------------------------------------------------------
 * getcolor --
 *---------------------------------------------------------------------
 */

static long
getcolor(char *name_, char *def, struct Log_lplot_proc_ctx *ctx)
{
    char name[256];
    na_strlist *l1, *l2;
    char STR1[256];
    char STR2[256];

    strcpy(name, name_);
    strcpy(STR1, strltrim(strrtrim(strupper(STR2, name))));
    strcpy(name, STR1);
    l1 = strlist_find(colors, name);
    if (l1 != NULL)
	l2 = (na_strlist *)l1->value;
    else
    {
	l1 = strlist_find(colors, def);
	if (l1 != NULL)
	    l2 = (na_strlist *)l1->value;
	else
	{
	    l2 = strlist_find(pencolors, def);
	    if (l2 == NULL)
		l2 = strlist_find(pencolors, defcolor);
	}
    }
    if (l2 == NULL)
    { /*or ((plotdev = lplot_file) and psfile)*/
	if (*name != '\0' && strsubset(name, "0123456789"))
	    return strtol(name, NULL, 0);
	else
	    return 1;
    }
    else
	return ((long)l2->value);
}


/*
 *---------------------------------------------------------------------
 * initplotter --
 *---------------------------------------------------------------------
 */

static void
initplotter(lplot_dev device, struct Log_lplot_proc_ctx *ctx)
{
    long addr, i;
    char size;
    char fn[256];
    log_action *act;
    long FORLIM;
    char STR2[256];

    *ctx->pspipe = '\0';
    act = lp_gg;
    switch (device)
    {
	case lplot_plotter:
	    if (lplotgattr[plotaddr - 1].blnk)
		addr = 0;
	    else
		addr = lplotgattr[plotaddr - 1].i1;
	    if (strlen(lplotgattr[sizecode - 1].c) == 1)
		size = lplotgattr[sizecode - 1].c[0];
	    else
		size = 'X';
	    TRY(try1);
		plot_init(addr, size);
	    RECOVER(try1);
		i = P_escapecode;
		if (i != -20)
		    (*act->hook.message)("LPLOT:  Unable to find plotter");
		if (i == 1)
		    _Escape(-1);
		else
		    _Escape((int)i);
	    ENDTRY(try1);
	    break;

	case lplot_screen:
	    plot_warminitscreen(0L, (long)baselineoff, m_across, m_down);
	    (*act->hook.clearscreen)();
	    FORLIM = P_imin2((long)numscreenpens, (long)plot_numscreenpens);
	    for (i = 0; i < FORLIM; i++)
		plot_screenpen[i] = screenpen[i];
	    ctx->baseline = m_down - baselineoff;
	    ctx->menuy1 = ctx->baseline + 5;
	    ctx->menuy2 = ctx->menuy1 + 11;
	    break;

	case lplot_file:
	    strcpy(fn,
		   lplotgattr[psfilename + lplotgattr[plotfiletype - 1].nv - 1]
			   .c);
	    i = strposc(fn, '|', 1L);
	    if (i != 0)
	    {
		strcpy(ctx->pspipe, strltrim(strcpy(STR2, fn + i)));
		sprintf(STR2, "%.*s", (int)(i - 1), fn);
		strcpy(fn, strrtrim(STR2));
		if (*fn == '\0')
		    strcpy(fn, "/tmp/*.plot");
	    }
	    i = strposc(fn, '*', 1L);
	    if (i != 0 && strpos2(fn, "*:", 1) != i)
	    {
		strcpy(fn + i - 1, fn + i);
		/* p2c: Note: Using % for possibly-negative arguments */
		sprintf(STR2, "%s%ld%s", P_citinfo->username,
			timers_sysclock() % 10000, fn + i - 1);
		strcpy(fn + i - 1, STR2);
	    }
	    strcpy(ctx->psfilenm, fn);
	    i = strposc(ctx->pspipe, '*', 1L);
	    if (i != 0)
	    {
		strcpy(ctx->pspipe + i - 1, ctx->pspipe + i);
		sprintf(STR2, "%s%s", fn, ctx->pspipe + i - 1);
		strcpy(ctx->pspipe + i - 1, STR2);
	    }
	    TRY(try2);
		if (ctx->outf != NULL)
		    ctx->outf = freopen(fn, "w", ctx->outf);
		else
		    ctx->outf = fopen(fn, "w");
		if (ctx->outf == NULL)
		{
		    P_escapecode = -10;
		    P_ioresult = FileNotFound;
		    goto _Ltry2;
		}
		if (strlen(lplotgattr[sizecode - 1].c) == 1)
		    size = lplotgattr[sizecode - 1].c[0];
		else
		    size = defsizecode;
		ctx->psfile = (lplotgattr[plotfiletype - 1].nv == 0);
		switch (lplotgattr[plotfiletype - 1].nv)
		{
		    case 0:
			plot_initps(&ctx->outf);
			break;

		    case 1:
			plot_initfile(&ctx->outf, size, false);
			break;

		    case 2:
			plot_initff(&ctx->outf);
			break;
		}
	    RECOVER2(try2, _Ltry2);
		i = P_escapecode;
		if (i != -20)
		{
		    sprintf(STR2, "LPLOT:  Unable to open output file %s", fn);
		    (*act->hook.message)(STR2);
		}
		_Escape((int)i);
	    ENDTRY(try2);
	    break;
    }
    ctx->plotdev = device;
    strcpy(ctx->prefstr, lplotgattr[prefixchar - 1].c);
    plot_ctrlchars(ctx->prefstr, "XF\0S\0BPUO");
    ctx->quality = lplotgattr[plotqual - 1].nv;
    switch (ctx->quality)
    {
	case 0:
	    plot_fast();
	    break;

	case 2:
	    plot_quality();
	    break;
    }
}

#undef baselineoff


/*
 *---------------------------------------------------------------------
 * setwindow --
 *---------------------------------------------------------------------
 */

static void
setwindow(long x1, long y1, long x2, long y2, struct Log_lplot_proc_ctx *ctx)
{
    long i;

    switch (ctx->plotdev)
    {
	case lplot_screen:
	    i = scrorient;
	    break;

	default:
	    i = orientation;
	    break;
    }
    switch (lplotgattr[i - 1].nv)
    {
	case 0:
	    plot_window(x1, y1, x2, y2);
	    break;

	case 1:
	    plot_pwindow(x1, y1, x2, y2);
	    break;

	case 2:
	    plot_lwindow(x1, y1, x2, y2);
	    break;
    }

    i = lplotgattr[showborder - 1].nv;
    if (i == 2 || (i == 1 && ctx->plotdev == lplot_screen))
    {
	plot_color(getcolor("BORDER", defcolor, ctx));
	plot_linestyle(filegattr[border_style - 1].i1);
	plot_box(x1, y1, x2, y2, 0L);
	plot_linestyle(0L);
    }

    if (lplotgattr[clipwindow - 1].b)
	plot_clip();
}


/*
 *---------------------------------------------------------------------
 * finish --
 *---------------------------------------------------------------------
 */

static void
finish(struct Log_lplot_proc_ctx *ctx)
{
    if (ctx->plotdev == lplot_nodev)
	return;
    TRY(try3);
	plot_view();
	plot_finish();
    RECOVER(try3);
	;
    ENDTRY(try3);
    switch (ctx->plotdev)
    {
	case lplot_screen:
	    (*lp_gg->hook.initscreen)();
	    break;

	case lplot_file:
	    TRY(try4);
		if (ctx->outf != NULL)
		    fclose(ctx->outf);
		ctx->outf = NULL;
	    RECOVER(try4);
		;
	    ENDTRY(try4);
	    if (*ctx->pspipe != '\0')
	    {
		system(ctx->pspipe);
		TRY(try5);
		    fp_remove(ctx->psfilenm);
		RECOVER(try5);
		    ;
		ENDTRY(try5);
	    }
	    break;
    }
    ctx->plotdev = lplot_nodev;
}


/*
 *---------------------------------------------------------------------
 * drawstr2 --
 *---------------------------------------------------------------------
 */

static void
drawstr2(long x, long y, char *str_, struct Log_lplot_proc_ctx *ctx)
{
    char str[256];

    strcpy(str, str_);
    (*lp_gg->hook.drawstr)((int)x, (int)y, str);
}


/*
 *---------------------------------------------------------------------
 * sortints --
 *---------------------------------------------------------------------
 */

static void
sortints(long *x, long *y, struct Log_lplot_proc_ctx *ctx)
{
    long t;

    if (*x <= *y)
	return;
    t = *x;
    *x = *y;
    *y = t;
}

/* Context shared by munchlabel() and its nested helper functions */
struct munchlabel_ctx
{
    struct Log_lplot_proc_ctx *outer;
    char *s;
    long i;
    char mode[256];
};

/*
 *---------------------------------------------------------------------
 * modestr --
 *---------------------------------------------------------------------
 */

static void
modestr(char *s1, struct munchlabel_ctx *ctx)
{
    long j, FORLIM;
    char STR1[256];

    if (!strcmp(s1, ctx->mode))
	return;
    FORLIM = strlen(ctx->mode);
    for (j = 0; j < FORLIM; j++)
    {
	if (ctx->mode[j] != ctx->outer->prefstr[0])
	    ctx->mode[j] = 'X';
    }
    sprintf(STR1, "%s%s", ctx->mode, ctx->s + ctx->i - 1);
    strcpy(ctx->s + ctx->i - 1, STR1);
    ctx->i += strlen(ctx->mode);
    sprintf(STR1, "%s%s", s1, ctx->s + ctx->i - 1);
    strcpy(ctx->s + ctx->i - 1, STR1);
    ctx->i += strlen(s1);
    strcpy(ctx->mode, s1);
}


/*
 *---------------------------------------------------------------------
 * munchlabel --
 *---------------------------------------------------------------------
 */

static void
munchlabel(char *s_, struct Log_lplot_proc_ctx *outer)
{
    struct munchlabel_ctx ctx;
    uchar ch;
    char STR1[4];
    char STR3[8];

    ctx.outer = outer;
    ctx.s = s_;
    ctx.i = 1;
    *ctx.mode = '\0';
    while (ctx.i <= strlen(ctx.s))
    {
	ch = ctx.s[ctx.i - 1];
	if (ch >= 128)
	{
	    if (*outer->prefstr == '\0')
	    {
		strcpy(ctx.s + ctx.i - 1, ctx.s + ctx.i);
		ctx.i--;
	    }
	    else
	    {
		switch (ch)
		{
		    case 194:
		    case 196:
		    case 198:
		    case 199:
		    case 200:
		    case 201:
		    case 202:
		    case 203:
		    case 204:
		    case 206:
		    case 207:
		    case 208:
			ctx.s[ctx.i - 1] = first[ch - 194];
			sprintf(STR3, "%cB%cB", outer->prefstr, outer->prefstr);
			modestr(STR3, &ctx);
			break;

		    case 195:
		    case 197:
		    case 205:
		    case 209:
		    case 210:
		    case 211:
		    case 212:
		    case 213:
			ctx.s[ctx.i - 1] = second[ch - 194];
			modestr("", &ctx);
			break;

		    default:
			if (ch >= 128 && ch <= 147)
			{
			    ctx.s[ctx.i - 1] = first[ch - 128];
			    sprintf(STR1, "%cB", outer->prefstr);
			    modestr(STR1, &ctx);
			}
			else if (ch >= 148 && ch <= 167)
			{
			    ctx.s[ctx.i - 1] = first[ch - 148];
			    sprintf(STR1, "%cP", outer->prefstr);
			    modestr(STR1, &ctx);
			}
			else if (ch >= 168 && ch <= 193)
			{
			    ctx.s[ctx.i - 1] = ch - 103;
			    sprintf(STR1, "%cB", outer->prefstr);
			    modestr(STR1, &ctx);
			}
			else if (ch >= 214 && ch <= 239)
			{
			    ctx.s[ctx.i - 1] = ch - 149;
			    sprintf(STR1, "%cO", outer->prefstr);
			    modestr(STR1, &ctx);
			}
			else if (ch >= 240 && ch <= 250)
			{
			    ctx.s[ctx.i - 1] = ch - 192;
			    sprintf(STR1, "%cO", outer->prefstr);
			    modestr(STR1, &ctx);
			}
			break;
		}
	    }
	}
	else
	    modestr("", &ctx);
	ctx.i++;
    }
}

#undef first
#undef second


/*
 *---------------------------------------------------------------------
 * refrplot --
 *---------------------------------------------------------------------
 */

static void
refrplot(boolean high, struct Log_lplot_proc_ctx *ctx)
{
    if (high)
	m_color((long)lp_gg->color.selword);
    else
	m_color((long)lp_gg->color.menuword);
    drawstr2(plotpos, (long)ctx->menuy1, "Plot", ctx);
    XFlush(m_display);
}

/*
 *---------------------------------------------------------------------
 * refrfile --
 *---------------------------------------------------------------------
 */

static void
refrfile(boolean high, struct Log_lplot_proc_ctx *ctx)
{
    if (high)
	m_color((long)lp_gg->color.selword);
    else
	m_color((long)lp_gg->color.menuword);
    drawstr2(filepos, (long)ctx->menuy1, "File", ctx);
    XFlush(m_display);
}

/* Context shared by doplotfile() and its nested helper functions */
struct doplotfile_ctx
{
    struct Log_lplot_proc_ctx *outer;
    boolean lrefrflag;
};

/* Context shared by plotfile() and its nested helper functions */
struct plotfile_ctx
{
    struct doplotfile_ctx *outer;
    long xx1, yy1, xx2, yy2, i;
    log_grec *g1;
    log_srec *mysbase;
};

/*
 *---------------------------------------------------------------------
 * bound --
 *---------------------------------------------------------------------
 */

static void
bound(short x, short y, struct plotfile_ctx *ctx)
{
    if (x < ctx->xx1)
	ctx->xx1 = x;
    else if (x > ctx->xx2)
	ctx->xx2 = x;
    if (y < ctx->yy1)
	ctx->yy1 = y;
    else if (y > ctx->yy2)
	ctx->yy2 = y;
}

/*
 *---------------------------------------------------------------------
 * addtempsolder --
 *---------------------------------------------------------------------
 */

static void
addtempsolder(struct plotfile_ctx *ctx)
{
    directions dir;
    long dirs;
    log_krec *k, *k1;
    log_grec *g, *g1;
    log_hwrec *hw;
    log_vwrec *vw;
    log_srec *s;
    long vx1, vy1, vx2, vy2;
    short rxx, rxy, ryx, ryy;
    long i, j, x0, y0, x3, y3;
    log_action *act;
    long FORLIM, FORLIM1;
    log_vectorrec *vec;

    act = lp_gg;
    ctx->mysbase = act->sbase[act->curpage - 1];
    g = act->gbase[act->curpage - 1]; /* add missing solder points */
    while (g != NULL)
    {
	k = g->kind;
	if (strlist_find(nosoldergates, k->name) == NULL)
	{
	    FORLIM = k->numpins;
	    for (i = 0; i < FORLIM; i++)
	    {
		dirs = 0;
		x0 = g->pinpos[i].x;
		y0 = g->pinpos[i].y;
		s = ctx->mysbase;
		while (s != NULL && (s->x != x0 || s->y != y0))
		    s = s->next;
		if (s == NULL)
		{
		    hw = act->hwbase[act->curpage - 1];
		    while (hw != NULL)
		    {
			if (hw->y == y0 && hw->x1 <= x0 && x0 <= hw->x2)
			{
			    if (hw->x1 < x0)
				dirs |= 1L << ((long)west);
			    if (hw->x2 > x0)
				dirs |= 1L << ((long)east);
			}
			hw = hw->next;
		    }
		    vw = act->vwbase[act->curpage - 1];
		    while (vw != NULL)
		    {
			if (vw->x == x0 && vw->y1 <= y0 && y0 <= vw->y2)
			{
			    if (vw->y1 < y0)
				dirs |= 1L << ((long)north);
			    if (vw->y2 > y0)
				dirs |= 1L << ((long)south);
			}
			vw = vw->next;
		    }
		    x3 = x0 * 5;
		    y3 = y0 * 5;
		    g1 = g;
		    while (g1 != NULL)
		    {
			k1 = g1->kind;
			if (abs(g1->x - g->x) <=
				    g->kind->bbmax + g1->kind->bbmax &&
			    abs(g1->y - g->y) <=
				    g->kind->bbmax + g1->kind->bbmax)
			{
			    rxx = log_rotxx[g1->rot];
			    rxy = log_rotxy[g1->rot];
			    ryx = log_rotyx[g1->rot];
			    ryy = log_rotyy[g1->rot];
			    FORLIM1 = k1->numvects;
			    for (j = 0; j < FORLIM1; j++)
			    {
				vec = &k1->vector[j];
				if (vec->vkind == 'v' &&
				    (vec->x1 == vec->x2) !=
					    (vec->y1 == vec->y2))
				{
				    vx1 = g1->x * 5 + vec->x1 * rxx +
					  vec->y1 * ryx;
				    vy1 = g1->y * 5 + vec->x1 * rxy +
					  vec->y1 * ryy;
				    vx2 = g1->x * 5 + vec->x2 * rxx +
					  vec->y2 * ryx;
				    vy2 = g1->y * 5 + vec->x2 * rxy +
					  vec->y2 * ryy;
				    if (vy1 == vec->y3 && vy2 == vec->y3)
				    {
					sortints(&vx1, &vx2, ctx->outer->outer);
					if (vx1 <= vec->x3 && vec->x3 <= vx2)
					{
					    if (vx1 < vec->x3)
						dirs |= 1L << ((long)west);
					    if (vx2 > vec->x3)
						dirs |= 1L << ((long)east);
					}
				    }
				    else if (vx1 == vec->x3 && vx2 == vec->x3)
				    {
					sortints(&vy1, &vy2, ctx->outer->outer);
					if (vy1 <= vec->y3 && vec->y3 <= vy2)
					{
					    if (vy1 < vec->y3)
						dirs |= 1L << ((long)north);
					    if (vy2 > vec->y3)
						dirs |= 1L << ((long)south);
					}
				    }
				}
			    }
			}
			g1 = g1->next;
		    }
		    j = 0;
		    for (dir = north; (long)dir <= (long)east;
			 dir = (directions)((long)dir + 1))
		    {
			if (((1L << ((long)dir)) & dirs) != 0)
			    j++;
		    }
		    if (j > 2)
		    {
			s = (log_srec *)Malloc(sizeof(log_srec));
			s->next = ctx->mysbase;
			ctx->mysbase = s;
			s->x = x0;
			s->y = y0;
		    }
		}
	    }
	}
	g = g->next;
    }
}

/*
 *---------------------------------------------------------------------
 * plottext --
 *---------------------------------------------------------------------
 */

static void
plottext(log_vectorrec *v, struct plotfile_ctx *ctx)
{
    long xx, yy, tx, ty;
    char STR3[256];

    if (ctx->outer->outer->plotdev == lplot_screen &&
	v->tsize < filegattr[gate_text_limit - 1].i1)
	return;

    plot_selfont(lplotgattr[sigfontnum - 1].i1);
    plot_charsize(sc_ * filegattr[gate_font_size - 1].i1 * v->tsize / dft_siz,
		  com_den, 2L);
    plot_charorient(0.0, false);
    xx = ctx->g1->x * sc_ + v->x1 * log_rotxx[ctx->g1->rot] +
	 v->y1 * log_rotyx[ctx->g1->rot];
    yy = -ctx->g1->y * sc_ - v->x1 * log_rotxy[ctx->g1->rot] -
	 v->y1 * log_rotyy[ctx->g1->rot];
    tx = (v->torg % 3 - 1) * log_rotxx[ctx->g1->rot] +
	 (v->torg / 3 - 1) * log_rotyx[ctx->g1->rot];
    ty = (v->torg % 3 - 1) * log_rotxy[ctx->g1->rot] +
	 (v->torg / 3 - 1) * log_rotyy[ctx->g1->rot];
    sprintf(STR3, "%.1s%.1s", "UCL" + ty + 1, "LCR" + tx + 1);
    plot_genstring(xx, yy, STR3, v->sp);
}

/*
 *---------------------------------------------------------------------
 * nodename --
 *---------------------------------------------------------------------
 */

static char *
nodename(char *Result, long num, struct plotfile_ctx *ctx)
{
    char STR1[256], STR2[256];

    if (num < 26)
    {
	sprintf(Result, "%c", (char)(num + 'A'));
	return Result;
    }
    else
    {
	sprintf(Result, "%s%s", nodename(STR1, num / 26 - 1, ctx),
		nodename(STR2, num % 26, ctx));
	return Result;
	/* p2c: Note: Using % for possibly-negative arguments */
    }
}

/*
 *---------------------------------------------------------------------
 * plotfile --
 *---------------------------------------------------------------------
 */

static void
plotfile(lplot_dev device, struct doplotfile_ctx *outer)
{
    struct plotfile_ctx ctx;
    long x1, y1, x2, y2, d, d1;
    double rx1, ry1, rx2, ry2, rx3, ry3, rx4, ry4;
    long xarr[4], yarr[4];
    short rxx, rxy, ryx, ryy;
    char name[256], st[256];
    char ch;
    log_krec *k;
    log_grec *g;
    log_hwrec *hw, *hw1;
    log_vwrec *vw, *vw1;
    log_srec *s, *s1;
    log_lrec *l;
    log_brec *b;
    log_nrec *n;
    double soldersize;
    boolean swap, horiz, flag, enabled;
    na_strlist *sl1, *sl2;
    log_action *act;
    long FORLIM;
    log_vectorrec *vec;
    char STR1[256];

    ctx.outer = outer;
    act = lp_gg;
    initplotter(device, outer->outer);
    g = act->gbase[act->curpage - 1];
    while (g != NULL)
    {
	g->temp = (na_long)(((unsigned long)g->temp) & (~(1L << 0)));
	g->temp = (na_long)(((unsigned long)g->temp) |
			    (((long)(strlist_find(noplotgates, g->kind->name) !=
				     NULL))
			     << 0));
	g = g->next;
    }
    ctx.xx1 = 32767; /*the boundpage procedure might*/
    ctx.yy1 = 32767; /*work well for this*/
    ctx.xx2 = -32768L;
    ctx.yy2 = -32768L;
    if (act->markers)
    {
	bound(act->markerx1, act->markery1, &ctx);
	bound(act->markerx2, act->markery2, &ctx);
    }
    else
    {
	*name = '\0';
	ctx.i = 0;
	n = act->nbase;
	while (n != NULL)
	{
	    n->temp = (na_long)ctx.i;
	    ctx.i++;
	    /*$if false$
                              i := strlen(name) + 1;
                              repeat
                                 i := i - 1;
                              until (i < 1) or (name[i] < 'Z');
                              if i < 1 then
                                 strappendc(name, 'A')
                              else
                                 name[i] := succ(name[i]);
                              for j := i+1 to strlen(name) do
                                 name[j] := 'A';
                              n^.temp.str := name;
$end$*/
	    n = n->next;
	}
	g = act->gbase[act->curpage - 1];
	while (g != NULL)
	{
	    if ((((unsigned long)g->temp) & (1L << 0)) == 0)
	    {
		bound(g->x - g->kind->bbmax, g->y - g->kind->bbmax, &ctx);
		bound(g->x + g->kind->bbmax, g->y + g->kind->bbmax, &ctx);
	    }
	    g = g->next;
	}
	hw = act->hwbase[act->curpage - 1];
	while (hw != NULL)
	{
	    bound(hw->x1, hw->y, &ctx);
	    bound(hw->x2, hw->y, &ctx);
	    hw = hw->next;
	}
	vw = act->vwbase[act->curpage - 1];
	while (vw != NULL)
	{
	    bound(vw->x, vw->y1, &ctx);
	    bound(vw->x, vw->y2, &ctx);
	    vw = vw->next;
	}
	l = act->lbase[act->curpage - 1];
	while (l != NULL)
	{
	    bound(l->x, l->y, &ctx);
	    bound(l->x + l->w, l->y + 2, &ctx);
	    l = l->next;
	}
	b = act->bbase[act->curpage - 1];
	while (b != NULL)
	{
	    bound(b->x1, b->y1, &ctx);
	    bound(b->x2, b->y2, &ctx);
	    b = b->next;
	}
    }
    ctx.xx1--;
    ctx.yy1--;
    ctx.xx2++;
    ctx.yy2++;
    if (ctx.xx1 < ctx.xx2)
    {
	addtempsolder(&ctx);
	setwindow(ctx.xx1 * sc_, -ctx.yy1 * sc_, ctx.xx2 * sc_, -ctx.yy2 * sc_,
		  outer->outer);
	ctx.xx1 -= 2;
	ctx.yy1 -= 2;
	ctx.xx2 += 2;
	ctx.yy2 += 2;
	g = act->gbase[act->curpage - 1];
	while (g != NULL)
	{ /*clear the "drawn" bits*/
	    flag = (ctx.xx1 > g->x + g->kind->bbmax ||
		    g->x - g->kind->bbmax > ctx.xx2 ||
		    ctx.yy1 > g->y + g->kind->bbmax ||
		    g->y - g->kind->bbmax > ctx.yy2 ||
		    (((unsigned long)g->temp) & (1L << 0)) != 0);
	    g->temp = (na_long)(((unsigned long)g->temp) & (~(1L << 0)));
	    g->temp = (na_long)(((unsigned long)g->temp) | (((long)flag) << 0));
	    g->temp = (na_long)(((unsigned long)g->temp) & (~(1L << 1)));
	    g->temp = (na_long)(((unsigned long)g->temp) |
				(((long)(flag ||
					 !(g->kind->flag.named && g->sig != 0)))
				 << 1));
	    g->temp = (na_long)(((unsigned long)g->temp) & (~(1L << 2)));
	    g->temp = (na_long)(((unsigned long)g->temp) | (((long)flag) << 2));
	    g = g->next;
	}
	hw = act->hwbase[act->curpage - 1];
	while (hw != NULL)
	{
	    hw->temp = (na_long)(((unsigned long)hw->temp) & (~(1L << 0)));
	    hw->temp =
		    (na_long)(((unsigned long)hw->temp) |
			      (((long)(ctx.xx1 > hw->x2 || hw->x1 > ctx.xx2 ||
				       ctx.yy1 > hw->y || hw->y > ctx.yy2))
			       << 0));
	    hw = hw->next;
	}
	vw = act->vwbase[act->curpage - 1];
	while (vw != NULL)
	{
	    vw->temp = (na_long)(((unsigned long)vw->temp) & (~(1L << 0)));
	    vw->temp = (na_long)(((unsigned long)vw->temp) |
				 (((long)(ctx.xx1 > vw->x || vw->x > ctx.xx2 ||
					  ctx.yy1 > vw->y2 || vw->y1 > ctx.yy2))
				  << 0));
	    vw = vw->next;
	}
	s = act->sbase[act->curpage - 1];
	while (s != NULL)
	{
	    s->temp = (na_long)(((unsigned long)s->temp) & (~(1L << 0)));
	    s->temp = (na_long)(((unsigned long)s->temp) |
				(((long)(ctx.xx1 > s->x || s->x > ctx.xx2 ||
					 ctx.yy1 > s->y || s->y > ctx.yy2))
				 << 0));
	    s = s->next;
	}
	b = act->bbase[act->curpage - 1];
	while (b != NULL)
	{
	    b->temp = (na_long)(((unsigned long)b->temp) & (~(1L << 0)));
	    b->temp = (na_long)(((unsigned long)b->temp) |
				(((long)(ctx.xx1 > b->x2 || b->x1 > ctx.xx2 ||
					 ctx.yy1 > b->y2 || b->y1 > ctx.yy2))
				 << 0));
	    b = b->next;
	}
	l = act->lbase[act->curpage - 1];
	while (l != NULL)
	{
	    l->temp = (na_long)(((unsigned long)l->temp) & (~(1L << 0)));
	    l->temp = (na_long)(((unsigned long)l->temp) |
				(((long)(ctx.xx1 > l->x + l->w * 2 ||
					 l->x > ctx.xx2 || ctx.yy1 > l->y + 3 ||
					 l->y - 1 > ctx.yy2))
				 << 0));
	    l = l->next;
	}
	x1 = ctx.xx1;
	y1 = ctx.yy1;
	plot_color(getcolor("GATE", defcolor, outer->outer));
	do
	{
	    d = LONG_MAX;
	    ctx.g1 = NULL;
	    g = act->gbase[act->curpage - 1];
	    while (g != NULL)
	    {
		if ((((unsigned long)g->temp) & (1L << 0)) == 0)
		{
		    d1 = labs(g->x - x1) + labs(g->y - y1);
		    if (d1 < d)
		    {
			d = d1;
			ctx.g1 = g;
		    }
		}
		g = g->next;
	    }
	    if (ctx.g1 != NULL)
	    {
		k = ctx.g1->kind;
		act->actflag = false;
		act->actstrlist = NULL;
		(*act->hook2->send_gengate)(ctx.g1, "PLOT");
		sl2 = act->actstrlist;
		ctx.i = plot_charname(k->name);
		if (!act->actflag)
		{
		    if (ctx.i < 0)
		    {
			rxx = log_rotxx[ctx.g1->rot];
			rxy = log_rotxy[ctx.g1->rot];
			ryx = log_rotyx[ctx.g1->rot];
			ryy = log_rotyy[ctx.g1->rot];
			FORLIM = k->numvects;
			for (ctx.i = 1; ctx.i <= FORLIM; ctx.i++)
			{
			    vec = &k->vector[ctx.i - 1];
			    switch (vec->vkind)
			    {
				case 'v':
				    plot_move(ctx.g1->x * sc_ + vec->x1 * rxx +
						      vec->y1 * ryx,
					      -ctx.g1->y * sc_ - vec->x1 * rxy -
						      vec->y1 * ryy);
				    plot_draw(ctx.g1->x * sc_ + vec->x2 * rxx +
						      vec->y2 * ryx,
					      -ctx.g1->y * sc_ - vec->x2 * rxy -
						      vec->y2 * ryy);
				    break;

				case 'F':
				    xarr[0] = ctx.g1->x * sc_ + vec->x1 * rxx +
					      vec->y1 * ryx;
				    yarr[0] = -ctx.g1->y * sc_ - vec->x1 * rxy -
					      vec->y1 * ryy;
				    xarr[1] = ctx.g1->x * sc_ + vec->x2 * rxx +
					      vec->y2 * ryx;
				    yarr[1] = -ctx.g1->y * sc_ - vec->x2 * rxy -
					      vec->y2 * ryy;
				    xarr[2] = ctx.g1->x * sc_ + vec->x3 * rxx +
					      vec->y3 * ryx;
				    yarr[2] = -ctx.g1->y * sc_ - vec->x3 * rxy -
					      vec->y3 * ryy;
				    xarr[3] = ctx.g1->x * sc_ + vec->x4 * rxx +
					      vec->y4 * ryx;
				    yarr[3] = -ctx.g1->y * sc_ - vec->x4 * rxy -
					      vec->y4 * ryy;
				    plot_polygon(4L, xarr, yarr, 1L);
				    break;

				case 'C':
				    xarr[0] = ctx.g1->x * sc_ + vec->x1 * rxx +
					      vec->y1 * ryx;
				    yarr[0] = -ctx.g1->y * sc_ - vec->x1 * rxy -
					      vec->y1 * ryy;
				    xarr[1] = ctx.g1->x * sc_ + vec->x2 * rxx +
					      vec->y2 * ryx;
				    yarr[1] = -ctx.g1->y * sc_ - vec->x2 * rxy -
					      vec->y2 * ryy;
				    xarr[2] = P_imax2(labs(xarr[0] - xarr[1]),
						      labs(yarr[0] - yarr[1]));
				    plot_rrellipse((xarr[0] + xarr[1]) / 2.0,
						   (yarr[0] + yarr[1]) / 2.0,
						   xarr[2] / 2.0, xarr[2] / 2.0,
						   0L);
				    break;

				case 'e':
				case 'E':
				    xarr[0] = ctx.g1->x * sc_ + vec->x1 * rxx +
					      vec->y1 * ryx;
				    yarr[0] = -ctx.g1->y * sc_ - vec->x1 * rxy -
					      vec->y1 * ryy;
				    xarr[1] = ctx.g1->x * sc_ + vec->x2 * rxx +
					      vec->y2 * ryx;
				    yarr[1] = -ctx.g1->y * sc_ - vec->x2 * rxy -
					      vec->y2 * ryy;
				    plot_rrellipse(
					    (xarr[0] + xarr[1]) / 2.0,
					    (yarr[0] + yarr[1]) / 2.0,
					    labs(xarr[0] - xarr[1]) / 2.0,
					    labs(yarr[0] - yarr[1]) / 2.0,
					    (long)(vec->vkind == 'E'));
				    break;

				case 'c':
				    plot_bezier(
					    ctx.g1->x * sc_ + vec->x1 * rxx +
						    vec->y1 * ryx,
					    -ctx.g1->y * sc_ - vec->x1 * rxy -
						    vec->y1 * ryy,
					    ctx.g1->x * sc_ + vec->x2 * rxx +
						    vec->y2 * ryx,
					    -ctx.g1->y * sc_ - vec->x2 * rxy -
						    vec->y2 * ryy,
					    ctx.g1->x * sc_ + vec->x3 * rxx +
						    vec->y3 * ryx,
					    -ctx.g1->y * sc_ - vec->x3 * rxy -
						    vec->y3 * ryy,
					    ctx.g1->x * sc_ + vec->x4 * rxx +
						    vec->y4 * ryx,
					    -ctx.g1->y * sc_ - vec->x4 * rxy -
						    vec->y4 * ryy,
					    0L);
				    break;

				case 'r':
				    plot_roundbox(
					    ctx.g1->x * sc_ + vec->x1 * rxx +
						    vec->y1 * ryx,
					    -ctx.g1->y * sc_ - vec->x1 * rxy -
						    vec->y1 * ryy,
					    ctx.g1->x * sc_ + vec->x2 * rxx +
						    vec->y2 * ryx,
					    -ctx.g1->y * sc_ - vec->x2 * rxy -
						    vec->y2 * ryy,
					    0L, 0L, 0L);
				    break;

				case 't':
				    plottext(&k->vector[ctx.i - 1], &ctx);
				    break;
			    }
			}
		    }
		    else
		    {
			plot_charsize(sc_ * filegattr[node_font_size - 1].i1,
				      com_den, 1L);
			switch (ctx.g1->rot)
			{
			    case 0:
				plot_charorient(0.0, false);
				break;

			    case 1:
				plot_charorient(90.0, false);
				break;

			    case 2:
				plot_charorient(180.0, false);
				break;

			    case 3:
				plot_charorient(270.0, false);
				break;

			    case 4:
				plot_charorient(0.0, true);
				break;

			    case 5:
				plot_charorient(270.0, true);
				break;

			    case 6:
				plot_charorient(180.0, true);
				break;

			    case 7:
				plot_charorient(90.0, true);
				break;
			}
			x2 = ctx.g1->x * sc_;
			y2 = -ctx.g1->y * sc_;
			plot_char(x2, y2, ctx.i);
		    }
		}
		/* don't draw anything extra */
		if (sl2 != NULL)
		{
		    sl1 = sl2;
		    enabled = true;
		    while (sl1 != NULL)
		    {
			strword(sl1->s, name);
			if (strcicmp(name, "COLOR") == 0)
			{
			    ctx.i = getcolor(sl1->s, "GATE", outer->outer);
			    enabled = (ctx.i > 0);
			    if (enabled)
				plot_color(ctx.i);
			}
			else if (enabled)
			{
			    if (strcicmp(name, "LINE") == 0)
			    {
				strcpy(STR1, sl1->s);
				sscanf(STR1, "%lg%lg%lg%lg%ln", &rx1, &ry1,
				       &rx2, &ry2, &ctx.i);
				ctx.i++;
				plot_rmove(rx1, -ry1);
				plot_rdraw(rx2, -ry2);
				/* change by Mark Smith, Sun */
				/*plot_rmove((double)x1, (double)(-y1));*/
				/*plot_rdraw((double)x2, (double)(-y2));*/
			    }
			    else if (strcicmp(name, "CURVE") == 0)
			    {
				strcpy(STR1, sl1->s);
				sscanf(STR1, "%lg%lg%lg%lg%lg%lg%lg%lg%ln",
				       &rx1, &ry1, &rx2, &ry2, &rx3, &ry3, &rx4,
				       &ry4, &ctx.i);
				ctx.i++;
				plot_rbezier(rx1, -ry1, rx2, -ry2, rx3, -ry3,
					     rx4, -ry4, 0L);
			    }
			    else if (strcicmp(name, "ELLIPSE") == 0)
			    {
				strcpy(STR1, sl1->s);
				sscanf(STR1, "%lg%lg%lg%lg%ln", &rx1, &ry1,
				       &rx2, &ry2, &ctx.i);
				ctx.i++;
				plot_rrellipse(rx1, -ry1, rx2, -ry2, 0L);
			    }
			    else if (strcicmp(name, "FELLIPSE") == 0)
			    {
				strcpy(STR1, sl1->s);
				sscanf(STR1, "%lg%lg%lg%lg%ln", &rx1, &ry1,
				       &rx2, &ry2, &ctx.i);
				ctx.i++;
				plot_rrellipse(rx1, -ry1, rx2, -ry2, 1L);
			    }
			    else if (strcicmp(name, "BOX") == 0)
			    {
				strcpy(STR1, sl1->s);
				sscanf(STR1, "%lg%lg%lg%lg%ln", &rx1, &ry1,
				       &rx2, &ry2, &ctx.i);
				ctx.i++;
				plot_rroundbox(rx1, -ry1, rx2, -ry2, 0.0, 0.0,
					       0L);
			    }
			    else if (strcicmp(name, "FILLBOX") == 0)
			    {
				strcpy(STR1, sl1->s);
				sscanf(STR1, "%lg%lg%lg%lg%ln", &rx1, &ry1,
				       &rx2, &ry2, &ctx.i);
				ctx.i++;
				plot_rroundbox(rx1, -ry1, rx2, -ry2, 0.0, 0.0,
					       1L);
			    }
			    else if (strcicmp(name, "TEXT") == 0 ||
				     strcicmp(name, "RTEXT") == 0)
			    {
				if (strcicmp(name, "TEXT") == 0)
				    x2 = 0;
				else
				    x2 = ctx.g1->rot;
				strword(sl1->s, name);
				x1 = (long)floor(atof(name) + 0.5);
				strword(sl1->s, name);
				y1 = (long)floor(atof(name) + 0.5);
				strword(sl1->s, name);
				plot_selfont(lplotgattr[sigfontnum - 1].i1);
				plot_charsize(
					sc_ * filegattr[gate_font_size - 1].i1 *
						strtol(name, NULL, 0) / dft_siz,
					com_den, 2L);
				switch (x2)
				{
				    case 0:
					plot_charorient(0.0, false);
					break;

				    case 1:
					plot_charorient(90.0, false);
					break;

				    case 2:
					plot_charorient(180.0, false);
					break;

				    case 3:
					plot_charorient(270.0, false);
					break;

				    case 4:
					plot_charorient(0.0, true);
					break;

				    case 5:
					plot_charorient(270.0, true);
					break;

				    case 6:
					plot_charorient(180.0, true);
					break;

				    case 7:
					plot_charorient(90.0, true);
					break;
				}
				strword(sl1->s, name);
				if (*sl1->s == '"' && strends(sl1->s, "\"") &&
				    strlen(sl1->s) > 1)
				    strcpy(sl1->s,
					   strpart(STR1, sl1->s, 2,
						   (int)(strlen(sl1->s) - 1L)));
				plot_genstring(x1, -y1, name, sl1->s);
			    }
			}
			sl1 = sl1->next;
		    }
		    plot_color(getcolor("GATE", defcolor, outer->outer));
		    strlist_empty(&sl2);
		}
		x1 = ctx.g1->x;
		y1 = ctx.g1->y;
		ctx.g1->temp =
			(na_long)(((unsigned long)ctx.g1->temp) | (1L << 0));
	    }
	} while (ctx.g1 != NULL);
	if (filegattr[shownums - 1].b)
	{
	    plot_color(getcolor("NODE", "GATE", outer->outer));
	    plot_selfont(1L);
	    plot_charsize(sc_ * filegattr[node_font_size - 1].i1, com_den, 1L);
	    plot_charorient(0.0, false);
	    do
	    {
		d = LONG_MAX;
		ctx.g1 = NULL;
		g = act->gbase[act->curpage - 1];
		while (g != NULL)
		{
		    if ((((unsigned long)g->temp) & (1L << 2)) == 0)
		    {
			d1 = labs(g->x - x1) + labs(g->y - y1);
			if (d1 < d)
			{
			    d = d1;
			    ctx.g1 = g;
			}
		    }
		    g = g->next;
		}
		if (ctx.g1 != NULL)
		{
		    k = ctx.g1->kind;
		    FORLIM = k->numpins;
		    for (ctx.i = 1; ctx.i <= FORLIM; ctx.i++)
			plot_rightstring(
				ctx.g1->pinpos[ctx.i - 1].x * sc_ - sc0 * 2L,
				-ctx.g1->pinpos[ctx.i - 1].y * sc_ -
					(sc_ + sc0) * 2L / 3,
				nodename(STR1,
					 (long)ctx.g1->pin[ctx.i - 1]->temp,
					 &ctx));
		    x1 = ctx.g1->x;
		    y1 = ctx.g1->y;
		    ctx.g1->temp = (na_long)(((unsigned long)ctx.g1->temp) |
					     (1L << 2));
		}
	    } while (ctx.g1 != NULL);
	}
	if (!act->textinvisible)
	{
	    plot_color(getcolor("SIGNAL", "GATE", outer->outer));
	    plot_selfont(lplotgattr[sigfontnum - 1].i1);
	    plot_charsize(sc_ * filegattr[signal_font_size - 1].i1, com_den,
			  2L);
	    plot_charorient(0.0, false);
	    do
	    {
		d = LONG_MAX;
		ctx.g1 = NULL;
		g = act->gbase[act->curpage - 1];
		while (g != NULL)
		{
		    if ((((unsigned long)g->temp) & (1L << 1)) == 0)
		    {
			d1 = labs(g->x - x1) + labs(g->y - y1);
			if (d1 < d)
			{
			    d = d1;
			    ctx.g1 = g;
			}
		    }
		    g = g->next;
		}
		if (ctx.g1 != NULL)
		{
		    strcpy(name, act->signaltab[ctx.g1->sig - 1].name);
		    munchlabel(name, outer->outer);
		    if (ctx.g1->kind->flag.nright == (ctx.g1->rot == 0))
			plot_genstring(ctx.g1->x * sc_ - sig_ofs,
				       -ctx.g1->y * sc_, "cl", name);
		    else
			plot_genstring(ctx.g1->x * sc_ + sig_ofs,
				       -ctx.g1->y * sc_, "cr", name);
		    x1 = ctx.g1->x;
		    y1 = ctx.g1->y;
		    ctx.g1->temp = (na_long)(((unsigned long)ctx.g1->temp) |
					     (1L << 1));
		}
	    } while (ctx.g1 != NULL);
	}
	plot_color(getcolor("WIRE", defcolor, outer->outer));
	do
	{
	    d = LONG_MAX;
	    hw1 = NULL;
	    vw1 = NULL;
	    horiz = false;
	    hw = act->hwbase[act->curpage - 1];
	    while (hw != NULL)
	    {
		if ((((unsigned long)hw->temp) & (1L << 0)) == 0)
		{
		    d1 = labs(hw->x1 - x1) + labs(hw->y - y1);
		    if (d1 < d)
		    {
			d = d1;
			hw1 = hw;
			swap = false;
			horiz = true;
		    }
		    d1 = labs(hw->x2 - x1) + labs(hw->y - y1);
		    if (d1 < d)
		    {
			d = d1;
			hw1 = hw;
			swap = true;
			horiz = true;
		    }
		}
		hw = hw->next;
	    }
	    vw = act->vwbase[act->curpage - 1];
	    while (vw != NULL)
	    {
		if ((((unsigned long)vw->temp) & (1L << 0)) == 0)
		{
		    d1 = labs(vw->x - x1) + labs(vw->y1 - y1);
		    if (d1 < d)
		    {
			d = d1;
			vw1 = vw;
			swap = false;
			horiz = false;
		    }
		    d1 = labs(vw->x - x1) + labs(vw->y2 - y1);
		    if (d1 < d)
		    {
			d = d1;
			vw1 = vw;
			swap = true;
			horiz = false;
		    }
		}
		vw = vw->next;
	    }
	    if (horiz)
	    {
		if (swap)
		{
		    plot_move(hw1->x2 * sc_, -hw1->y * sc_);
		    plot_draw(hw1->x1 * sc_, -hw1->y * sc_);
		    x1 = hw1->x1;
		}
		else
		{
		    plot_move(hw1->x1 * sc_, -hw1->y * sc_);
		    plot_draw(hw1->x2 * sc_, -hw1->y * sc_);
		    x1 = hw1->x2;
		}
		y1 = hw1->y;
		hw1->temp = (na_long)(((unsigned long)hw1->temp) | (1L << 0));
	    }
	    else if (vw1 != NULL)
	    {
		if (swap)
		{
		    plot_move(vw1->x * sc_, -vw1->y2 * sc_);
		    plot_draw(vw1->x * sc_, -vw1->y1 * sc_);
		    y1 = vw1->y1;
		}
		else
		{
		    plot_move(vw1->x * sc_, -vw1->y1 * sc_);
		    plot_draw(vw1->x * sc_, -vw1->y2 * sc_);
		    x1 = vw1->x;
		    y1 = vw1->y2;
		}
		x1 = vw1->x;
		vw1->temp = (na_long)(((unsigned long)vw1->temp) | (1L << 0));
	    }
	} while (hw1 != NULL || vw1 != NULL);
	if (!filegattr[sdotsize - 1].blnk)
	{
	    plot_color(getcolor("SOLDER", "WIRE", outer->outer));
	    soldersize = filegattr[sdotsize - 1].r;
	    do
	    {
		d = LONG_MAX;
		s1 = NULL;
		s = ctx.mysbase;
		while (s != NULL)
		{
		    if ((((unsigned long)s->temp) & (1L << 0)) == 0)
		    {
			d1 = labs(s->x - x1) + labs(s->y - y1);
			if (d1 < d)
			{
			    d = d1;
			    s1 = s;
			}
		    }
		    s = s->next;
		}
		if (s1 != NULL)
		{
		    if (outer->outer->quality == 2)
			plot_rellipse(s1->x * sc_, -s1->y * sc_, soldersize,
				      soldersize, 1L);
		    else
			plot_rellipse(s1->x * sc_, -s1->y * sc_, soldersize,
				      soldersize, 0L);
		    x1 = s1->x;
		    y1 = s1->y;
		    s1->temp = (na_long)(((unsigned long)s1->temp) | (1L << 0));
		}
	    } while (s1 != NULL);
	}
	if (!act->textinvisible)
	{
	    plot_color(getcolor("DASHBOX", "LABELTEXT", outer->outer));
	    plot_linestyle(filegattr[box_style - 1].i1);
	    b = act->bbase[act->curpage - 1];
	    while (b != NULL)
	    {
		plot_move(b->x1 * sc_, -b->y1 * sc_);
		plot_draw(b->x2 * sc_, -b->y1 * sc_);
		plot_draw(b->x2 * sc_, -b->y2 * sc_);
		plot_draw(b->x1 * sc_, -b->y2 * sc_);
		plot_draw(b->x1 * sc_, -b->y1 * sc_);
		x1 = b->x1;
		y1 = b->y1;
		b->temp = (na_long)(((unsigned long)b->temp) | (1L << 0));
		b = b->next;
	    }
	    plot_linestyle(0L);
	    plot_color(getcolor("LABELTEXT", "DASHBOX", outer->outer));
	    plot_selfont(lplotgattr[fontnum - 1].i1);
	    plot_charsize(sc_ * filegattr[label_font_size - 1].i1, com_den, 3L);
	    plot_charorient(0.0, false);
	    l = act->lbase[act->curpage - 1];
	    while (l != NULL)
	    {
		if (*l->name != '\0')
		{
		    strcpy(st, l->name);
		    ch = 'L';
		    if (strlen(st) >= 2 && *outer->outer->prefstr != '\0' &&
			st[0] == outer->outer->prefstr[0] &&
			(st[1] == 'r' || st[1] == 'c' || st[1] == 'l' ||
			 st[1] == 'R' || st[1] == 'C' || st[1] == 'L'))
		    {
			ch = toupper(st[1]);
			strcpy(st, st + 2);
		    }
		    munchlabel(st, outer->outer);
		    switch (ch)
		    {
			case 'L':
			    plot_genstring(l->x * sc_, -l->y * sc_, "cl", st);
			    break;

			case 'C':
			    plot_genstring(l->x * sc_, -l->y * sc_, "cc", st);
			    break;

			case 'R':
			    plot_genstring(l->x * sc_, -l->y * sc_, "cr", st);
			    break;
		    }
		}
		l = l->next;
	    }
	}
	while (ctx.mysbase != act->sbase[act->curpage - 1])
	{
	    s = ctx.mysbase->next;
	    Free(ctx.mysbase);
	    ctx.mysbase = s;
	}
    }
    finish(outer->outer);
}

#if 0

/* this is the original version, it didn't survive the port. The one that
follows this is a quick hack to get something somewhat usable, we should
go back later and make it cleaner --jl */

static void zoomincommand(LINK)
struct doplotfile_ctx *outer;
{
  long x1, y1, xx1, yy1, x2, y2, xx2, yy2;
  char ch;
  log_action *WITH;

  WITH = lp_gg;
  y1 = m_down - WITH->t.y;
  plot_unxform(WITH->t.x, y1, &x1, &y1);
  x1 = (x1 + sc_ / 2) * sc_;
  y1 = (y1 - sc_ / 2) * sc_;
  plot_xform(x1, y1, &xx1, &yy1);
  yy1 = m_down - yy1;
  if (yy1 <= LINK->outer->baseline) {
    do {
      y2 = m_down - WITH->t.y;
      plot_unxform(WITH->t.x, y2, &x2, &y2);
      x2 = (x2 + sc_ / 2) * sc_;
      y2 = (y2 - sc_ / 2) * sc_;
      plot_xform(x2, y2, &xx2, &yy2);
      yy2 = m_down - yy2;
      if (yy2 <= LINK->outer->baseline) {
	m_color((long)(WITH->color.marker + m_xor));
	m_drawrect(xx1, yy1, xx2, yy2);
      }
      do {
	(*WITH->hook.pass)();
	(*WITH->hook.pen)();
      } while (!(WITH->t.moving || m_pollkbd()));
      if (yy2 <= LINK->outer->baseline) {
	m_color((long)(WITH->color.marker + m_xor));
	m_drawrect(xx1, yy1, xx2, yy2);
      }
    } while (WITH->t.depressed && !m_pollkbd());
    if (!m_pollkbd() && x1 != x2 && y1 != y2 && yy2 <= LINK->outer->baseline) {
      sortints(&x1, &x2, LINK->outer);
      sortints(&y1, &y2, LINK->outer);
      WITH->markerx1 = x1;
      WITH->markery1 = -y2;
      WITH->markerx2 = x2;
      WITH->markery2 = -y1;
      WITH->markers = true;
      LINK->lrefrflag = true;
    }
  }
  if (m_inkeyn() == EXEC)
    ch = m_inkey();
}

#endif

/*
 *---------------------------------------------------------------------
 * zoomincommand --
 *---------------------------------------------------------------------
 */

static void
zoomincommand(struct doplotfile_ctx *ctx)
{
    long x1, y1, xx1, yy1, x2, y2, xx2, yy2;
    char ch;
    log_action *act;

    m_colormode((long)m_xor);
    act = lp_gg;
    y1 = m_down - act->t.y;
    plot_unxform(act->t.x, y1, &x1, &y1);
    plot_xform(x1, y1, &xx1, &yy1);
    yy1 = m_down - yy1;
    if (yy1 <= ctx->outer->baseline)
    {
	do
	{
	    y2 = m_down - act->t.y;
	    plot_unxform(act->t.x, y2, &x2, &y2);
	    plot_xform(x2, y2, &xx2, &yy2);
	    yy2 = m_down - yy2;
	    if (yy2 <= ctx->outer->baseline)
	    {
		m_color((long)(act->color.marker));
		m_drawrect(xx1, yy1, xx2, yy2);
	    }
	    do
	    {
		(*act->hook.pass)();
		(*act->hook.pen)();
	    } while (!(act->t.moving || m_pollkbd()));
	    if (yy2 <= ctx->outer->baseline)
	    {
		m_color((long)(act->color.marker));
		m_drawrect(xx1, yy1, xx2, yy2);
	    }
	} while (act->t.depressed && !m_pollkbd());
	if (!m_pollkbd() && x1 != x2 && y1 != y2 && yy2 <= ctx->outer->baseline)
	{
	    sortints(&x1, &x2, ctx->outer);
	    sortints(&y1, &y2, ctx->outer);
	    x1 = x1 / log_scale0;
	    x2 = x2 / log_scale0;
	    y1 = y1 / log_scale0;
	    y2 = y2 / log_scale0;
	    act->markerx1 = x1;
	    act->markery1 = -y2;
	    act->markerx2 = x2;
	    act->markery2 = -y1;
	    act->markers = true;
	    ctx->lrefrflag = true;
	}
    }
    if (m_inkeyn() == EXEC)
	ch = m_inkey();
    m_colormode((long)m_normal);
}


/*
 *---------------------------------------------------------------------
 * refrscreen --
 *---------------------------------------------------------------------
 */

static void
refrscreen(struct doplotfile_ctx *ctx)
{
    m_nocursor();
    (*lp_gg->hook.remcursor)();
    plotfile(lplot_screen, ctx);
    m_noclip();
    m_color((long)lp_gg->color.menuword);
    drawstr2((long)quit1pos, (long)ctx->outer->menuy1, "QUIT", ctx->outer);
    drawstr2((long)configpos, (long)ctx->outer->menuy1, "Config", ctx->outer);
    drawstr2(optionspos, (long)ctx->outer->menuy1, "Options", ctx->outer);
    drawstr2(zoomoutpos, (long)ctx->outer->menuy1, "Zoom out", ctx->outer);
    drawstr2((long)quit2pos, (long)ctx->outer->menuy1, "QUIT", ctx->outer);
    refrplot(false, ctx->outer);
    refrfile(false, ctx->outer);
}


/*
 *---------------------------------------------------------------------
 * doplotfile --
 *---------------------------------------------------------------------
 */

static void
doplotfile(struct Log_lplot_proc_ctx *outer)
{
    struct doplotfile_ctx ctx;
    boolean exitflag;
    char ch;
    log_action *act;

    ctx.outer = outer;
    act = lp_gg;
    ctx.lrefrflag = true;
    exitflag = false;
    do
    {
	if (ctx.lrefrflag)
	    refrscreen(&ctx);
	ctx.lrefrflag = false;
	ch = '\0';
	do
	{
	    (*act->hook.pass)();
	    (*act->hook.pen)();
	    if (m_pollkbd())
		(*act->hook.inkey)(&ch);
	} while (!(act->t.dn || ch != '\0'));
	(*act->hook.remcursor)();
	m_noclip();
	if (act->t.dn)
	{
	    if (act->t.y > outer->baseline)
	    {
		if (act->t.x < configpos - 3)
		    ch = EXEC;
		else if (act->t.x < optionspos - 3)
		    ch = 'C';
		else if (act->t.x < nextpos - 3)
		{
		    ch = 'O';
		}
		else if (act->t.x >= quit2pos - 3)
		    ch = EXEC;
		else if (act->t.x >= filepos - 3)
		    ch = 'F';
		else if (act->t.x >= plotpos - 3)
		    ch = 'P';
		else if (act->t.x >= zoomoutpos - 3)
		{
		    if (act->markers)
		    {
			act->markers = false;
			ctx.lrefrflag = true;
		    }
		}
	    }
	    else
		zoomincommand(&ctx);
	}
	switch ((uchar)ch)
	{
	    case EXEC:
	    case '\004':
	    case 'q':
	    case 'Q':
		exitflag = true;
		break;

	    case 'c':
	    case 'C':
		configlplot();
		ctx.lrefrflag = true;
		break;

	    case 'o':
	    case 'O':
		configfile();
		ctx.lrefrflag = true;
		break;

	    case 'f':
	    case 'F':
		refrfile(true, outer);
		plotfile(lplot_file, &ctx);
		refrfile(false, outer);
		break;

	    case 'P':
		refrplot(true, outer);
		plotfile(lplot_plotter, &ctx);
		refrplot(false, outer);
		break;

	    case ' ':
	    case 250:
	    case 251:
		ctx.lrefrflag = true;
		break;
	}
    } while (!exitflag);
} /*doplotfile*/

#undef sc0
#undef sc_

/* Context shared by doplotdata() and its nested helper functions */
struct doplotdata_ctx
{
    struct Log_lplot_proc_ctx *outer;
    boolean lrefrflag;
    na_strlist *timesym, *timesym2, *constants;
    double time;
    double *sigs, *vars;
    double *xvec, *yvec;
    long size, finalsize, numsigs;
};

/*
 *---------------------------------------------------------------------
 * initsymtab --
 *---------------------------------------------------------------------
 */

static void
initsymtab(struct doplotdata_ctx *ctx)
{
    na_strlist *l1;
    long i;
    log_hnrec *hn, *hn2;
    char name[256];

    ctx->constants = NULL;
    ctx->numsigs = 0;
    hn = lp_gg->hnbase;
    while (hn != NULL)
    {
	ctx->numsigs++;
	hn = hn->next;
    }
    ctx->sigs = (double *)Malloc(ctx->numsigs * sizeof(double));
    nedesc.casesens = false;
    hn = lp_gg->hnbase;
    while (hn != NULL && !nedesc.casesens)
    {
	strcpy(name, lp_gg->signaltab[hn->sig - 1].name);
	hn2 = hn->next;
	while (hn2 != NULL)
	{
	    if (strcmp(lp_gg->signaltab[hn2->sig - 1].name, name) &&
		strcicmp(lp_gg->signaltab[hn2->sig - 1].name, name) == 0)
		nedesc.casesens = true;
	    hn2 = hn2->next;
	}
	hn = hn->next;
    }
    ne_disposesymtab(&nedesc.symtab);
    hn = lp_gg->hnbase;
    i = 0;
    while (hn != NULL)
    {
	i++;
	strcpy(name, lp_gg->signaltab[hn->sig - 1].name);
	if (!nedesc.casesens)
	    strupper(name, name);
	l1 = strlist_append(&nedesc.symtab, name);
	ne_makerealvar(l1, &ctx->sigs[i - 1]);
	hn = hn->next;
    }
    ctx->timesym = strlist_append(&nedesc.symtab, "TIME");
    ne_makerealvar(ctx->timesym, &ctx->time);
    if (nedesc.casesens)
    {
	ctx->timesym2 = strlist_append(&nedesc.symtab, "Time");
	ne_makerealvar(ctx->timesym2, &ctx->time);
    }
    ctx->vars = (double *)Malloc(numuvars * sizeof(double));
    for (i = 1; i <= numuvars; i++)
    {
	sprintf(name, "%c", (char)(i + 64));
	if (strlist_find(nedesc.symtab, name) == NULL)
	{
	    l1 = strlist_append(&nedesc.symtab, name);
	    ne_makerealvar(l1, &ctx->vars[i - 1]);
	    l1 = strlist_append(&ctx->constants, name);
	}
    }
}

/*
 *---------------------------------------------------------------------
 * disposesymtab --
 *---------------------------------------------------------------------
 */

static void
disposesymtab(struct doplotdata_ctx *ctx)
{
    Free(ctx->sigs);
    Free(ctx->vars);
    ne_disposesymtab(&nedesc.symtab);
    strlist_empty(&ctx->constants);
}

/*
 *---------------------------------------------------------------------
 * neerror --
 *---------------------------------------------------------------------
 */

static char *
neerror(char *Result, ne_errorkind err, struct doplotdata_ctx *ctx)
{
    switch (err)
    {
	case ne_syntax:
	    strcpy(Result, "Syntax error");
	    break;

	case ne_overflow:
	    strcpy(Result, "Arithmetic overflow");
	    break;

	case ne_underflow:
	    strcpy(Result, "Arithmetic underflow");
	    break;

	case ne_divzero:
	    strcpy(Result, "Division by zero");
	    break;

	case ne_strlong:
	    strcpy(Result, "String too long");
	    break;

	case ne_badtypes:
	    strcpy(Result, "Data type error");
	    break;

	case ne_undef:
	    strcpy(Result, "Undefined name used");
	    break;

	default:
	    sprintf(Result, "Error (%d)", P_escapecode);
	    break;
    }
    return Result;
}

/*
 *---------------------------------------------------------------------
 * whicherror --
 *---------------------------------------------------------------------
 */

static ne_errorkind
whicherror(struct doplotdata_ctx *ctx)
{
    ne_errorkind Result;

    if ((ne_errorkind)nedesc.error != ne_noerror)
	return ((ne_errorkind)nedesc.error);
    switch (P_escapecode)
    {
	case -4:
	case -6:
	case -15:
	case -16:
	case -17:
	case -18:
	case -19:
	    Result = ne_overflow;
	    break;

	case -7:
	    Result = ne_underflow;
	    break;

	case -5:
	    Result = ne_divzero;
	    break;

	default:
	    Result = ne_noerror;
	    break;
    }
    return Result;
}

/*
 *---------------------------------------------------------------------
 * printnex --
 *---------------------------------------------------------------------
 */

static char *
printnex(char *Result, ne_nexrec *nex, struct doplotdata_ctx *ctx)
{
    char buf[256];

    ne_uncompile(nex, buf, &nedesc);
    return strcpy(Result, buf);
}

/*
 *---------------------------------------------------------------------
 * computedata --
 *---------------------------------------------------------------------
 */

static void
computedata(struct doplotdata_ctx *ctx)
{
    ne_nexrec *xnex, *ynex;
    log_htrec *ht;
    long i, p;
    double xval, yval;
    boolean nogood, nofuncs;
    long xerr, yerr;
    ne_errorkind err;
    long FORLIM;
    char STR1[256], STR4[256];

    nogood = false;
    nofuncs = false;
    xnex = NULL;
    ynex = NULL;
    ctx->xvec = NULL;
    ctx->yvec = NULL;
    ctx->size = 0;
    ctx->finalsize = 0;
    TRY(try6);
	for (i = 0; i < numuvars; i++)
	    ctx->vars[i] = 0.0;
	for (i = 1; i <= numuvars; i++)
	{
	    TRY(try7);
		ctx->vars[i - 1] =
			ne_revalexpr(varsgattr[uservar1 + i - 2].c, &nedesc);
	    RECOVER(try7);
		sprintf(STR4, "%s while computing %c",
			neerror(STR1, (ne_errorkind)nedesc.error, ctx),
			(char)(i + 64));
		(*lp_gg->hook.message)(STR4);
		nogood = true;
		if (P_escapecode == -20)
		    goto _Ltry6;
	    ENDTRY(try7);
	}
	if (*datagattr[x_func - 1].c == '\0')
	{
	    (*lp_gg->hook.message)("No X-axis function to plot");
	    nofuncs = true;
	}
	if (*datagattr[y_func - 1].c == '\0')
	{
	    (*lp_gg->hook.message)("No Y-axis function to plot");
	    nofuncs = true;
	}
	if (!nofuncs)
	{
	    ne_compile(datagattr[x_func - 1].c, &xnex, &nedesc);
	    ne_compile(datagattr[y_func - 1].c, &ynex, &nedesc);
	    ne_constantlist(&xnex, &nedesc, ctx->constants);
	    ne_constantlist(&ynex, &nedesc, ctx->constants);
	    if ((ne_opkind)xnex->op == ne_error)
	    {
		sprintf(STR4, "%s in X-axis function",
			neerror(STR1, (ne_errorkind)xnex->err, ctx));
		(*lp_gg->hook.message)(STR4);
		nogood = true;
	    }
	    else if (xnex->op < 32 &&
		     ((1L << xnex->op) &
		      ((1L << ((long)ne_ic)) | (1L << ((long)ne_rc)))) != 0)
	    {
		sprintf(STR4, "X-axis function is constant: %s",
			printnex(STR1, xnex, ctx));
		(*lp_gg->hook.message)(STR4);
		nogood = true;
	    }
	    if ((ne_opkind)ynex->op == ne_error)
	    {
		sprintf(STR4, "%s in Y-axis function",
			neerror(STR1, (ne_errorkind)xnex->err, ctx));
		(*lp_gg->hook.message)(STR4);
		nogood = true;
	    }
	    else if (ynex->op < 32 &&
		     ((1L << ynex->op) &
		      ((1L << ((long)ne_ic)) | (1L << ((long)ne_rc)))) != 0)
	    {
		sprintf(STR4, "Y-axis function is constant: %s",
			printnex(STR1, ynex, ctx));
		(*lp_gg->hook.message)(STR4);
		nogood = true;
	    }
	}
	if (nogood || nofuncs)
	{
	    P_escapecode = 1;
	    goto _Ltry6;
	}
	ht = lp_gg->htbase;
	while (ht != NULL)
	{
	    ctx->size++;
	    ht = ht->next;
	}
	ctx->xvec = (double *)Malloc(ctx->size * sizeof(double));
	ctx->yvec = (double *)Malloc(ctx->size * sizeof(double));
	p = 0;
	ht = lp_gg->htbase;
	xerr = 0;
	yerr = 0;
	while (ht != NULL)
	{
	    ctx->time = ht->time;
	    FORLIM = ctx->numsigs;
	    for (i = 0; i < FORLIM; i++)
		ctx->sigs[i] = na_srtor(ht->val[i]);
	    TRY(try8);
		xval = ne_revaluate(xnex, &nedesc);
		TRY(try9);
		    yval = ne_revaluate(ynex, &nedesc);
		    p++;
		    ctx->xvec[p - 1] = xval;
		    ctx->yvec[p - 1] = yval;
		RECOVER(try9);
		    if (P_escapecode == -20)
			goto _Ltry8;
		    yerr |= 1L << ((long)whicherror(ctx));
		ENDTRY(try9);
	    RECOVER2(try8, _Ltry8);
		if (P_escapecode == -20)
		    goto _Ltry6;
		xerr |= 1L << ((long)whicherror(ctx));
	    ENDTRY(try8);
	    ht = ht->next;
	}
	for (err = ne_noerror; (long)err <= (long)ne_undef;
	     err = (ne_errorkind)((long)err + 1))
	{
	    if (((1L << ((long)err)) & xerr) != 0)
	    {
		sprintf(STR4, "%s while computing X-axis",
			neerror(STR1, err, ctx));
		(*lp_gg->hook.message)(STR4);
	    }
	    if (((1L << ((long)err)) & yerr) != 0)
	    {
		sprintf(STR4, "%s while computing Y-axis",
			neerror(STR1, err, ctx));
		(*lp_gg->hook.message)(STR4);
	    }
	}
	ctx->finalsize = p;
    RECOVER2(try6, _Ltry6);
	i = P_escapecode;
	Free(ctx->xvec);
	Free(ctx->yvec);
	ne_dispose(&xnex);
	ne_dispose(&ynex);
	if (i == -20)
	    _Escape((int)i);
	if (i != 1)
	{
	    sprintf(STR1, "Error %ld while computing data", i);
	    (*lp_gg->hook.message)(STR1);
	}
    ENDTRY(try6);
}

/*
 *---------------------------------------------------------------------
 * disposedata --
 *---------------------------------------------------------------------
 */

static void
disposedata(struct doplotdata_ctx *ctx)
{
    Free(ctx->xvec);
    Free(ctx->yvec);
}

/*
 *---------------------------------------------------------------------
 * isitlog --
 *---------------------------------------------------------------------
 */

static char *
isitlog(char *Result, long n)
{
    if (datagattr[n - 1].nv == 1)
	return strcpy(Result, "log");
    else
	return strcpy(Result, "linear");
}

/*
 *---------------------------------------------------------------------
 * plotdata --
 *---------------------------------------------------------------------
 */

static void
plotdata(lplot_dev device, struct doplotdata_ctx *ctx)
{
    double stupid;
    long x1, y1, x2, y2, i;
    log_action *act;
    char STR1[17], STR2[17];
    log_gattrrec *gattr;
    double mintmp, maxtmp, inttmp;

    act = lp_gg;
    initplotter(device, ctx->outer);
    initsymtab(ctx);
    computedata(ctx);
    if (ctx->finalsize != 0)
    {
	mam_setup_generic();
	plot_getwindow(&x1, &y1, &x2, &y2);
	setwindow(x1, y1, x2, y2, ctx->outer);
	i = datagattr[biglabels - 1].nv;
	if (i == 2 || i == 1 && ctx->outer->plotdev == lplot_screen)
	{
	    stupid = mam_defcharsize;
	    stupid *= 3;
	    stupid /= 2;
	    mam_axissize(stupid);
	    mam_labelsize(stupid);
	}
	mam_init_generic();
	mam_color(getcolor("SCOPE", defcolor, ctx->outer));
	if (datagattr[x_min - 1].blnk || datagattr[x_max - 1].blnk)
	    mam_scale_generic(1L, &ctx->xvec, ctx->finalsize);
	else
	    mam_range(1L, datagattr[x_min - 1].r, datagattr[x_max - 1].r);
	if (datagattr[y_min - 1].blnk || datagattr[y_max - 1].blnk)
	    mam_scale_generic(2L, &ctx->yvec, ctx->finalsize);
	else
	    mam_range(2L, datagattr[y_min - 1].r, datagattr[y_max - 1].r);
	mam_axis(datagattr[x_label - 1].c, datagattr[x_units - 1].c,
		 isitlog(STR1, (long)x_scale), datagattr[y_label - 1].c,
		 datagattr[y_units - 1].c, isitlog(STR2, (long)y_scale));
	mam_getrange(1L, &mintmp, &maxtmp, &inttmp);
	mam_getrange(2L, &mintmp, &maxtmp, &inttmp);
	gattr = &datagattr[datastyle - 1];
	if (gattr->nv != 0)
	{
	    switch (gattr->nv)
	    {
		case 2:
		    mam_datastyle(2L);
		    break;

		case 3:
		    mam_datastyle(4L);
		    break;

		case 4:
		    mam_datastyle(1L);
		    break;
	    }
	    mam_plot(&ctx->xvec, &ctx->yvec, ctx->finalsize);
	}
	gattr = &datagattr[datasymbol - 1];
	switch (gattr->nv)
	{
	    case 1:
		mam_splot(&ctx->xvec, &ctx->yvec, ctx->finalsize, '*');
		break;

	    case 2:
	    case 3:
	    case 4:
	    case 5:
	    case 6:
		mam_symbolfont(14L);
		mam_symboloffset(0.0, 0.0);
		mam_splot(&ctx->xvec, &ctx->yvec, ctx->finalsize,
			  gattr->nv + 63);
		break;
	}
	if (*datagattr[titlestring - 1].c != '\0')
	    mam_title(datagattr[titlestring - 1].c);
	mam_close_generic();
	disposedata(ctx);
    }
    disposesymtab(ctx);
    finish(ctx->outer);
}

/*
 *---------------------------------------------------------------------
 * zoomincommand_ --
 *---------------------------------------------------------------------
 */

static void
zoomincommand_(struct doplotdata_ctx *ctx)
{
}

/*
 *---------------------------------------------------------------------
 * zoomoutcommand --
 *---------------------------------------------------------------------
 */

static void
zoomoutcommand(struct doplotdata_ctx *ctx)
{
    datagattr[x_min - 1].blnk = true;
    datagattr[x_max - 1].blnk = true;
    datagattr[y_min - 1].blnk = true;
    datagattr[y_max - 1].blnk = true;
    ctx->lrefrflag = true;
}

/*
 *---------------------------------------------------------------------
 * refrscreen_ --
 *---------------------------------------------------------------------
 */

static void
refrscreen_(struct doplotdata_ctx *ctx)
{
    m_nocursor();
    (*lp_gg->hook.remcursor)();
    plotdata(lplot_screen, ctx);
    m_noclip();
    m_color((long)lp_gg->color.menuword);
    drawstr2((long)quit1pos, (long)ctx->outer->menuy1, "QUIT", ctx->outer);
    drawstr2((long)configpos, (long)ctx->outer->menuy1, "Config", ctx->outer);
    drawstr2(optionspos, (long)ctx->outer->menuy1, "Options", ctx->outer);
    drawstr2(varspos, (long)ctx->outer->menuy1, "Variables", ctx->outer);
    drawstr2(zoomoutpos, (long)ctx->outer->menuy1, "Zoom out", ctx->outer);
    drawstr2((long)quit2pos, (long)ctx->outer->menuy1, "QUIT", ctx->outer);
    refrplot(false, ctx->outer);
    refrfile(false, ctx->outer);
}


/*
 *---------------------------------------------------------------------
 * doplotdata --
 *---------------------------------------------------------------------
 */

static void
doplotdata(char *xfunc_, char *yfunc_, struct Log_lplot_proc_ctx *outer)
{
    struct doplotdata_ctx ctx;
    char xfunc[256], yfunc[256];
    boolean exitflag;
    char ch;
    log_action *act;

    ctx.outer = outer;
    strcpy(xfunc, xfunc_);
    strcpy(yfunc, yfunc_);
    act = lp_gg;
    strcpy(xfun, datagattr[x_func - 1].c);
    if (*xfunc != '\0' && strcmp(xfunc, xfun))
    {
	strcpy(datagattr[x_func - 1].c, xfunc);
	datagattr[x_func - 1].blnk = false;
	datagattr[x_min - 1].blnk = true;
	datagattr[x_max - 1].blnk = true;
	changexfunc();
    }
    strcpy(yfun, datagattr[y_func - 1].c);
    if (*yfunc != '\0' && strcmp(yfunc, yfun))
    {
	strcpy(datagattr[y_func - 1].c, yfunc);
	datagattr[y_func - 1].blnk = false;
	datagattr[y_min - 1].blnk = true;
	datagattr[y_max - 1].blnk = true;
	changeyfunc();
    }
    ctx.lrefrflag = true;
    exitflag = false;
    do
    {
	if (ctx.lrefrflag)
	    refrscreen_(&ctx);
	ctx.lrefrflag = false;
	ch = '\0';
	do
	{
	    (*act->hook.pass)();
	    (*act->hook.pen)();
	    if (m_pollkbd())
		(*act->hook.inkey)(&ch);
	} while (!(act->t.dn || ch != '\0'));
	(*act->hook.remcursor)();
	if (act->t.dn)
	{
	    if (act->t.y > outer->baseline)
	    {
		if (act->t.x < configpos - 3)
		    ch = EXEC;
		else if (act->t.x < optionspos - 3)
		    ch = 'C';
		else if (act->t.x < varspos - 3)
		    ch = 'O';
		else if (act->t.x < next2pos - 3)
		{
		    ch = 'V';
		}
		else if (act->t.x >= quit2pos - 3)
		    ch = EXEC;
		else if (act->t.x >= filepos - 3)
		    ch = 'F';
		else if (act->t.x >= plotpos - 3)
		    ch = 'P';
		else if (act->t.x >= zoomoutpos - 3)
		    zoomoutcommand(&ctx);
	    }
	    else
		zoomincommand_(&ctx);
	}
	switch ((uchar)ch)
	{
	    case EXEC:
	    case '\004':
	    case 'q':
	    case 'Q':
		exitflag = true;
		break;

	    case 'c':
	    case 'C':
		configlplot();
		ctx.lrefrflag = true;
		break;

	    case 'o':
	    case 'O':
		configdata();
		ctx.lrefrflag = true;
		break;

	    case 'v':
	    case 'V':
		configvars();
		ctx.lrefrflag = true;
		break;

	    case 'f':
	    case 'F':
		refrfile(true, outer);
		plotdata(lplot_file, &ctx);
		refrfile(false, outer);
		break;

	    case 'P':
		refrplot(true, outer);
		plotdata(lplot_plotter, &ctx);
		refrplot(false, outer);
		break;

	    case ' ':
	    case 250:
	    case 251:
		ctx.lrefrflag = true;
		break;
	}
    } while (!exitflag);
} /*doplotdata*/

#undef numuvars
#undef varspos
#undef next2pos


/*
 *---------------------------------------------------------------------
 * setupcomplete --
 *---------------------------------------------------------------------
 */

static boolean
setupcomplete(struct Log_lplot_proc_ctx *ctx)
{
    return true;
}


/*
 *---------------------------------------------------------------------
 * doit --
 *---------------------------------------------------------------------
 */

static void
doit(char *args_, struct Log_lplot_proc_ctx *ctx)
{
    char args[256], cmd[256], cmd2[256];
    long esc, ior;
    log_action *act;
    char STR3[256];

    strcpy(args, args_);
    ctx->plotdev = lplot_nodev;
    if (setupcomplete(ctx))
    {
	act = lp_gg;
	(*act->hook.getword)(args, cmd);
	TRY(try10);
	    if (!strcmp(cmd, "CIRCUIT") || *cmd == '\0')
		doplotfile(ctx);
	    else if (!strcmp(cmd, "SCOPE"))
	    {
		strword(args, cmd);
		strword(args, cmd2);
		doplotdata(cmd, cmd2, ctx);
	    }
	    finish(ctx);
	    (*lp_gg->hook.redrawscreen)();
	RECOVER(try10);
	    esc = P_escapecode;
	    ior = P_ioresult;
	    finish(ctx);
	    (*lp_gg->hook.redrawscreen)();
	    if (esc == -20)
		(*act->hook.message)("LPLOT was stopped prematurely");
	    else if (esc == -1)
		(*act->hook.message)("LPLOT halted unsuccessfully");
	    else if (esc != 0)
	    {
		sprintf(STR3, "LPLOT crashed with %ld/%ld", esc, ior);
		(*act->hook.message)(STR3);
	    }
	ENDTRY(try10);
	return;
    }
    (*lp_gg->hook.beginerror)();
    printf("LPLOT:  Parameters are not yet defined\n");
    (*lp_gg->hook.enderror)();
    (*lp_gg->hook.redrawscreen)();
}

/* Context shared by parsecommand() and its nested helper functions */
struct parsecommand_ctx
{
    struct Log_lplot_proc_ctx *outer;
    char args[256];
    na_strlist *l1;
};

/*
 *---------------------------------------------------------------------
 * getpenname --
 *---------------------------------------------------------------------
 */

static na_strlist *
getpenname(struct parsecommand_ctx *ctx)
{
    char word[256], buf[256];
    long i;
    log_action *act;
    char STR1[256];

    act = lp_gg;
    (*act->hook.getword)(ctx->args, word);
    ctx->l1 = strlist_find(pencolors, word);
    if (ctx->l1 != NULL)
	return ctx->l1;
    else
    {
	ctx->l1 = strlist_find(colors, word);
	if (ctx->l1 != NULL)
	    return ((na_strlist *)ctx->l1->value);
	else
	{
	    strcpy(buf, word);
	    (*act->hook.getint)(buf, &i, -1L);
	    if (i <= 0)
	    {
		if (*word != '\0')
		{
		    sprintf(STR1, "LPLOT: Can't understand pen name %s", buf);
		    (*act->hook.message)(STR1);
		}
		return NULL;
	    }
	    else
	    {
		sprintf(STR1, "%ld", i);
		ctx->l1 = strlist_add(&pencolors, STR1);
		ctx->l1->value = (na_long)i;
		return ctx->l1;
	    }
	}
    }
}

/*
 *---------------------------------------------------------------------
 * getintattr --
 *---------------------------------------------------------------------
 */

static void
getintattr(log_gattrrec *ga, struct parsecommand_ctx *ctx)
{
    long i;

    (*lp_gg->hook.getint)(ctx->args, &i, LONG_MAX);
    if (i != LONG_MAX)
    {
	ga->i1 = i;
	ga->blnk = false;
    }
    else
	ga->blnk = true;
}


/*
 *---------------------------------------------------------------------
 * parsecommand --
 *---------------------------------------------------------------------
 */

static void
parsecommand(char *cmd_, char *args_, struct Log_lplot_proc_ctx *outer)
{
    struct parsecommand_ctx ctx;
    char cmd[256], buf[256];
    na_strlist *l2;
    long i;
    log_action *act;
    log_gattrrec *gattr;
    char STR3[256];
    double lw;

    ctx.outer = outer;
    strcpy(cmd, cmd_);
    strcpy(ctx.args, args_);
    act = lp_gg;
    if (!strcmp(cmd, "PENCOLOR"))
    {
	(*act->hook.getword)(ctx.args, buf);
	if (*buf != '\0')
	{
	    (*act->hook.getint)(ctx.args, &i, -1L);
	    if (i != -1)
	    {
		ctx.l1 = strlist_add(&pencolors, buf);
		ctx.l1->value = (na_long)i;
	    }
	}
    }
    else if (!strcmp(cmd, "FILE"))
    {
	(*act->hook.getword)(ctx.args, buf);
	newci_fixfname(buf, "ps", "");
	gattr = &lplotgattr[psfilename - 1];
	if (strcmp(buf, gattr->c))
	    strcpy(gattr->c, buf);
	sprintf(STR3, "LPLOT:  plotting to %s", buf);
	(*act->hook.message)(STR3);
    }
    else if (!strcmp(cmd, "COLOR"))
    {
	(*act->hook.getword)(ctx.args, buf);
	if (*buf != '\0')
	{
	    l2 = getpenname(&ctx);
	    if (l2 != NULL)
	    {
		ctx.l1 = strlist_add(&colors, buf);
		ctx.l1->value = (void *)l2;
	    }
	}
    }
    else if (!strcmp(cmd, "PENS"))
    {
	ctx.l1 = pencolors;
	while (ctx.l1 != NULL)
	{
	    if (!isdigit(ctx.l1->s[0]))
	    {
		sprintf(STR3, "Pen color %s = %ld", ctx.l1->s,
			(long)ctx.l1->value);
		(*act->hook.message)(STR3);
	    }
	    ctx.l1 = ctx.l1->next;
	}
    }
    else if (!strcmp(cmd, "COLORS"))
    {
	ctx.l1 = colors;
	while (ctx.l1 != NULL)
	{
	    l2 = (na_strlist *)ctx.l1->value;
	    sprintf(STR3, "Color %s = %s", ctx.l1->s, l2->s);
	    (*act->hook.message)(STR3);
	    ctx.l1 = ctx.l1->next;
	}
    }
    else if (!strcmp(cmd, "FONT"))
	plot_fontfile(ctx.args);
    else if (!strcmp(cmd, "PSFILE"))
	strcpy(lplotgattr[psfilename - 1].c, ctx.args);
    else if (!strcmp(cmd, "HEADER"))
	plot_headerfile(ctx.args, false);
    else if (!strcmp(cmd, "PLOTTER"))
	getintattr(&lplotgattr[plotaddr - 1], &ctx);
    else if (!strcmp(cmd, "LABELFONT"))
	getintattr(&lplotgattr[fontnum - 1], &ctx);
    else if (!strcmp(cmd, "SIGFONT"))
	getintattr(&lplotgattr[sigfontnum - 1], &ctx);
    else if (!strcmp(cmd, "SIZE"))
    {
	(*act->hook.getword)(ctx.args, buf);
	if (strlen(buf) == 1)
	    strcpy(lplotgattr[sizecode - 1].c, buf);
	else
	    strcpy(lplotgattr[sizecode - 1].c, autosize);
    }
    else if (!strcmp(cmd, "CONFIG"))
	configlplot();
    else if (!strcmp(cmd, "NODOTS"))
    {
	do
	{
	    (*act->hook.getword)(ctx.args, buf);
	    if (*buf != '\0')
		ctx.l1 = strlist_add(&nosoldergates, buf);
	} while (*buf != '\0');
    }
    else if (!strcmp(cmd, "DOTS"))
    {
	do
	{
	    (*act->hook.getword)(ctx.args, buf);
	    if (*buf != '\0')
		strlist_remove(&nosoldergates, buf);
	} while (*buf != '\0');
    }
    else if (!strcmp(cmd, "INVISIBLE"))
    {
	do
	{
	    (*act->hook.getword)(ctx.args, buf);
	    if (*buf != '\0')
		ctx.l1 = strlist_add(&noplotgates, buf);
	} while (*buf != '\0');
    }
    else if (!strcmp(cmd, "VISIBLE"))
    {
	do
	{
	    (*act->hook.getword)(ctx.args, buf);
	    if (*buf != '\0')
		strlist_remove(&noplotgates, buf);
	} while (*buf != '\0');
    }
    else if (!strcmp(cmd, "LABELFONTSIZE"))
    {
	getintattr(&filegattr[label_font_size - 1], &ctx);
    }
    else if (!strcmp(cmd, "SIGNALFONTSIZE"))
    {
	getintattr(&filegattr[signal_font_size - 1], &ctx);
    }
    else if (!strcmp(cmd, "GATEFONTSIZE"))
    {
	getintattr(&filegattr[gate_font_size - 1], &ctx);
    }
    else if (!strcmp(cmd, "NODEFONTSIZE"))
    {
	getintattr(&filegattr[node_font_size - 1], &ctx);
    }
    else if (!strcmp(cmd, "BORDERSTYLE"))
    {
	getintattr(&filegattr[border_style - 1], &ctx);
    }
    else if (!strcmp(cmd, "BOXSTYLE"))
    {
	getintattr(&filegattr[box_style - 1], &ctx);
    }
    else if (!strcmp(cmd, "LINEWIDTH"))
    {
	lw = filegattr[ps_line_width - 1].r;
	plot_linewidth(lw);
    }
    else if (!strcmp(cmd, "GATETEXTLIMIT"))
    {
	getintattr(&filegattr[gate_text_limit - 1], &ctx);
    }
    else
    {
	sprintf(STR3, "LPLOT:  Can't understand command %s", cmd);
	(*act->hook.message)(STR3);
    }
    (*act->hook.clearfunc)();
}


/*
 *---------------------------------------------------------------------
 * status_lplot --
 *---------------------------------------------------------------------
 */

static void
status_lplot(struct Log_lplot_proc_ctx *ctx)
{
    na_strlist *l1;
    log_action *act;

    act = lp_gg;
    if (!act->actflag)
	return;
    nc_gotoXY(0, 4);
    printf("INVISIBLE gates: ");
    if (noplotgates == NULL)
	printf(" (none)");
    l1 = noplotgates;
    while (l1 != NULL)
    {
	printf(" %s", l1->s);
	l1 = l1->next;
    }
    printf("\nNODOTS gates: ");
    if (nosoldergates == NULL)
	printf(" (none)");
    l1 = nosoldergates;
    while (l1 != NULL)
    {
	printf(" %s", l1->s);
	l1 = l1->next;
    }
    printf("\n\nDo an \"LPLOT CONFIG\" for more status\n");
    act->actflag = false;
}


/*
 *---------------------------------------------------------------------
 * init_lplot --
 *---------------------------------------------------------------------
 */

static void
init_lplot(struct Log_lplot_proc_ctx *ctx)
{
    na_strlist *l1;
    log_action *act;
    char STR2[26];

    act = lp_gg;
    colors = NULL;
    pencolors = NULL;
    noplotgates = NULL;
    nosoldergates = NULL;
    strlist_init(&lplotlbl);
    l1 = strlist_append(&lplotlbl, "LOG Plotting Tool");
    l1 = strlist_append(&lplotlbl, "");
    sprintf(STR2, "C%s:Paper size:", autosize);
    l1 = strlist_append(&lplotlbl, STR2);
    l1 = strlist_append(&lplotlbl, "I:Font number for labels:");
    l1 = strlist_append(&lplotlbl, "I:Font number for signal names:");
    l1 = strlist_append(&lplotlbl, "1OC$:Prefix character for labels:");
    l1 = strlist_append(&lplotlbl, "");
    l1 = strlist_append(
	    &lplotlbl,
	    "2V(automatic),Portrait,Landscape:Orientation (screen):");
    l1 = strlist_append(
	    &lplotlbl,
	    "V(automatic),Portrait,Landscape:Orientation (plotter):");
    l1 = strlist_append(&lplotlbl, "2VLow,Normal,High:Plot quality:");
    l1 = strlist_append(&lplotlbl,
			"1VNo,Screen only,Yes:Display plotting border?");
    l1 = strlist_append(&lplotlbl, "BY:Clip to plotting border?");
    l1 = strlist_append(&lplotlbl, "");
    l1 = strlist_append(&lplotlbl, "I:Plotter HP-IB address:");
    l1 = strlist_append(&lplotlbl, "");
    l1 = strlist_append(&lplotlbl, "VPostScript,HPGL,FF:Output file type:");
    l1 = strlist_append(&lplotlbl,
			"PostScript;C/tmp/*.ps | lpr  *:Output file name:");
    l1 = strlist_append(&lplotlbl, "HPGL;Clplot.hpgl:Output file name:");
    l1 = strlist_append(&lplotlbl, "FF;Clplot.ff:Output file name:");
    (*act->hook.parselabel)(&lplotlbl, &lplotnumattrs, &lplotkattr);
    (*act->hook.newattrs)(&lplotgattr, lplotnumattrs, lplotkattr);
    strlist_init(&filelbl);
    l1 = strlist_append(&filelbl, "LOG Circuit Plotting Options");
    l1 = strlist_append(&filelbl, "");
    l1 = strlist_append(&filelbl, "1OR1:Solder dot size:");
    l1 = strlist_append(&filelbl, "");
    l1 = strlist_append(&filelbl, "BN:Show node names?");
    l1 = strlist_append(&filelbl, "");
    l1 = strlist_append(&filelbl, "I16:Label font size");
    l1 = strlist_append(&filelbl, "I18:Signal font size");
    l1 = strlist_append(&filelbl, "I12:Gate font size");
    l1 = strlist_append(&filelbl, "I8:Node font size");
    l1 = strlist_append(&filelbl, "I1:Border line style");
    l1 = strlist_append(&filelbl, "I2:Box line style");
    l1 = strlist_append(&filelbl, "R7.0:Line width");
    l1 = strlist_append(&filelbl, "I60:Gate text limit");

    (*act->hook.parselabel)(&filelbl, &filenumattrs, &filekattr);
    (*act->hook.newattrs)(&filegattr, filenumattrs, filekattr);
    strlist_init(&datalbl);
    l1 = strlist_append(&datalbl, "LOG Data Plotting Options");
    l1 = strlist_append(&datalbl, "");
    l1 = strlist_append(&datalbl, "C:Y-axis function:");
    l1 = strlist_append(&datalbl, "C:  Label:");
    l1 = strlist_append(&datalbl, "C:  Units:");
    l1 = strlist_append(&datalbl, "VLinear,Logarithmic:  Type of scale:");
    l1 = strlist_append(&datalbl, "R:  Minimum value:");
    l1 = strlist_append(&datalbl, "R:  Maximum value:");
    l1 = strlist_append(&datalbl, "");
    l1 = strlist_append(&datalbl, "C:X-axis function:");
    l1 = strlist_append(&datalbl, "C:  Label:");
    l1 = strlist_append(&datalbl, "C:  Units:");
    l1 = strlist_append(&datalbl, "VLinear,Logarithmic:  Type of scale:");
    l1 = strlist_append(&datalbl, "R:  Minimum value:");
    l1 = strlist_append(&datalbl, "R:  Maximum value:");
    l1 = strlist_append(&datalbl, "");
    l1 = strlist_append(&datalbl, "C:Title string:");
    l1 = strlist_append(&datalbl,
			"1VNone,Solid,Dashes,Dot-Dash,Dots:Data line style:");
    l1 = strlist_append(&datalbl,
			"VNone,Stars,Squares,Solid squares,Circles,Solid "
			"circles,Triangles:Data point symbol:");
    l1 = strlist_append(&datalbl,
			"1VNo,Screen only,Yes:Display extra-large labels?");
    (*act->hook.parselabel)(&datalbl, &datanumattrs, &datakattr);
    (*act->hook.newattrs)(&datagattr, datanumattrs, datakattr);
    strlist_init(&varslbl);
    l1 = strlist_append(&varslbl, "LOG User Variables");
    l1 = strlist_append(&varslbl, "");
    l1 = strlist_append(&varslbl, "C0:Variable A:");
    l1 = strlist_append(&varslbl, "C0:Variable B:");
    l1 = strlist_append(&varslbl, "C0:Variable C:");
    l1 = strlist_append(&varslbl, "C0:Variable D:");
    l1 = strlist_append(&varslbl, "C0:Variable E:");
    l1 = strlist_append(&varslbl, "C0:Variable F:");
    (*act->hook.parselabel)(&varslbl, &varsnumattrs, &varskattr);
    (*act->hook.newattrs)(&varsgattr, varsnumattrs, varskattr);
}


/*
 *---------------------------------------------------------------------
 * actionname --
 *---------------------------------------------------------------------
 */

static char *
actionname(char *Result, log_actionkinds action, struct Log_lplot_proc_ctx *ctx)
{
    long i;
    char s[33];

    strcpy(s, log_actionkinds_NAMES[(long)action]);
    i = strlen(s) + 1;
    s[i - 1] = '\0';
    /* p2c: Note: Modification of string length may translate incorrectly */
    return strcpy(Result, s);
}


/*
 *---------------------------------------------------------------------
 * Log_lplot_proc --
 *---------------------------------------------------------------------
 */

void
Log_lplot_proc(log_action *lact)
{
    struct Log_lplot_proc_ctx ctx;
    char buf[256];
    char STR1[33];
    char STR2[44];


    ctx.outf = NULL;
    sprintf(STR2, "LPLOT got %s", actionname(STR1, lact->action, &ctx));
    (*lact->hook.trace)(STR2);
    switch (lact->action)
    {
	case act_init:
	    (*lact->hook.trace)("LPLOT entered INIT");
	    lp_gg = lact;

	    ne_init(&nedesc);

	    plot_initfonts();
	    lact->acttool->ready = true;
	    lact->acttool->keep = true;
	    strcpy(lact->acttool->shortname, "LPLOT");
	    if (*lact->acttool->comment == '\0')
		strcpy(lact->acttool->comment, "LOG plotting tool");
	    (*lact->hook.trace)("LPLOT calling init_lplot");
	    init_lplot(&ctx);
	    (*lact->hook.trace)("LPLOT back from init_lplot");
	    break;

	case act_func:
	    if (!strcmp(lact->func, "PLOT"))
	    {
		doit(lact->funcarg, &ctx);
		(*lact->hook.clearfunc)();
	    }
	    else if (!strcmp(lact->func, "LPLOT") ||
		     !strcmp(lact->func, "LPLOT:"))
	    {
		(*lact->hook.getword)(lact->funcarg, buf);
		parsecommand(buf, lact->funcarg, &ctx);
	    }
	    break;

	case act_cnf:
	    parsecommand(lact->func, lact->funcarg, &ctx);
	    break;

	case act_status:
	    status_lplot(&ctx);
	    break;

	case act_color:                                           /*log_red*/
	    (*lact->hook.getcolor)("PEN1", screenpen, log_white); /*log_green*/
	    (*lact->hook.getcolor)("PEN2", &screenpen[1],
				   log_red); /*log_dyellow*/
	    (*lact->hook.getcolor)("PEN3", &screenpen[2],
				   log_green); /*log_cyan*/
	    (*lact->hook.getcolor)("PEN4", &screenpen[3],
				   log_orange); /*log_pink*/
	    (*lact->hook.getcolor)("PEN5", &screenpen[4],
				   log_cyan); /*log_lgray*/
	    (*lact->hook.getcolor)("PEN6", &screenpen[5], log_yellow);
	    break;
    }
    if (ctx.outf != NULL)
	fclose(ctx.outf);
}


/* End. */
