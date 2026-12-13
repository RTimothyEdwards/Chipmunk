#ifndef MATH_H
#define MATH_H


#include <p2c/newasm.h>


#define ma_maxreal 1.797073134862315e308
#define ma_eps 1.110765125711e-16
#define ma_minreal (-ma_maxreal)
#define ma_pi 3.1415926535897932384
#define ma_2pi 6.2831853071795864768
#define ma_hpi 1.5707963267948966192
#define ma_ln10 2.3025850929940456840
#define ma_iln10 0.4342944819032518277
#define ma_dr 0.0174532925199433
#define ma_rd 57.2957795130823


#define ma_fmt_vprec 1
#define ma_fmt_usej 2
#define ma_fmt_usespace 4
#define ma_fmt_useparen 8


/* obsolete -- use initrandom/seedrandom */
extern double ma_rtrunc(double r);
extern double ma_max2(double a, double b);
extern char *ma_strfmtreal(char *ma_Result, double r, long wid, long prec);
extern double ma_log(double r);
extern double ma_tentox(double x);
extern double ma_ytoi(double y, long i);
extern double ma_ytox(double y, double x);
extern double ma_tan(double r);

/* = arctan(r1/r2) */

/* a >= b */
extern long ma_rand2(long min, long max);
extern double ma_urandom(void *s);
extern long ma_irandom(void *s, long min, long max);
extern double ma_rrandom(void *s, double min, double max);


#endif /* MATH_H */

/* End. */
