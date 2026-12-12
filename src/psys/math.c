/* Output from P2C, the Pascal-to-C translator */
/* From input file "math.text" */


#include <p2c/p2c.h>


#include <p2c/math.h>

/* Global variables declared in math.h */


#include <p2c/newci.h>
#include <p2c/rnd.h>
#include <p2c/sysglobals.h>


#define rshufsize 17

#define ifactmaxfast 12    /*largest n such that n! fits in an integer*/
#define lnfactmaxfast 25   /*largest n before we switch to gamma function*/
#define lnfactcachesize 25 /*size of lnfactorial cache, >= lnfactmaxfast*/


typedef struct rstaterec
{
    long seed, index;
    long shuf[rshufsize];
    long n_seed;
    double n_next;
} rstaterec;


static rstaterec sysrstaterec, *sysrstate;
static boolean sysrstinit; /*will be initialized to zero by the loader*/


/*
 *---------------------------------------------------------------------
 * ma_rtrunc --
 *---------------------------------------------------------------------
 */

double
ma_rtrunc(double r)
{
    boolean minus;
    double r2;
    long scale;

    if (r < 0)
    {
	minus = true;
	r = -r;
    }
    else
	minus = false;
    if (r <= LONG_MAX)
	r = (long)r;
    else
    {
	if (r <= 1e17)
	{ /*note 1e17<<sqr(maxint)*/
	    r2 = r;
	    scale = 0;
	    while (r2 > LONG_MAX)
	    {
		scale++;
		r2 /= 10;
	    }
	    r2 = (long)r2;
	    while (scale > 0)
	    {
		r2 *= 10;
		scale--;
	    }
	    r = (long)(r - r2) + r2;
	}
    }
    if (minus)
	return (-r);
    else
	return r;
}


/*
 *---------------------------------------------------------------------
 * ma_max2 --
 *---------------------------------------------------------------------
 */

double
ma_max2(double a, double b)
{
    if (a > b)
	return a;
    else
	return b;
}


/* String munching */

/*
 *---------------------------------------------------------------------
 * formatreal --
 *---------------------------------------------------------------------
 */

static void
formatreal(char *buf, double r, long wid, long prec, long flags, double minv,
	   double maxv)
{
    long i, pwid, maxlen, expon;
    boolean nowid, carry, minus;
    char text[256];

    buf[0] = '\0';
    nowid = (wid < 0);
    minus = (r < 0);
    if (minus)
    {
	r = -r;
	wid--;
    }
    if (maxv == 0)
    {
	if (nowid)
	    maxv = 1e9;
	else
	{
	    switch (wid)
	    {
		case 0:
		case 1:
		case 2:
		case 3:
		case 4:
		    maxv = 1e4;
		    break;

		case 5:
		    maxv = 1e5;
		    break;

		case 6:
		    maxv = 1e6;
		    break;

		case 7:
		    maxv = 1e7;
		    break;

		case 8:
		    maxv = 1e8;
		    break;

		case 9:
		    maxv = 1e9;
		    break;

		case 10:
		    maxv = 1e10;
		    break;

		case 11:
		    maxv = 1e11;
		    break;

		case 12:
		    maxv = 1e12;
		    break;

		case 13:
		    maxv = 1e13;
		    break;

		case 14:
		    maxv = 1e14;
		    break;

		case 15:
		    maxv = 1e15;
		    break;

		default:
		    maxv = 1e16;
		    break;
	    }
	}
    }
    if (r < minv && r != 0 || r >= maxv)
    {
	if (nowid)
	{
	    sprintf(buf, "%.5E", r);
	}
	else
	{
	    sprintf(buf, "%50.43E", r);
	}
    }
    else
    {
	if (prec >= 0)
	{
	    sprintf(buf, "%50.*f", (int)prec, r);
	    if (prec == 0)
		strcat(buf, ".");
	}
	else if (nowid)
	{
	    sprintf(buf, "%50.9f", r);
	}
	else
	{
	    sprintf(buf, "%50.18f", r);
	}
    }
    i = strposc(buf, 'E', 1L);
    if (i == 0)
	expon = LONG_MAX;
    else
    {
	expon = strtol(buf + i, NULL, 10);
	buf[i - 1] = '\0';
	if (expon < 0)
	    wid--;
	if (labs(expon) >= 10)
	{
	    if (labs(expon) >= 100)
		wid -= 4;
	    else
		wid -= 3;
	}
	else
	    wid -= 2;
    }
    if (strends(buf, " "))
	strrtrim(buf);
    if (*buf == ' ')
    {
	strtriml(buf);
    }
    if (nowid)
	pwid = LONG_MAX;
    else
    {
	if (expon != LONG_MAX && prec >= 0)
	    pwid = P_imin2(prec + (prec > 0) + 1, wid);
	else
	    pwid = wid;
    }
    if (strlen(buf) > pwid)
    {
	i = strposc(buf, '.', 1L);
	maxlen = P_imax2(pwid, i);
	carry = (buf[maxlen] >= '5');
	buf[maxlen] = '\0';
	while (carry && maxlen >= 1)
	{
	    if (buf[maxlen - 1] == '.')
	    {
		maxlen--;
		continue;
	    }
	    buf[maxlen - 1]++;
	    carry = (buf[maxlen - 1] > '9');
	    if (!carry)
		break;
	    buf[maxlen - 1] = '0';
	    maxlen--;
	}
	if (carry)
	{
	    sprintf(buf, "1%s", strcpy(text, buf));
	    if (strends(buf, "0"))
		buf[strlen(buf) - 1] = '\0';
	}
    }
    if (prec < 0 || (flags & ma_fmt_vprec) != 0)
    {
	while (buf[strlen(buf) - 1] == '0')
	    buf[strlen(buf) - 1] = '\0';
    }
    if ((prec != 0 || expon != LONG_MAX) && buf[strlen(buf) - 1] == '.')
	buf[strlen(buf) - 1] = '\0';
    if (minus)
    {
	i = strlen(buf);
	while (i >= 1 &&
	       (buf[i - 1] == 'e' || buf[i - 1] == '.' || buf[i - 1] == '0'))
	    i--;
	if (i > 0)
	{
	    sprintf(buf, "-%s", strcpy(text, buf));
	    wid++;
	}
    }
    if ((long)strlen(buf) < wid)
    {
	sprintf(text, "%*s%s", (int)(wid - strlen(buf)), "", buf);
	strcpy(buf, text);
    }
    if (expon != LONG_MAX)
    {
	strcat(buf, "e");
	sprintf(buf + strlen(buf), "%ld", expon);
    }
}


/*
 *---------------------------------------------------------------------
 * ma_strfmtreal --
 *---------------------------------------------------------------------
 */

char *
ma_strfmtreal(char *ma_Result, double r, long wid, long prec)
{
    char s[256];

    formatreal(s, r, wid, prec, 0L, 1e-2, 0.0);
    return strcpy(ma_Result, s);
}


/* Logarithms and roots */

/*
 *---------------------------------------------------------------------
 * ma_log --
 *---------------------------------------------------------------------
 */

double
ma_log(double r)
{
    return (log(r) * ma_iln10);
}


/*
 *---------------------------------------------------------------------
 * ma_ytoi --
 *---------------------------------------------------------------------
 */

double
ma_ytoi(double y, long i)
{
    double yy;

    if (y == 0.0)
    {
	if (i <= 0) /*"divide by zero"*/
	    _Escape(-5);
	else
	    return 0.0;
    }
    else
    {
	if (i < 0)
	{
	    y = 1 / y;
	    i = -i;
	}
	if (i & 1)
	    yy = y;
	else
	    yy = 1.0;
	while (i > 1)
	{
	    i /= 2;
	    y *= y;
	    if (i & 1)
		yy *= y;
	}
	return yy;
    }
}


/*
 *---------------------------------------------------------------------
 * ma_ytox --
 *---------------------------------------------------------------------
 */

double
ma_ytox(double y, double x)
{
    long i;

    if (fabs(x) <= LONG_MAX)
    {
	if (x == 0.5)
	    return sqrt(y);
	else
	{
	    i = (long)floor(x + 0.5);
	    if (i == x)
		return (ma_ytoi(y, i));
	    else
		return exp(x * log(y));
	}
    }
    else
    {
	if (y == 0)
	    return 0.0;
	else
	    return exp(x * log(y));
    }
}


/*
 *---------------------------------------------------------------------
 * ma_tentox --
 *---------------------------------------------------------------------
 */

/* Warning: this is almost, but not quite, monotonic*/
double
ma_tentox(double x)
{
    long i;

    if (x < -1000)
	return 0.0;
    else
    {
	i = (long)floor(x + 0.5);
	if (i == x)
	    return (ma_ytoi(10.0, i));
	else
	    return exp(x * ma_ln10);
    }
}


/*
 *---------------------------------------------------------------------
 * ma_tan --
 *---------------------------------------------------------------------
 */

double
ma_tan(double r)
{
    return (sin(r) / cos(r));
}


#define c1_ 76.18009173 /*from Numerical Recipes*/
#define c2_ (-86.50532033)
#define c3 24.01409822
#define c4 (-1.231739516)
#define c5 0.120858003e-2
#define c6 (-0.536282e-5)
#define stp 2.50662827465 /*sqrt(2*pi)*/


#undef c1_
#undef c2_
#undef c3
#undef c4
#undef c5
#undef c6
#undef stp


typedef long tabletype[ifactmaxfast + 1];


const tabletype table = { 1,        1,         2,         6,      24,
			  120,      720,       5040,      40320L, 362880L,
			  3628800L, 39916800L, 479001600L };


/* Context shared by ma_strsubreadcomplex() and its nested helper functions */
struct ma_strsubreadcomplex_ctx
{
    char *buf;
    double sign;
    long i;
};


/* Shuffled/seeded random number generator */
/* Various algorithms taken from chapter 7 of "Numerical Recipes" */

/*
 *---------------------------------------------------------------------
 * seedrand --
 *---------------------------------------------------------------------
 */

static void
seedrand(rstaterec *st, long seed)
{
    long i;

    if (seed <= 0)
	seed = timers_sysclock() + 1;
    for (i = 1; i <= 10; i++)
	P_random(&seed);
    for (i = 0; i < rshufsize; i++)
    {
	P_random(&seed);
	st->shuf[i] = seed;
    }
    st->index = P_rand(&seed, (long)rshufsize);
    st->seed = seed;
    st->n_seed = 0;
}


/*
 *---------------------------------------------------------------------
 * ma_urandom --
 *---------------------------------------------------------------------
 */

double
ma_urandom(void *s)
{
    long i;
    double v;
    rstaterec *rstate;

    rstate = (rstaterec *)s;
    i = rstate->shuf[rstate->index];
    P_random(&rstate->seed);
    rstate->shuf[rstate->index] = rstate->seed;
    rstate->index = i / 1024 * rshufsize / 2097152L;
    v = i / 2147483648.0;
    i = rstate->shuf[rstate->index];
    P_random(&rstate->seed);
    rstate->shuf[rstate->index] = rstate->seed;
    rstate->index = i / 1024 * rshufsize / 2097152L;
    return ((v + i) / 2147483648.0);
}


/*
 *---------------------------------------------------------------------
 * ma_rrandom --
 *---------------------------------------------------------------------
 */

double
ma_rrandom(void *s, double min, double max)
{
    if (max <= min)
	return min;
    else
	return (ma_urandom(s) * (max - min) + min);
}


/*
 *---------------------------------------------------------------------
 * ma_irandom --
 *---------------------------------------------------------------------
 */

long
ma_irandom(void *s, long min, long max)
{
    long i, diff;
    rstaterec *rstate;

    if (max <= min)
	return min;
    else
    {
	diff = max - min + 1;
	if (diff <= 0 || diff > 32767)
	    return ((long)ma_rrandom(s, (double)min, (double)max));
	else
	{
	    rstate = (rstaterec *)s;
	    i = rstate->shuf[rstate->index];
	    P_random(&rstate->seed);
	    rstate->shuf[rstate->index] = rstate->seed;
	    rstate->index = i / 1024 * rshufsize / 2097152L;
	    return (i / 32768L * diff / 65536L + min);
	}
    }
}


/* Non-seedable random number generator */

/*
 *---------------------------------------------------------------------
 * seedsysrand --
 *---------------------------------------------------------------------
 */

static void
seedsysrand(void)
{
    seedrand(&sysrstaterec, 0L);
    sysrstate = &sysrstaterec;
    sysrstinit = true;
}


/*
 *---------------------------------------------------------------------
 * ma_rand2 --
 *---------------------------------------------------------------------
 */

long
ma_rand2(long min, long max)
{
    if (!sysrstinit)
	seedsysrand();
    return (ma_irandom((void *)sysrstate, min, max));
}


/* End. */
