#ifndef MATHLIB_H
#define MATHLIB_H


#include "newasm.h"


#define ma_ln10 2.3025850929940456840
#define ma_iln10 0.4342944819032518277


#define ma_fmt_vprec 1


extern double ma_rtrunc(double r);
extern double ma_max2(double a, double b);
extern char *ma_strfmtreal(char *ma_Result, double r, long wid, long prec);
extern double ma_log(double r);
extern double ma_tentox(double x);
extern double ma_ytoi(double y, long i);
extern double ma_ytox(double y, double x);
extern double ma_tan(double r);


/* a >= b */
extern long ma_rand2(long min, long max);
extern double ma_urandom(void *s);
extern long ma_irandom(void *s, long min, long max);
extern double ma_rrandom(void *s, double min, double max);


#endif /* MATHLIB_H */

/* End. */
