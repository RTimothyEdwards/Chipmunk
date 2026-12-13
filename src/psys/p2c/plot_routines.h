#ifndef PLOT_ROUTINES_H
#define PLOT_ROUTINES_H


#include <p2c/sysglobals.h>
#include <p2c/plot.h>
#include <p2c/newasm.h>


#define mam_x 1
#define mam_y 2
#define mam_y2 3

#define mam_defcharsize 0.018

/* 1/55 */
#define mam_deftitlesize 0.025

/* 1/40 */
#define mam_defsymbolxoff (-0.3125)

/* optimized for "*" in font 2 */
#define mam_defsymbolyoff (-0.69)


/* For internal use, or for use with mam_new */
/* For lazy users to pass in */
/* Initialization & exit */


/* obsolete */
/* The axes of a plot */
#define XAXIS 0
#define YAXIS 1
#define Y2AXIS 2

extern void mam_init_generic(void);
extern void mam_setup_generic(void);
extern void mam_close_generic(void);

/* Allocate a variable-sized vector */

/* Scaling the data */
extern double mam_log(double x);

/* see also log(x) in MATH module */
extern void mam_scale_generic(long axis, double **x, long len);
extern void mam_range(long axis, double min, double max);
extern void mam_getrange(long axis, double *min, double *max, double *interval);

/* integers only */

/* engineering notation */

/* floating notation */

/* decimal notation */

/* Setting & drawing the axes */
extern void mam_axis(char *xtitle, char *xunits, char *xplottype, char *ytitle,
		     char *yunits, char *yplottype);
extern void mam_drawborder(void);
extern void mam_drawaxes(void);

/* Low-level graphics */

/* These names are BAD to export! */

/* -- DAVE 11/10/87 */

/* Plotting the data */
extern void mam_plot(double **x, double **y, long len);
extern void mam_splot(double **x, double **y, long len, char symbol);

/* Plotting other stuff */
extern void mam_title(char *s);

/* MAS 11/4/86 */

/* Setting up internal parameters */

/* size of all characters */

/* font for everything */
extern void mam_color(long col);

/* color for everything */
extern void mam_axissize(double frac);

/* set size of axis names only */
extern void mam_axiscolor(long col);
extern void mam_labelsize(double frac);

/* set size of axis values only */
extern void mam_labelcolor(long col);

/* set size of title string only */
extern void mam_titlecolor(long col);

/* set size of symbol character only */
extern void mam_symbolfont(long num);
extern void mam_symbolcolor(long col);
extern void mam_symboloffset(double xfrac, double yfrac);

/* size of tick marks */
extern void mam_tickcolor(long col);
extern void mam_bordercolor(long col);
extern void mam_datacolor(long col);
extern void mam_datastyle(long style);

/* *** some random data analysis stuff, added by Mass *** */


extern long lowerfudge;


#endif /* PLOT_ROUTINES_H */

/* End. */
