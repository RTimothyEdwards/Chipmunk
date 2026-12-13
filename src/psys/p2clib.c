
/* Run-time library for use with "p2c", the Pascal to C translator */

/* "p2c"  Copyright (C) 1989 Dave Gillespie.
 * This file may be copied, modified, etc. in any way.  It is not restricted
 * by the licence agreement accompanying p2c itself.
 */


#include <time.h>

#include <errno.h>
#include <sys/select.h>
#include <p2c/p2c.h>


#define Isspace(c) isspace(c) /* or "((c) == ' ')" if preferred */

int P_argc;
char **P_argv;

short P_escapecode;
int P_ioresult;
int bigendian;

long EXCP_LINE; /* Used by Pascal workstation system */


__p2c_jmp_buf *__top_jb;


/* determines endian-ness of machine */
/* contributed by Marwan Jabri, U Sydney */

/*
 *---------------------------------------------------------------------
 * isbigendian --
 *---------------------------------------------------------------------
 */

static int
isbigendian(void)
{
    short d = 0x1234;
    char *p = (char *)&d;

    return *p == 0x12;
}


/*
 *---------------------------------------------------------------------
 * PASCAL_MAIN --
 *---------------------------------------------------------------------
 */

void
PASCAL_MAIN(int argc, char **argv)
{
    P_argc = argc;
    P_argv = argv;
    __top_jb = NULL;
    bigendian = isbigendian();

    extern void _local_p2c_init(void);
    _local_p2c_init();
}


/* Common string functions: */

/* Store in "ret" the substring of length "len" starting from "pos" (1-based).
   Store a shorter or null string if out-of-range.  Return "ret". */

/*
 *---------------------------------------------------------------------
 * strsub --
 *---------------------------------------------------------------------
 */

char *
strsub(register char *ret, register char *s, register int pos, register int len)
{
    register char *s2;

    if (--pos < 0 || len <= 0)
    {
	*ret = 0;
	return ret;
    }
    while (pos > 0)
    {
	if (!*s++)
	{
	    *ret = 0;
	    return ret;
	}
	pos--;
    }
    s2 = ret;
    while (--len >= 0)
    {
	if (!(*s2++ = *s++))
	    return ret;
    }
    *s2 = 0;
    return ret;
}


/* Return the index of the first occurrence of "pat" as a substring of "s",
   starting at index "pos" (1-based).  Result is 1-based, 0 if not found. */

/*
 *---------------------------------------------------------------------
 * strpos2 --
 *---------------------------------------------------------------------
 */

int
strpos2(char *s, register char *pat, register int pos)
{
    register char *cp, ch;
    register int slen;

    if (--pos < 0)
	return 0;
    slen = strlen(s) - pos;
    cp = s + pos;
    if (!(ch = *pat++))
	return 0;
    pos = strlen(pat);
    slen -= pos;
    while (--slen >= 0)
    {
	if (*cp++ == ch && !strncmp(cp, pat, pos))
	    return cp - s;
    }
    return 0;
}


/* Case-insensitive version of strcmp. */

/*
 *---------------------------------------------------------------------
 * strcicmp --
 *---------------------------------------------------------------------
 */

int
strcicmp(register char *s1, register char *s2)
{
    register unsigned char c1, c2;

    while (*s1)
    {
	if (*s1++ != *s2++)
	{
	    if (!s2[-1])
		return 1;
	    c1 = toupper(s1[-1]);
	    c2 = toupper(s2[-1]);
	    if (c1 != c2)
		return c1 - c2;
	}
    }
    if (*s2)
	return -1;
    return 0;
}


/* HP and Turbo Pascal string functions: */

/* Trim blanks at left end of string. */

/*
 *---------------------------------------------------------------------
 * strltrim --
 *---------------------------------------------------------------------
 */

char *
strltrim(register char *s)
{
    while (Isspace(*s++))
	;
    return s - 1;
}


/* Trim blanks at right end of string. */

/*
 *---------------------------------------------------------------------
 * strrtrim --
 *---------------------------------------------------------------------
 */

char *
strrtrim(register char *s)
{
    register char *s2 = s;

    if (!*s)
	return s;
    while (*++s2)
	;
    while (s2 > s && Isspace(*--s2))
	*s2 = 0;
    return s;
}

/*
 *---------------------------------------------------------------------
 * strip_newline --
 *
 *	Remove the newline from a line read with fgets().
 *---------------------------------------------------------------------
 */

void
strip_newline(char *s)
{
    s[strcspn(s, "\n")] = '\0';
}


/*
 *---------------------------------------------------------------------
 * strtriml --
 *
 * Remove blanks from the left end of a string, in place.
 *---------------------------------------------------------------------
 */

void
strtriml(char *s)
{
    strcpy(s, strltrim(s)); /* strcpy handles overlap; see p2c.h */
}

/*
 *---------------------------------------------------------------------
 * strtrim --
 *
 * Remove blanks from both ends of a string, in place.
 *---------------------------------------------------------------------
 */

void
strtrim(char *s)
{
    strrtrim(s);
    strtriml(s);
}

/*
 *---------------------------------------------------------------------
 * P_scanreal --
 *
 * Read a real number from the start of a string, after any blanks.
 * Returns false, without setting *r, if there is none.  Unlike strtod(),
 * accepts only what Pascal did: not "inf", "nan" or hexadecimal, nor
 * numbers too large for a double.  *end (if end is not NULL) is set to the
 * first character after the number, or to s if there is none.
 *---------------------------------------------------------------------
 */

boolean
P_scanreal(char *s, char **end, double *r)
{
    char *p = s, *stop;
    double value;

    if (end != NULL)
	*end = s;
    while (isspace((uchar)*p))
	p++;
    stop = p;
    if (*p == '+' || *p == '-')
	p++;
    if (!isdigit((uchar)*p) && !(*p == '.' && isdigit((uchar)p[1])))
	return false;
    if (*p == '0' && (p[1] == 'x' || p[1] == 'X'))
    {
	value = 0.0; /* just the zero; strtod() would read hexadecimal */
	stop = p + 1;
    }
    else
	value = strtod(stop, &stop);
    if (!isfinite(value))
	return false;
    *r = value;
    if (end != NULL)
	*end = stop;
    return true;
}

/*
 *---------------------------------------------------------------------
 * P_strtod --
 *
 * Like strtod(), but raise an I/O error (BadInputFormat) if the string does
 * not start with a number, as reading a number did in Pascal.
 *---------------------------------------------------------------------
 */

double
P_strtod(char *s, char **end)
{
    double value = 0.0;

    if (!P_scanreal(s, end, &value))
	_EscIO(BadInputFormat);
    return value;
}

/*
 *---------------------------------------------------------------------
 * P_strtol --
 *
 * Like strtol(), but raise an I/O error (BadInputFormat) if the string does
 * not start with a number in the given base, or it is out of range.
 *---------------------------------------------------------------------
 */

long
P_strtol(char *s, char **end, int base)
{
    char *stop;
    long value;

    errno = 0;
    value = strtol(s, &stop, base);
    if (end != NULL)
	*end = stop;
    if (stop == s || errno == ERANGE)
	_EscIO(BadInputFormat);
    return value;
}

/*
 *---------------------------------------------------------------------
 * P_div --
 *
 * Pascal's "div": like C's "/", but division by zero raises Pascal's error
 * instead of terminating the program.
 *---------------------------------------------------------------------
 */

long
P_div(long a, long b)
{
    if (b == 0)
	_Escape(-5); /* divide by zero */
    if (b == -1)
	return (long)(-(unsigned long)a); /* LONG_MIN / -1 traps */
    return a / b;
}

/*
 *---------------------------------------------------------------------
 * P_mod --
 *
 * Pascal's "mod": the result is never negative for a positive divisor (in C,
 * "%" takes the sign of the dividend: -1 % 5 is -1, but -1 mod 5 is 4).
 * A zero divisor raises Pascal's error.
 *---------------------------------------------------------------------
 */

long
P_mod(long a, long b)
{
    long r;

    if (b == 0)
	_Escape(-5); /* divide by zero */
    if (b == -1)
	return 0; /* LONG_MIN % -1 traps */
    r = a % b;
    if (r < 0)
	r += labs(b);
    return r;
}


/* Copy the substring of length "len" from index "spos" of "s" (1-based)
   to index "dpos" of "d", lengthening "d" if necessary.  Length and
   indices must be in-range. */

/*
 *---------------------------------------------------------------------
 * strmove --
 *---------------------------------------------------------------------
 */

void
strmove(register int len, register char *s, register int spos, register char *d,
	register int dpos)
{
    s += spos - 1;
    d += dpos - 1;
    while (*d && --len >= 0)
	*d++ = *s++;
    if (len > 0)
    {
	while (--len >= 0)
	    *d++ = *s++;
	*d = 0;
    }
}


/* File functions */


/* Check if at end of file, using Pascal "eof" semantics.  End-of-file for
   stdin is broken; remove the special case for it to be broken in a
   different way. */

/*
 *---------------------------------------------------------------------
 * P_eof --
 *---------------------------------------------------------------------
 */

int
P_eof(FILE *f)
{
    register int ch;

    if (feof(f))
	return 1;
    if (f == stdin)
	return 0; /* not safe to look-ahead on the keyboard! */
    ch = getc(f);
    if (ch == EOF)
	return 1;
    ungetc(ch, f);
    return 0;
}


/* Check if at end of line (or end of entire file). */

/*
 *---------------------------------------------------------------------
 * P_eoln --
 *---------------------------------------------------------------------
 */

int
P_eoln(FILE *f)
{
    register int ch;

    ch = getc(f);
    if (ch == EOF)
	return 1;
    ungetc(ch, f);
    return (ch == '\n');
}


/* Pascal's "memavail" doesn't make much sense in Unix with virtual memory.
   We fix memory size as 10Meg as a reasonable compromise. */

/*
 *---------------------------------------------------------------------
 * memavail --
 *---------------------------------------------------------------------
 */

long
memavail(void)
{
    return 10000000; /* worry about this later! */
}


/* Sets are stored as an array of longs.  S[0] is the size of the set;
   S[N] is the N'th 32-bit chunk of the set.  S[0] equals the maximum
   I such that S[I] is nonzero.  S[0] is zero for an empty set.  Within
   each long, bits are packed from lsb to msb.  The first bit of the
   set is the element with ordinal value 0.  (Thus, for a "set of 5..99",
   the lowest five bits of the first long are unused and always zero.) */

/* (Sets with 32 or fewer elements are normally stored as plain longs.) */

/*
 *---------------------------------------------------------------------
 * P_setunion --
 *---------------------------------------------------------------------
 */

long *
P_setunion(register long *d, register long *s1,
	   register long *s2) /* d := s1 + s2 */
{
    long *dbase = d++;
    register int sz1 = *s1++, sz2 = *s2++;
    while (sz1 > 0 && sz2 > 0)
    {
	*d++ = *s1++ | *s2++;
	sz1--, sz2--;
    }
    while (--sz1 >= 0)
	*d++ = *s1++;
    while (--sz2 >= 0)
	*d++ = *s2++;
    *dbase = d - dbase - 1;
    return dbase;
}


/*
 *---------------------------------------------------------------------
 * P_setdiff --
 *---------------------------------------------------------------------
 */

long *
P_setdiff(register long *d, register long *s1,
	  register long *s2) /* d := s1 - s2 */
{
    long *dbase = d++;
    register int sz1 = *s1++, sz2 = *s2++;
    while (--sz1 >= 0 && --sz2 >= 0)
	*d++ = *s1++ & ~*s2++;
    if (sz1 >= 0)
    {
	while (sz1-- >= 0)
	    *d++ = *s1++;
    }
    while (--d > dbase && !*d)
	;
    *dbase = d - dbase;
    return dbase;
}


/*
 *---------------------------------------------------------------------
 * P_inset --
 *---------------------------------------------------------------------
 */

int
P_inset(register unsigned int val, register long *s) /* val IN s */
{
    register int bit;
    bit = val % SETBITS;
    val /= SETBITS;
    if (val < *s++ && ((1 << bit) & s[val]))
	return 1;
    return 0;
}


/*
 *---------------------------------------------------------------------
 * P_addset --
 *---------------------------------------------------------------------
 */

long *
P_addset(register long *s, register unsigned int val) /* s := s + [val] */
{
    register long *sbase = s;
    register int bit, size;
    bit = val % SETBITS;
    val /= SETBITS;
    size = *s;
    if (++val > size)
    {
	s += size;
	while (val > size)
	    *++s = 0, size++;
	*sbase = size;
    }
    else
	s += val;
    *s |= 1 << bit;
    return sbase;
}


/*
 *---------------------------------------------------------------------
 * P_addsetr --
 *---------------------------------------------------------------------
 */

long *
P_addsetr(register long *s, register unsigned int v1,
	  register unsigned int v2) /* s := s + [v1..v2] */
{
    register long *sbase = s;
    register int b1, b2, size;
    if ((int)v1 > (int)v2)
	return sbase;
    b1 = v1 % SETBITS;
    v1 /= SETBITS;
    b2 = v2 % SETBITS;
    v2 /= SETBITS;
    size = *s;
    v1++;
    if (++v2 > size)
    {
	while (v2 > size)
	    s[++size] = 0;
	s[v2] = 0;
	*s = v2;
    }
    s += v1;
    if (v1 == v2)
    {
	*s |= (~((-2) << (b2 - b1))) << b1;
    }
    else
    {
	*s++ |= (-1) << b1;
	while (++v1 < v2)
	    *s++ = -1;
	*s |= ~((-2) << b2);
    }
    return sbase;
}


/*
 *---------------------------------------------------------------------
 * P_remset --
 *---------------------------------------------------------------------
 */

long *
P_remset(register long *s, register unsigned int val) /* s := s - [val] */
{
    register int bit;
    bit = val % SETBITS;
    val /= SETBITS;
    if (++val <= *s)
    {
	if (!(s[val] &= ~(1 << bit)))
	    while (*s && !s[*s])
		(*s)--;
    }
    return s;
}


/*
 *---------------------------------------------------------------------
 * P_subset --
 *---------------------------------------------------------------------
 */

int
P_subset(register long *s1, register long *s2) /* s1 <= s2 */
{
    register int sz1 = *s1++, sz2 = *s2++;
    if (sz1 > sz2)
	return 0;
    while (--sz1 >= 0)
    {
	if (*s1++ & ~*s2++)
	    return 0;
    }
    return 1;
}


/*
 *---------------------------------------------------------------------
 * P_setcpy --
 *---------------------------------------------------------------------
 */

long *
P_setcpy(register long *d, register long *s) /* d := s */
{
    register long *save_d = d;

    register int i = *s + 1;
    while (--i >= 0)
	*d++ = *s++;
    return save_d;
}


/* s is a "smallset", i.e., a 32-bit or less set stored
   directly in a long. */

/*
 *---------------------------------------------------------------------
 * P_expset --
 *---------------------------------------------------------------------
 */

long *
P_expset(register long *d, register long s) /* d := s */
{
    if (s)
    {
	d[1] = s;
	*d = 1;
    }
    else
	*d = 0;
    return d;
}


/*
 *---------------------------------------------------------------------
 * _OutMem --
 *---------------------------------------------------------------------
 */

int
_OutMem(void)
{
    return _Escape(-2);
}


/* The following is suitable for the HP Pascal operating system.
   It might want to be revised when emulating another system. */

/*
 *---------------------------------------------------------------------
 * _ShowEscape --
 *---------------------------------------------------------------------
 */

char *
_ShowEscape(char *buf, int code, int ior, char *prefix)
{
    char *bufp;

    if (prefix && *prefix)
    {
	strcpy(buf, prefix);
	strcat(buf, ": ");
	bufp = buf + strlen(buf);
    }
    else
    {
	bufp = buf;
    }
    if (code == -10)
    {
	sprintf(bufp, "Pascal system I/O error %d", ior);
	switch (ior)
	{
	    case 3:
		strcat(buf, " (illegal I/O request)");
		break;
	    case 7:
		strcat(buf, " (bad file name)");
		break;
	    case FileNotFound: /*10*/
		strcat(buf, " (file not found)");
		break;
	    case FileNotOpen: /*13*/
		strcat(buf, " (file not open)");
		break;
	    case BadInputFormat: /*14*/
		strcat(buf, " (bad input format)");
		break;
	    case 24:
		strcat(buf, " (not open for reading)");
		break;
	    case 25:
		strcat(buf, " (not open for writing)");
		break;
	    case 26:
		strcat(buf, " (not open for direct access)");
		break;
	    case 28:
		strcat(buf, " (string subscript out of range)");
		break;
	    case EndOfFile: /*30*/
		strcat(buf, " (end-of-file)");
		break;
	    case FileWriteError: /*38*/
		strcat(buf, " (file write error)");
		break;
	}
    }
    else
    {
	sprintf(bufp, "Pascal system error %d", code);
	switch (code)
	{
	    case -2:
		strcat(buf, " (out of memory)");
		break;
	    case -3:
		strcat(buf, " (reference to NIL pointer)");
		break;
	    case -4:
		strcat(buf, " (integer overflow)");
		break;
	    case -5:
		strcat(buf, " (divide by zero)");
		break;
	    case -6:
		strcat(buf, " (real math overflow)");
		break;
	    case -8:
		strcat(buf, " (value range error)");
		break;
	    case -9:
		strcat(buf, " (CASE value range error)");
		break;
	    case -12:
		strcat(buf, " (bus error)");
		break;
	    case -20:
		strcat(buf, " (stopped by user)");
		break;
	}
    }
    return buf;
}


/*
 *---------------------------------------------------------------------
 * _Escape --
 *---------------------------------------------------------------------
 */

int
_Escape(int code)
{
    char buf[100];

    P_escapecode = code;
    if (__top_jb)
    {
	__p2c_jmp_buf *jb = __top_jb;
	__top_jb = jb->next;
	longjmp(jb->jbuf, 1);
    }
    if (code == 0)
	exit(0);
    if (code == -1)
	exit(1);
    fprintf(stderr, "%s\n", _ShowEscape(buf, P_escapecode, P_ioresult, ""));
    exit(1);
}

/*
 *---------------------------------------------------------------------
 * _EscIO --
 *---------------------------------------------------------------------
 */

int
_EscIO(int code)
{
    P_ioresult = code;
    return _Escape(-10);
}

/* the following functions were contributed by Marwan Jabri for Ultrix port */
/* added Sun Jul 26 14:43:44 PDT 1992 */

#ifndef NULL
#define NULL 0
#endif


/*
 *---------------------------------------------------------------------
 * GetChipmunkPath --
 *---------------------------------------------------------------------
 */

char *
GetChipmunkPath(char *ev, char *deft)
{
    char *s;

    if ((s = getenv(ev)) != (char *)NULL)
	return (s);
    else
	return (deft);
}

/*
 *---------------------------------------------------------------------
 * microsleep --
 *---------------------------------------------------------------------
 */

/* Sleep for the given number of microseconds.  Returns 0 if ok, else -1. */
int
microsleep(long usec)
{
    struct timeval delay;

    delay.tv_sec = usec / 1000000L;
    delay.tv_usec = usec % 1000000L;
    return select(0, NULL, NULL, NULL, &delay);
}


/* End. */
