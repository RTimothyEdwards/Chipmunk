#ifndef PLOT_H
#define PLOT_H


#include <p2c/newasm.h>


#define plot_numscreenpens 8


/* unused */


typedef struct plot_namerec
{
    char s[9];
    short num;
    struct plot_namerec *next;
} plot_namerec;

typedef struct plot_fontrec
{
    uchar num, height, attr;
    short arr[256];
    struct plot_fontrec *next;
} plot_fontrec;

typedef enum
{
    plot_act_init,
    plot_act_finish,
    plot_act_clip,
    plot_act_raise,
    plot_act_lower,
    plot_act_view,
    plot_act_quality,
    plot_act_fast,
    plot_act_move,
    plot_act_draw,
    plot_act_ellipse,
    plot_act_color,
    plot_act_style,
    plot_act_pattern,
    plot_act_text,
    plot_act_box,
    plot_act_polygon
} plot_devaction;

typedef struct plot_devrec
{
    plot_devaction act;
    long x1, y1, x2, y2;
    na_quadword q1, q2, q3;
} plot_devrec;


extern plot_fontrec *plot_fontbase;
extern plot_namerec *plot_namebase;
extern long plot_lastchar, plot_bx1, plot_bx2, plot_by1, plot_by2;
extern long plot_screenpen[plot_numscreenpens];


extern void plot_p1p2(long x1, long y1, long x2, long y2);
extern void plot_init(long addr, char sizecode);
extern void plot_warminitscreen(long x1, long y1, long x2, long y2);
extern void plot_initfile(FILE **f, char sizecode, boolean hascircles);
extern void plot_initps(FILE **f);
extern void plot_initff(FILE **f);
extern void plot_window(long x1, long y1, long x2, long y2);
extern void plot_pwindow(long x1, long y1, long x2, long y2);
extern void plot_lwindow(long x1, long y1, long x2, long y2);
extern void plot_getwindow(long *x1, long *y1, long *x2, long *y2);
extern void plot_out(char *s);

/* no longer supported */

/* no longer supported */
extern void plot_lift(void);
extern void plot_view(void);
extern void plot_finish(void);
extern void plot_quality(void);
extern void plot_fast(void);
extern void plot_velocity(double vel);
extern void plot_color(long c);
extern void plot_clip(void);
extern void plot_xform(long x, long y, long *xx, long *yy);
extern void plot_rxform(double x, double y, long *xx, long *yy);
extern void plot_unxform(long xx, long yy, long *x, long *y);
extern void plot_relxform(long x, long y, long *xx, long *yy);
extern void plot_rrelxform(double x, double y, long *xx, long *yy);
extern void plot_linestyle(long num);
extern void plot_linewidth(double num);
extern void plot_move(long x, long y);
extern void plot_draw(long x, long y);
extern void plot_rmove(double x, double y);
extern void plot_rdraw(double x, double y);
extern void plot_box(long x1, long y1, long x2, long y2, long pat);
extern void plot_rellipse(long x1, long y1, double rx, double ry, long pat);
extern void plot_rrellipse(double x1, double y1, double rx, double ry,
			   long pat);
extern void plot_bezier(long x1, long y1, long x2, long y2, long x3, long y3,
			long x4, long y4, long epsilon);
extern void plot_rbezier(double x1, double y1, double x2, double y2, double x3,
			 double y3, double x4, double y4, long epsilon);
extern void plot_polygon(long n, long *x, long *y, long pat);
extern void plot_roundbox(long x1, long y1, long x2, long y2, long rx, long ry,
			  long pat);
extern void plot_rroundbox(double x1, double y1, double x2, double y2,
			   double rx, double ry, long pat);
extern void plot_initfonts(void);
extern void plot_fontfile(char *fn);
extern void plot_loadfonts(long *which);
extern void plot_ctrlchars(char *pref, char *chrs);
extern void plot_selfont(long num);
extern long plot_height(void);
extern void plot_charsize(long num, long den, long scale);
extern void plot_charorient(double theta, boolean mirrorx);
extern long plot_charnum(char ch);
extern long plot_charname(char *s);
extern void plot_char(long x, long y, long num);
extern void plot_string(long x, long y, char *s);
extern void plot_rightstring(long x, long y, char *s);
extern void plot_centerstring(long x, long y, char *s);
extern void plot_genstring(long x, long y, char *orient, char *s);
extern long plot_stringwidth(char *s);
extern void plot_headerfile(char *fn, boolean incflag);


#endif /* PLOT_H */

/* End. */
