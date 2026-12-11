/* Output from p2c, the Pascal-to-C translator */
/* From input file "plot.text" */


/* Chipmunk plotting library.  David Gillespie  12/27/85 */

/*caged_date='I{ Last edit by $U on $X (To add things for lplot) $]'*/
/* Last edit by dave on Mar 5, 1989 9:06 pm (To add things for lplot) */
/* Last edit by dave on Jan 6, 1989 11:14 pm (To add things for lplot) */
/* Last edit by dave on Nov 27, 1988 6:46 pm (To add things for lplot) */
/* Last edit by dave on Aug 9, 1988 4:54 am (To add things for lplot) */
/* Last edit by dave on Aug 5, 1988 5:15 pm (To add things for lplot) */
/* Last edit by dave on Feb 29, 1988 11:50 pm (To make imports internal) */
/* Last edit by dave on Dec 9, 1987 6:11 am (To make imports internal) */
/* Last edit by dave on Nov 8, 1987 9:29 am (To make imports internal) */
/* Last edit by dave on Oct 21, 1987 5:28 pm (To add this line) */
/* Last edit by maryann on Dec 11, 1986 11:16 pm (To add this line) */
/* Last edit by dave on Nov 15, 1986 2:04 am (To add this line) */
/* Last edit by dave on Nov 5, 1986 12:23 pm (To add this line) */


/*$debug${*/

extern char *GetChipmunkPath(char *ev, char *deft);

#ifndef CHIPLIB
#define CHIPLIB "/usr/chipmunk/lib"
#endif

#ifndef PSLIB
#define PSLIB CHIPLIB
#endif

#ifndef FONTLIB
#define FONTLIB CHIPLIB
#endif


#include <stdint.h>
#include <p2c/p2c.h>


#include <p2c/plot.h>

/* Global variables declared in plot.h */
plot_fontrec *plot_fontbase;
plot_namerec *plot_namebase;
long plot_lastchar, plot_bx1, plot_bx2, plot_by1, plot_by2;
long plot_screenpen[plot_numscreenpens];


#ifndef GENERAL_1_H
#include <p2c/general_1.h>
#endif

#ifndef GENERAL_2_H
#include <p2c/general_2.h>
#endif

#ifndef HPIB_2_H
#include <p2c/hpib_2.h>
#endif

/*file support*/

#ifndef FS_H
#include <p2c/fs.h>
#endif

#ifndef NEWCI_H
#include <p2c/newci.h>
#endif

/*graphics,*/

#ifndef MYLIB_H
#include <p2c/mylib.h>
#endif


#define scale_ 200

#define pi 3.14159265

#define unitspcm 402
#define qualvel 10

#define ps_scale 10

#define ps_fudge (ps_scale * 30)
#define ps_maxx (ps_scale * 791)
#define ps_maxy (ps_scale * 611)

#define ff_scale 10


typedef int32_t int32;


typedef char pac8[8];


typedef enum
{
    out_normal,
    out_hpgl,
    out_ps,
    out_ff
} outmodekind;

typedef struct point
{
    unsigned circ : 1;
    signed int px : 7;
    unsigned drw : 1;
    signed int py : 7;
} point;

typedef point ptarr[1000000L];

typedef struct chardesc
{
    char xleft, xright;
    uchar width;
    char ybase;
    uchar reserved, numpts;
    ptarr v;
} chardesc;

typedef chardesc *indexarr[1000000L];

typedef union swap2
{
    short ival;
    unsigned char c[2];
} swap2;

typedef union swap4
{
    int32 ival;
    unsigned char c[4];
} swap4;


/*
 *---------------------------------------------------------------------
 * getshortsw --
 *---------------------------------------------------------------------
 */

static short
getshortsw(char *c)
{
    swap2 s;

    if (bigendian)
    {
	s.c[1] = c[1];
	s.c[0] = c[0];
    }
    else
    {
	s.c[0] = c[1];
	s.c[1] = c[0];
    }

    return s.ival;
}

/*
 *---------------------------------------------------------------------
 * getintsw --
 *---------------------------------------------------------------------
 */

static long
getintsw(char *c)
{
    swap4 s;

    if (bigendian)
    {
	s.c[0] = c[0];
	s.c[1] = c[1];
	s.c[2] = c[2];
	s.c[3] = c[3];
    }
    else
    {
	s.c[0] = c[3];
	s.c[1] = c[2];
	s.c[2] = c[1];
	s.c[3] = c[0];
    }

    return (long)s.ival;
}


static short w1x, w1y, w2x, w2y, pp1x, pp1y, pp2x, pp2y, p1x, p1y, p2x, p2y,
	pltc, pltcolr, pltpat, plotter;
static long csnum, csden, csn, csnxx, csnxy, csnyx, csnyy, sbo, spo, sod, csns,
	csnc, csah, csav, csad, csd, csdsc, cssc, cscsc, orgx, orgy, pltx, plty,
	xpos, ypos, sc;
static long b1x, b1y, b2x, b2y;
static double csth;
static boolean quality, fast, rotate, fancy, pendn, spendn, hasellipse;
static char prefchar[11], ctrlchars[11], ctrllchars[11];
static outmodekind outmode;

static long ps_curx, ps_cury, ps_curstyle, ps_veccount;
static boolean ps_flag, ps_needinit;
static char *ff_title;

static _PROCEDURE proc;
static plot_devrec rec;

static chardesc **ix;
static plot_fontrec *curft;
static long loadft[9];
static char fontfn[256], headerfn[256] = PSLIB "/texstuff.ps";
static boolean headerincflag;
static FILE **outf, **foutf;
static boolean foutfopen;
static double ps_linewidth = 7.0;


/*$if false$
procedure graphics_crt_zlptn(c1, c2 : char; n : shortint);
   external;
$end$*/


/*
 *---------------------------------------------------------------------
 * copyfile --
 *---------------------------------------------------------------------
 */

static void
copyfile(char *fn)
{
    FILE *f;
    char buf[256];
    boolean okay;
    char *TEMP;

    f = NULL;
    TRY(try1);
	if (f != NULL)
	    f = freopen(fn, "r", f);
	else
	    f = fopen(fn, "r");
	if (f == NULL)
	{
	    P_escapecode = -10;
	    P_ioresult = FileNotFound;
	    goto _Ltry1;
	}
	okay = true;
    RECOVER2(try1, _Ltry1);
	okay = false;
	printf("Unable to open %s\n", fn);
    ENDTRY(try1);
    if (okay)
    {
	while (fgets(buf, 256, f) != NULL)
	{
	    TEMP = (char *)strchr(buf, '\n');
	    if (TEMP != NULL)
		*TEMP = 0;
	    plot_out(buf);
	}
	if (f != NULL)
	    fclose(f);
	f = NULL;
    }
    if (f != NULL)
	fclose(f);
}


/*
 *---------------------------------------------------------------------
 * plot_out --
 *---------------------------------------------------------------------
 */

void
plot_out(char *s)
{
    char STR1[256];

    if (outf == NULL)
    {
	if (outmode == out_hpgl)
	    P_writestring(plotter + 700L, s);
	return;
    }
    if (!headerincflag && !strncmp(s, "% $ Include", 11L))
	copyfile(strcpy(STR1, s + 12));
    else
	fprintf(*outf, "%s\n", s);
}


/*
 *---------------------------------------------------------------------
 * plot_in --
 *---------------------------------------------------------------------
 */

void
plot_in(char *s)
{
}


/*
 *---------------------------------------------------------------------
 * hpgl_proc --
 *---------------------------------------------------------------------
 */

static void
hpgl_proc(plot_devrec *rec)
{
    char s[256];
    long i;

    switch (rec->act)
    {
	case plot_act_finish:
	    plot_out("SP0;DF;");
	    break;

	case plot_act_clip:
	    sprintf(s, "IW%ld,%ld,%ld,%ld;", rec->x1, rec->y1, rec->x2,
		    rec->y2);
	    i = strlen(s);
	    s[i] = '\0';
	    plot_out(s);
	    break;

	case plot_act_raise:
	    plot_out("PU;");
	    break;

	case plot_act_lower:
	    plot_out("PD;");
	    break;

	case plot_act_view:
	    plot_out("PA0,32767;SP0;");
	    break;

	case plot_act_quality:
	    plot_velocity((double)qualvel);
	    break;

	case plot_act_move:
	case plot_act_draw:
	    sprintf(s, "PA%ld,%ld;", rec->x1, rec->y1);
	    i = strlen(s);
	    s[i] = '\0';
	    plot_out(s);
	    break;

	case plot_act_box:
	    if (fancy)
	    {
		sprintf(s, "PA%ld,%ld;", rec->x1, rec->y1);
		i = strlen(s);
		s[i] = '\0';
		plot_out(s);
		sprintf(s, "EA%ld,%ld;", rec->x2, rec->y2);
		i = strlen(s);
		s[i] = '\0';
		plot_out(s);
		s[0] = 'R';
		if (rec->q1.i1 != 0 && !fast)
		    plot_out(s);
		rec->q1.i1 = -1;
	    }
	    break;

	case plot_act_color:
	    sprintf(s, "SP%ld;", rec->x1);
	    i = strlen(s);
	    s[i] = '\0';
	    plot_out(s);
	    break;

	case plot_act_style:
	    if (rec->x1 == 0)
		plot_out("LT;");
	    else
	    {
		sprintf(s, "LT%ld,2;", rec->x1);
		i = strlen(s);
		s[i] = '\0';
		plot_out(s);
	    }
	    break;

	case plot_act_pattern:
	    if (fancy && rec->x1 != pltpat && rec->x1 != 0)
	    {
		pltpat = rec->x1;
		if (rotate)
		{
		    switch (rec->x1)
		    {
			case 2:
			    plot_out("FT2;");
			    break;

			case 3:
			    plot_out("FT3,60,90;");
			    break;

			case 4:
			    plot_out("FT3,60,45;");
			    break;

			case 5:
			    plot_out("FT3,60,0;");
			    break;

			case 6:
			    plot_out("FT4,60,0;");
			    break;

			case 7:
			    plot_out("FT4,60,45;");
			    break;

			default:
			    plot_out("FT1;");
			    break;
		    }
		}
		else
		{
		    switch (rec->x1)
		    {
			case 2:
			    plot_out("FT2;");
			    break;

			case 3:
			    plot_out("FT3,60,0;");
			    break;

			case 4:
			    plot_out("FT3,60,45;");
			    break;

			case 5:
			    plot_out("FT3,60,90;");
			    break;

			case 6:
			    plot_out("FT4,60,0;");
			    break;

			case 7:
			    plot_out("FT4,60,45;");
			    break;

			default:
			    plot_out("FT1;");
			    break;
		    }
		}
	    }
	    break;
    }
}


#define vectorlimit 1000

#define sizefudge 1.4


/* Context shared by ps_proc() and its nested helper functions */
struct ps_proc_ctx
{
    char s[256];
};

/*
 *---------------------------------------------------------------------
 * init --
 *---------------------------------------------------------------------
 */

static void
init(struct ps_proc_ctx *ctx)
{
    char STR1[256], STR3[256];

    plot_out("save");
    sprintf(STR1, "%% $ Include %s", headerfn);
    plot_out(STR1);
    sprintf(ctx->s, "[%ld %ld %ld %ld]", (long)(pp1y / ps_scale),
	    (long)(pp1x / ps_scale), (long)(pp2y / ps_scale),
	    (long)(pp2x / ps_scale));
    if (rotate)
	plot_out(ctx->s);
    else
    {
	sprintf(STR3, "{%s} Not-In-TeX", ctx->s);
	plot_out(STR3);
	sprintf(STR1, "{[%ld %ld %ld %ld]} In-TeX", (long)(pp1x / ps_scale),
		(long)(pp1y / ps_scale), (long)(pp2x / ps_scale),
		(long)(pp2y / ps_scale));
	plot_out(STR1);
    }
    plot_out("/My-MBB exch def");
    plot_out("My-MBB TeX-do-square-scale");
    plot_out("/M {moveto} def /D {lineto} def /S {stroke} def /F {fill} def /G "
	     "{setgray} def");
    plot_out("/E {matrix currentmatrix 5 1 roll translate scale 0 0 1 0 360 "
	     "arc setmatrix} def");
    plot_out("/TF {findfont setfont} def /TB {gsave} def");
    plot_out("/TY {currentpoint grestore currentpoint pop exch pop -.8} def");
    plot_out("/TX {3 1 roll exch sub} def /TJ {exch rmoveto} def");
    plot_out(
	    "/TNJ {pop 0} def /TCJ {.5 mul} def /TW {stringwidth rmoveto} def");
    plot_out("/TBP {0 .5 rmoveto .75 .75 scale} def /TBB {0 -.2 rmoveto .75 "
	     ".75 scale} def");
    plot_out("/TFP {1.3333 dup scale 0 -.5 rmoveto} def /TFB {1.3333 dup scale "
	     "0 .2 rmoveto} def");
    plot_out("/BOX { 2 copy M 3 index exch D 3 -1 roll 2 index D exch D "
	     "closepath } def");
    sprintf(STR1, "%g setlinewidth 1 setlinejoin", ps_linewidth);
    plot_out(STR1);
    sprintf(STR1, "1 %ld div dup scale newpath", (long)ps_scale);
    plot_out(STR1);
    if (rotate)
    {
	sprintf(STR3, "{180 rotate %ld %ld translate} In-TeX",
		pp1y - pp2y - ps_fudge * 2L, pp1x - pp2x - ps_fudge * 2L);
	plot_out(STR3);
    }
    else
    {
	sprintf(STR3, "{90 rotate 0 %ld translate} In-TeX",
		pp1x - pp2x - ps_fudge * 2L);
	plot_out(STR3);
    }
    ps_curstyle = 0;
    ps_veccount = 0;
    ps_needinit = false;
}

/*
 *---------------------------------------------------------------------
 * dostroke --
 *---------------------------------------------------------------------
 */

static void
dostroke(struct ps_proc_ctx *ctx)
{
    if (ps_needinit)
	init(ctx);
    if (!ps_flag)
	plot_out("S");
    ps_veccount = 0;
    ps_flag = true;
}

/*
 *---------------------------------------------------------------------
 * writecoord --
 *---------------------------------------------------------------------
 */

static void
writecoord(long x, struct ps_proc_ctx *ctx)
{
    sprintf(ctx->s + strlen(ctx->s), "%ld", x);
    strcat(ctx->s, " ");
}

/*
 *---------------------------------------------------------------------
 * writereal --
 *---------------------------------------------------------------------
 */

static void
writereal(double x, struct ps_proc_ctx *ctx)
{
    long i;

    i = strlen(ctx->s) + 1;
    ctx->s[255] = '\0';
    sprintf(ctx->s + i - 1, "%1.2f", x);
    i = strlen(ctx->s);
    ctx->s[i] = '\0';
    strcat(ctx->s, " ");
}

/* Context shared by showstring() and its nested helper functions */
struct showstring_ctx
{
    struct ps_proc_ctx *outer;
    char msg[256];
    boolean hassubscr;
};

/* Context shared by showstr() and its nested helper functions */
struct showstr_ctx
{
    struct showstring_ctx *outer;
    boolean showit;
    long where;
    char buf[256];
};

/*
 *---------------------------------------------------------------------
 * dumpbuf --
 *---------------------------------------------------------------------
 */

static void
dumpbuf(struct showstr_ctx *ctx)
{
    char STR1[256];

    if (*ctx->buf == '\0')
	return;
    sprintf(ctx->buf, "(%s", strcpy(STR1, ctx->buf));
    switch (ctx->where)
    {
	case 1:
	    sprintf(ctx->buf, "TBP %s", strcpy(STR1, ctx->buf));
	    break;

	case -1:
	    sprintf(ctx->buf, "TBB %s", strcpy(STR1, ctx->buf));
	    break;
    }
    strcat(ctx->buf, ")");
    if (ctx->showit)
	strcat(ctx->buf, " show");
    else
	strcat(ctx->buf, " TW");
    switch (ctx->where)
    {
	case 1:
	    strcat(ctx->buf, " TFP");
	    break;

	case -1:
	    strcat(ctx->buf, " TFB");
	    break;
    }
    plot_out(ctx->buf);
    *ctx->buf = '\0';
}

/*
 *---------------------------------------------------------------------
 * showstr --
 *---------------------------------------------------------------------
 */

static void
showstr(boolean showit_, struct showstring_ctx *outer)
{
    /*cheap subset of $ formats*/
    struct showstr_ctx ctx;
    long i;

    ctx.outer = outer;
    ctx.showit = showit_;
    ctx.where = 0;
    *ctx.buf = '\0';
    i = 1;
    while (i <= strlen(outer->msg))
    {
	if (outer->msg[i - 1] == '$' && outer->hassubscr)
	{
	    i++;
	    if (outer->msg[i - 1] == '$')
		strcat(ctx.buf, "$");
	    else
	    {
		dumpbuf(&ctx);
		switch (outer->msg[i - 1])
		{
		    case 'P':
		    case 'p':
			ctx.where = 1;
			break;

		    case 'B':
		    case 'b':
			ctx.where = -1;
			break;

		    case 'X':
		    case 'x': /*ignore*/
			ctx.where = 0;
			break;
		}
	    }
	}
	else if (outer->msg[i - 1] == '\\' || outer->msg[i - 1] == ')' ||
		 outer->msg[i - 1] == '(')
	{
	    strcat(ctx.buf, "\\");
	    sprintf(ctx.buf + strlen(ctx.buf), "%c", outer->msg[i - 1]);
	}
	else if (outer->msg[i - 1] < ' ' || (outer->msg[i - 1] & 255) >= '\177')
	{
	    strcat(ctx.buf, "\\");
	    sprintf(ctx.buf + strlen(ctx.buf), "%c",
		    outer->msg[i - 1] / 64 + 48);
	    sprintf(ctx.buf + strlen(ctx.buf), "%c",
		    ((outer->msg[i - 1] / 8) & 7) + 48);
	    sprintf(ctx.buf + strlen(ctx.buf), "%c",
		    (outer->msg[i - 1] & 7) + 48);
	}
	else
	    sprintf(ctx.buf + strlen(ctx.buf), "%c", outer->msg[i - 1]);
	i++;
    }
    dumpbuf(&ctx);
}

/*
 *---------------------------------------------------------------------
 * showstring --
 *---------------------------------------------------------------------
 */

static void
showstring(char *msg_, long x, long y, long mode, long font, long num, long den,
	   long sc, double theta, struct ps_proc_ctx *outer)
{
    struct showstring_ctx ctx;

    ctx.outer = outer;
    strcpy(ctx.msg, msg_);
    dostroke(outer);
    ctx.hassubscr =
	    (!strcmp(prefchar, "$") && strlen(ctrlchars) >= 7 &&
	     ctrlchars[0] == 'X' && ctrlchars[5] == 'B' && ctrlchars[6] == 'P');
    strcpy(outer->s, "gsave /");
    switch (font)
    {
	case 2:
	    strcat(outer->s, "Times-Roman");
	    break;

	case 3:
	    strcat(outer->s, "Times-Italic");
	    break;

	case 4:
	    strcat(outer->s, "Times-Bold");
	    break;

	case 5:
	    strcat(outer->s, "Times-BoldItalic");
	    break;

	case 7:
	case 8:
	case 9:
	case 10:
	case 12:
	case 13:
	    strcat(outer->s, "ZapfChancery-MediumItalic");
	    break;

	case 11:
	    strcat(outer->s, "AvantGarde-Book");
	    break;

	default:
	    strcat(outer->s, "Helvetica");
	    break;
    }
    strcat(outer->s, " TF ");
    writecoord(y, outer);
    writecoord(ps_maxx - x, outer);
    strcat(outer->s, "M ");
    sprintf(outer->s + strlen(outer->s), "%g", theta - 90);
    strcat(outer->s, " rotate ");
    sprintf(outer->s + strlen(outer->s), "%g",
	    (double)num / den * 21 * sc / scale_ * sizefudge);
    strcat(outer->s, " dup scale");
    plot_out(outer->s);
    if (mode != 1)
    {
	plot_out("TB");
	showstr(false, &ctx);
	strcpy(outer->s, "TY");
	switch (mode)
	{
	    case 1:
	    case 2:
	    case 3:
		strcat(outer->s, " TNJ");
		break;

	    case 4:
	    case 8:
	    case 9:
		strcat(outer->s, " TCJ");
		break;
	}
	strcat(outer->s, " TX");
	switch (mode)
	{
	    case 1:
	    case 7:
	    case 8:
		strcat(outer->s, " TNJ");
		break;

	    case 2:
	    case 6:
	    case 9:
		strcat(outer->s, " TCJ");
		break;
	}
	strcat(outer->s, " TJ");
	plot_out(outer->s);
    }
    showstr(true, &ctx);
    plot_out("grestore");
}


/*
 *---------------------------------------------------------------------
 * ps_proc --
 *---------------------------------------------------------------------
 */

static void
ps_proc(plot_devrec *rec)
{
    struct ps_proc_ctx ctx;
    long i, FORLIM;

    switch (rec->act)
    {
	case plot_act_init:
	    plot_out("%!PS-Adobe-2.0");
	    plot_out("% PostScript output from PLOT library");
	    ps_needinit = true;
	    ps_flag = true;
	    break;

	case plot_act_finish:
	    dostroke(&ctx);
	    plot_out("{showpage} Not-In-TeX");
	    plot_out("restore");
	    plot_out("% End of PLOT-generated PostScript");
	    break;

	case plot_act_move:
	    dostroke(&ctx);
	    ps_curx = rec->x1;
	    ps_cury = rec->y1;
	    break;

	case plot_act_draw:
	    ps_veccount++;
	    if (ps_veccount == vectorlimit) /*DAVE 10/31/86*/
		dostroke(&ctx);
	    *ctx.s = '\0';
	    if (ps_flag)
	    {
		writecoord(ps_cury, &ctx);
		writecoord(ps_maxx - ps_curx, &ctx);
		strcat(ctx.s, "M ");
	    }
	    writecoord(rec->y1, &ctx);
	    writecoord(ps_maxx - rec->x1, &ctx);
	    strcat(ctx.s, "D");
	    plot_out(ctx.s);
	    ps_flag = false;
	    ps_curx = rec->x1;
	    ps_cury = rec->y1;
	    break;

	case plot_act_color:
	    dostroke(&ctx);
	    *ctx.s = '\0';
	    /* p2c: Note: Using % for possibly-negative arguments */
	    writereal((rec->x1 - 1) % 6 / 6.0, &ctx);
	    strcat(ctx.s, "G");
	    plot_out(ctx.s);
	    break;

	case plot_act_ellipse:
	    dostroke(&ctx);
	    *ctx.s = '\0';
	    writereal(rec->q2.r, &ctx);
	    writereal(rec->q1.r, &ctx);
	    writecoord(rec->y1, &ctx);
	    writecoord(ps_maxx - rec->x1, &ctx);
	    strcat(ctx.s, "E");
	    plot_out(ctx.s);
	    if (rec->x2 != 0)
		plot_out("F");
	    else
		plot_out("S");
	    break;

	case plot_act_text:
	    if (rec->y2 < 14)
	    {
		showstring(rec->q1.sp1, rec->x1, rec->y1, rec->x2, rec->y2,
			   rec->q3.i1, rec->q3.i2, rec->q1.i2, rec->q2.r, &ctx);
		rec->q1.i1 = 0;
	    }
	    break;

	case plot_act_box:
	    dostroke(&ctx);
	    *ctx.s = '\0';
	    writecoord(rec->y1, &ctx);
	    writecoord(ps_maxx - rec->x1, &ctx);
	    writecoord(rec->y2, &ctx);
	    writecoord(ps_maxx - rec->x2, &ctx);
	    strcat(ctx.s, "BOX ");
	    if (rec->q1.i1 == 0)
		strcat(ctx.s, "S");
	    else
		strcat(ctx.s, "F");
	    plot_out(ctx.s);
	    rec->q1.i1 = -1;
	    break;

	case plot_act_polygon:
	    dostroke(&ctx);
	    *ctx.s = '\0';
	    writecoord((long)rec->q1.lap2[0], &ctx);
	    writecoord(ps_maxx - (long)rec->q1.lap1[0], &ctx);
	    strcat(ctx.s, "M");
	    plot_out(ctx.s);
	    FORLIM = rec->x1;
	    for (i = 1; i < FORLIM; i++)
	    {
		*ctx.s = '\0';
		writecoord((long)rec->q1.lap2[i], &ctx);
		writecoord(ps_maxx - (long)rec->q1.lap1[i], &ctx);
		strcat(ctx.s, "D");
		plot_out(ctx.s);
	    }
	    if (rec->x2 == 0)
		plot_out("closepath S");
	    else
		plot_out("closepath F");
	    rec->x1 = 0;
	    break;

	case plot_act_style:
	    if (rec->x1 != ps_curstyle)
	    {
		dostroke(&ctx);
		switch (rec->x1)
		{
		    case 1: /*#               */
			plot_out("[10 90] 0 setdash");
			break;

		    case 2: /*########        */
			plot_out("[100] 0 setdash");
			break;

		    case 3: /*############    */
			plot_out("[150 50] 0 setdash");
			break;

		    case 4: /*############# # */
			plot_out("[150 20 10 20] 0 setdash");
			break;

		    case 5: /*############ ## */
			plot_out("[150 10 30 10] 0 setdash");
			break;

		    case 6: /*######### ## ## */
			plot_out("[100 10 30 20 30 10] 0 setdash");
			break;

		    default:
			plot_out("[] 0 setdash");
			break;
		}
		ps_curstyle = rec->x1;
	    }
	    break;
    }
}

#undef vectorlimit
#undef sizefudge


/* Context shared by ff_proc() and its nested helper functions */
struct ff_proc_ctx
{
    char s[256];
};

/*
 *---------------------------------------------------------------------
 * dofigs --
 *---------------------------------------------------------------------
 */

static void
dofigs(long col, char c1, char c2, char c3)
{
    char STR1[12];
    char STR2[256];

    sprintf(STR1, "F ``%c` [](", c1);
    plot_out(STR1);
    sprintf(STR2, "O (%ld )", col);
    plot_out(STR2);
    plot_out("B (-160 -160 160 160 )");
    plot_out(")");
    sprintf(STR1, "F ``%c` [](", c2);
    plot_out(STR1);
    sprintf(STR2, "O (%ld )", col);
    plot_out(STR2);
    plot_out("C (0 0 160 )");
    plot_out(")");
    sprintf(STR1, "F ``%c` [](", c3);
    plot_out(STR1);
    sprintf(STR2, "O (%ld )", col);
    plot_out(STR2);
    plot_out("L [7 ](0 160 -160 -160 160 -160 )");
    plot_out(")");
}

/*
 *---------------------------------------------------------------------
 * init_ --
 *---------------------------------------------------------------------
 */

static void
init_(struct ff_proc_ctx *ctx)
{
    char STR2[256];

    dofigs(2L, 'A', 'C', 'E');
    dofigs(5L, 'B', 'D', 'F');
    sprintf(STR2, "F ``%s` [](", ff_title);
    plot_out(STR2);
    ps_needinit = false;
}

/*
 *---------------------------------------------------------------------
 * dostroke_ --
 *---------------------------------------------------------------------
 */

static void
dostroke_(struct ff_proc_ctx *ctx)
{
    if (ps_needinit)
	init_(ctx);
    if (!ps_flag)
	plot_out(")");
    ps_flag = true;
}

/*
 *---------------------------------------------------------------------
 * writecoord_ --
 *---------------------------------------------------------------------
 */

static void
writecoord_(long x, struct ff_proc_ctx *ctx)
{
    sprintf(ctx->s + strlen(ctx->s), "%ld", x);
    strcat(ctx->s, " ");
}

/*
 *---------------------------------------------------------------------
 * writereal_ --
 *---------------------------------------------------------------------
 */

static void
writereal_(double x, struct ff_proc_ctx *ctx)
{
    writecoord_((long)floor(x + 0.5), ctx);
}

/*
 *---------------------------------------------------------------------
 * writestr --
 *---------------------------------------------------------------------
 */

static void
writestr(char *s1, struct ff_proc_ctx *ctx)
{
    char ch;

    ch = '`';
    while (strposc(s1, ch, 1L) != 0)
	ch--;
    sprintf(ctx->s + strlen(ctx->s), "%c", ch);
    strcat(ctx->s, s1);
    sprintf(ctx->s + strlen(ctx->s), "%c", ch);
}


/*
 *---------------------------------------------------------------------
 * ff_proc --
 *---------------------------------------------------------------------
 */

static void
ff_proc(plot_devrec *rec)
{
    struct ff_proc_ctx ctx;
    char STR1[256];

    switch (rec->act)
    {
	case plot_act_init:
	    ps_needinit = true;
	    ps_flag = true;
	    ff_title = (char *)Malloc(256);
	    strcpy(ff_title, "UNTITLED");
	    break;

	case plot_act_finish:
	    dostroke_(&ctx);
	    plot_out(")");
	    break;

	case plot_act_move:
	    dostroke_(&ctx);
	    ps_curx = rec->x1;
	    ps_cury = rec->y1;
	    break;

	case plot_act_draw:
	    *ctx.s = '\0';
	    if (ps_flag)
	    {
		strcpy(ctx.s, "L (");
		writecoord_(ps_curx, &ctx);
		writecoord_(ps_cury, &ctx);
	    }
	    writecoord_(rec->x1, &ctx);
	    writecoord_(rec->y1, &ctx);
	    plot_out(strrtrim(strcpy(STR1, ctx.s)));
	    ps_flag = false;
	    ps_curx = rec->x1;
	    ps_cury = rec->y1;
	    break;

	case plot_act_color:
	    dostroke_(&ctx);
	    strcpy(ctx.s, "O (");
	    writecoord_(rec->x1, &ctx);
	    strcat(ctx.s, ")");
	    plot_out(ctx.s);
	    break;

	case plot_act_ellipse:
	    dostroke_(&ctx);
	    if (rec->q1.r == rec->q2.r)
	    {
		strcpy(ctx.s, "C (");
		writecoord_(rec->x1, &ctx);
		writecoord_(rec->y1, &ctx);
		writereal_(rec->q1.r, &ctx);
		strcat(ctx.s, ")");
	    }
	    else
	    {
		strcpy(ctx.s, "E (");
		writecoord_(rec->x1, &ctx);
		writecoord_(rec->y1, &ctx);
		writereal_(rec->q1.r, &ctx);
		writereal_(rec->q2.r, &ctx);
		strcat(ctx.s, " 0 360 0)");
	    }
	    plot_out(ctx.s);
	    break;

	case plot_act_text:
	    dostroke_(&ctx);
	    if (rec->y2 == 14 && strlen(rec->q1.sp1) == 1)
	    { /*ugh!*/
		strcpy(ctx.s, "i (``");
		strcat(ctx.s, rec->q1.sp1);
		strcat(ctx.s, "` 0 ");
		writecoord_(rec->x1, &ctx);
		writecoord_(rec->y1, &ctx);
		strcat(ctx.s, "1 1 1 )");
	    }
	    else
	    {
		strcpy(ctx.s, "T [");
		if (rec->x2 != 1)
		{
		    writecoord_(1L, &ctx);
		    writecoord_(rec->x2, &ctx);
		}
		if (rec->q2.r != 0)
		{
		    writecoord_(4L, &ctx);
		    writereal_(rec->q2.r, &ctx);
		}
		strcat(ctx.s, "](``");
		strcat(ctx.s, rec->q1.sp1);
		strcat(ctx.s, "` ");
		writecoord_(rec->x1, &ctx);
		writecoord_(rec->y1, &ctx);
		strcat(ctx.s, ")");
	    }
	    plot_out(ctx.s);
	    rec->q1.i1 = 0;
	    break;
    }
}


/*$if false$
procedure graphics_proc(var rec : plot_devrec);
   var
      i : integer;
   begin
      with rec do
         case rec.act of
            plot_act_clip:
               begin
                  crt_zdlim(x1, x2, y1, y2);
               end;
            plot_act_move:
               begin
                  crt_zdmov(x1, y1);
                  if x1 < plot_bx1 then plot_bx1 := x1;
                  if x1 > plot_bx2 then plot_bx2 := x1;
                  if y1 < plot_by1 then plot_by1 := y1;
                  if y1 > plot_by2 then plot_by2 := y1;
               end;
            plot_act_draw:
               begin
                  crt_zddrw(x1, y1);
                  if x1 < plot_bx1 then plot_bx1 := x1;
                  if x1 > plot_bx2 then plot_bx2 := x1;
                  if y1 < plot_by1 then plot_by1 := y1;
                  if y1 > plot_by2 then plot_by2 := y1;
               end;
            plot_act_color:
               begin
                  if (x1 >= 1) and (x1 <= plot_numscreenpens) then
                     i := plot_screenpen[x1]
                  else
                     i := x1;
                  crt_zcolr(i);
               end;
            plot_act_style:
               begin
                  case x1 of
                     1: i := hex('8000');       {#               }
                     2: i := hex('FF00');       {########        }
                     3: i := hex('FFF0');       {############    }
                     4: i := hex('FFFA');       {############# # }
                     5: i := hex('FFF6');       {############ ## }
                     6: i := hex('FFD6');       {######### ## ## }
                     otherwise
                        i := 0;
                  end;
                  if i = 0 then
                     crt_zlstl(0)
                  else
                     begin
                        graphics_crt_zlptn(chr(i div 256), chr(i mod 256), 15);
                        crt_zlstl(15);
                     end;
               end;
            otherwise ;
         end;
   end;
$end$*/


/*
 *---------------------------------------------------------------------
 * graphics_proc --
 *---------------------------------------------------------------------
 */

static void
graphics_proc(plot_devrec *rec)
{
    long i;

    switch (rec->act)
    {
	case plot_act_clip:
	    m_clip(rec->x1, rec->y1, rec->x2, rec->y2);
	    break;

	case plot_act_move:
	    m_move(rec->x1, rec->y1);
	    if (rec->x1 < plot_bx1)
		plot_bx1 = rec->x1;
	    if (rec->x1 > plot_bx2)
		plot_bx2 = rec->x1;
	    if (rec->y1 < plot_by1)
		plot_by1 = rec->y1;
	    if (rec->y1 > plot_by2)
		plot_by2 = rec->y1;
	    break;

	case plot_act_draw:
	    m_draw(rec->x1, rec->y1);
	    if (rec->x1 < plot_bx1)
		plot_bx1 = rec->x1;
	    if (rec->x1 > plot_bx2)
		plot_bx2 = rec->x1;
	    if (rec->y1 < plot_by1)
		plot_by1 = rec->y1;
	    if (rec->y1 > plot_by2)
		plot_by2 = rec->y1;
	    break;

	case plot_act_polygon:
	    if (rec->x2 == 0)
		m_drawpoly(rec->x1, (int *)rec->q1.lap1, (int *)rec->q1.lap2);
	    else
		m_fillpoly(rec->x1, (int *)rec->q1.lap1, (int *)rec->q1.lap2);
	    rec->x1 = 0;
	    break;

	case plot_act_color:
	    if (rec->x1 >= 1 && rec->x1 <= plot_numscreenpens)
		i = plot_screenpen[rec->x1 - 1];
	    else
		i = rec->x1;
	    m_color(i);
	    break;

	case plot_act_style:
	    switch (rec->x1)
	    {
		case 1: /*#               */
		    i = 0x8000L;
		    break;

		case 2: /*########        */
		    i = 0xff00L;
		    break;

		case 3: /*############    */
		    i = 0xfff0L;
		    break;

		case 4: /*############# # */
		    i = 0xfffaL;
		    break;

		case 5: /*############ ## */
		    i = 0xfff6L;
		    break;

		case 6: /*######### ## ## */
		    i = 0xffd6L;
		    break;

		default:
		    i = 0;
		    break;
	    }
	    if (i == 0)
		m_linestyle(0L);
	    else
	    {
		m_setlinestyle(15L, i);
		m_linestyle(15L);
	    }
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * ucase --
 *---------------------------------------------------------------------
 */

static void
ucase(char *s)
{
    long i, FORLIM;

    FORLIM = strlen(s);
    for (i = 0; i < FORLIM; i++)
    {
	if (islower(s[i]))
	    s[i] -= 32;
    }
}


/*
 *---------------------------------------------------------------------
 * lcase --
 *---------------------------------------------------------------------
 */

static void
lcase(char *s)
{
    long i, FORLIM;

    FORLIM = strlen(s);
    for (i = 0; i < FORLIM; i++)
    {
	if (isupper(s[i]))
	    s[i] += 32;
    }
}


/*
 *---------------------------------------------------------------------
 * init__ --
 *---------------------------------------------------------------------
 */

static void
init__(void)
{
    char STR1[256];
    curft = NULL;
    w1x = pp1x;
    w1y = pp1y;
    w2x = pp2x;
    w2y = pp2y;
    rotate = false;
    sc = scale_;
    p1x = 0;
    p1y = 0;
    orgx = 0;
    orgy = 0;
    pltc = -1;
    pltcolr = 1;
    pltpat = -1;
    pltx = LONG_MAX;
    plty = LONG_MAX;
    sbo = 1;
    spo = 2;
    sod = 4;
    csnum = 1;
    csden = 1;
    cssc = 1;
    cscsc = 1;
    csns = 0;
    csnc = scale_;
    csth = 0.0;
    csah = 1;
    csav = 1;
    csad = 1;
    csd = 0;
    pendn = false;
    spendn = false;
    quality = false;
    fast = false;
    fancy = false;
    *prefchar = '\0';
    strcpy(ctrlchars, "\0\001\002\003\004\005\006\007\b");
    strcpy(ctrllchars, ctrlchars);
    /* sprintf(STR1,"%s/%s",PSLIB,"texstuff.ps"); */
    /* strcpy(headerfn, STR1); */
    /* headerincflag = false; */
    foutfopen = false;
    hasellipse = false;
    ff_title = NULL;
}


/*
 *---------------------------------------------------------------------
 * setsize --
 *---------------------------------------------------------------------
 */

static void
setsize(char sizecode)
{
    switch (sizecode)
    {
	case 'A':
	case 'a':
	    pp1x = 250;
	    pp1y = 596;
	    pp2x = 10250;
	    pp2y = 7796;
	    break;

	case 'B':
	case 'b':
	    pp1x = 522;
	    pp1y = 256;
	    pp2x = 15722;
	    pp2y = 10259;
	    break;

	case 'U':
	case 'u':
	    /* blank case */
	    break;

	default:
	    printf("Error in PLOT_INIT: Size code %c not supported\n",
		   sizecode);
	    _Escape(-1);
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * plot_p1p2 --
 *---------------------------------------------------------------------
 */

void
plot_p1p2(long x1, long y1, long x2, long y2)
{
    pp1x = x1;
    pp1y = y1;
    pp2x = x2;
    pp2y = y2;
}


/*
 *---------------------------------------------------------------------
 * plot_figtitle --
 *---------------------------------------------------------------------
 */

void
plot_figtitle(char *title_)
{
    char title[256];
    long i;

    strcpy(title, title_);
    if (ff_title == NULL)
	return;
    i = strlen(title);
    while (i > 0 && title[i - 1] != '/' && title[i - 1] != ':')
	i--;
    if (i > 0)
	strcpy(title, title + i);
    i = strlen(title);
    while (i > 0 && title[i - 1] != '.')
	i--;
    if (i > 0)
    {
	title[i - 1] = '\0';
	/* p2c: Note: Modification of string length may translate incorrectly */
    }
    if (*title != '\0')
	strcpy(ff_title, title);
}


/*
 *---------------------------------------------------------------------
 * plot_init --
 *---------------------------------------------------------------------
 */

void
plot_init(long addr, char sizecode)
{
    long i;
    char s[256];
    char ch;
    boolean exists;

    proc.proc = (void *)hpgl_proc;
    proc.link = (void *)NULL;
    outmode = out_hpgl;
    outf = NULL;
    if (addr == 0)
	plotter = 5;
    else
	plotter = addr;
    exists = false;
    TRY(try2);
	set_timeout(7, 0.5);
	plot_out("DF;");
	exists = true;
    RECOVER(try2);
	if (P_escapecode != -26)
	    _Escape(P_escapecode);
    ENDTRY(try2);
    set_timeout(7, 60.0);
    abort_hpib(7);
    if (!exists)
	_Escape(1);
    if (sizecode == 'x' || sizecode == 'X')
    {
	plot_out("OP;");
	P_readstring(plotter + 700L, s);
	sscanf(s, "%hd%c%hd%c%hd%c%hd%ln", &pp1x, &ch, &pp1y, &ch, &pp2x, &ch,
	       &pp2y, &i);
	i++;
    }
    else
	setsize(sizecode);
    /*   plot_out('OO;');
     readstring(700+plotter, s);   */
    plot_out("PU;SP0;");
    init__();
    /*   if (strlen(s) >= 9) and (s[9] = '1') then
        fancy := true;    */
}


/*
 *---------------------------------------------------------------------
 * plot_init_fast --
 *---------------------------------------------------------------------
 */

void
plot_init_fast(void)
{
    plot_init(0L, 'X');
    plot_initfonts();
    plot_selfont(2L);
}


/*
 *---------------------------------------------------------------------
 * plot_warminitscreen --
 *---------------------------------------------------------------------
 */

void
plot_warminitscreen(long x1, long y1, long x2, long y2)
{
    long i;

    proc.proc = (void *)graphics_proc;
    proc.link = (void *)NULL;
    outmode = out_normal;
    outf = NULL;
    pp1x = x1;
    pp1y = y1;
    pp2x = x2;
    pp2y = y2;
    /*$if false$
      crt_zlstl(0);
      crt_zcolr(1);
      crt_zdlim(pp1x, pp2x, pp1y, pp2y);
$end$*/
    m_nolinestyle();
    m_nolinewidth();
    m_colormode((long)m_normal);
    m_color(1L);
    m_notransform();
    m_clip(x1, y1, x2, y2);
    for (i = 1; i <= plot_numscreenpens; i++)
	plot_screenpen[i - 1] = i;
    init__();
}


/*
 *---------------------------------------------------------------------
 * plot_initscreen --
 *---------------------------------------------------------------------
 */

void
plot_initscreen(long x1, long y1, long x2, long y2)
{
    /*$if false$
var k : short_int;
      crt_setup(k);
      crt_init;
$end$*/
    m_init_graphics_nopen();
    if (x2 <= 0)
	x2 += m_across;
    if (y2 <= 0)
	y2 += m_down;
    plot_warminitscreen(x1, y1, x2, y2);
}


/*
 *---------------------------------------------------------------------
 * plot_initscreen_fast --
 *---------------------------------------------------------------------
 */

void
plot_initscreen_fast(void)
{
    plot_initscreen(0L, 0L, 0L, 0L);
    plot_initfonts();
    plot_selfont(2L);
}


/*
 *---------------------------------------------------------------------
 * plot_initps --
 *---------------------------------------------------------------------
 */

void
plot_initps(FILE **f)
{
    proc.proc = (void *)ps_proc;
    proc.link = (void *)NULL;
    outmode = out_ps;
    plotter = 0;
    plot_p1p2(ps_fudge, ps_fudge, ps_maxx - ps_fudge, ps_maxy - ps_fudge);
    init__();
    outf = f;
    fancy = false;
    rec.act = plot_act_init;
    if (proc.link != NULL)
	(*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec, proc.link);
    else
	(*(void (*)(plot_devrec *rec))proc.proc)(&rec);
    hasellipse = true;
}


#define maxz 1000


/*
 *---------------------------------------------------------------------
 * plot_initff --
 *---------------------------------------------------------------------
 */

void
plot_initff(FILE **f)
{
    proc.proc = (void *)ff_proc;
    proc.link = (void *)NULL;
    outmode = out_ff;
    plotter = 0;
    plot_p1p2((long)(-maxz), (long)(-maxz), (long)maxz, (long)maxz);
    init__();
    sc = ff_scale * scale_;
    outf = f;
    fancy = false;
    rec.act = plot_act_init;
    if (proc.link != NULL)
	(*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec, proc.link);
    else
	(*(void (*)(plot_devrec *rec))proc.proc)(&rec);
    hasellipse = true;
}

#undef maxz


/*
 *---------------------------------------------------------------------
 * plot_initfile --
 *---------------------------------------------------------------------
 */

void
plot_initfile(FILE **f, char sizecode, boolean hascircles)
{
    proc.proc = (void *)hpgl_proc;
    proc.link = (void *)NULL;
    outmode = out_hpgl;
    plotter = 0;
    if (sizecode == 'x' || sizecode == 'X')
    {
	printf("\007Error in PLOT_INIT: Auto-sizing not available for files\n");
	_Escape(-1);
    }
    setsize(sizecode);
    init__();
    outf = f;
    fancy = hascircles;
    plot_out("DF;PU;");
}


/*
 *---------------------------------------------------------------------
 * plot_initgen --
 *---------------------------------------------------------------------
 */

void
plot_initgen(char *fn_)
{
    char fn[256];

    strcpy(fn, fn_);
    foutf = (FILE **)Malloc(sizeof(FILE *));
    *foutf = NULL;
    if (*foutf != NULL)
	*foutf = freopen(fn, "w", *foutf);
    else
	*foutf = fopen(fn, "w");
    if (*foutf == NULL)
	_EscIO(FileNotFound);
    strupper(fn, fn);
    if (strends(fn, ".PS"))
	plot_initps(foutf);
    else if (strends(fn, ".FF"))
	plot_initff(foutf);
    else
	plot_initfile(foutf, 'A', false);
    plot_figtitle(fn);
    foutfopen = true;
}


/*
 *---------------------------------------------------------------------
 * plot_initgen_fast --
 *---------------------------------------------------------------------
 */

void
plot_initgen_fast(char *fn)
{
    plot_initgen(fn);
    plot_initfonts();
    plot_selfont(2L);
}


/*
 *---------------------------------------------------------------------
 * plot_initfile_fast --
 *---------------------------------------------------------------------
 */

void
plot_initfile_fast(char *fn_)
{
    char fn[256];

    strcpy(fn, fn_);
    if (*fn == '\0')
	strcpy(fn, "plot.hpgl");
    newci_fixfname(fn, "hpgl", "");
    plot_initgen_fast(fn);
}


/*
 *---------------------------------------------------------------------
 * plot_initps_fast --
 *---------------------------------------------------------------------
 */

void
plot_initps_fast(char *fn_)
{
    char fn[256];

    strcpy(fn, fn_);
    if (*fn == '\0')
    {
	sprintf(fn, "plot%ld.ps", timers_sysclock() % 1000);
	/* p2c: Note: Using % for possibly-negative arguments */
    }
    newci_fixfname(fn, "ps", "");
    plot_initgen_fast(fn);
}


/*
 *---------------------------------------------------------------------
 * plot_inituser --
 *---------------------------------------------------------------------
 */

void
plot_inituser(_PROCEDURE devproc)
{
    proc = devproc;
    outmode = out_normal;
    outf = NULL;
    rec.q1.i1 = 0;
    rec.q1.i2 = 0;
    rec.act = plot_act_init;
    if (proc.link != NULL)
	(*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec, proc.link);
    else
	(*(void (*)(plot_devrec *rec))proc.proc)(&rec);
    pp1x = rec.x1;
    pp1y = rec.y1;
    pp2x = rec.x2;
    pp2y = rec.y2;
    init__();
    hasellipse = P_getbits_UB(rec.q1.b, 0, 0, 3);
}


/*
 *---------------------------------------------------------------------
 * window_ --
 *---------------------------------------------------------------------
 */

static void
window_(long x1, long y1, long x2, long y2, boolean rot)
{
    long sc1, i;
    short tx;

    w1x = x1;
    w1y = y1;
    w2x = x2;
    w2y = y2;
    if (x1 > x2)
    {
	i = x1;
	x1 = x2;
	x2 = i;
    }
    if (y1 > y2)
    {
	i = y1;
	y1 = y2;
	y2 = i;
    }
    rotate = (rot && outmode != out_ff);
    if (rotate)
    {
	p1y = pp1x;
	p1x = pp1y;
	p2y = pp2x;
	p2x = pp2y;
    }
    else
    {
	p1x = pp1x;
	p1y = pp1y;
	p2x = pp2x;
	p2y = pp2y;
    }
    orgx = x1;
    orgy = y1;
    sc = labs((p2x - p1x) * scale_ / (x2 - x1));
    sc1 = labs((p2y - p1y) * scale_ / (y2 - y1));
    if (sc1 < sc)
    {
	if (rotate)
	{
	    tx = ((p2x - p1x) - (x2 - x1) * (p2y - p1y) / (y2 - y1)) / 2;
	    p1x += tx;
	    p2x -= tx;
	}
	else
	    p1x = (p1x + p2x - (x2 - x1) * (p2y - p1y) / (y2 - y1)) / 2;
	sc = sc1;
	return;
    }
    if (rotate)
	p1y = (p1y + p2y - (y2 - y1) * (p2x - p1x) / (x2 - x1)) / 2;
    else
	p1y = (p1y + p2y - (y2 - y1) * (p2x - p1x) / (x2 - x1)) / 2;
}


/*
 *---------------------------------------------------------------------
 * plot_window --
 *---------------------------------------------------------------------
 */

void
plot_window(long x1, long y1, long x2, long y2)
{
    window_(x1, y1, x2, y2, labs(x2 - x1) < labs(y2 - y1));
}


/*
 *---------------------------------------------------------------------
 * plot_nrwindow --
 *---------------------------------------------------------------------
 */

void
plot_nrwindow(long x1, long y1, long x2, long y2)
{
    window_(x1, y1, x2, y2, false);
}


/*
 *---------------------------------------------------------------------
 * plot_pwindow --
 *---------------------------------------------------------------------
 */

void
plot_pwindow(long x1, long y1, long x2, long y2)
{
    window_(x1, y1, x2, y2, pp2x - pp1x >= pp2y - pp1y);
}


/*
 *---------------------------------------------------------------------
 * plot_lwindow --
 *---------------------------------------------------------------------
 */

void
plot_lwindow(long x1, long y1, long x2, long y2)
{
    window_(x1, y1, x2, y2, pp2x - pp1x < pp2y - pp1y);
}


/*
 *---------------------------------------------------------------------
 * plot_getwindow --
 *---------------------------------------------------------------------
 */

void
plot_getwindow(long *x1, long *y1, long *x2, long *y2)
{
    *x1 = w1x;
    *y1 = w1y;
    *x2 = w2x;
    *y2 = w2y;
}


/*
 *---------------------------------------------------------------------
 * plot_quality --
 *---------------------------------------------------------------------
 */

void
plot_quality(void)
{
    quality = true;
    rec.act = plot_act_quality;
    if (proc.link != NULL)
	(*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec, proc.link);
    else
	(*(void (*)(plot_devrec *rec))proc.proc)(&rec);
}


/*
 *---------------------------------------------------------------------
 * plot_fast --
 *---------------------------------------------------------------------
 */

void
plot_fast(void)
{
    fast = true;
    rec.act = plot_act_fast;
    if (proc.link != NULL)
	(*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec, proc.link);
    else
	(*(void (*)(plot_devrec *rec))proc.proc)(&rec);
}


/*
 *---------------------------------------------------------------------
 * plot_velocity --
 *---------------------------------------------------------------------
 */

void
plot_velocity(double vel)
{
    char s[21];
    long i;
    char STR1[256];
    char STR3[256];

    if (outmode != out_hpgl)
	return;
    if (vel == 0)
    {
	plot_out("VS;");
	return;
    }
    sprintf(s, "%20.2f", vel);
    i = strlen(s) + 1;
    s[i - 1] = '\0';
    sprintf(STR3, "VS%s;", strcpy(STR1, strltrim(s)));
    /* p2c: Note: Modification of string length may translate incorrectly */
    plot_out(STR3);
}


/*
 *---------------------------------------------------------------------
 * raisepen --
 *---------------------------------------------------------------------
 */

static void
raisepen(void)
{
    if (pendn)
    {
	rec.act = plot_act_raise;
	if (proc.link != NULL)
	    (*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec,
								  proc.link);
	else
	    (*(void (*)(plot_devrec *rec))proc.proc)(&rec);
    }
    pendn = false;
}


/*
 *---------------------------------------------------------------------
 * lowerpen --
 *---------------------------------------------------------------------
 */

static void
lowerpen(void)
{
    if (!pendn)
    {
	rec.act = plot_act_lower;
	if (proc.link != NULL)
	    (*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec,
								  proc.link);
	else
	    (*(void (*)(plot_devrec *rec))proc.proc)(&rec);
    }
    pendn = true;
}


/*
 *---------------------------------------------------------------------
 * plot_lift --
 *---------------------------------------------------------------------
 */

void
plot_lift(void)
{
    if (outf == NULL)
	raisepen();
}


/*
 *---------------------------------------------------------------------
 * plot_view --
 *---------------------------------------------------------------------
 */

void
plot_view(void)
{
    raisepen();
    rec.act = plot_act_view;
    if (proc.link != NULL)
	(*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec, proc.link);
    else
	(*(void (*)(plot_devrec *rec))proc.proc)(&rec);
    pltc = -1;
    pltx = LONG_MAX;
    plty = LONG_MAX;
}


/*
 *---------------------------------------------------------------------
 * plot_finish --
 *---------------------------------------------------------------------
 */

void
plot_finish(void)
{
    raisepen();
    rec.act = plot_act_finish;
    if (proc.link != NULL)
	(*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec, proc.link);
    else
	(*(void (*)(plot_devrec *rec))proc.proc)(&rec);
    if (foutfopen)
    {
	if (*foutf != NULL)
	    fclose(*foutf);
	*foutf = NULL;
    }
    pltc = -1;
}


/*
 *---------------------------------------------------------------------
 * pattern --
 *---------------------------------------------------------------------
 */

static void
pattern(long pat)
{
    rec.act = plot_act_pattern;
    rec.x1 = pat;
    if (proc.link != NULL)
	(*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec, proc.link);
    else
	(*(void (*)(plot_devrec *rec))proc.proc)(&rec);
}


/*
 *---------------------------------------------------------------------
 * pmove --
 *---------------------------------------------------------------------
 */

static void
pmove(long x, long y)
{
    if (x == pltx && y == plty)
	return;
    raisepen();
    if (rotate)
    {
	rec.x1 = p1y + y;
	rec.y1 = p2x - x;
    }
    else
    {
	rec.x1 = p1x + x;
	rec.y1 = p1y + y;
    }
    rec.act = plot_act_move;
    if (proc.link != NULL)
	(*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec, proc.link);
    else
	(*(void (*)(plot_devrec *rec))proc.proc)(&rec);
    pltx = x;
    plty = y;
}


/*
 *---------------------------------------------------------------------
 * pdraw --
 *---------------------------------------------------------------------
 */

static void
pdraw(long x, long y)
{
    lowerpen();
    if (rotate)
    {
	rec.x1 = p1y + y;
	rec.y1 = p2x - x;
    }
    else
    {
	rec.x1 = p1x + x;
	rec.y1 = p1y + y;
    }
    rec.act = plot_act_draw;
    if (proc.link != NULL)
	(*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec, proc.link);
    else
	(*(void (*)(plot_devrec *rec))proc.proc)(&rec);
    pltx = x;
    plty = y;
}


/*
 *---------------------------------------------------------------------
 * pcircle --
 *---------------------------------------------------------------------
 */

static void
pcircle(long pat, double rx, double ry)
{
    char s[256];
    long nseg, i, cx, cy, r;
    double theta, dth;

    rx = fabs(rx);
    ry = fabs(ry);
    r = (long)floor(rx + 0.5);
    if (ry > rx)
	r = (long)floor(ry + 0.5);
    if (r < 2)
	r = 2;
    if (fast)
	nseg = r / 16 + 4;
    else
	nseg = r / 8 + 5;
    if (quality)
	nseg *= 3;
    if (nseg > 90)
	nseg = 90;
    if (fancy && outmode == out_hpgl && pat != 0 && rx == ry && !fast)
    {
	pattern(pat);
	sprintf(s, "CI%ld,%ld;", r, 360 / nseg);
	i = strlen(s);
	s[i] = '\0';
	plot_out(s);
	sprintf(s, "WG%ld,0,360,%ld;", r, 360 / nseg);
	i = strlen(s);
	s[i] = '\0';
	plot_out(s);
	return;
    }
    if (hasellipse)
    {
	raisepen();
	if (rotate)
	{
	    rec.x1 = p1y + plty;
	    rec.y1 = p2x - pltx;
	    rec.q1.r = ry;
	    rec.q2.r = rx;
	}
	else
	{
	    rec.x1 = p1x + pltx;
	    rec.y1 = p1y + plty;
	    rec.q1.r = rx;
	    rec.q2.r = ry;
	}
	rec.x2 = pat;
	rec.act = plot_act_ellipse;
	if (proc.link != NULL)
	    (*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec,
								  proc.link);
	else
	    (*(void (*)(plot_devrec *rec))proc.proc)(&rec);
	return;
    }
    cx = pltx;
    cy = plty;
    dth = (pi + pi) / nseg;
    theta = 0.0;
    pmove(cx + (long)rx, cy);
    for (i = 1; i <= nseg; i++)
    {
	theta += dth;
	pdraw(cx + (long)(cos(theta) * rx), cy + (long)(sin(theta) * ry));
    }
    pmove(cx, cy);
}


/*
 *---------------------------------------------------------------------
 * plot_color --
 *---------------------------------------------------------------------
 */

void
plot_color(long c)
{
    pltcolr = c;
}


/*
 *---------------------------------------------------------------------
 * defpen --
 *---------------------------------------------------------------------
 */

static void
defpen(void)
{
    if (pltc == pltcolr)
	return;
    plot_lift();
    rec.act = plot_act_color;
    rec.x1 = pltcolr;
    if (proc.link != NULL)
	(*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec, proc.link);
    else
	(*(void (*)(plot_devrec *rec))proc.proc)(&rec);
    pltc = pltcolr;
}


/*
 *---------------------------------------------------------------------
 * plot_prepare --
 *---------------------------------------------------------------------
 */

void
plot_prepare(void)
{
    defpen();
}


/*
 *---------------------------------------------------------------------
 * plot_clip --
 *---------------------------------------------------------------------
 */

void
plot_clip(void)
{
    long x1, y1, x2, y2;

    x1 = (w1x - orgx) * sc / scale_;
    x2 = (w2x - orgx) * sc / scale_;
    y1 = (w1y - orgy) * sc / scale_;
    y2 = (w2y - orgy) * sc / scale_;
    if (rotate)
    {
	rec.x1 = p1y + y1;
	rec.x2 = p1y + y2;
	rec.y1 = p1x - x1;
	rec.y2 = p1x + x2;
    }
    else
    {
	rec.x1 = p1x + x1;
	rec.x2 = p1x + x2;
	rec.y1 = p1y + y1;
	rec.y2 = p1y + y2;
    }
    rec.act = plot_act_clip;
    if (proc.link != NULL)
	(*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec, proc.link);
    else
	(*(void (*)(plot_devrec *rec))proc.proc)(&rec);
}


/*
 *---------------------------------------------------------------------
 * plot_noclip --
 *---------------------------------------------------------------------
 */

void
plot_noclip(void)
{
    rec.x1 = pp1y;
    rec.x2 = pp1y;
    rec.y1 = pp1x;
    rec.y2 = pp1x;
    rec.act = plot_act_clip;
    if (proc.link != NULL)
	(*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec, proc.link);
    else
	(*(void (*)(plot_devrec *rec))proc.proc)(&rec);
}


/*
 *---------------------------------------------------------------------
 * plot_cm --
 *---------------------------------------------------------------------
 */

long
plot_cm(double cm)
{
    long i;

    i = (long)(cm * unitspcm * scale_ / sc);
    if (i <= 0)
	i = 1;
    return i;
}


/*
 *---------------------------------------------------------------------
 * plot_xform --
 *---------------------------------------------------------------------
 */

void
plot_xform(long x, long y, long *xx, long *yy)
{
    x = (x - orgx) * sc / scale_;
    y = (y - orgy) * sc / scale_;
    if (rotate)
    {
	*xx = p1y + y;
	*yy = p2x - x;
    }
    else
    {
	*xx = p1x + x;
	*yy = p1y + y;
    }
}


/*
 *---------------------------------------------------------------------
 * plot_rxform --
 *---------------------------------------------------------------------
 */

void
plot_rxform(double x, double y, long *xx, long *yy)
{
    long ix, iy;

    ix = (long)floor((x - orgx) * sc / scale_ + 0.5);
    iy = (long)floor((y - orgy) * sc / scale_ + 0.5);
    if (rotate)
    {
	*xx = p1y + iy;
	*yy = p2x - ix;
    }
    else
    {
	*xx = p1x + ix;
	*yy = p1y + iy;
    }
}


/*
 *---------------------------------------------------------------------
 * plot_unxform --
 *---------------------------------------------------------------------
 */

void
plot_unxform(long xx, long yy, long *x, long *y)
{
    if (rotate)
    {
	*y = xx - p1y;
	*x = p2x - yy;
    }
    else
    {
	*x = xx - p1x;
	*y = yy - p1y;
    }
    *x = (*x * scale_ + sc / 2) / sc + orgx;
    *y = (*y * scale_ + sc / 2) / sc + orgy;
}


/*
 *---------------------------------------------------------------------
 * plot_relxform --
 *---------------------------------------------------------------------
 */

void
plot_relxform(long x, long y, long *xx, long *yy)
{
    x = x * sc / scale_;
    y = y * sc / scale_;
    if (rotate)
    {
	*xx = y;
	*yy = -x;
    }
    else
    {
	*xx = x;
	*yy = y;
    }
}


/*
 *---------------------------------------------------------------------
 * plot_rrelxform --
 *---------------------------------------------------------------------
 */

void
plot_rrelxform(double x, double y, long *xx, long *yy)
{
    long ix, iy;

    ix = (long)floor(x * sc / scale_ + 0.5);
    iy = (long)floor(y * sc / scale_ + 0.5);
    if (rotate)
    {
	*xx = iy;
	*yy = -ix;
    }
    else
    {
	*xx = ix;
	*yy = iy;
    }
}


/*
 *---------------------------------------------------------------------
 * plot_relunxform --
 *---------------------------------------------------------------------
 */

void
plot_relunxform(long xx, long yy, long *x, long *y)
{
    if (rotate)
    {
	*y = xx;
	*x = -yy;
    }
    else
    {
	*x = xx;
	*y = yy;
    }
    *x = (*x * scale_ + sc / 2) / sc;
    *y = (*y * scale_ + sc / 2) / sc;
}


/*
 *---------------------------------------------------------------------
 * plot_linestyle --
 *---------------------------------------------------------------------
 */

void
plot_linestyle(long num)
{
    rec.act = plot_act_style;
    rec.x1 = num;
    if (proc.link != NULL)
	(*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec, proc.link);
    else
	(*(void (*)(plot_devrec *rec))proc.proc)(&rec);
}


/*
 *---------------------------------------------------------------------
 * plot_linewidth --
 *---------------------------------------------------------------------
 */

void
plot_linewidth(double n)
{
    ps_linewidth = n;
}


/*
 *---------------------------------------------------------------------
 * plot_move --
 *---------------------------------------------------------------------
 */

void
plot_move(long x, long y)
{
    xpos = x;
    ypos = y;
    pmove((x - orgx) * sc / scale_, (y - orgy) * sc / scale_);
}


/*
 *---------------------------------------------------------------------
 * plot_rmove --
 *---------------------------------------------------------------------
 */

void
plot_rmove(double x, double y)
{
    xpos = (long)floor(x + 0.5);
    ypos = (long)floor(y + 0.5);
    pmove((long)floor((x - orgx) * sc / scale_ + 0.5),
	  (long)floor((y - orgy) * sc / scale_ + 0.5));
}


/*
 *---------------------------------------------------------------------
 * plot_draw --
 *---------------------------------------------------------------------
 */

void
plot_draw(long x, long y)
{
    defpen();
    xpos = x;
    ypos = y;
    pdraw((x - orgx) * sc / scale_, (y - orgy) * sc / scale_);
}


/*
 *---------------------------------------------------------------------
 * plot_rdraw --
 *---------------------------------------------------------------------
 */

void
plot_rdraw(double x, double y)
{
    defpen();
    xpos = (long)floor(x + 0.5);
    ypos = (long)floor(y + 0.5);
    pdraw((long)floor((x - orgx) * sc / scale_ + 0.5),
	  (long)floor((y - orgy) * sc / scale_ + 0.5));
}


/*
 *---------------------------------------------------------------------
 * plot_moverel --
 *---------------------------------------------------------------------
 */

void
plot_moverel(long dx, long dy)
{
    plot_move(xpos + dx, ypos + dy);
}


/*
 *---------------------------------------------------------------------
 * plot_drawrel --
 *---------------------------------------------------------------------
 */

void
plot_drawrel(long dx, long dy)
{
    plot_draw(xpos + dx, ypos + dy);
}


/*
 *---------------------------------------------------------------------
 * plot_line --
 *---------------------------------------------------------------------
 */

void
plot_line(long x1, long y1, long x2, long y2)
{
    defpen();
    plot_move(x1, y1);
    plot_draw(x2, y2);
}


/*
 *---------------------------------------------------------------------
 * plot_roundbox --
 *---------------------------------------------------------------------
 */

void
plot_roundbox(long x1, long y1, long x2, long y2, long rx, long ry, long pat)
{
    defpen();
    pattern(pat);
    rec.act = plot_act_box;
    plot_xform(x1, y1, &rec.x1, &rec.y1);
    plot_xform(x2, y2, &rec.x2, &rec.y2);
    plot_relxform(rx, ry, &rec.q2.i1, &rec.q2.i2);
    rec.q1.i1 = pat;
    rec.q1.i2 = 0;
    if (proc.link != NULL)
	(*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec, proc.link);
    else
	(*(void (*)(plot_devrec *rec))proc.proc)(&rec);
    if (rec.q1.i1 != pat)
	return;
    plot_move(x1, y1);
    plot_draw(x1, y2);
    plot_draw(x2, y2);
    plot_draw(x2, y1);
    plot_draw(x1, y1);
}


/*
 *---------------------------------------------------------------------
 * plot_rroundbox --
 *---------------------------------------------------------------------
 */

void
plot_rroundbox(double x1, double y1, double x2, double y2, double rx, double ry,
	       long pat)
{
    defpen();
    pattern(pat);
    rec.act = plot_act_box;
    plot_rxform(x1, y1, &rec.x1, &rec.y1);
    plot_rxform(x2, y2, &rec.x2, &rec.y2);
    plot_rrelxform(rx, ry, &rec.q2.i1, &rec.q2.i2);
    rec.q1.i1 = pat;
    rec.q1.i2 = 0;
    if (proc.link != NULL)
	(*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec, proc.link);
    else
	(*(void (*)(plot_devrec *rec))proc.proc)(&rec);
    if (rec.q1.i1 != pat)
	return;
    plot_rmove(x1, y1);
    plot_rdraw(x1, y2);
    plot_rdraw(x2, y2);
    plot_rdraw(x2, y1);
    plot_rdraw(x1, y1);
}


/*
 *---------------------------------------------------------------------
 * plot_box --
 *---------------------------------------------------------------------
 */

void
plot_box(long x1, long y1, long x2, long y2, long pat)
{
    plot_roundbox(x1, y1, x2, y2, 0L, 0L, pat);
}


/*
 *---------------------------------------------------------------------
 * plot_circle --
 *---------------------------------------------------------------------
 */

void
plot_circle(long x1, long y1, long r, long pat)
{
    defpen();
    plot_move(x1, y1);
    r = r * sc / scale_;
    pcircle(pat, (double)r, (double)r);
}


/*
 *---------------------------------------------------------------------
 * plot_rellipse --
 *---------------------------------------------------------------------
 */

void
plot_rellipse(long x1, long y1, double rx, double ry, long pat)
{
    defpen();
    plot_move(x1, y1);
    rx = rx * sc / scale_;
    ry = ry * sc / scale_;
    pcircle(pat, rx, ry);
}


/*
 *---------------------------------------------------------------------
 * plot_rrellipse --
 *---------------------------------------------------------------------
 */

void
plot_rrellipse(double x1, double y1, double rx, double ry, long pat)
{
    defpen();
    plot_rmove(x1, y1);
    rx = rx * sc / scale_;
    ry = ry * sc / scale_;
    pcircle(pat, rx, ry);
}


/* Context shared by plot_rbezier() and its nested helper functions */
struct plot_rbezier_ctx
{
    long epsilon;
};

/*
 *---------------------------------------------------------------------
 * bezier --
 *---------------------------------------------------------------------
 */

static void
bezier(long x1, long y1, long x2, long y2, long x3, long y3, long x4, long y4,
       struct plot_rbezier_ctx *ctx)
{
    long x5, y5, x7, y7, x8, y8, x9, y9, x10, y10;
    double y43, x43, y42, x42;

    /*   if (abs(x1 - x2) < epsilon) and (abs(y1 - y2) < epsilon) and
        (abs(x1 - x3) < epsilon) and (abs(y1 - y3) < epsilon) and
        (abs(x1 - x4) < epsilon) and (abs(y1 - y4) < epsilon) then  */
    y43 = y4 - y3;
    x43 = x4 - x3; /*avoid overflows*/
    y42 = y4 - y2;
    x42 = x4 - x2;
    if (fabs(y43 * (x3 - x1) - x43 * (y3 - y1)) < ctx->epsilon &&
	fabs(y42 * (x2 - x1) - x42 * (y2 - y1)) < ctx->epsilon)
    { /*Ron Goodman's method*/
	pdraw((x4 + 8) / 16, (y4 + 8) / 16);
	return;
    }
    x5 = (x1 + x2) / 2;
    y5 = (y1 + y2) / 2;
    x7 = (x3 + x4) / 2;
    y7 = (y3 + y4) / 2;
    x8 = (x1 + x2 * 2 + x3) / 4;
    y8 = (y1 + y2 * 2 + y3) / 4;
    x9 = (x2 + x3 * 2 + x4) / 4;
    y9 = (y2 + y3 * 2 + y4) / 4;
    x10 = (x8 + x9) / 2;
    y10 = (y8 + y9) / 2;
    bezier(x1, y1, x5, y5, x8, y8, x10, y10, ctx);
    bezier(x10, y10, x9, y9, x7, y7, x4, y4, ctx);
}


/*
 *---------------------------------------------------------------------
 * plot_rbezier --
 *---------------------------------------------------------------------
 */

void
plot_rbezier(double x1, double y1, double x2, double y2, double x3, double y3,
	     double x4, double y4, long epsilon_)
{
    struct plot_rbezier_ctx ctx;
    long smalle, xx, yy, ix1, iy1, ix2, iy2, ix3, iy3, ix4, iy4;
    double reps;
    char STR1[256], STR2[256];
    char STR3[256];

    ctx.epsilon = epsilon_;
    defpen();
    if (outmode == out_ps)
    {
	plot_rxform(x1, y1, &xx, &yy);
	sprintf(STR1, "%ld %ld M", yy, ps_maxx - xx);
	plot_out(STR1);
	plot_rxform(x2, y2, &xx, &yy);
	sprintf(STR2, "%ld %ld", yy, ps_maxx - xx);
	plot_out(STR2);
	plot_rxform(x3, y3, &xx, &yy);
	sprintf(STR3, "%ld %ld", yy, ps_maxx - xx);
	plot_out(STR3);
	plot_rxform(x4, y4, &xx, &yy);
	sprintf(STR1, "%ld %ld", yy, ps_maxx - xx);
	plot_out(STR1);
	plot_out("curveto");
	return;
    }
    xpos = (long)floor(x4 + 0.5);
    ypos = (long)floor(y4 + 0.5);
    ix1 = (long)floor((x1 - orgx) * 16 * sc / scale_ + 0.5) - 8;
    ix2 = (long)floor((x2 - orgx) * 16 * sc / scale_ + 0.5) - 8;
    ix3 = (long)floor((x3 - orgx) * 16 * sc / scale_ + 0.5) - 8;
    ix4 = (long)floor((x4 - orgx) * 16 * sc / scale_ + 0.5) - 8;
    iy1 = (long)floor((y1 - orgy) * 16 * sc / scale_ + 0.5) - 8;
    iy2 = (long)floor((y2 - orgy) * 16 * sc / scale_ + 0.5) - 8;
    iy3 = (long)floor((y3 - orgy) * 16 * sc / scale_ + 0.5) - 8;
    iy4 = (long)floor((y4 - orgy) * 16 * sc / scale_ + 0.5) - 8;
    pmove((ix1 + 8) / 16, (iy1 + 8) / 16);
    /*    smalle := imax(20, (imax4(x1,x2,x3,x4) - imin4(x1,x2,x3,x4) +
                          imax4(y1,y2,y3,y4) - imin4(y1,y2,y3,y4)) div 3200);   */
    smalle = abs(pp1x - pp2x) + abs(pp1y - pp2y);
    if (ctx.epsilon == 0)
	ctx.epsilon = smalle * 3;
    else if (ctx.epsilon < smalle)
	ctx.epsilon = smalle;
    reps = ctx.epsilon;
    bezier(ix1, iy1, ix2, iy2, ix3, iy3, ix4, iy4, &ctx);
}


/*
 *---------------------------------------------------------------------
 * plot_bezier --
 *---------------------------------------------------------------------
 */

void
plot_bezier(long x1, long y1, long x2, long y2, long x3, long y3, long x4,
	    long y4, long epsilon)
{
    plot_rbezier((double)x1, (double)y1, (double)x2, (double)y2, (double)x3,
		 (double)y3, (double)x4, (double)y4, epsilon);
}


/*
 *---------------------------------------------------------------------
 * plot_polygon --
 *---------------------------------------------------------------------
 */

void
plot_polygon(long n, long *x, long *y, long pat)
{
    long *xx, *yy;
    long i;
    void *xxptr = &xx, *yyptr = &yy;

    if (n < 2)
	return;
    defpen();
    pattern(pat);
    /* p2c: Note: Call to NA_ALLOC */
    na_alloc(xxptr, n * sizeof(long));
    /* p2c: Note: Call to NA_ALLOC */
    na_alloc(yyptr, n * sizeof(long));
    for (i = 0; i < n; i++)
	plot_xform(x[i], y[i], &xx[i], &yy[i]);
    rec.act = plot_act_polygon;
    rec.x1 = n;
    rec.x2 = pat;
    rec.q1.p1 = (void *)xx;
    rec.q1.p2 = (void *)yy;
    if (proc.link != NULL)
	(*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec, proc.link);
    else
	(*(void (*)(plot_devrec *rec))proc.proc)(&rec);
    if (rec.x1 != n)
	return;
    plot_move(x[n - 1], y[n - 1]);
    for (i = 0; i < n; i++)
	plot_draw(x[i], y[i]);
}


/*
 *---------------------------------------------------------------------
 * plot_initfonts --
 *---------------------------------------------------------------------
 */

void
plot_initfonts(void)
{
    char STR1[256];

    plot_lastchar = 0;
    ix = NULL;
    plot_fontbase = NULL;
    plot_namebase = NULL;
    sprintf(STR1, "%s/%s", GetChipmunkPath("LOGLIB", FONTLIB), "plot.font");
    strcpy(fontfn, STR1);
    P_expset(loadft, 0L);
}


/*
 *---------------------------------------------------------------------
 * plot_fontfile --
 *---------------------------------------------------------------------
 */

void
plot_fontfile(char *fn)
{
    strcpy(fontfn, fn);
}


/*
 *---------------------------------------------------------------------
 * plot_headerfile --
 *---------------------------------------------------------------------
 */

void
plot_headerfile(char *fn, boolean incflag)
{
    strcpy(headerfn, fn);
    headerincflag = incflag;
}


/*
 *---------------------------------------------------------------------
 * warning --
 *---------------------------------------------------------------------
 */

static void
warning(char *msg)
{
    puts(msg);
    printf("\007Press return to continue.\n");
    scanf("%*[^\n]");
    getchar();
}


typedef struct _REC_findexarr
{
    long ptr;
    short siz;
} _REC_findexarr;

typedef _REC_findexarr findexarr[1000000L];

typedef struct fontdesc
{
    long ptr;
    uchar num, height, attr, numchrs;
} fontdesc;

typedef fontdesc ffontarr[1000000L];

typedef struct fchardesc
{
    char ch;
    uchar reserved;
    short num;
} fchardesc;

typedef struct fname
{
    pac8 nam;
    short num;
} fname;

typedef fname fnamearr[1000000L];

/*
 *---------------------------------------------------------------------
 * readchardesc --
 *---------------------------------------------------------------------
 */

void
readchardesc(int f, chardesc *fd, int siz)
{
    uchar d;
    point p1, *pp1;
    int i;
    uchar x[2];
    if (read(f, fd, 6) <= 0)
	fprintf(stderr, "file read error (readchardesc)\n");
    pp1 = fd->v;
    siz -= 6;
    for (i = 0; i < (siz / 2); i++)
    {
	if (read(f, x, 2) <= 0)
	    fprintf(stderr, "file read error (readchardesc)\n");
	pp1->drw = (x[1] >> 7) & 1;
	pp1->py = (signed int)(x[1] & 0x7f);
	pp1->circ = (x[0] >> 7) & 1;
	pp1->px = (signed int)(x[0] & 0x7f);
	pp1 += 1;
    }
}


/*
 *---------------------------------------------------------------------
 * plot_loadfonts --
 *---------------------------------------------------------------------
 */

void
plot_loadfonts(long *which_)
{
    long which[9];
    FILE *f;
    _REC_findexarr *fix;
    fname *fnm;
    fontdesc *fft;
    plot_namerec *nm, *nm1;
    plot_fontrec *ft, *ft1;
    fchardesc cd;
    short i, j;
    uchar ch;
    long ver, ixp, nmp, ftp, offset, p, p2;
    chardesc **oldix;
    short oldnc, newnc, nn, nf;
    chardesc *loadme;
    char fn[256], fn2[256];
    boolean all, warned, failed;
    long SET[257];
    char STR1[256];
    short FORLIM;
    long SET1[257];
    short TEMP;
    short FORLIM1;
    char STR4[256];
    point *pp1;
    chardesc *cd1;

    P_setcpy(which, which_);
    f = NULL;
    all = (*which == 0L);
    P_setdiff(which, which, loadft);
    strcpy(fn, fontfn);
    while (*fn != '\0' && (all || *which != 0L))
    {
	strword(fn, fn2);
	newci_fixfname(fn2, "font", "");
	failed = true;
	TRY(try3);
	    if (f != NULL)
		f = freopen(fn2, "r", f);
	    else
		f = fopen(fn2, "r");
	    if (f == NULL)
	    {
		P_escapecode = -10;
		P_ioresult = FileNotFound;
		goto _Ltry3;
	    }
	    if (f != NULL)
	    {
		rewind(f);
	    }
	    else
		f = tmpfile();
	    if (f == NULL)
	    {
		P_escapecode = -10;
		P_ioresult = FileNotFound;
		goto _Ltry3;
	    }
	    failed = false;
	RECOVER2(try3, _Ltry3);
	    if (P_escapecode != -10)
		_Escape(P_escapecode);
	    sprintf(STR1, "Warning:  Unable to open font file %s", fn2);
	    warning(STR1);
	ENDTRY(try3);
	if (failed)
	    continue;
	/* p2c: Note: Can't interpret size in NA_NEW */
	loadme = (chardesc *)Malloc(4L); /*dummy address*/
	fread(STR1, sizeof(int32), 1, f);
	ver = (long)getintsw(STR1);
	fread(STR1, sizeof(int32), 1, f);
	ixp = (long)getintsw(STR1);
	fread(STR1, sizeof(int32), 1, f);
	nmp = (long)getintsw(STR1);
	fread(STR1, sizeof(int32), 1, f);
	ftp = (long)getintsw(STR1);
	if (ver != 1)
	{
	    printf("Font file %s is incorrect version\n", fn2);
	    _Escape(-1);
	}
	fseek(f, ixp - 1, 0);
	oldnc = plot_lastchar;
	fread(STR1, 2, 1, f);
	newnc = getshortsw(STR1);
	plot_lastchar += newnc;
	oldix = ix;
	ix = (chardesc **)Malloc(plot_lastchar * sizeof(chardesc *));
	if (oldix != NULL)
	{
	    for (i = 0; i < oldnc; i++)
		ix[i] = oldix[i];
	    Free(oldix);
	}
	offset = oldnc;
	/* p2c: Note: Can't interpret size in NA_NEW */
	fix = (_REC_findexarr *)Malloc(newnc * sizeof(_REC_findexarr));
	/* p2c: Note: Can't interpret size in FREADBYTES */
	for (i = 0; i < newnc; i++)
	{
	    fread(STR1, 4, 1, f);
	    fix[i].ptr = (long)getintsw(STR1);
	    fread(STR1, 2, 1, f);
	    fix[i].siz = getshortsw(STR1);
	}
	if (all)
	{
	    FORLIM = plot_lastchar;
	    for (i = offset; i < FORLIM; i++)
		ix[i] = loadme;
	}
	else
	{
	    FORLIM = plot_lastchar;
	    for (i = offset; i < FORLIM; i++)
		ix[i] = NULL;
	}
	warned = false;
	fseek(f, ftp - 1, 0);
	fread(STR1, 2, 1, f);
	nf = getshortsw(STR1);
	/* p2c: Note: Can't interpret size in NA_NEW */
	fft = (fontdesc *)Malloc(nf * sizeof(fontdesc));
	/* p2c: Note: Can't interpret size in FREADBYTES */
	if (bigendian)
	{
	    for (i = 0; i < nf; i++)
	    {
		fread(&(fft[i].ptr), 4, 1, f);
		fread(&(fft[i].num), 1, 1, f);
		fread(&(fft[i].height), 1, 1, f);
		fread(&(fft[i].attr), 1, 1, f);
		fread(&(fft[i].numchrs), 1, 1, f);
	    }
	}
	else
	{
	    for (i = 0; i < nf; i++)
	    {
		fread(STR1, 4, 1, f);
		fft[i].ptr = getintsw(STR1);
		fread(&(fft[i].num), 1, 1, f);
		fread(&(fft[i].height), 1, 1, f);
		fread(&(fft[i].attr), 1, 1, f);
		fread(&(fft[i].numchrs), 1, 1, f);
	    }
	}
	for (i = 0; i < nf; i++)
	{
	    if (all || P_inset(fft[i].num, which))
	    {
		P_remset(which, fft[i].num);
		P_addset(loadft, fft[i].num);
		ft = (plot_fontrec *)Malloc(sizeof(plot_fontrec));
		ft->next = plot_fontbase;
		plot_fontbase = ft;
		ft->num = fft[i].num;
		ft->height = fft[i].height;
		ft->attr = fft[i].attr;
		for (TEMP = '\0'; TEMP <= 255; TEMP++)
		{
		    ch = TEMP;
		    ft->arr[ch] = -1;
		}
		fseek(f, fft[i].ptr - 1, 0);
		FORLIM1 = fft[i].numchrs;
		for (j = 1; j <= FORLIM1; j++)
		{
		    fread(&(cd.ch), 1, 1, f);
		    fread(&(cd.reserved), 1, 1, f);
		    fread(STR1, 2, 1, f);
		    cd.num = getshortsw(STR1);
		    ft->arr[cd.ch] = cd.num + offset;
		    ix[cd.num + offset - 1] = loadme;
		}
		/* p2c: Note: Can't interpret size in FREADBYTES */
		ft1 = plot_fontbase->next;
		while (ft1 != NULL && ft1->num != ft->num)
		    ft1 = ft1->next;
		if (ft1 != NULL)
		{
		    if (!warned)
			printf("Warning: two fonts named");
		    warned = true;
		    printf(" %d", ft->num);
		}
	    }
	}
	if (warned)
	    printf(".\n");
	Free(fft);
	warned = false;
	if (all || P_inset(0, which))
	{
	    fseek(f, nmp - 1, 0);
	    fread(STR1, 2, 1, f);
	    nn = getshortsw(STR1);
	    /* p2c: Note: Can't interpret size in NA_NEW */
	    fnm = (fname *)Malloc(nn * sizeof(fname));
	    /* p2c: Note: Can't interpret size in FREADBYTES */
	    for (i = 0; i < nn; i++)
	    {
		fread(fnm[i].nam, 8, 1, f); /* read chars */
		fread(STR1, 2, 1, f);
		fnm[i].num = getshortsw(STR1);
	    }
	    for (i = 0; i < nn; i++)
	    {
		nm = (plot_namerec *)Malloc(sizeof(plot_namerec));
		nm->next = plot_namebase;
		plot_namebase = nm;
		nm->num = fnm[i].num + offset;
		ix[nm->num - 1] = loadme;
		nm->s[8] = '\0';
		strmove(8, fnm[i].nam, 1, nm->s, 1);
		strcpy(nm->s, strrtrim(strcpy(STR1, nm->s)));
		nm1 = plot_namebase->next;
		while (nm1 != NULL && strcmp(nm1->s, nm->s))
		    nm1 = nm1->next;
		if (nm1 != NULL)
		{
		    if (!warned)
			printf("Warning: two characters named");
		    warned = true;
		    printf(" %s", nm->s);
		}
	    }
	    Free(fnm);
	}
	if (warned)
	    printf(".\n");
	p = -1;
	for (i = 0; i < newnc; i++)
	{
	    if (ix[i + offset] == loadme)
	    {
		p2 = fix[i].ptr;
		if (p2 != p)
		{
		    fseek(f, p2 - 1, 0);
		    p = p2;
		}
		/* p2c: Note: Can't interpret size in NA_NEW */
		ix[i + offset] =
			(chardesc *)Malloc(sizeof(point) * fix[i].siz + 1);
		/* p2c: Note: Can't interpret size in FREADBYTES */

		/* readchardesc(fileno(f),(chardesc *)ix[i+offset],fix[i].siz); */
		/* code below replaces above commented-out line */

		cd1 = (chardesc *)ix[i + offset];
		fread(cd1, 6, 1, f); /* read chars */
		pp1 = cd1->v;
		for (j = 0; j < ((fix[i].siz - 6) / 2); j++)
		{
		    fread(STR1, 2, 1, f); /* reading fields */
		    pp1[j].drw = (STR1[1] >> 7) & 1;
		    pp1[j].py = (signed int)(STR1[1] & 0x7f);
		    pp1[j].circ = (STR1[0] >> 7) & 1;
		    pp1[j].px = (signed int)(STR1[0] & 0x7f);
		}

		/* end of replaced code */

		p += fix[i].siz;
	    }
	}
	Free(fix);
	if (f != NULL)
	    fclose(f);
	f = NULL;
    }
    for (i = 0; i <= 255; i++)
    {
	if (P_inset(i, which))
	{
	    sprintf(STR1, "Warning:  Font %d was not found!", i);
	    warning(STR1);
	}
    }
    if (f != NULL)
	fclose(f);
} /*loadfonts*/


/*
 *---------------------------------------------------------------------
 * plot_morefontset --
 *---------------------------------------------------------------------
 */

void
plot_morefontset(char *fn, long *which)
{
    plot_fontfile(fn);
    plot_loadfonts(which);
}


/*
 *---------------------------------------------------------------------
 * plot_readfontset --
 *---------------------------------------------------------------------
 */

void
plot_readfontset(char *fn, long *which)
{
    plot_initfonts();
    plot_morefontset(fn, which);
}


/*
 *---------------------------------------------------------------------
 * plot_readfont --
 *---------------------------------------------------------------------
 */

void
plot_readfont(char *fn)
{
    long SET[9];

    plot_readfontset(fn, P_expset(SET, 0L));
}


/*
 *---------------------------------------------------------------------
 * plot_ctrlchars --
 *---------------------------------------------------------------------
 */

void
plot_ctrlchars(char *pref, char *chrs_)
{
    char chrs[256];

    strcpy(chrs, chrs_);
    if (strlen(prefchar) > 1)
	prefchar[1] = '\0';
    strcpy(prefchar, pref);
    if (strlen(chrs) > 10)
	chrs[10] = '\0';
    strcpy(ctrlchars, chrs);
    ucase(ctrlchars);
    strcpy(ctrllchars, ctrlchars);
    lcase(ctrllchars);
}


/*
 *---------------------------------------------------------------------
 * plot_selfont --
 *---------------------------------------------------------------------
 */

void
plot_selfont(long num)
{
    plot_fontrec *ft;
    long SET[257];

    plot_loadfonts(P_addset(P_expset(SET, 0L), (int)num));
    ft = plot_fontbase;
    while (ft != NULL && ft->num != num)
	ft = ft->next;
    if (ft != NULL)
	curft = ft;
}


/*
 *---------------------------------------------------------------------
 * plot_height --
 *---------------------------------------------------------------------
 */

long
plot_height(void)
{
    if (curft != NULL)
	return (curft->height);
    else
	return 1;
}


/*
 *---------------------------------------------------------------------
 * plotsize --
 *---------------------------------------------------------------------
 */

static void
plotsize(void)
{
    csn = cscsc * csnum;
    csd = cssc * csden;
    csnyy = csn * csnc * csav / (scale_ * csad);
    csnxy = csn * csns * csav / (scale_ * csad);
    csnyx = -(csn * csns * csah / (scale_ * csad));
    csnxx = csn * csnc * csah / (scale_ * csad);
    csdsc = csd * scale_;
}


/*
 *---------------------------------------------------------------------
 * plot_charsize --
 *---------------------------------------------------------------------
 */

void
plot_charsize(long num, long den, long scale)
{
    if (den == 0)
	_Escape(-5);
    csnum = num;
    csden = den;
    if (scale != 0)
	cssc = labs(scale);
    else
	cssc = 1;
    cscsc = cssc;
    plotsize();
}


/*
 *---------------------------------------------------------------------
 * plot_charscale --
 *---------------------------------------------------------------------
 */

void
plot_charscale(long scale)
{
    cscsc = scale;
    plotsize();
}


/*
 *---------------------------------------------------------------------
 * plot_charorient --
 *---------------------------------------------------------------------
 */

void
plot_charorient(double theta, boolean mirrorx)
{
    if (theta == 0)
    {
	csnc = scale_;
	csns = 0;
    }
    else if (theta == 90)
    {
	csnc = 0;
	csns = scale_;
    }
    else if (theta == 180)
    {
	csnc = -scale_;
	csns = 0;
    }
    else if (theta == 270)
    {
	csnc = 0;
	csns = -scale_;
    }
    else
    {
	csnc = (long)(cos(theta * pi / 180) * scale_);
	csns = (long)(sin(theta * pi / 180) * scale_);
    }
    if (mirrorx)
	csah = -1;
    else
	csah = 1;
    csth = theta;
    csav = 1;
    csad = 1;
    plotsize();
}


/*
 *---------------------------------------------------------------------
 * plot_charaspect --
 *---------------------------------------------------------------------
 */

void
plot_charaspect(long horiz, long vert, long den)
{
    csah = horiz;
    csav = vert;
    csad = den;
    plotsize();
}


/*
 *---------------------------------------------------------------------
 * plot_charnum --
 *---------------------------------------------------------------------
 */

long
plot_charnum(char ch)
{
    if (curft == NULL)
	return -1;
    else
	return (curft->arr[ch]);
}


/*
 *---------------------------------------------------------------------
 * plot_charname --
 *---------------------------------------------------------------------
 */

long
plot_charname(char *s)
{
    plot_namerec *nm;

    nm = plot_namebase;
    while (nm != NULL && strcmp(nm->s, s))
	nm = nm->next;
    if (nm == NULL)
	return -1;
    else
	return (nm->num);
}


/*
 *---------------------------------------------------------------------
 * plot_ssoffset --
 *---------------------------------------------------------------------
 */

void
plot_ssoffset(long sub, long sup, long den)
{
    sbo = sub;
    spo = sup;
    sod = den;
}


/*
 *---------------------------------------------------------------------
 * plotchar --
 *---------------------------------------------------------------------
 */

static void
plotchar(long *x, long *y, long num)
{
    short i;
    long xx, yy, x0, y0, x1, y1, x2, y2, x3, y3;
    double rad;
    chardesc *cd;
    short FORLIM;
    point *pt;

    defpen();
    x3 = -1000;
    y3 = -1000;
    xx = *x * sc;
    yy = *y * sc;
    if (1 > num || num > plot_lastchar)
	return;
    cd = ix[num - 1];
    FORLIM = cd->numpts;
    for (i = 0; i < FORLIM; i++)
    {
	pt = &cd->v[i];
	if (pt->circ)
	{
	    rad = (double)((labs(x0 - SEXT(pt->px, 7)) +
			    labs(y0 - SEXT(pt->py, 7))) *
			   csn * sc) /
		  csdsc;
	    pcircle(0L, rad, rad);
	    x3 = -1000;
	}
	else
	{
	    x0 = SEXT(pt->px, 7);
	    y0 = SEXT(pt->py, 7);
	    x1 = (SEXT(pt->px, 7) - SEXT(cd->xleft, 8)) * sc;
	    y1 = (SEXT(cd->ybase, 8) - SEXT(pt->py, 7)) * sc;
	    x2 = (xx + x1 * csnxx + y1 * csnyx) / csdsc;
	    y2 = (yy + x1 * csnxy + y1 * csnyy) / csdsc;
	    if (pt->drw)
		pdraw(x2, y2);
	    else if (quality || labs(x2 - x3) + labs(y2 - y3) > 1)
		pmove(x2, y2);
	    x3 = x2;
	    y3 = y2;
	}
    }
    *x += cd->width * csnxx;
    *y += cd->width * csnxy;
}


/*
 *---------------------------------------------------------------------
 * plot_char --
 *---------------------------------------------------------------------
 */

void
plot_char(long x, long y, long num)
{
    if (csd == 0)
	plotsize();
    x = (x - orgx) * csd;
    y = (y - orgy) * csd;
    plotchar(&x, &y, num);
}


/* Context shared by plotstring() and its nested helper functions */
struct plotstring_ctx
{
    long *x, *y;
    char *s;
    boolean plotit;
    short i, j;
};

/*
 *---------------------------------------------------------------------
 * strnum --
 *---------------------------------------------------------------------
 */

static long
strnum(boolean binary, char term, struct plotstring_ctx *ctx)
{
    long Result, n;

    if (binary)
    {
	if (ctx->i > strlen(ctx->s))
	    return 0;
	Result = ctx->s[ctx->i - 1];
	ctx->i++;
	return Result;
    }
    else
    {
	n = 0;
	while (ctx->i <= strlen(ctx->s) && ctx->s[ctx->i - 1] != term)
	{
	    if (isdigit(ctx->s[ctx->i - 1]))
		n = n * 10 + ctx->s[ctx->i - 1] - 48;
	    ctx->i++;
	}
	if (ctx->i <= strlen(ctx->s))
	    ctx->i++;
	return n;
    }
    return Result;
}

/*
 *---------------------------------------------------------------------
 * substr_ --
 *---------------------------------------------------------------------
 */

static void
substr_(struct plotstring_ctx *ctx)
{
    char ch;
    long x0, y0, num;
    plot_fontrec *orgft;
    boolean done, flag;
    chardesc *cd;

    done = false;
    while (ctx->i <= strlen(ctx->s) && !done)
    {
	ch = ctx->s[ctx->i - 1];
	ctx->i++;
	ctx->j = strlen(ctrlchars);
	if (*prefchar != '\0')
	{
	    if (ch == prefchar[0] && ctx->i <= strlen(ctx->s))
	    {
		ch = ctx->s[ctx->i - 1];
		ctx->i++;
	    }
	    else
		ctx->j = 0;
	}
	if (ch == '\0' && ctx->j > 1)
	    ctx->j = 1;
	while (ctx->j >= 1 && ch != ctrlchars[ctx->j - 1] &&
	       ch != ctrllchars[ctx->j - 1])
	    ctx->j--;
	switch (ctx->j)
	{
	    case 1: /*end*/
		done = true;
		break;

	    case 2:
	    case 3: /*font*/
		orgft = curft;
		num = strnum(ctx->j & 1, ';', ctx);
		if (!fast)
		    plot_selfont(num);
		substr_(ctx);
		curft = orgft;
		break;

	    case 4:
	    case 5: /*scale*/
		x0 = cscsc;
		cscsc = strnum(ctx->j & 1, ';', ctx);
		plotsize();
		substr_(ctx);
		cscsc = x0;
		plotsize();
		break;

	    case 6: /*subscript*/
		flag = (cscsc > 1);
		if (flag)
		    cscsc--;
		plotsize();
		*ctx->x -= curft->height * csnyx * sbo / sod;
		*ctx->y -= curft->height * csnyy * sbo / sod;
		substr_(ctx);
		*ctx->x += curft->height * csnyx * sbo / sod;
		*ctx->y += curft->height * csnyy * sbo / sod;
		if (flag)
		    cscsc++;
		plotsize();
		break;

	    case 7: /*superscript*/
		flag = (cscsc > 1);
		if (flag)
		    cscsc--;
		plotsize();
		*ctx->x += curft->height * csnyx * spo / sod;
		*ctx->y += curft->height * csnyy * spo / sod;
		substr_(ctx);
		*ctx->x -= curft->height * csnyx * spo / sod;
		*ctx->y -= curft->height * csnyy * spo / sod;
		if (flag)
		    cscsc++;
		plotsize();
		break;

	    case 8: /*underline*/
		x0 = *ctx->x;
		y0 = *ctx->y;
		substr_(ctx);
		if (ctx->plotit)
		{
		    pmove((x0 - curft->height * csnyx / 5) * sc / csdsc,
			  (y0 - curft->height * csnyy / 5) * sc / csdsc);
		    pdraw((*ctx->x - curft->height * csnyx / 5) * sc / csdsc,
			  (*ctx->y - curft->height * csnyy / 5) * sc / csdsc);
		}
		break;

	    case 9: /*overline*/
		x0 = *ctx->x;
		y0 = *ctx->y;
		substr_(ctx);
		if (ctx->plotit)
		{
		    pmove((x0 + curft->height * csnyx * 6 / 5) * sc / csdsc,
			  (y0 + curft->height * csnyy * 6 / 5) * sc / csdsc);
		    pdraw((*ctx->x + curft->height * csnyx * 6 / 5) * sc /
				  csdsc,
			  (*ctx->y + curft->height * csnyy * 6 / 5) * sc /
				  csdsc);
		}
		break;

	    default:
		ctx->j = plot_charnum(ch);
		if (ctx->j >= 0)
		{
		    if (ctx->plotit)
			plotchar(ctx->x, ctx->y, (long)ctx->j);
		    else
		    {
			cd = ix[ctx->j - 1];
			*ctx->x += cd->width * csnxx;
			*ctx->y += cd->width * csnxy;
		    }
		}
		break;
	}
    }
}


/*
 *---------------------------------------------------------------------
 * plotstring --
 *---------------------------------------------------------------------
 */

static void
plotstring(long *x_, long *y_, char *s_, boolean plotit_)
{
    struct plotstring_ctx ctx;

    ctx.x = x_;
    ctx.y = y_;
    ctx.s = s_;
    ctx.plotit = plotit_;
    if (csd == 0)
	plotsize();
    TRY(try4);
	if (curft != NULL)
	{
	    ctx.i = 1;
	    do
	    {
		substr_(&ctx);
	    } while (ctx.i <= strlen(ctx.s));
	}
    RECOVER(try4);
	if (P_escapecode == -20)
	    _Escape(P_escapecode);
	printf("\007Error %d in PLOT_STRING\n", P_escapecode);
    ENDTRY(try4);
}


/*
 *---------------------------------------------------------------------
 * stringlen --
 *---------------------------------------------------------------------
 */

static void
stringlen(long *x, long *y, char *s_)
{
    char s[256];

    strcpy(s, s_);
    *x = 0;
    *y = 0;
    plotstring(x, y, s, false);
}


/*
 *---------------------------------------------------------------------
 * plot_stringrel --
 *---------------------------------------------------------------------
 */

void
plot_stringrel(char *s_)
{
    char s[256];
    long x, y;

    strcpy(s, s_);
    x = (xpos - orgx) * csd;
    y = (ypos - orgy) * csd;
    plotstring(&x, &y, s, true);
    xpos = x / csd + orgx;
    ypos = y / csd + orgy;
}


/*
 *---------------------------------------------------------------------
 * candotext --
 *---------------------------------------------------------------------
 */

static boolean
candotext(long x, long y, char *s, long mode)
{
    defpen();
    rec.act = plot_act_text;
    plot_xform(x, y, &rec.x1, &rec.y1);
    if (rotate)
    {
	rec.x2 = mode;
	rec.q2.r = csth - 90.0;
    }
    else
    {
	rec.x2 = mode;
	rec.q2.r = csth;
    }
    if (curft == NULL)
	rec.y2 = 0;
    else
	rec.y2 = curft->num;
    rec.q1.sp1 = s;
    rec.q1.i2 = cscsc * scale_ / cssc;
    rec.q3.i1 = csnum * sc;
    rec.q3.i2 = csden * scale_;
    if (proc.link != NULL)
	(*(void (*)(plot_devrec *rec, void *_link))proc.proc)(&rec, proc.link);
    else
	(*(void (*)(plot_devrec *rec))proc.proc)(&rec);
    return (rec.q1.i1 == 0);
}


/*
 *---------------------------------------------------------------------
 * plot_string --
 *---------------------------------------------------------------------
 */

void
plot_string(long x, long y, char *s_)
{
    char s[256];

    strcpy(s, s_);
    if (candotext(x, y, s, 1L))
	return;
    x = (x - orgx) * csd;
    y = (y - orgy) * csd;
    plotstring(&x, &y, s, true);
}


/*
 *---------------------------------------------------------------------
 * plot_rightstring --
 *---------------------------------------------------------------------
 */

void
plot_rightstring(long x, long y, char *s_)
{
    char s[256];
    long x1, y1;

    strcpy(s, s_);
    if (candotext(x, y, s, 3L))
	return;
    stringlen(&x1, &y1, s);
    x = (x - orgx) * csd - x1;
    y = (y - orgy) * csd - y1;
    plotstring(&x, &y, s, true);
}


/*
 *---------------------------------------------------------------------
 * plot_centerstring --
 *---------------------------------------------------------------------
 */

void
plot_centerstring(long x, long y, char *s_)
{
    char s[256];
    long x1, y1;

    strcpy(s, s_);
    if (candotext(x, y, s, 2L))
	return;
    stringlen(&x1, &y1, s);
    x = (x - orgx) * csd - x1 / 2;
    y = (y - orgy) * csd - y1 / 2;
    plotstring(&x, &y, s, true);
}


/*
 *---------------------------------------------------------------------
 * plot_genstring --
 *---------------------------------------------------------------------
 */

void
plot_genstring(long x, long y, char *orient_, char *s_)
{
    char orient[256], s[256];
    long i, x1, y1;

    strcpy(orient, orient_);
    strcpy(s, s_);
    strlower(orient, orient);
    if (!strcmp(orient, "ll"))
	i = 1;
    else if (!strcmp(orient, "lc"))
	i = 2;
    else if (!strcmp(orient, "lr"))
	i = 3;
    else if (!strcmp(orient, "cr"))
	i = 4;
    else if (!strcmp(orient, "ur"))
	i = 5;
    else if (!strcmp(orient, "uc"))
	i = 6;
    else if (!strcmp(orient, "ul"))
	i = 7;
    else if (!strcmp(orient, "cl"))
	i = 8;
    else if (!strcmp(orient, "cc"))
	i = 9;
    else
    {
	strcpy(orient, "ll");
	i = 1;
    }
    if (candotext(x, y, s, i))
	return;
    if (curft == NULL) /* no font loaded (e.g. font file missing) */
	return;
    x = (x - orgx) * csd;
    y = (y - orgy) * csd;
    if (strcmp(orient, "ll"))
    {
	stringlen(&x1, &y1, s);
	if (orient[0] == 'u')
	{
	    x -= curft->height * csnyx;
	    y -= curft->height * csnyy;
	}
	else if (orient[0] == 'c')
	{
	    x -= curft->height * csnyx / 2;
	    y -= curft->height * csnyy / 2;
	}
	if (orient[1] == 'r')
	{
	    x -= x1;
	    y -= y1;
	}
	else if (orient[1] == 'c')
	{
	    x -= x1 / 2;
	    y -= y1 / 2;
	}
    }
    plotstring(&x, &y, s, true);
}


/*
 *---------------------------------------------------------------------
 * plot_stringwidth --
 *---------------------------------------------------------------------
 */

long
plot_stringwidth(char *s)
{
    long x1, y1;

    stringlen(&x1, &y1, s);
    return ((x1 + y1) / csd);
}


/*plot*/


/* End. */
