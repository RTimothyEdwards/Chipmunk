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


#include "lplot.h"


#define defcolor "BLACK"

#define numscreenpens 6

#define autosize "(automatic)"

#define defsizecode 'A'


#define sizecode 0
#define fontnum 1
#define sigfontnum 2
#define prefixchar 3
#define scrorient 4
#define orientation 5
#define plotqual 6
#define showborder 7
#define clipwindow 8
#define plotaddr 9
#define plotfiletype 10
#define psfilename 11
#define hpglfilename 12
#define fffilename 13

#define sdotsize 0
#define shownums 1
#define label_font_size 2
#define signal_font_size 3
#define gate_font_size 4
#define node_font_size 5
#define border_style 6
#define box_style 7
#define ps_line_width 8
#define gate_text_limit 9

#define y_func 0
#define y_label 1
#define y_units 2
#define y_scale 3
#define y_min 4
#define y_max 5
#define x_func 6
#define x_label 7
#define x_units 8
#define x_scale 9
#define x_min 10
#define x_max 11
#define titlestring 12
#define datastyle 13
#define datasymbol 14
#define biglabels 15

#define uservar1 0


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
    long attrnum;

    act = lp_gg;
    attrnum = act->actx - 1; /* actx counts from 1 */
    gattr = &lplotgattr[attrnum];
    switch (attrnum)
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
    (*lp_gg->hook.editattrs)(lplotgattr, lplotnumattrs, lplotkattr, lplotlbl,
			     "LPLOT", lplotproc1, lplotproc2, lplotproc3);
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
    long attrnum;

    act = lp_gg;
    attrnum = act->actx - 1; /* actx counts from 1 */
    gattr = &filegattr[attrnum];
    switch (attrnum)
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
    (*lp_gg->hook.editattrs)(filegattr, filenumattrs, filekattr, filelbl,
			     "Circuits", fileproc1, fileproc2, fileproc3);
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

    gattr = &datagattr[x_label];
    if (!strcmp(gattr->c, xfun) && strcmp(datagattr[x_func].c, xfun) ||
	*gattr->c == '\0')
    {
	strcpy(gattr->c, datagattr[x_func].c);
	gattr->blnk = (*gattr->c == '\0');
	gattr->changed = true;
    }
    strcpy(xfun, datagattr[x_func].c);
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

    gattr = &datagattr[y_label];
    if (!strcmp(gattr->c, yfun) && strcmp(datagattr[y_func].c, yfun) ||
	*gattr->c == '\0')
    {
	strcpy(gattr->c, datagattr[y_func].c);
	gattr->blnk = (*gattr->c == '\0');
	gattr->changed = true;
    }
    strcpy(yfun, datagattr[y_func].c);
}


/*
 *---------------------------------------------------------------------
 * swaplimits --
 *---------------------------------------------------------------------
 */

static void
swaplimits(long i, long j)
{
    double r;

    r = datagattr[i].r;
    datagattr[i].r = datagattr[j].r;
    datagattr[j].r = r;
    datagattr[i].changed = true;
    datagattr[j].changed = true;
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
    long attrnum;

    act = lp_gg;
    attrnum = act->actx - 1; /* actx counts from 1 */
    gattr = &datagattr[attrnum];
    switch (attrnum)
    {
	case x_func:
	    changexfunc();
	    break;

	case x_min:
	    if (!gattr->blnk && !datagattr[x_max].blnk)
	    {
		if (gattr->r == datagattr[x_max].r)
		    act->actflag = false;
		else if (gattr->r > datagattr[x_max].r)
		    swaplimits((long)x_min, (long)x_max);
	    }
	    break;

	case x_max:
	    if (!gattr->blnk && !datagattr[x_min].blnk)
	    {
		if (gattr->r == datagattr[x_min].r)
		    act->actflag = false;
		else if (gattr->r < datagattr[x_min].r)
		    swaplimits((long)x_min, (long)x_max);
	    }
	    break;

	case y_func:
	    changeyfunc();
	    break;

	case y_min:
	    if (!gattr->blnk && !datagattr[y_max].blnk)
	    {
		if (gattr->r == datagattr[y_max].r)
		    act->actflag = false;
		else if (gattr->r > datagattr[y_max].r)
		    swaplimits((long)y_min, (long)y_max);
	    }
	    break;

	case y_max:
	    if (!gattr->blnk && !datagattr[y_min].blnk)
	    {
		if (gattr->r == datagattr[y_min].r)
		    act->actflag = false;
		else if (gattr->r < datagattr[y_min].r)
		    swaplimits((long)y_min, (long)y_max);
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
    strcpy(xfun, datagattr[x_func].c);
    strcpy(yfun, datagattr[y_func].c);
    (*lp_gg->hook.editattrs)(datagattr, datanumattrs, datakattr, datalbl,
			     "Data", dataproc1, dataproc2, dataproc3);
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

    act = lp_gg;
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
    (*lp_gg->hook.editattrs)(varsgattr, varsnumattrs, varskattr, varslbl,
			     "Variables", varsproc1, varsproc2, varsproc3);
}


#define baselineoff 26


#define first "0.,+123-456*789/E()^"
#define second " \002 \013       \001   \f\020\021\022\023"


#define PLOTSCALE 5 /* plot units in a grid step of a gate */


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
getcolor(char *name_, char *def)
{
    char name[256];
    na_strlist *l1, *l2;

    strcpy(name, name_);
    strupper(name, name);
    strtrim(name);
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
	    return strtol(name, NULL, 10);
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
    char msg[256];

    *ctx->pspipe = '\0';
    act = lp_gg;
    switch (device)
    {
	case lplot_plotter:
	    if (lplotgattr[plotaddr].blnk)
		addr = 0;
	    else
		addr = lplotgattr[plotaddr].i1;
	    if (strlen(lplotgattr[sizecode].c) == 1)
		size = lplotgattr[sizecode].c[0];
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
	    for (i = 0;
		 i < P_imin2((long)numscreenpens, (long)plot_numscreenpens);
		 i++)
		plot_screenpen[i] = screenpen[i];
	    ctx->baseline = m_down - baselineoff;
	    ctx->menuy1 = ctx->baseline + 5;
	    ctx->menuy2 = ctx->menuy1 + 11;
	    break;

	case lplot_file:
	    strcpy(fn, lplotgattr[psfilename + lplotgattr[plotfiletype].nv].c);
	    i = strposc(fn, '|', 1L);
	    if (i != 0)
	    {
		strcpy(ctx->pspipe, strltrim(strcpy(msg, fn + i)));
		sprintf(msg, "%.*s", (int)(i - 1), fn);
		strcpy(fn, strrtrim(msg));
		if (*fn == '\0')
		    strcpy(fn, "/tmp/*.plot");
	    }
	    i = strposc(fn, '*', 1L);
	    if (i != 0 && strpos2(fn, "*:", 1) != i)
	    {
		strcpy(fn + i - 1, fn + i);
		sprintf(msg, "%s%ld%s", P_citinfo->username,
			timers_sysclock() % 10000, fn + i - 1);
		strcpy(fn + i - 1, msg);
	    }
	    strcpy(ctx->psfilenm, fn);
	    i = strposc(ctx->pspipe, '*', 1L);
	    if (i != 0)
	    {
		strcpy(ctx->pspipe + i - 1, ctx->pspipe + i);
		sprintf(msg, "%s%s", fn, ctx->pspipe + i - 1);
		strcpy(ctx->pspipe + i - 1, msg);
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
		if (strlen(lplotgattr[sizecode].c) == 1)
		    size = lplotgattr[sizecode].c[0];
		else
		    size = defsizecode;
		ctx->psfile = (lplotgattr[plotfiletype].nv == 0);
		switch (lplotgattr[plotfiletype].nv)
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
		    sprintf(msg, "LPLOT:  Unable to open output file %s", fn);
		    (*act->hook.message)(msg);
		}
		_Escape((int)i);
	    ENDTRY(try2);
	    break;
    }
    ctx->plotdev = device;
    strcpy(ctx->prefstr, lplotgattr[prefixchar].c);
    if (*ctx->prefstr != '\0')
	plot_ctrlchars(ctx->prefstr, "XF\001S\001BPUO");
    else
	plot_ctrlchars("", "");
    ctx->quality = lplotgattr[plotqual].nv;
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
    switch (lplotgattr[i].nv)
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

    i = lplotgattr[showborder].nv;
    if (i == 2 || (i == 1 && ctx->plotdev == lplot_screen))
    {
	plot_color(getcolor("BORDER", defcolor));
	plot_linestyle(filegattr[border_style].i1);
	plot_box(x1, y1, x2, y2, 0L);
	plot_linestyle(0L);
    }

    if (lplotgattr[clipwindow].b)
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
drawstr2(long x, long y, char *str_)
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
sortints(long *x, long *y)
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
    long j, len;
    char text[256];

    if (!strcmp(s1, ctx->mode))
	return;
    len = strlen(ctx->mode);
    for (j = 0; j < len; j++)
    {
	if (ctx->mode[j] != ctx->outer->prefstr[0])
	    ctx->mode[j] = 'X';
    }
    sprintf(text, "%s%s", ctx->mode, ctx->s + ctx->i);
    strcpy(ctx->s + ctx->i, text);
    ctx->i += strlen(ctx->mode);
    sprintf(text, "%s%s", s1, ctx->s + ctx->i);
    strcpy(ctx->s + ctx->i, text);
    ctx->i += strlen(s1);
    strcpy(ctx->mode, s1);
}


/*
 *---------------------------------------------------------------------
 * munchlabel --
 *---------------------------------------------------------------------
 */

static void
munchlabel(char *s, struct Log_lplot_proc_ctx *outer)
{
    struct munchlabel_ctx ctx;
    uchar ch;
    char text[4];
    char text2[8];

    ctx.outer = outer;
    ctx.s = s;
    ctx.i = 0;
    *ctx.mode = '\0';
    while (ctx.s[ctx.i] != '\0')
    {
	ch = ctx.s[ctx.i];
	if (ch >= 128)
	{
	    if (*outer->prefstr == '\0')
	    {
		strcpy(ctx.s + ctx.i, ctx.s + ctx.i + 1);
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
			ctx.s[ctx.i] = first[ch - 194];
			sprintf(text2, "%cB%cB", outer->prefstr[0],
				outer->prefstr[0]);
			modestr(text2, &ctx);
			break;

		    case 195:
		    case 197:
		    case 205:
		    case 209:
		    case 210:
		    case 211:
		    case 212:
		    case 213:
			ctx.s[ctx.i] = second[ch - 194];
			modestr("", &ctx);
			break;

		    default:
			if (ch >= 128 && ch <= 147)
			{
			    ctx.s[ctx.i] = first[ch - 128];
			    sprintf(text, "%cB", outer->prefstr[0]);
			    modestr(text, &ctx);
			}
			else if (ch >= 148 && ch <= 167)
			{
			    ctx.s[ctx.i] = first[ch - 148];
			    sprintf(text, "%cP", outer->prefstr[0]);
			    modestr(text, &ctx);
			}
			else if (ch >= 168 && ch <= 193)
			{
			    ctx.s[ctx.i] = ch - 103;
			    sprintf(text, "%cB", outer->prefstr[0]);
			    modestr(text, &ctx);
			}
			else if (ch >= 214 && ch <= 239)
			{
			    ctx.s[ctx.i] = ch - 149;
			    sprintf(text, "%cO", outer->prefstr[0]);
			    modestr(text, &ctx);
			}
			else if (ch >= 240 && ch <= 250)
			{
			    ctx.s[ctx.i] = ch - 192;
			    sprintf(text, "%cO", outer->prefstr[0]);
			    modestr(text, &ctx);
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
    drawstr2(plotpos, (long)ctx->menuy1, "Plot");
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
    drawstr2(filepos, (long)ctx->menuy1, "File");
    XFlush(m_display);
}

/* Marks in the "temp" of gates, wires etc. while they are plotted */
#define DRAWN 1     /* done, or not to be drawn */
#define NAMEDRAWN 2 /* the same for the signal name of a gate */
#define NUMSDRAWN 4 /* the same for the node numbers of a gate */

/*
 *---------------------------------------------------------------------
 * setmark --
 *---------------------------------------------------------------------
 */

static void
setmark(na_long *temp, long mark, boolean on)
{
    if (on)
	*temp = (na_long)((long)*temp | mark);
    else
	*temp = (na_long)((long)*temp & ~mark);
}


/* Context shared by plotfile() and its nested helper functions */
struct plotfile_ctx
{
    struct Log_lplot_proc_ctx *outer;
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
    long i, j, x0, y0;
    log_action *act;
    long numpins, numvects;
    log_vectorrec *vec;

    act = lp_gg;
    ctx->mysbase = act->sbase[act->curpage - 1];
    g = act->gbase[act->curpage - 1]; /* add missing solder points */
    while (g != NULL)
    {
	k = g->kind;
	if (strlist_find(nosoldergates, k->name) == NULL)
	{
	    numpins = k->numpins;
	    for (i = 0; i < numpins; i++)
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
				dirs |= 1L << west;
			    if (hw->x2 > x0)
				dirs |= 1L << east;
			}
			hw = hw->next;
		    }
		    vw = act->vwbase[act->curpage - 1];
		    while (vw != NULL)
		    {
			if (vw->x == x0 && vw->y1 <= y0 && y0 <= vw->y2)
			{
			    if (vw->y1 < y0)
				dirs |= 1L << north;
			    if (vw->y2 > y0)
				dirs |= 1L << south;
			}
			vw = vw->next;
		    }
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
			    numvects = k1->numvects;
			    for (j = 0; j < numvects; j++)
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
					sortints(&vx1, &vx2);
					if (vx1 <= vec->x3 && vec->x3 <= vx2)
					{
					    if (vx1 < vec->x3)
						dirs |= 1L << west;
					    if (vx2 > vec->x3)
						dirs |= 1L << east;
					}
				    }
				    else if (vx1 == vec->x3 && vx2 == vec->x3)
				    {
					sortints(&vy1, &vy2);
					if (vy1 <= vec->y3 && vec->y3 <= vy2)
					{
					    if (vy1 < vec->y3)
						dirs |= 1L << north;
					    if (vy2 > vec->y3)
						dirs |= 1L << south;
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
			if (((1L << dir) & dirs) != 0)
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
    char text[256];

    if (ctx->outer->plotdev == lplot_screen &&
	v->tsize < filegattr[gate_text_limit].i1)
	return;

    plot_selfont(lplotgattr[sigfontnum].i1);
    plot_charsize(PLOTSCALE * filegattr[gate_font_size].i1 * v->tsize / dft_siz,
		  com_den, 2L);
    plot_charorient(0.0, false);
    xx = ctx->g1->x * PLOTSCALE + v->x1 * log_rotxx[ctx->g1->rot] +
	 v->y1 * log_rotyx[ctx->g1->rot];
    yy = -ctx->g1->y * PLOTSCALE - v->x1 * log_rotxy[ctx->g1->rot] -
	 v->y1 * log_rotyy[ctx->g1->rot];
    tx = (v->torg % 3 - 1) * log_rotxx[ctx->g1->rot] +
	 (v->torg / 3 - 1) * log_rotyx[ctx->g1->rot];
    ty = (v->torg % 3 - 1) * log_rotxy[ctx->g1->rot] +
	 (v->torg / 3 - 1) * log_rotyy[ctx->g1->rot];
    sprintf(text, "%.1s%.1s", "UCL" + ty + 1, "LCR" + tx + 1);
    plot_genstring(xx, yy, text, v->sp);
}

/*
 *---------------------------------------------------------------------
 * nodename --
 *---------------------------------------------------------------------
 */

static char *
nodename(char *Result, long num, struct plotfile_ctx *ctx)
{
    char text[256], text2[256];

    if (num < 26)
    {
	sprintf(Result, "%c", (char)(num + 'A'));
	return Result;
    }
    else
    {
	sprintf(Result, "%s%s", nodename(text, num / 26 - 1, ctx),
		nodename(text2, num % 26, ctx));
	return Result;
    }
}

/*
 *---------------------------------------------------------------------
 * plotfile --
 *---------------------------------------------------------------------
 */

static void
plotfile(lplot_dev device, struct Log_lplot_proc_ctx *outer)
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
    long numvects, numpins;
    log_vectorrec *vec;
    char text[256];

    ctx.outer = outer;
    act = lp_gg;
    initplotter(device, outer);
    g = act->gbase[act->curpage - 1];
    while (g != NULL)
    {
	setmark(&g->temp, DRAWN,
		(strlist_find(noplotgates, g->kind->name) != NULL));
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
	    if (!((long)g->temp & DRAWN))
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
	setwindow(ctx.xx1 * PLOTSCALE, -ctx.yy1 * PLOTSCALE,
		  ctx.xx2 * PLOTSCALE, -ctx.yy2 * PLOTSCALE, outer);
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
		    ((long)g->temp & DRAWN) != 0);
	    setmark(&g->temp, DRAWN, flag);
	    setmark(&g->temp, NAMEDRAWN,
		    (flag || !((g->kind->flags & NAMED) && g->sig != 0)));
	    setmark(&g->temp, NUMSDRAWN, flag);
	    g = g->next;
	}
	hw = act->hwbase[act->curpage - 1];
	while (hw != NULL)
	{
	    setmark(&hw->temp, DRAWN,
		    (ctx.xx1 > hw->x2 || hw->x1 > ctx.xx2 || ctx.yy1 > hw->y ||
		     hw->y > ctx.yy2));
	    hw = hw->next;
	}
	vw = act->vwbase[act->curpage - 1];
	while (vw != NULL)
	{
	    setmark(&vw->temp, DRAWN,
		    (ctx.xx1 > vw->x || vw->x > ctx.xx2 || ctx.yy1 > vw->y2 ||
		     vw->y1 > ctx.yy2));
	    vw = vw->next;
	}
	s = act->sbase[act->curpage - 1];
	while (s != NULL)
	{
	    setmark(&s->temp, DRAWN,
		    (ctx.xx1 > s->x || s->x > ctx.xx2 || ctx.yy1 > s->y ||
		     s->y > ctx.yy2));
	    s = s->next;
	}
	b = act->bbase[act->curpage - 1];
	while (b != NULL)
	{
	    setmark(&b->temp, DRAWN,
		    (ctx.xx1 > b->x2 || b->x1 > ctx.xx2 || ctx.yy1 > b->y2 ||
		     b->y1 > ctx.yy2));
	    b = b->next;
	}
	l = act->lbase[act->curpage - 1];
	while (l != NULL)
	{
	    setmark(&l->temp, DRAWN,
		    (ctx.xx1 > l->x + l->w * 2 || l->x > ctx.xx2 ||
		     ctx.yy1 > l->y + 3 || l->y - 1 > ctx.yy2));
	    l = l->next;
	}
	x1 = ctx.xx1;
	y1 = ctx.yy1;
	plot_color(getcolor("GATE", defcolor));
	do
	{
	    d = LONG_MAX;
	    ctx.g1 = NULL;
	    g = act->gbase[act->curpage - 1];
	    while (g != NULL)
	    {
		if (!((long)g->temp & DRAWN))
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
			numvects = k->numvects;
			for (ctx.i = 0; ctx.i < numvects; ctx.i++)
			{
			    vec = &k->vector[ctx.i];
			    switch (vec->vkind)
			    {
				case 'v':
				    plot_move(ctx.g1->x * PLOTSCALE +
						      vec->x1 * rxx +
						      vec->y1 * ryx,
					      -ctx.g1->y * PLOTSCALE -
						      vec->x1 * rxy -
						      vec->y1 * ryy);
				    plot_draw(ctx.g1->x * PLOTSCALE +
						      vec->x2 * rxx +
						      vec->y2 * ryx,
					      -ctx.g1->y * PLOTSCALE -
						      vec->x2 * rxy -
						      vec->y2 * ryy);
				    break;

				case 'F':
				    xarr[0] = ctx.g1->x * PLOTSCALE +
					      vec->x1 * rxx + vec->y1 * ryx;
				    yarr[0] = -ctx.g1->y * PLOTSCALE -
					      vec->x1 * rxy - vec->y1 * ryy;
				    xarr[1] = ctx.g1->x * PLOTSCALE +
					      vec->x2 * rxx + vec->y2 * ryx;
				    yarr[1] = -ctx.g1->y * PLOTSCALE -
					      vec->x2 * rxy - vec->y2 * ryy;
				    xarr[2] = ctx.g1->x * PLOTSCALE +
					      vec->x3 * rxx + vec->y3 * ryx;
				    yarr[2] = -ctx.g1->y * PLOTSCALE -
					      vec->x3 * rxy - vec->y3 * ryy;
				    xarr[3] = ctx.g1->x * PLOTSCALE +
					      vec->x4 * rxx + vec->y4 * ryx;
				    yarr[3] = -ctx.g1->y * PLOTSCALE -
					      vec->x4 * rxy - vec->y4 * ryy;
				    plot_polygon(4L, xarr, yarr, 1L);
				    break;

				case 'C':
				    xarr[0] = ctx.g1->x * PLOTSCALE +
					      vec->x1 * rxx + vec->y1 * ryx;
				    yarr[0] = -ctx.g1->y * PLOTSCALE -
					      vec->x1 * rxy - vec->y1 * ryy;
				    xarr[1] = ctx.g1->x * PLOTSCALE +
					      vec->x2 * rxx + vec->y2 * ryx;
				    yarr[1] = -ctx.g1->y * PLOTSCALE -
					      vec->x2 * rxy - vec->y2 * ryy;
				    xarr[2] = P_imax2(labs(xarr[0] - xarr[1]),
						      labs(yarr[0] - yarr[1]));
				    plot_rrellipse((xarr[0] + xarr[1]) / 2.0,
						   (yarr[0] + yarr[1]) / 2.0,
						   xarr[2] / 2.0, xarr[2] / 2.0,
						   0L);
				    break;

				case 'e':
				case 'E':
				    xarr[0] = ctx.g1->x * PLOTSCALE +
					      vec->x1 * rxx + vec->y1 * ryx;
				    yarr[0] = -ctx.g1->y * PLOTSCALE -
					      vec->x1 * rxy - vec->y1 * ryy;
				    xarr[1] = ctx.g1->x * PLOTSCALE +
					      vec->x2 * rxx + vec->y2 * ryx;
				    yarr[1] = -ctx.g1->y * PLOTSCALE -
					      vec->x2 * rxy - vec->y2 * ryy;
				    plot_rrellipse(
					    (xarr[0] + xarr[1]) / 2.0,
					    (yarr[0] + yarr[1]) / 2.0,
					    labs(xarr[0] - xarr[1]) / 2.0,
					    labs(yarr[0] - yarr[1]) / 2.0,
					    (long)(vec->vkind == 'E'));
				    break;

				case 'c':
				    plot_bezier(ctx.g1->x * PLOTSCALE +
							vec->x1 * rxx +
							vec->y1 * ryx,
						-ctx.g1->y * PLOTSCALE -
							vec->x1 * rxy -
							vec->y1 * ryy,
						ctx.g1->x * PLOTSCALE +
							vec->x2 * rxx +
							vec->y2 * ryx,
						-ctx.g1->y * PLOTSCALE -
							vec->x2 * rxy -
							vec->y2 * ryy,
						ctx.g1->x * PLOTSCALE +
							vec->x3 * rxx +
							vec->y3 * ryx,
						-ctx.g1->y * PLOTSCALE -
							vec->x3 * rxy -
							vec->y3 * ryy,
						ctx.g1->x * PLOTSCALE +
							vec->x4 * rxx +
							vec->y4 * ryx,
						-ctx.g1->y * PLOTSCALE -
							vec->x4 * rxy -
							vec->y4 * ryy,
						0L);
				    break;

				case 'r':
				    plot_roundbox(ctx.g1->x * PLOTSCALE +
							  vec->x1 * rxx +
							  vec->y1 * ryx,
						  -ctx.g1->y * PLOTSCALE -
							  vec->x1 * rxy -
							  vec->y1 * ryy,
						  ctx.g1->x * PLOTSCALE +
							  vec->x2 * rxx +
							  vec->y2 * ryx,
						  -ctx.g1->y * PLOTSCALE -
							  vec->x2 * rxy -
							  vec->y2 * ryy,
						  0L, 0L, 0L);
				    break;

				case 't':
				    plottext(vec, &ctx);
				    break;
			    }
			}
		    }
		    else
		    {
			plot_charsize(PLOTSCALE * filegattr[node_font_size].i1,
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
			x2 = ctx.g1->x * PLOTSCALE;
			y2 = -ctx.g1->y * PLOTSCALE;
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
			    ctx.i = getcolor(sl1->s, "GATE");
			    enabled = (ctx.i > 0);
			    if (enabled)
				plot_color(ctx.i);
			}
			else if (enabled)
			{
			    if (strcicmp(name, "LINE") == 0)
			    {
				strcpy(text, sl1->s);
				sscanf(text, "%lg%lg%lg%lg%ln", &rx1, &ry1,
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
				strcpy(text, sl1->s);
				sscanf(text, "%lg%lg%lg%lg%lg%lg%lg%lg%ln",
				       &rx1, &ry1, &rx2, &ry2, &rx3, &ry3, &rx4,
				       &ry4, &ctx.i);
				ctx.i++;
				plot_rbezier(rx1, -ry1, rx2, -ry2, rx3, -ry3,
					     rx4, -ry4, 0L);
			    }
			    else if (strcicmp(name, "ELLIPSE") == 0)
			    {
				strcpy(text, sl1->s);
				sscanf(text, "%lg%lg%lg%lg%ln", &rx1, &ry1,
				       &rx2, &ry2, &ctx.i);
				ctx.i++;
				plot_rrellipse(rx1, -ry1, rx2, -ry2, 0L);
			    }
			    else if (strcicmp(name, "FELLIPSE") == 0)
			    {
				strcpy(text, sl1->s);
				sscanf(text, "%lg%lg%lg%lg%ln", &rx1, &ry1,
				       &rx2, &ry2, &ctx.i);
				ctx.i++;
				plot_rrellipse(rx1, -ry1, rx2, -ry2, 1L);
			    }
			    else if (strcicmp(name, "BOX") == 0)
			    {
				strcpy(text, sl1->s);
				sscanf(text, "%lg%lg%lg%lg%ln", &rx1, &ry1,
				       &rx2, &ry2, &ctx.i);
				ctx.i++;
				plot_rroundbox(rx1, -ry1, rx2, -ry2, 0.0, 0.0,
					       0L);
			    }
			    else if (strcicmp(name, "FILLBOX") == 0)
			    {
				strcpy(text, sl1->s);
				sscanf(text, "%lg%lg%lg%lg%ln", &rx1, &ry1,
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
				plot_selfont(lplotgattr[sigfontnum].i1);
				plot_charsize(
					PLOTSCALE *
						filegattr[gate_font_size].i1 *
						strtol(name, NULL, 10) /
						dft_siz,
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
					   strpart(text, sl1->s, 2,
						   (int)(strlen(sl1->s) - 1L)));
				plot_genstring(x1, -y1, name, sl1->s);
			    }
			}
			sl1 = sl1->next;
		    }
		    plot_color(getcolor("GATE", defcolor));
		    strlist_empty(&sl2);
		}
		x1 = ctx.g1->x;
		y1 = ctx.g1->y;
		setmark(&ctx.g1->temp, DRAWN, true);
	    }
	} while (ctx.g1 != NULL);
	if (filegattr[shownums].b)
	{
	    plot_color(getcolor("NODE", "GATE"));
	    plot_selfont(1L);
	    plot_charsize(PLOTSCALE * filegattr[node_font_size].i1, com_den,
			  1L);
	    plot_charorient(0.0, false);
	    do
	    {
		d = LONG_MAX;
		ctx.g1 = NULL;
		g = act->gbase[act->curpage - 1];
		while (g != NULL)
		{
		    if (!((long)g->temp & NUMSDRAWN))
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
		    numpins = k->numpins;
		    for (ctx.i = 0; ctx.i < numpins; ctx.i++)
			plot_rightstring(
				ctx.g1->pinpos[ctx.i].x * PLOTSCALE - 2L,
				-ctx.g1->pinpos[ctx.i].y * PLOTSCALE -
					(PLOTSCALE + 1) * 2L / 3,
				nodename(text, (long)ctx.g1->pin[ctx.i]->temp,
					 &ctx));
		    x1 = ctx.g1->x;
		    y1 = ctx.g1->y;
		    setmark(&ctx.g1->temp, NUMSDRAWN, true);
		}
	    } while (ctx.g1 != NULL);
	}
	if (!act->textinvisible)
	{
	    plot_color(getcolor("SIGNAL", "GATE"));
	    plot_selfont(lplotgattr[sigfontnum].i1);
	    plot_charsize(PLOTSCALE * filegattr[signal_font_size].i1, com_den,
			  2L);
	    plot_charorient(0.0, false);
	    do
	    {
		d = LONG_MAX;
		ctx.g1 = NULL;
		g = act->gbase[act->curpage - 1];
		while (g != NULL)
		{
		    if (!((long)g->temp & NAMEDRAWN))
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
		    munchlabel(name, outer);
		    if (((ctx.g1->kind->flags & NRIGHT) != 0) ==
			(ctx.g1->rot == 0))
			plot_genstring(ctx.g1->x * PLOTSCALE - sig_ofs,
				       -ctx.g1->y * PLOTSCALE, "cl", name);
		    else
			plot_genstring(ctx.g1->x * PLOTSCALE + sig_ofs,
				       -ctx.g1->y * PLOTSCALE, "cr", name);
		    x1 = ctx.g1->x;
		    y1 = ctx.g1->y;
		    setmark(&ctx.g1->temp, NAMEDRAWN, true);
		}
	    } while (ctx.g1 != NULL);
	}
	plot_color(getcolor("WIRE", defcolor));
	do
	{
	    d = LONG_MAX;
	    hw1 = NULL;
	    vw1 = NULL;
	    horiz = false;
	    hw = act->hwbase[act->curpage - 1];
	    while (hw != NULL)
	    {
		if (!((long)hw->temp & DRAWN))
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
		if (!((long)vw->temp & DRAWN))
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
		    plot_move(hw1->x2 * PLOTSCALE, -hw1->y * PLOTSCALE);
		    plot_draw(hw1->x1 * PLOTSCALE, -hw1->y * PLOTSCALE);
		    x1 = hw1->x1;
		}
		else
		{
		    plot_move(hw1->x1 * PLOTSCALE, -hw1->y * PLOTSCALE);
		    plot_draw(hw1->x2 * PLOTSCALE, -hw1->y * PLOTSCALE);
		    x1 = hw1->x2;
		}
		y1 = hw1->y;
		setmark(&hw1->temp, DRAWN, true);
	    }
	    else if (vw1 != NULL)
	    {
		if (swap)
		{
		    plot_move(vw1->x * PLOTSCALE, -vw1->y2 * PLOTSCALE);
		    plot_draw(vw1->x * PLOTSCALE, -vw1->y1 * PLOTSCALE);
		    y1 = vw1->y1;
		}
		else
		{
		    plot_move(vw1->x * PLOTSCALE, -vw1->y1 * PLOTSCALE);
		    plot_draw(vw1->x * PLOTSCALE, -vw1->y2 * PLOTSCALE);
		    x1 = vw1->x;
		    y1 = vw1->y2;
		}
		x1 = vw1->x;
		setmark(&vw1->temp, DRAWN, true);
	    }
	} while (hw1 != NULL || vw1 != NULL);
	if (!filegattr[sdotsize].blnk)
	{
	    plot_color(getcolor("SOLDER", "WIRE"));
	    soldersize = filegattr[sdotsize].r;
	    do
	    {
		d = LONG_MAX;
		s1 = NULL;
		s = ctx.mysbase;
		while (s != NULL)
		{
		    if (!((long)s->temp & DRAWN))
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
		    if (outer->quality == 2)
			plot_rellipse(s1->x * PLOTSCALE, -s1->y * PLOTSCALE,
				      soldersize, soldersize, 1L);
		    else
			plot_rellipse(s1->x * PLOTSCALE, -s1->y * PLOTSCALE,
				      soldersize, soldersize, 0L);
		    x1 = s1->x;
		    y1 = s1->y;
		    setmark(&s1->temp, DRAWN, true);
		}
	    } while (s1 != NULL);
	}
	if (!act->textinvisible)
	{
	    plot_color(getcolor("DASHBOX", "LABELTEXT"));
	    plot_linestyle(filegattr[box_style].i1);
	    b = act->bbase[act->curpage - 1];
	    while (b != NULL)
	    {
		plot_move(b->x1 * PLOTSCALE, -b->y1 * PLOTSCALE);
		plot_draw(b->x2 * PLOTSCALE, -b->y1 * PLOTSCALE);
		plot_draw(b->x2 * PLOTSCALE, -b->y2 * PLOTSCALE);
		plot_draw(b->x1 * PLOTSCALE, -b->y2 * PLOTSCALE);
		plot_draw(b->x1 * PLOTSCALE, -b->y1 * PLOTSCALE);
		x1 = b->x1;
		y1 = b->y1;
		setmark(&b->temp, DRAWN, true);
		b = b->next;
	    }
	    plot_linestyle(0L);
	    plot_color(getcolor("LABELTEXT", "DASHBOX"));
	    plot_selfont(lplotgattr[fontnum].i1);
	    plot_charsize(PLOTSCALE * filegattr[label_font_size].i1, com_den,
			  3L);
	    plot_charorient(0.0, false);
	    l = act->lbase[act->curpage - 1];
	    while (l != NULL)
	    {
		if (*l->name != '\0')
		{
		    strcpy(st, l->name);
		    ch = 'L';
		    if (strlen(st) >= 2 && *outer->prefstr != '\0' &&
			st[0] == outer->prefstr[0] &&
			(st[1] == 'r' || st[1] == 'c' || st[1] == 'l' ||
			 st[1] == 'R' || st[1] == 'C' || st[1] == 'L'))
		    {
			ch = toupper(st[1]);
			strcpy(st, st + 2);
		    }
		    munchlabel(st, outer);
		    switch (ch)
		    {
			case 'L':
			    plot_genstring(l->x * PLOTSCALE, -l->y * PLOTSCALE,
					   "cl", st);
			    break;

			case 'C':
			    plot_genstring(l->x * PLOTSCALE, -l->y * PLOTSCALE,
					   "cc", st);
			    break;

			case 'R':
			    plot_genstring(l->x * PLOTSCALE, -l->y * PLOTSCALE,
					   "cr", st);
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
    finish(outer);
}

/*
 *---------------------------------------------------------------------
 * zoompoint --
 *
 *	Find the circuit grid point nearest to the pen, and where that
 *	point is on the screen.
 *---------------------------------------------------------------------
 */

static void
zoompoint(long *gridx, long *gridy, long *scrnx, long *scrny)
{
    long x, y;

    plot_unxform(lp_gg->t.x, m_down - lp_gg->t.y, &x, &y);
    *gridx = (long)floor((double)x / PLOTSCALE + 0.5);
    *gridy = (long)floor((double)y / PLOTSCALE + 0.5);
    plot_xform(*gridx * PLOTSCALE, *gridy * PLOTSCALE, scrnx, scrny);
    *scrny = m_down - *scrny;
}


/*
 *---------------------------------------------------------------------
 * zoomincommand --
 *
 *	Drag out a rectangle on the plot, snapped to the circuit grid, and
 *	set the printing markers to it.
 *---------------------------------------------------------------------
 */

static void
zoomincommand(struct Log_lplot_proc_ctx *ctx, boolean *lrefrflag)
{
    long x1, y1, xx1, yy1, x2, y2, xx2, yy2;
    log_action *act;

    m_colormode((long)m_xor);
    act = lp_gg;
    zoompoint(&x1, &y1, &xx1, &yy1);
    if (yy1 <= ctx->baseline)
    {
	do
	{
	    zoompoint(&x2, &y2, &xx2, &yy2);
	    if (yy2 <= ctx->baseline)
	    {
		m_color((long)(act->color.marker));
		m_drawrect(xx1, yy1, xx2, yy2);
	    }
	    do
	    {
		(*act->hook.pass)();
		(*act->hook.pen)();
	    } while (!(act->t.moving || m_pollkbd()));
	    if (yy2 <= ctx->baseline)
	    {
		m_color((long)(act->color.marker));
		m_drawrect(xx1, yy1, xx2, yy2);
	    }
	} while (act->t.depressed && !m_pollkbd());
	if (!m_pollkbd() && x1 != x2 && y1 != y2 && yy2 <= ctx->baseline)
	{
	    sortints(&x1, &x2);
	    sortints(&y1, &y2);
	    act->markerx1 = x1;
	    act->markery1 = -y2;
	    act->markerx2 = x2;
	    act->markery2 = -y1;
	    act->markers = true;
	    *lrefrflag = true;
	}
    }
    if (m_inkeyn() == EXEC)
	m_inkey();
    m_colormode((long)m_normal);
}


/*
 *---------------------------------------------------------------------
 * refrscreen --
 *---------------------------------------------------------------------
 */

static void
refrscreen(struct Log_lplot_proc_ctx *ctx)
{
    m_nocursor();
    (*lp_gg->hook.remcursor)();
    plotfile(lplot_screen, ctx);
    m_noclip();
    m_color((long)lp_gg->color.menuword);
    drawstr2((long)quit1pos, (long)ctx->menuy1, "QUIT");
    drawstr2((long)configpos, (long)ctx->menuy1, "Config");
    drawstr2(optionspos, (long)ctx->menuy1, "Options");
    drawstr2(zoomoutpos, (long)ctx->menuy1, "Zoom out");
    drawstr2((long)quit2pos, (long)ctx->menuy1, "QUIT");
    refrplot(false, ctx);
    refrfile(false, ctx);
}


/*
 *---------------------------------------------------------------------
 * doplotfile --
 *---------------------------------------------------------------------
 */

static void
doplotfile(struct Log_lplot_proc_ctx *outer)
{
    boolean lrefrflag;
    boolean exitflag;
    char ch;
    log_action *act;

    act = lp_gg;
    lrefrflag = true;
    exitflag = false;
    do
    {
	if (lrefrflag)
	    refrscreen(outer);
	lrefrflag = false;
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
			lrefrflag = true;
		    }
		}
	    }
	    else
		zoomincommand(outer, &lrefrflag);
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
		lrefrflag = true;
		break;

	    case 'o':
	    case 'O':
		configfile();
		lrefrflag = true;
		break;

	    case 'f':
	    case 'F':
		refrfile(true, outer);
		plotfile(lplot_file, outer);
		refrfile(false, outer);
		break;

	    case 'P':
		refrplot(true, outer);
		plotfile(lplot_plotter, outer);
		refrplot(false, outer);
		break;

	    case ' ':
	    case 250:
	    case 251:
		lrefrflag = true;
		break;
	}
    } while (!exitflag);
} /*doplotfile*/

#undef PLOTSCALE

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
	strcpy(name, lp_gg->signaltab[hn->sig - 1].name);
	if (!nedesc.casesens)
	    strupper(name, name);
	l1 = strlist_append(&nedesc.symtab, name);
	ne_makerealvar(l1, &ctx->sigs[i]);
	i++;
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
    for (i = 0; i < numuvars; i++)
    {
	sprintf(name, "%c", (char)('A' + i));
	if (strlist_find(nedesc.symtab, name) == NULL)
	{
	    l1 = strlist_append(&nedesc.symtab, name);
	    ne_makerealvar(l1, &ctx->vars[i]);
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
neerror(char *Result, ne_errorkind err)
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
whicherror(void)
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
printnex(char *Result, ne_nexrec *nex)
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
    char msg[256], msg2[256];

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
	for (i = 0; i < numuvars; i++)
	{
	    TRY(try7);
		ctx->vars[i] = ne_revalexpr(varsgattr[uservar1 + i].c, &nedesc);
	    RECOVER(try7);
		sprintf(msg2, "%s while computing %c",
			neerror(msg, (ne_errorkind)nedesc.error),
			(char)('A' + i));
		(*lp_gg->hook.message)(msg2);
		nogood = true;
		if (P_escapecode == -20)
		    goto _Ltry6;
	    ENDTRY(try7);
	}
	if (*datagattr[x_func].c == '\0')
	{
	    (*lp_gg->hook.message)("No X-axis function to plot");
	    nofuncs = true;
	}
	if (*datagattr[y_func].c == '\0')
	{
	    (*lp_gg->hook.message)("No Y-axis function to plot");
	    nofuncs = true;
	}
	if (!nofuncs)
	{
	    ne_compile(datagattr[x_func].c, &xnex, &nedesc);
	    ne_compile(datagattr[y_func].c, &ynex, &nedesc);
	    ne_constantlist(&xnex, &nedesc, ctx->constants);
	    ne_constantlist(&ynex, &nedesc, ctx->constants);
	    if ((ne_opkind)xnex->op == ne_error)
	    {
		sprintf(msg2, "%s in X-axis function",
			neerror(msg, (ne_errorkind)xnex->err));
		(*lp_gg->hook.message)(msg2);
		nogood = true;
	    }
	    else if (xnex->op == ne_ic || xnex->op == ne_rc)
	    {
		sprintf(msg2, "X-axis function is constant: %s",
			printnex(msg, xnex));
		(*lp_gg->hook.message)(msg2);
		nogood = true;
	    }
	    if ((ne_opkind)ynex->op == ne_error)
	    {
		sprintf(msg2, "%s in Y-axis function",
			neerror(msg, (ne_errorkind)ynex->err));
		(*lp_gg->hook.message)(msg2);
		nogood = true;
	    }
	    else if (ynex->op == ne_ic || ynex->op == ne_rc)
	    {
		sprintf(msg2, "Y-axis function is constant: %s",
			printnex(msg, ynex));
		(*lp_gg->hook.message)(msg2);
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
	    for (i = 0; i < ctx->numsigs; i++)
		ctx->sigs[i] = na_srtor(ht->val[i]);
	    TRY(try8);
		xval = ne_revaluate(xnex, &nedesc);
		TRY(try9);
		    yval = ne_revaluate(ynex, &nedesc);
		    ctx->xvec[p] = xval;
		    ctx->yvec[p] = yval;
		    p++;
		RECOVER(try9);
		    if (P_escapecode == -20)
			goto _Ltry8;
		    yerr |= 1L << whicherror();
		ENDTRY(try9);
	    RECOVER2(try8, _Ltry8);
		if (P_escapecode == -20)
		    goto _Ltry6;
		xerr |= 1L << whicherror();
	    ENDTRY(try8);
	    ht = ht->next;
	}
	for (err = ne_noerror; (long)err <= (long)ne_undef;
	     err = (ne_errorkind)((long)err + 1))
	{
	    if (((1L << err) & xerr) != 0)
	    {
		sprintf(msg2, "%s while computing X-axis", neerror(msg, err));
		(*lp_gg->hook.message)(msg2);
	    }
	    if (((1L << err) & yerr) != 0)
	    {
		sprintf(msg2, "%s while computing Y-axis", neerror(msg, err));
		(*lp_gg->hook.message)(msg2);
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
	    sprintf(msg, "Error %ld while computing data", i);
	    (*lp_gg->hook.message)(msg);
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
    if (datagattr[n].nv == 1)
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
    struct Log_lplot_proc_ctx *lplot = ctx->outer;
    double stupid;
    long x1, y1, x2, y2, i;
    char text[17], text2[17];
    log_gattrrec *gattr;
    double mintmp, maxtmp, inttmp;

    initplotter(device, lplot);
    initsymtab(ctx);
    computedata(ctx);
    if (ctx->finalsize != 0)
    {
	mam_setup_generic();
	plot_getwindow(&x1, &y1, &x2, &y2);
	setwindow(x1, y1, x2, y2, lplot);
	i = datagattr[biglabels].nv;
	if (i == 2 || i == 1 && lplot->plotdev == lplot_screen)
	{
	    stupid = mam_defcharsize;
	    stupid *= 3;
	    stupid /= 2;
	    mam_axissize(stupid);
	    mam_labelsize(stupid);
	}
	mam_init_generic();
	mam_color(getcolor("SCOPE", defcolor));
	if (datagattr[x_min].blnk || datagattr[x_max].blnk)
	    mam_scale_generic((long)XAXIS, &ctx->xvec, ctx->finalsize);
	else
	    mam_range((long)XAXIS, datagattr[x_min].r, datagattr[x_max].r);
	if (datagattr[y_min].blnk || datagattr[y_max].blnk)
	    mam_scale_generic((long)YAXIS, &ctx->yvec, ctx->finalsize);
	else
	    mam_range((long)YAXIS, datagattr[y_min].r, datagattr[y_max].r);
	mam_axis(datagattr[x_label].c, datagattr[x_units].c,
		 isitlog(text, (long)x_scale), datagattr[y_label].c,
		 datagattr[y_units].c, isitlog(text2, (long)y_scale));
	mam_getrange((long)XAXIS, &mintmp, &maxtmp, &inttmp);
	mam_getrange((long)YAXIS, &mintmp, &maxtmp, &inttmp);
	gattr = &datagattr[datastyle];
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
	gattr = &datagattr[datasymbol];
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
	if (*datagattr[titlestring].c != '\0')
	    mam_title(datagattr[titlestring].c);
	mam_close_generic();
	disposedata(ctx);
    }
    disposesymtab(ctx);
    finish(lplot);
}

/*
 *---------------------------------------------------------------------
 * zoomincommand_ --
 *---------------------------------------------------------------------
 */

static void
zoomincommand_(void)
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
    datagattr[x_min].blnk = true;
    datagattr[x_max].blnk = true;
    datagattr[y_min].blnk = true;
    datagattr[y_max].blnk = true;
    ctx->lrefrflag = true;
}

/*
 *---------------------------------------------------------------------
 * refrdatascreen --
 *---------------------------------------------------------------------
 */

static void
refrdatascreen(struct doplotdata_ctx *ctx)
{
    struct Log_lplot_proc_ctx *lplot = ctx->outer;
    m_nocursor();
    (*lp_gg->hook.remcursor)();
    plotdata(lplot_screen, ctx);
    m_noclip();
    m_color((long)lp_gg->color.menuword);
    drawstr2((long)quit1pos, (long)lplot->menuy1, "QUIT");
    drawstr2((long)configpos, (long)lplot->menuy1, "Config");
    drawstr2(optionspos, (long)lplot->menuy1, "Options");
    drawstr2(varspos, (long)lplot->menuy1, "Variables");
    drawstr2(zoomoutpos, (long)lplot->menuy1, "Zoom out");
    drawstr2((long)quit2pos, (long)lplot->menuy1, "QUIT");
    refrplot(false, lplot);
    refrfile(false, lplot);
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
    strcpy(xfun, datagattr[x_func].c);
    if (*xfunc != '\0' && strcmp(xfunc, xfun))
    {
	strcpy(datagattr[x_func].c, xfunc);
	datagattr[x_func].blnk = false;
	datagattr[x_min].blnk = true;
	datagattr[x_max].blnk = true;
	changexfunc();
    }
    strcpy(yfun, datagattr[y_func].c);
    if (*yfunc != '\0' && strcmp(yfunc, yfun))
    {
	strcpy(datagattr[y_func].c, yfunc);
	datagattr[y_func].blnk = false;
	datagattr[y_min].blnk = true;
	datagattr[y_max].blnk = true;
	changeyfunc();
    }
    ctx.lrefrflag = true;
    exitflag = false;
    do
    {
	if (ctx.lrefrflag)
	    refrdatascreen(&ctx);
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
		zoomincommand_();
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
setupcomplete(void)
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
    char msg[256];

    strcpy(args, args_);
    ctx->plotdev = lplot_nodev;
    if (setupcomplete())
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
		sprintf(msg, "LPLOT crashed with %ld/%ld", esc, ior);
		(*act->hook.message)(msg);
	    }
	ENDTRY(try10);
	return;
    }
    (*lp_gg->hook.beginerror)();
    printf("LPLOT:  Parameters are not yet defined\n");
    (*lp_gg->hook.enderror)();
    (*lp_gg->hook.redrawscreen)();
}

/*
 *---------------------------------------------------------------------
 * getpenname --
 *---------------------------------------------------------------------
 */

static na_strlist *
getpenname(char *args, na_strlist **l1)
{
    char word[256], buf[256];
    long i;
    log_action *act;
    char msg[256];

    act = lp_gg;
    (*act->hook.getword)(args, word);
    *l1 = strlist_find(pencolors, word);
    if (*l1 != NULL)
	return *l1;
    else
    {
	*l1 = strlist_find(colors, word);
	if (*l1 != NULL)
	    return ((na_strlist *)(*l1)->value);
	else
	{
	    strcpy(buf, word);
	    (*act->hook.getint)(buf, &i, -1L);
	    if (i <= 0)
	    {
		if (*word != '\0')
		{
		    sprintf(msg, "LPLOT: Can't understand pen name %s", buf);
		    (*act->hook.message)(msg);
		}
		return NULL;
	    }
	    else
	    {
		sprintf(msg, "%ld", i);
		*l1 = strlist_add(&pencolors, msg);
		(*l1)->value = (na_long)i;
		return *l1;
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
getintattr(log_gattrrec *ga, char *args)
{
    long i;

    (*lp_gg->hook.getint)(args, &i, LONG_MAX);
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
parsecommand(char *cmd_, char *args_)
{
    char args[256];
    na_strlist *l1;
    char cmd[256], buf[256];
    na_strlist *l2;
    long i;
    log_action *act;
    log_gattrrec *gattr;
    char msg[256];
    double lw;

    strcpy(cmd, cmd_);
    strcpy(args, args_);
    act = lp_gg;
    if (!strcmp(cmd, "PENCOLOR"))
    {
	(*act->hook.getword)(args, buf);
	if (*buf != '\0')
	{
	    (*act->hook.getint)(args, &i, -1L);
	    if (i != -1)
	    {
		l1 = strlist_add(&pencolors, buf);
		l1->value = (na_long)i;
	    }
	}
    }
    else if (!strcmp(cmd, "FILE"))
    {
	(*act->hook.getword)(args, buf);
	newci_fixfname(buf, "ps", "");
	gattr = &lplotgattr[psfilename];
	if (strcmp(buf, gattr->c))
	    strcpy(gattr->c, buf);
	sprintf(msg, "LPLOT:  plotting to %s", buf);
	(*act->hook.message)(msg);
    }
    else if (!strcmp(cmd, "COLOR"))
    {
	(*act->hook.getword)(args, buf);
	if (*buf != '\0')
	{
	    l2 = getpenname(args, &l1);
	    if (l2 != NULL)
	    {
		l1 = strlist_add(&colors, buf);
		l1->value = (void *)l2;
	    }
	}
    }
    else if (!strcmp(cmd, "PENS"))
    {
	l1 = pencolors;
	while (l1 != NULL)
	{
	    if (!isdigit(l1->s[0]))
	    {
		sprintf(msg, "Pen color %s = %ld", l1->s, (long)l1->value);
		(*act->hook.message)(msg);
	    }
	    l1 = l1->next;
	}
    }
    else if (!strcmp(cmd, "COLORS"))
    {
	l1 = colors;
	while (l1 != NULL)
	{
	    l2 = (na_strlist *)l1->value;
	    sprintf(msg, "Color %s = %s", l1->s, l2->s);
	    (*act->hook.message)(msg);
	    l1 = l1->next;
	}
    }
    else if (!strcmp(cmd, "FONT"))
	plot_fontfile(args);
    else if (!strcmp(cmd, "PSFILE"))
	strcpy(lplotgattr[psfilename].c, args);
    else if (!strcmp(cmd, "HEADER"))
	plot_headerfile(args, false);
    else if (!strcmp(cmd, "PLOTTER"))
	getintattr(&lplotgattr[plotaddr], args);
    else if (!strcmp(cmd, "LABELFONT"))
	getintattr(&lplotgattr[fontnum], args);
    else if (!strcmp(cmd, "SIGFONT"))
	getintattr(&lplotgattr[sigfontnum], args);
    else if (!strcmp(cmd, "SIZE"))
    {
	(*act->hook.getword)(args, buf);
	if (strlen(buf) == 1)
	    strcpy(lplotgattr[sizecode].c, buf);
	else
	    strcpy(lplotgattr[sizecode].c, autosize);
    }
    else if (!strcmp(cmd, "CONFIG"))
	configlplot();
    else if (!strcmp(cmd, "NODOTS"))
    {
	do
	{
	    (*act->hook.getword)(args, buf);
	    if (*buf != '\0')
		l1 = strlist_add(&nosoldergates, buf);
	} while (*buf != '\0');
    }
    else if (!strcmp(cmd, "DOTS"))
    {
	do
	{
	    (*act->hook.getword)(args, buf);
	    if (*buf != '\0')
		strlist_remove(&nosoldergates, buf);
	} while (*buf != '\0');
    }
    else if (!strcmp(cmd, "INVISIBLE"))
    {
	do
	{
	    (*act->hook.getword)(args, buf);
	    if (*buf != '\0')
		l1 = strlist_add(&noplotgates, buf);
	} while (*buf != '\0');
    }
    else if (!strcmp(cmd, "VISIBLE"))
    {
	do
	{
	    (*act->hook.getword)(args, buf);
	    if (*buf != '\0')
		strlist_remove(&noplotgates, buf);
	} while (*buf != '\0');
    }
    else if (!strcmp(cmd, "LABELFONTSIZE"))
    {
	getintattr(&filegattr[label_font_size], args);
    }
    else if (!strcmp(cmd, "SIGNALFONTSIZE"))
    {
	getintattr(&filegattr[signal_font_size], args);
    }
    else if (!strcmp(cmd, "GATEFONTSIZE"))
    {
	getintattr(&filegattr[gate_font_size], args);
    }
    else if (!strcmp(cmd, "NODEFONTSIZE"))
    {
	getintattr(&filegattr[node_font_size], args);
    }
    else if (!strcmp(cmd, "BORDERSTYLE"))
    {
	getintattr(&filegattr[border_style], args);
    }
    else if (!strcmp(cmd, "BOXSTYLE"))
    {
	getintattr(&filegattr[box_style], args);
    }
    else if (!strcmp(cmd, "LINEWIDTH"))
    {
	lw = filegattr[ps_line_width].r;
	plot_linewidth(lw);
    }
    else if (!strcmp(cmd, "GATETEXTLIMIT"))
    {
	getintattr(&filegattr[gate_text_limit], args);
    }
    else
    {
	sprintf(msg, "LPLOT:  Can't understand command %s", cmd);
	(*act->hook.message)(msg);
    }
    (*act->hook.clearfunc)();
}


/*
 *---------------------------------------------------------------------
 * status_lplot --
 *---------------------------------------------------------------------
 */

static void
status_lplot(void)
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
init_lplot(void)
{
    log_action *act;
    char text[26];

    act = lp_gg;
    colors = NULL;
    pencolors = NULL;
    noplotgates = NULL;
    nosoldergates = NULL;
    strlist_init(&lplotlbl);
    strlist_append(&lplotlbl, "LOG Plotting Tool");
    strlist_append(&lplotlbl, "");
    sprintf(text, "C%s:Paper size:", autosize);
    strlist_append(&lplotlbl, text);
    strlist_append(&lplotlbl, "I:Font number for labels:");
    strlist_append(&lplotlbl, "I:Font number for signal names:");
    strlist_append(&lplotlbl, "1OC$:Prefix character for labels:");
    strlist_append(&lplotlbl, "");
    strlist_append(&lplotlbl,
		   "2V(automatic),Portrait,Landscape:Orientation (screen):");
    strlist_append(&lplotlbl,
		   "V(automatic),Portrait,Landscape:Orientation (plotter):");
    strlist_append(&lplotlbl, "2VLow,Normal,High:Plot quality:");
    strlist_append(&lplotlbl, "1VNo,Screen only,Yes:Display plotting border?");
    strlist_append(&lplotlbl, "BY:Clip to plotting border?");
    strlist_append(&lplotlbl, "");
    strlist_append(&lplotlbl, "I:Plotter HP-IB address:");
    strlist_append(&lplotlbl, "");
    strlist_append(&lplotlbl, "VPostScript,HPGL,FF:Output file type:");
    strlist_append(&lplotlbl,
		   "PostScript;C/tmp/*.ps | lpr  *:Output file name:");
    strlist_append(&lplotlbl, "HPGL;Clplot.hpgl:Output file name:");
    strlist_append(&lplotlbl, "FF;Clplot.ff:Output file name:");
    (*act->hook.parselabel)(&lplotlbl, &lplotnumattrs, &lplotkattr);
    (*act->hook.newattrs)(&lplotgattr, lplotnumattrs, lplotkattr);
    strlist_init(&filelbl);
    strlist_append(&filelbl, "LOG Circuit Plotting Options");
    strlist_append(&filelbl, "");
    strlist_append(&filelbl, "1OR1:Solder dot size:");
    strlist_append(&filelbl, "");
    strlist_append(&filelbl, "BN:Show node names?");
    strlist_append(&filelbl, "");
    strlist_append(&filelbl, "I16:Label font size");
    strlist_append(&filelbl, "I18:Signal font size");
    strlist_append(&filelbl, "I12:Gate font size");
    strlist_append(&filelbl, "I8:Node font size");
    strlist_append(&filelbl, "I1:Border line style");
    strlist_append(&filelbl, "I2:Box line style");
    strlist_append(&filelbl, "R7.0:Line width");
    strlist_append(&filelbl, "I60:Gate text limit");

    (*act->hook.parselabel)(&filelbl, &filenumattrs, &filekattr);
    (*act->hook.newattrs)(&filegattr, filenumattrs, filekattr);
    strlist_init(&datalbl);
    strlist_append(&datalbl, "LOG Data Plotting Options");
    strlist_append(&datalbl, "");
    strlist_append(&datalbl, "C:Y-axis function:");
    strlist_append(&datalbl, "C:  Label:");
    strlist_append(&datalbl, "C:  Units:");
    strlist_append(&datalbl, "VLinear,Logarithmic:  Type of scale:");
    strlist_append(&datalbl, "R:  Minimum value:");
    strlist_append(&datalbl, "R:  Maximum value:");
    strlist_append(&datalbl, "");
    strlist_append(&datalbl, "C:X-axis function:");
    strlist_append(&datalbl, "C:  Label:");
    strlist_append(&datalbl, "C:  Units:");
    strlist_append(&datalbl, "VLinear,Logarithmic:  Type of scale:");
    strlist_append(&datalbl, "R:  Minimum value:");
    strlist_append(&datalbl, "R:  Maximum value:");
    strlist_append(&datalbl, "");
    strlist_append(&datalbl, "C:Title string:");
    strlist_append(&datalbl,
		   "1VNone,Solid,Dashes,Dot-Dash,Dots:Data line style:");
    strlist_append(&datalbl, "VNone,Stars,Squares,Solid squares,Circles,Solid "
			     "circles,Triangles:Data point symbol:");
    strlist_append(&datalbl,
		   "1VNo,Screen only,Yes:Display extra-large labels?");
    (*act->hook.parselabel)(&datalbl, &datanumattrs, &datakattr);
    (*act->hook.newattrs)(&datagattr, datanumattrs, datakattr);
    strlist_init(&varslbl);
    strlist_append(&varslbl, "LOG User Variables");
    strlist_append(&varslbl, "");
    strlist_append(&varslbl, "C0:Variable A:");
    strlist_append(&varslbl, "C0:Variable B:");
    strlist_append(&varslbl, "C0:Variable C:");
    strlist_append(&varslbl, "C0:Variable D:");
    strlist_append(&varslbl, "C0:Variable E:");
    strlist_append(&varslbl, "C0:Variable F:");
    (*act->hook.parselabel)(&varslbl, &varsnumattrs, &varskattr);
    (*act->hook.newattrs)(&varsgattr, varsnumattrs, varskattr);
}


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
 * Log_lplot_proc --
 *---------------------------------------------------------------------
 */

void
Log_lplot_proc(log_action *lact)
{
    struct Log_lplot_proc_ctx ctx;
    char buf[256];
    char text[33];
    char text2[44];


    ctx.outf = NULL;
    sprintf(text2, "LPLOT got %s", actionname(text, lact->action));
    (*lact->hook.trace)(text2);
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
	    init_lplot();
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
		parsecommand(buf, lact->funcarg);
	    }
	    break;

	case act_cnf:
	    parsecommand(lact->func, lact->funcarg);
	    break;

	case act_status:
	    status_lplot();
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
