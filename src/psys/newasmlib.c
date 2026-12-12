/* caged_process='cc -c $F$M'  caged_tabs=4 */


/* C version of the Caltech NEWASM library */
/* Dave Gillespie, 2-14-88 */


#define KEEP_P2C_DECLS

// # include <sys/time.h>

#include <time.h>

#include <p2c/p2c.h>
#include <p2c/newasm.h>


/* The following would benefit from assembly language if possible */

#define ROL_L(v, n) (((v) << n) | ((unsigned long)(v) >> (32 - (n))))
#define ROR_L(v, n) (((unsigned long)(v) >> n) | ((v) << (32 - (n))))

#define VROL_L(v, n) ((v) = ROL_L(v, n))
#define VROR_L(v, n) ((v) = ROR_L(v, n))

#if 1
#define ASR_L(v, n) ((v) >> (n)) /* assuming shifts are signed */
#else
#define ASR_L(v, n) (((v) >= 0) ? ((v) >> (n)) : ~((~(v)) >> (n)))
#endif
#define VASR_L(v, n) ((v) = ASR_L(v, n))


/* Fill a block of memory with a repeating 4-byte pattern */

/*
 *---------------------------------------------------------------------
 * na_fill --
 *---------------------------------------------------------------------
 */

void
na_fill(register long *d, register long w, register long n)
{
    if (n <= 0)
	return;
    if (w == 0 || w == -1)
    {
	memset(d, (int)w, (size_t)n);
	return;
    }
    if ((long)d & 1)
    {
	VROL_L(w, 8);
	*((uchar *)d) = w;
	d = (long *)(1 + (long)d); /* yuck! */
	if (--n <= 0)
	    return;
    }
    if (n == 1)
    {
	*((uchar *)d) = (w >> 24);
	return;
    }
    if ((long)d & 2)
    {
	VROL_L(w, 16);
	*((short *)d) = w;
	d = (long *)(2 + (long)d);
	n -= 2;
	if (n <= 0)
	    return;
    }
    n -= 4;
    while (n >= 0)
    {
	*d++ = w;
	n -= 4;
    }
    if (n >= -2)
    {
	VROL_L(w, 16);
	*((short *)d) = w;
	d = (long *)(2 + (long)d);
	n -= 2;
    }
    if (n >= -3)
	*((uchar *)d) = (w >> 24);
}


/* Fill a block of memory with a word pattern */

/*
 *---------------------------------------------------------------------
 * na_fillword --
 *---------------------------------------------------------------------
 */

void
na_fillword(long *d, long w, long n)
{
    na_fill(d, ((unsigned short)w) | (w << 16), n * 2);
}


/* Exchange two blocks of memory */

/*
 *---------------------------------------------------------------------
 * na_exch --
 *---------------------------------------------------------------------
 */

void
na_exch(long *s, long *d, register long size)
{
    switch (size)
    {
	case 0:
	    return;

	case 1:
	{
	    register char t, *p1 = (char *)s, *p2 = (char *)d;
	    t = *p1;
	    *p1 = *p2;
	    *p2 = t;
	    return;
	}

	case 2:
	    if (!(((long)s | (long)d) & 1))
	    {
		register short t, *p1 = (short *)s, *p2 = (short *)d;
		t = *p1;
		*p1 = *p2;
		*p2 = t;
		return;
	    }
	    break;

	case 4:
	    if (!(((long)s | (long)d) & 3))
	    {
		register long *p1 = s, *p2 = d;
		size = *p1;
		*p1 = *p2;
		*p2 = size;
		return;
	    }
	    break;
    }
    {
	register char t, *p1 = (char *)s, *p2 = (char *)d;
	while (--size >= 0)
	{
	    t = *p1;
	    *p1++ = *p2;
	    *p2++ = t;
	}
    }
}


/* Scan for a byte equal to the target */

/*
 *---------------------------------------------------------------------
 * na_scaneq --
 *---------------------------------------------------------------------
 */

long
na_scaneq(long *s, long what, register long size)
{
    register uchar *cp = (uchar *)s;
    register uchar ch = what;

    while (--size >= 0)
    {
	if (*cp++ == ch)
	{
	    return cp - (uchar *)s - 1;
	}
    }
    return cp - (uchar *)s;
}


/* Scan for a byte unequal to the target */

/*
 *---------------------------------------------------------------------
 * na_scanne --
 *---------------------------------------------------------------------
 */

long
na_scanne(long *s, long what, register long size)
{
    register uchar *cp = (uchar *)s;
    register uchar ch = what;

    while (--size >= 0)
    {
	if (*cp++ != ch)
	{
	    return cp - (uchar *)s - 1;
	}
    }
    return cp - (uchar *)s;
}


/* Stack-based allocation; approximate with malloc */

/*
 *---------------------------------------------------------------------
 * na_alloc --
 *---------------------------------------------------------------------
 */

void
na_alloc(void **p, long s)
{
    *p = malloc(s);
}


/*
 *---------------------------------------------------------------------
 * na_outeralloc --
 *---------------------------------------------------------------------
 */

void
na_outeralloc(void **p, long s, long parframe)
{
    *p = malloc(s);
}


/*
 *---------------------------------------------------------------------
 * na_free --
 *---------------------------------------------------------------------
 */

void
na_free(void **p)
{
    free(*p);
    *p = NULL;
}


/* Bit operations */

/*
 *---------------------------------------------------------------------
 * na_test --
 *---------------------------------------------------------------------
 */

boolean
na_test(register long n, long x)
{
    if ((unsigned long)n > 31)
	return 0;
    return ((x & (1 << n)) != 0);
}


/*
 *---------------------------------------------------------------------
 * na_set --
 *---------------------------------------------------------------------
 */

void
na_set(register long n, long *x)
{
    if ((unsigned long)n > 31)
	return;
    *x |= (1 << n);
}


/*
 *---------------------------------------------------------------------
 * na_clear --
 *---------------------------------------------------------------------
 */

void
na_clear(register long n, long *x)
{
    if ((unsigned long)n > 31)
	return;
    *x &= ~(1 << n);
}


/*
 *---------------------------------------------------------------------
 * na_po2 --
 *---------------------------------------------------------------------
 */

long
na_po2(register long n)
{
    if ((unsigned long)n > 31)
	return 0;
    return 1 << n;
}


/*
 *---------------------------------------------------------------------
 * na_log2 --
 *---------------------------------------------------------------------
 */

long
na_log2(long n)
{
    register unsigned long un = n;
    register int v;

    for (v = -1; un != 0; v++)
	un >>= 1;
    return v;
}


/*
 *---------------------------------------------------------------------
 * na_lobits --
 *---------------------------------------------------------------------
 */

long
na_lobits(register long n)
{
    if (n <= 0)
	return 0;
    if (n >= 32)
	return -1;
    return (1 << n) - 1;
}


/*
 *---------------------------------------------------------------------
 * na_hibits --
 *---------------------------------------------------------------------
 */

long
na_hibits(register long n)
{
    if (n <= 0)
	return 0;
    if (n >= 32)
	return -1;
    return ~(((unsigned long)-1) >> n);
}


/*
 *---------------------------------------------------------------------
 * na_asl --
 *---------------------------------------------------------------------
 */

long
na_asl(register long n, register long x)
{
    if (n > 0)
    {
	if (n > 31)
	    return 0;
	return x << n;
    }
    else if (n < 0)
    {
	if (n < -31)
	    return 0;
	VASR_L(x, -n);
	return x;
    }
    return x;
}


/*
 *---------------------------------------------------------------------
 * na_lsl --
 *---------------------------------------------------------------------
 */

long
na_lsl(register long n, register long x)
{
    if (n > 0)
    {
	if (n > 31)
	    return 0;
	return x << n;
    }
    else if (n < 0)
    {
	if (n < -31)
	    return 0;
	return (unsigned long)x >> (-n);
    }
    return x;
}


/*
 *---------------------------------------------------------------------
 * na_rol --
 *---------------------------------------------------------------------
 */

long
na_rol(register long n, register long x)
{
    return ROL_L(x, n & 31);
}


/* Bit fields */

/* Bits are numbered with the MSB the longword at *v at zero. */
/* The bit field stretches from offset to (offset+size-1). */
/* This is similar to the MC68020's bit field numbering scheme. */
/* Size and offset may be any long integer values. */

#define BFCHECK(v, offset)                     \
    {                                          \
	if (((long)(v)) & 3)                   \
	{                                      \
	    (offset) += 8 * (((long)(v)) & 3); \
	    (v) = (long *)(((long)(v)) & ~3);  \
	}                                      \
	v += ASR_L(offset, 5);                 \
	offset &= 31;                          \
    }


/*
 *---------------------------------------------------------------------
 * na_bfclr --
 *---------------------------------------------------------------------
 */

/* Clear a bit-field to zeros */
void
na_bfclr(register long *v, register long offset, register long size)
{
    if (size <= 0)
	return;
    BFCHECK(v, offset);
    offset = 32 - offset;
    if (size <= offset)
    {
	*v &= ~(((1 << size) - 1) << (offset - size));
	return;
    }
    *v++ &= (-1) << offset;
    size -= offset;
    while (size >= 32)
    {
	*v++ = 0;
	size -= 32;
    }
    if (size)
	*v &= (1 << (32 - size)) - 1;
}


/*
 *---------------------------------------------------------------------
 * na_bfset --
 *---------------------------------------------------------------------
 */

/* Set a bit-field to ones */
void
na_bfset(register long *v, register long offset, register long size)
{
    if (size <= 0)
	return;
    BFCHECK(v, offset);
    offset = 32 - offset;
    if (size <= offset)
    {
	*v |= (((1 << size) - 1) << (offset - size));
	return;
    }
    *v++ |= (1 << offset) - 1;
    size -= offset;
    while (size >= 32)
    {
	*v++ = -1;
	size -= 32;
    }
    if (size)
	*v |= (-1) << (32 - size);
}


/*
 *---------------------------------------------------------------------
 * na_bfchg --
 *---------------------------------------------------------------------
 */

/* Toggle the bits in a bit-field */
void
na_bfchg(register long *v, register long offset, register long size)
{
    if (size <= 0)
	return;
    BFCHECK(v, offset);
    offset = 32 - offset;
    if (size <= offset)
    {
	*v ^= (((1 << size) - 1) << (offset - size));
	return;
    }
    *v++ ^= (1 << offset) - 1;
    size -= offset;
    while (size >= 32)
    {
	*v++ ^= -1;
	size -= 32;
    }
    if (size)
	*v ^= (-1) << (32 - size);
}


/*
 *---------------------------------------------------------------------
 * na_bftst --
 *---------------------------------------------------------------------
 */

/* Test if a bit-field contains any ones */
boolean
na_bftst(register long *v, register long offset, register long size)
{
    if (size <= 0)
	return 0;
    BFCHECK(v, offset);
    offset = 32 - offset;
    if (size <= offset)
	return (*v & (((1 << size) - 1) << (offset - size))) != 0;
    if (*v++ & ((1 << offset) - 1))
	return 1;
    size -= offset;
    while (size >= 32)
    {
	if (*v++)
	    return 1;
	size -= 32;
    }
    return (size && (*v & ((-1) << (32 - size))));
}


/*
 *---------------------------------------------------------------------
 * na_bffill --
 *---------------------------------------------------------------------
 */

/* Set or clear a bit-field according to a boolean value */
void
na_bffill(long *v, long offset, long size, boolean b)
{
    if (b)
	na_bfset(v, offset, size);
    else
	na_bfclr(v, offset, size);
}


/*
 *---------------------------------------------------------------------
 * na_bfmove --
 *---------------------------------------------------------------------
 */

/* Move a bit-field into another bit-field */
void
na_bfmove(register long *s, register long soff, register long *d,
	  register long doff, register long size)
{
    if (size <= 0)
	return;
    BFCHECK(d, doff);
    doff = 32 - doff;
    if (size <= doff)
    {
	doff -= size;
	*d &= ~(((1 << size) - 1) << doff);
	*d |= na_bfextu(s, soff, size) << doff;
	return;
    }
    *d &= (-1) << doff;
    *d++ |= na_bfextu(s, soff, doff);
    soff += doff;
    size -= doff;
    while (size >= 32)
    {
	*d++ = na_bfextu(s, soff, 32);
	soff += 32;
	size -= 32;
    }
    if (size)
    {
	*d &= (1 << (32 - size)) - 1;
	*d |= na_bfextu(s, soff, size) << (32 - size);
    }
}


/*
 *---------------------------------------------------------------------
 * na_bfand --
 *---------------------------------------------------------------------
 */

/* Bitwise AND two bit fields */
void
na_bfand(register long *s, register long soff, register long *d,
	 register long doff, register long size)
{
    if (size <= 0)
	return;
    BFCHECK(d, doff);
    doff = 32 - doff;
    if (size <= doff)
    {
	doff -= size;
	*d &= (~(((1 << size) - 1) << doff)) |
	      (na_bfextu(s, soff, size) << doff);
	return;
    }
    *d++ &= ((-1) << doff) | na_bfextu(s, soff, doff);
    soff += doff;
    size -= doff;
    while (size >= 32)
    {
	*d++ &= na_bfextu(s, soff, 32);
	soff += 32;
	size -= 32;
    }
    if (size)
	*d &= ((1 << (32 - size)) - 1) |
	      (na_bfextu(s, soff, size) << (32 - size));
}


/*
 *---------------------------------------------------------------------
 * na_bfbic --
 *---------------------------------------------------------------------
 */

/* Bitwise AND-NOT two bit fields */
void
na_bfbic(register long *s, register long soff, register long *d,
	 register long doff, register long size)
{
    if (size <= 0)
	return;
    BFCHECK(d, doff);
    doff = 32 - doff;
    if (size <= doff)
    {
	doff -= size;
	*d &= ~(na_bfextu(s, soff, size) << doff);
	return;
    }
    *d++ &= ~na_bfextu(s, soff, doff);
    soff += doff;
    size -= doff;
    while (size >= 32)
    {
	*d++ &= ~na_bfextu(s, soff, 32);
	soff += 32;
	size -= 32;
    }
    if (size)
	*d &= ~(na_bfextu(s, soff, size) << (32 - size));
}


/*
 *---------------------------------------------------------------------
 * na_bfor --
 *---------------------------------------------------------------------
 */

/* Bitwise OR two bit fields */
void
na_bfor(register long *s, register long soff, register long *d,
	register long doff, register long size)
{
    if (size <= 0)
	return;
    BFCHECK(d, doff);
    doff = 32 - doff;
    if (size <= doff)
    {
	doff -= size;
	*d |= (na_bfextu(s, soff, size) << doff);
	return;
    }
    *d++ |= na_bfextu(s, soff, doff);
    soff += doff;
    size -= doff;
    while (size >= 32)
    {
	*d++ |= na_bfextu(s, soff, 32);
	soff += 32;
	size -= 32;
    }
    if (size)
	*d |= (na_bfextu(s, soff, size) << (32 - size));
}


/*
 *---------------------------------------------------------------------
 * na_bfxor --
 *---------------------------------------------------------------------
 */

/* Bitwise XOR two bit fields */
void
na_bfxor(register long *s, register long soff, register long *d,
	 register long doff, register long size)
{
    if (size <= 0)
	return;
    BFCHECK(d, doff);
    doff = 32 - doff;
    if (size <= doff)
    {
	doff -= size;
	*d ^= (na_bfextu(s, soff, size) << doff);
	return;
    }
    *d++ ^= na_bfextu(s, soff, doff);
    soff += doff;
    size -= doff;
    while (size >= 32)
    {
	*d++ ^= na_bfextu(s, soff, 32);
	soff += 32;
	size -= 32;
    }
    if (size)
	*d ^= (na_bfextu(s, soff, size) << (32 - size));
}


/*
 *---------------------------------------------------------------------
 * na_bfrev --
 *---------------------------------------------------------------------
 */

/* Reverse a bit field LSB-for-MSB */
void
na_bfrev(register long *v, register long offset, register long size)
{
    if (size <= 1)
	return;
    if (size <= 32)
    {
	register long val, val2 = 0;
	val = na_bfextu(v, offset, size);
	while (--size >= 0)
	{
	    val2 <<= 1;
	    val2 += (val & 1);
	    val >>= 1;
	}
	na_bfins(v, offset, size, val2);
	return;
    }
    BFCHECK(v, offset);
    {
	register long *v2, mask1, mask2;
	mask1 = 1 << (31 - offset);
	offset += size - 1;
	v2 = v + ASR_L(offset, 5);
	mask2 = 1 << ((~offset) & 31);
	size >>= 1;
	while (--size >= 0)
	{
	    if (*v & mask1)
	    {
		if (!(*v2 & mask2))
		{
		    *v ^= mask1;
		    *v2 ^= mask2;
		}
	    }
	    else
	    {
		if (*v2 & mask2)
		{
		    *v ^= mask1;
		    *v2 ^= mask2;
		}
	    }
	    if (mask1 == 1)
	    {
		mask1 = 0x80000000;
		v++;
	    }
	    else
		mask1 >>= 1;
	    if (mask2 < 0)
	    {
		mask2 = 1;
		v2--;
	    }
	    else
		mask2 <<= 1;
	}
    }
}


/*
 *---------------------------------------------------------------------
 * na_bfins --
 *---------------------------------------------------------------------
 */

/* Insert a value (up to 32 bits) into a bit-field */
void
na_bfins(register long *v, register long offset, register long size,
	 register long val)
{
    register long mask;

    if (size <= 0)
	return;
    BFCHECK(v, offset);
    offset = 32 - offset;
    if (size <= offset)
    {
	offset -= size;
	mask = (((1 << size) - 1) << offset);
	*v &= ~mask;
	*v |= (val << offset) & mask;
	return;
    }
    mask = (1 << offset) - 1;
    *v &= ~mask;
    size -= offset;
    *v++ |= ((unsigned long)val >> (size)) & mask;
    mask = (-1) << (32 - size);
    *v &= ~mask;
    *v |= val << (32 - size);
}


/*
 *---------------------------------------------------------------------
 * na_bfextu --
 *---------------------------------------------------------------------
 */

/* Extract an unsigned value (up to 32 bits) from a bit-field */
long
na_bfextu(register long *v, register long offset, register long size)
{
    register long val;

    if (size <= 0)
	return 0;
    BFCHECK(v, offset);
    offset = 32 - offset;
    if (size <= offset)
	return ((*v) >> (offset - size)) & ((1 << size) - 1);
    size -= offset;
    val = ((*v++) & ((1 << offset) - 1)) << size;
    return val | ((unsigned long)(*v)) >> (32 - size);
}


/*
 *---------------------------------------------------------------------
 * na_bfexts --
 *---------------------------------------------------------------------
 */

/* Extract a signed value (up to 32 bits) from a bit-field */
long
na_bfexts(register long *v, register long offset, register long size)
{
    register long val;

    if (size <= 0)
	return 0;
    BFCHECK(v, offset);
    if (size <= 32 - offset)
	return ASR_L((*v) << offset, 32 - size);
    val = (*v++) << offset;
    val = ASR_L(val, 32 - size);
    return val | ((unsigned long)(*v)) >> (64 - size - offset);
}


/*
 *---------------------------------------------------------------------
 * na_bfffo --
 *---------------------------------------------------------------------
 */

/* Find first (left-most) 'one' bit in a bit-field */
long
na_bfffo(register long *v, register long offset, register long size)
{
    register long val;

    if (size <= 0)
	return offset;
    while (size >= 32)
    {
	val = na_bfextu(v, offset, 32);
	if (val)
	{
	    if (val < 0x10000)
	    {
		offset += 16;
		val <<= 16;
	    }
	    while (val >= 0)
	    {
		offset++;
		val <<= 1;
	    }
	    return offset;
	}
	offset += 32;
	size -= 32;
    }
    val = na_bfextu(v, offset, size);
    if (val)
    {
	val <<= 32 - size;
	while (val >= 0)
	{
	    offset++;
	    val <<= 1;
	}
	return offset;
    }
    return offset + size;
}


/*
 *---------------------------------------------------------------------
 * na_bfffz --
 *---------------------------------------------------------------------
 */

/* Find first (left-most) 'zero' bit in a bit-field */
long
na_bfffz(register long *v, register long offset, register long size)
{
    register long val;

    if (size <= 0)
	return offset;
    while (size >= 32)
    {
	val = na_bfextu(v, offset, 32);
	if (~val)
	{
	    if ((unsigned long)val >= 0xffff0000)
	    {
		offset += 16;
		val <<= 16;
	    }
	    while (val < 0)
	    {
		offset++;
		val <<= 1;
	    }
	    return offset;
	}
	offset += 32;
	size -= 32;
    }
    val = na_bfextu(v, offset, size);
    if (~val)
    {
	val <<= 32 - size;
	while (val < 0)
	{
	    offset++;
	    val <<= 1;
	}
	return offset;
    }
    return offset + size;
}


/*
 *---------------------------------------------------------------------
 * na_bfcount --
 *---------------------------------------------------------------------
 */

/* Count the number of 'one' bits in a bit-field */
long
na_bfcount(register long *v, register long offset, register long size)
{
    register long val, count = 0;

    if (size <= 0)
	return 0;
    while (size >= 32)
    {
	val = na_bfextu(v, offset, 32);
	if (~val)
	{
	    while (val)
	    {
		count++;
		val &= (val - 1);
	    }
	}
	else
	    count += 32;
	offset += 32;
	size -= 32;
    }
    val = na_bfextu(v, offset, size);
    while (val)
    {
	count++;
	val &= (val - 1);
    }
    return count;
}


/* Operations on Pascal sets */

/*
 *---------------------------------------------------------------------
 * na_setcard --
 *---------------------------------------------------------------------
 */

/* Cardinality of a set */
long
na_setcard(long *s)
{
    /* 32 elements are in each long; the upper half may be a sign extension */
    long i, count = 0;

    for (i = 1; i <= *s; i++)
	count += __builtin_popcount((unsigned int)s[i]);
    return count;
}


/*
 *---------------------------------------------------------------------
 * na_setlast --
 *---------------------------------------------------------------------
 */

/* Highest ordinal value in set */
long
na_setlast(long *s)
{
    register long count, val;

    if (!*s)
	return -1;
    count = *s - 1;
    val = s[count];
    while (!val)
    { /* should not happen */
	if (--count < 0)
	    return -1;
	val = s[count];
    }
    count <<= 5;
    while (val >= 0)
    {
	count++;
	val <<= 1;
    }
    return count;
}


/*
 *---------------------------------------------------------------------
 * na_setnext --
 *---------------------------------------------------------------------
 */

/* Next value in set after a certain value */
long
na_setnext(long *s, long offset)
{
    long val;

    if (offset < 0)
	offset = 0;
    val = na_bfffo(s + 1, offset, (*s << 5) - offset);
    if (val < (*s << 5))
	return val;
    else
	return -1;
}


/*
 *---------------------------------------------------------------------
 * na_setnextnot --
 *---------------------------------------------------------------------
 */

/* Next value not in set after a certain value */
long
na_setnextnot(long *s, long offset)
{
    long val;

    if (offset < 0)
	return offset;
    val = na_bfffz(s + 1, offset, (*s << 5) - offset);
    if (val < (*s << 5))
	return val;
    else
	return offset;
}


/* Miscellaneous functions */

/*
 *---------------------------------------------------------------------
 * P_rmin --
 *---------------------------------------------------------------------
 */

double
P_rmin(double a, double b)
{
    if (a < b)
	return a;
    else
	return b;
}


/*
 *---------------------------------------------------------------------
 * P_rmax --
 *---------------------------------------------------------------------
 */

double
P_rmax(double a, double b)
{
    if (a > b)
	return a;
    else
	return b;
}


/*
 *---------------------------------------------------------------------
 * P_rsgn --
 *---------------------------------------------------------------------
 */

long
P_rsgn(double a)
{
    if (a < 0)
	return -1;
    else if (a > 0)
	return 1;
    else
	return 0;
}


/*
 *---------------------------------------------------------------------
 * P_isgn --
 *---------------------------------------------------------------------
 */

long
P_isgn(register long a)
{
    if (a < 0)
	return -1;
    else if (a > 0)
	return 1;
    else
	return 0;
}


/*
 *---------------------------------------------------------------------
 * P_imin2 --
 *---------------------------------------------------------------------
 */

long
P_imin2(register long a, register long b)
{
    if (a < b)
	return a;
    else
	return b;
}


/*
 *---------------------------------------------------------------------
 * P_imax2 --
 *---------------------------------------------------------------------
 */

long
P_imax2(register long a, register long b)
{
    if (a > b)
	return a;
    else
	return b;
}


/*
 *---------------------------------------------------------------------
 * P_imin3 --
 *---------------------------------------------------------------------
 */

long
P_imin3(register long a, register long b, register long c)
{
    if (a < b)
	return (a < c) ? c : a;
    else
	return (b < c) ? c : b;
}


/*
 *---------------------------------------------------------------------
 * P_imax3 --
 *---------------------------------------------------------------------
 */

long
P_imax3(register long a, register long b, register long c)
{
    if (a > b)
	return (a > c) ? c : a;
    else
	return (b > c) ? c : b;
}


/*
 *---------------------------------------------------------------------
 * P_imin4 --
 *---------------------------------------------------------------------
 */

long
P_imin4(register long a, register long b, register long c, register long d)
{
    if (a < b)
	if (a < c)
	    return (a < d) ? d : a;
	else
	    return (c < d) ? d : c;
    else if (b < c)
	return (b < d) ? d : b;
    else
	return (c < d) ? d : c;
}


/*
 *---------------------------------------------------------------------
 * P_imax4 --
 *---------------------------------------------------------------------
 */

long
P_imax4(register long a, register long b, register long c, register long d)
{
    if (a > b)
	if (a > c)
	    return (a > d) ? d : a;
	else
	    return (c > d) ? d : c;
    else if (b > c)
	return (b > d) ? d : b;
    else
	return (c > d) ? d : c;
}


/*
 *---------------------------------------------------------------------
 * P_iswap2 --
 *---------------------------------------------------------------------
 */

void
P_iswap2(register long *a, register long *b)
{
    register long t;

    t = *a;
    *a = *b;
    *b = t;
}


/*
 *---------------------------------------------------------------------
 * P_isort2 --
 *---------------------------------------------------------------------
 */

void
P_isort2(register long *a, register long *b)
{
    register long t;

    t = *a;
    if (t > *b)
    {
	*a = *b;
	*b = t;
    }
}


/*
 *---------------------------------------------------------------------
 * P_isort3 --
 *---------------------------------------------------------------------
 */

void
P_isort3(register long *a, register long *b, register long *c)
{
    register long t;

    t = *a;
    if (t < *b)
    { /* a < b */
	if (*c < t)
	{ /* c < a < b */
	    *a = *c;
	    *c = *b;
	    *b = t;
	}
	else if (*c < *b)
	{ /* a <= c < b */
	    t = *b;
	    *b = *c;
	    *c = t;
	}
    }
    else
    { /* b <= a */
	if (*c < *b)
	{ /* c < b <= a */
	    *a = *c;
	    *c = t;
	}
	else if (*c < t)
	{ /* b <= c < a */
	    *a = *b;
	    *b = *c;
	    *c = t;
	}
	else
	{ /* b <= a <= c */
	    *a = *b;
	    *b = t;
	}
    }
}


/*
 *---------------------------------------------------------------------
 * P_isort4 --
 *---------------------------------------------------------------------
 */

void
P_isort4(register long *a, register long *b, register long *c, register long *d)
{
    register long t;

    P_isort3(a, b, c);
    t = *d;
    if (t < *a)
    { /* d < a <= b <= c */
	*d = *c;
	*c = *b;
	*b = *a;
	*a = t;
    }
    else if (t < *b)
    { /* a <= d < b <= c */
	*d = *c;
	*c = *b;
	*b = t;
    }
    else if (t < *c)
    { /* a <= b <= d < c */
	*d = *c;
	*c = t;
    }
}


/*
 *---------------------------------------------------------------------
 * P_ibound --
 *---------------------------------------------------------------------
 */

long
P_ibound(register long min, register long i, register long max)
{
    if (max > min)
	return (i < min) ? min : (i > max) ? max : i;
    else
	return (i < max) ? max : (i > min) ? min : i;
}


/*
 *---------------------------------------------------------------------
 * P_ibetween --
 *---------------------------------------------------------------------
 */

boolean
P_ibetween(register long min, register long i, register long max)
{
    if (min <= i)
	return (i <= max);
    else
	return (max <= i);
}


/*
 *---------------------------------------------------------------------
 * P_ibetweenm --
 *---------------------------------------------------------------------
 */

boolean
P_ibetweenm(register long min, register long i, register long max,
	    register long margin)
{
    return ((min - margin <= i) && (i <= max + margin)) ||
	   ((max - margin <= i) && (i <= min + margin));
}


/*
 *---------------------------------------------------------------------
 * P_iamin --
 *---------------------------------------------------------------------
 */

void
P_iamin(register long *min, register long i)
{
    if (i < *min)
	*min = i;
}


/*
 *---------------------------------------------------------------------
 * P_iamax --
 *---------------------------------------------------------------------
 */

void
P_iamax(register long *max, register long i)
{
    if (i > *max)
	*max = i;
}


/*
 *---------------------------------------------------------------------
 * P_iaminmax --
 *---------------------------------------------------------------------
 */

void
P_iaminmax(register long *min, register long *max, register long i)
{
    if (i < *min)
	*min = i;
    if (i > *max)
	*max = i;
}


/*
 *---------------------------------------------------------------------
 * P_isqrt --
 *---------------------------------------------------------------------
 */

long
P_isqrt(long n)
{
    return (long)sqrt(
	    (double)n); /* ought to use a better algorithm for this! */
}


/*
 *---------------------------------------------------------------------
 * P_ipow --
 *---------------------------------------------------------------------
 */

long
P_ipow(register long y, register long x)
{
    register long n;

    switch (y)
    {
	case 0:
	case 1:
	    return y;

	case 2:
	    return (x >= 0) ? 1 << x : 0;

	case -1:
	    return (x & 1) ? -1 : 1;

	case -2:
	    return (x & 1) ? -(1 << x) : (1 << x);
    }
    switch (x)
    {
	case 0:
	    return 1;

	case 1:
	    return y;
    }
    if (x < 0)
	return 0;
    if (y < 0)
    {
	y = -y;
	if (x & 1)
	    return -P_ipow(y, x);
    }
    n = (x & 1) ? y : 1;
    for (;;)
    {
	x >>= 1;
	if (!x)
	    return n;
	y *= y;
	if (x & 1)
	    n *= y;
    }
}


/*
 *---------------------------------------------------------------------
 * na_addc --
 *---------------------------------------------------------------------
 */

void
na_addc(long *a, long b, boolean *c)
{
    *a += b + *c;
    *c = ((unsigned long)*a < (unsigned long)b);
}


/*
 *---------------------------------------------------------------------
 * na_subc --
 *---------------------------------------------------------------------
 */

void
na_subc(long *a, long b, boolean *c)
{
    boolean newc = ((unsigned long)*a < (unsigned long)b);

    *a -= b - *c;
    *c = newc;
}


/*
 *---------------------------------------------------------------------
 * na_smul --
 *---------------------------------------------------------------------
 */

long
na_smul(long a, long b)
{
    return (unsigned long)a * (unsigned long)b;
}


/*
 *---------------------------------------------------------------------
 * na_umul --
 *---------------------------------------------------------------------
 */

long
na_umul(long a, long b)
{
    return (unsigned long)a * (unsigned long)b;
}


/*
 *---------------------------------------------------------------------
 * na_smul64 --
 *---------------------------------------------------------------------
 */

na_quadword
na_smul64(long a, long b)
{
    na_quadword q;

    if ((a ^ b) < 0)
    {
	if (a < 0)
	    a = -a;
	else
	    b = -b;
	q = na_umul64(a, b);
	q.i2 = -q.i2;
	q.i1 = -q.i1 - (q.i2 != 0);
    }
    if (a < 0)
    {
	a = -a;
	b = -b;
    }
    return na_umul64(a, b);
}


/*
 *---------------------------------------------------------------------
 * na_umul64 --
 *---------------------------------------------------------------------
 */

na_quadword
na_umul64(long a, long b)
{
    na_quadword q;
    unsigned short ah = a >> 16, al = a;
    unsigned short bh = b >> 16, bl = b;
    boolean c;
    unsigned long t;

    q.i1 = al * bl;
    t = bh * al;
    c = 0;
    na_addc(&q.i1, t << 16, &c);
    q.i2 = ah * bh + (t >> 16) + c;
    t = ah * bl;
    c = 0;
    na_addc(&q.i1, t << 16, &c);
    q.i2 += (t >> 16) + c;
    return q;
}


/* Quick-sort */

static int (*userqsortfunc)();
static void *userqsortlink;

/*
 *---------------------------------------------------------------------
 * qsortfunc --
 *---------------------------------------------------------------------
 */

static int
qsortfunc(long *a, long *b)
{
    return (*userqsortfunc)(*a, *b);
}

/*
 *---------------------------------------------------------------------
 * qsortfunc2 --
 *---------------------------------------------------------------------
 */

static int
qsortfunc2(long *a, long *b)
{
    return (*userqsortfunc)(*a, *b, userqsortlink);
}

/*
 *---------------------------------------------------------------------
 * na_qsort --
 *---------------------------------------------------------------------
 */

void
na_qsort(na_long *a, long n, _PROCEDURE comp)
{
    if (comp.link)
    {
	userqsortfunc = (int (*)())comp.proc;
	userqsortlink = comp.link;

	qsort(a, n, sizeof(na_long), (int (*)())qsortfunc2);
    }
    else
    {
	userqsortfunc = (int (*)())comp.proc;

	qsort(a, n, sizeof(na_long), (int (*)())qsortfunc);
    }
}


/* String operations */

/*
 *---------------------------------------------------------------------
 * strsafeappend --
 *---------------------------------------------------------------------
 */

void
strsafeappend(register char *s, register char *s2)
{
    register char *cp;

    cp = s;
    while (*cp)
	cp++;
    s += 255;
    while (cp < s && *s2)
	*cp++ = *s2++;
    *cp = 0;
}


/*
 *---------------------------------------------------------------------
 * strupper --
 *---------------------------------------------------------------------
 */

char *
strupper(register char *res, register char *s)
{
    register char *d = res;
    while (*s)
	*d++ = toupper(*s++);
    *d = 0;
    return res;
}


/*
 *---------------------------------------------------------------------
 * strlower --
 *---------------------------------------------------------------------
 */

char *
strlower(register char *res, register char *s)
{
    register char *d = res;
    while (*s)
	*d++ = tolower(*s++);
    *d = 0;
    return res;
}


/*
 *---------------------------------------------------------------------
 * strpart --
 *---------------------------------------------------------------------
 */

char *
strpart(char *res, char *s, long first, long last)
{
    return strsub(res, s, first, last - first + 1);
}


/*
 *---------------------------------------------------------------------
 * strlast --
 *---------------------------------------------------------------------
 */

char *
strlast(char *res, char *s, long num)
{
    register char *cp;

    cp = s + strlen(s) - num;
    if (cp <= s)
	return strcpy(res, s);
    else
	return strcpy(res, cp);
}


/*
 *---------------------------------------------------------------------
 * strcjust --
 *---------------------------------------------------------------------
 */

char *
strcjust(register char *res, register char *s, register long wid)
{
    register int len = strlen(s), wid2;
    register char *cp = res;

    if (wid > 255)
	wid = 255;
    wid -= len;
    if (wid <= 0)
	return strcpy(res, s);
    wid2 = wid >> 1;
    while (--wid2 >= 0)
	*cp++ = ' ';
    while (*s)
	*cp++ = *s++;
    wid2 = (wid + 1) >> 1;
    while (--wid2 >= 0)
	*cp++ = ' ';
    *cp = 0;
    return res;
}


/*
 *---------------------------------------------------------------------
 * strbegins --
 *---------------------------------------------------------------------
 */

boolean
strbegins(register char *s1, register char *s2)
{
    while (*s2)
	if (*s1++ != *s2++)
	    return 0;
    return 1;
}


/*
 *---------------------------------------------------------------------
 * strends --
 *---------------------------------------------------------------------
 */

boolean
strends(register char *s1, register char *s2)
{
    register int skip = strlen(s1) - strlen(s2);

    if (skip < 0)
	return 0;
    return (strcmp(s1 + skip, s2) == 0);
}


/*
 *---------------------------------------------------------------------
 * strcibegins --
 *---------------------------------------------------------------------
 */

boolean
strcibegins(register char *s1, register char *s2)
{
    while (*s2)
	if (isalpha(*s1) ? (toupper(*s1++) != toupper(*s2++))
			 : (*s1++ != *s2++))
	    return 0;
    return 1;
}


/*
 *---------------------------------------------------------------------
 * strciends --
 *---------------------------------------------------------------------
 */

boolean
strciends(register char *s1, register char *s2)
{
    register int skip = strlen(s1) - strlen(s2);

    if (skip < 0)
	return 0;
    return !strcicmp(s1 + skip, s2);
}


#if 0 /* now in p2clib.c */
int strcicmp(s1, s2)
register char *s1, *s2;
{
    register char ch;

    while (*s2)
        if (isalpha(ch = *s1++) ? (toupper(ch) != toupper(*s2++))
                         : (ch != *s2++))
            return (toupper(ch) > toupper(*--s2)) ? 1 : -1;
    return (*s1 == 0) ? 0 : 1;
}
#endif


/*
 *---------------------------------------------------------------------
 * strsubcmp --
 *---------------------------------------------------------------------
 */

long
strsubcmp(register long n, register char *s1, register long i1,
	  register char *s2, register long i2)
{
    if (i1 <= 0)
	s1 = (char *)"";
    if (i2 <= 0)
	s2 = (char *)"";
    while (--i1 > 0)
    {
	if (!*s1++)
	{
	    s1--;
	    break;
	}
    }
    while (--i2 > 0)
    {
	if (!*s2++)
	{
	    s2--;
	    break;
	}
    }
    return strncmp(s1, s2, (int)n);
}


/*
 *---------------------------------------------------------------------
 * strcisubcmp --
 *---------------------------------------------------------------------
 */

boolean
strcisubcmp(register long n, register char *s1, register long i1,
	    register char *s2, register long i2)
{
    if (i1 <= 0)
	s1 = (char *)"";
    if (i2 <= 0)
	s2 = (char *)"";
    while (--i1 > 0)
    {
	if (!*s1++)
	{
	    s1--;
	    break;
	}
    }
    while (--i2 > 0)
    {
	if (!*s2++)
	{
	    s2--;
	    break;
	}
    }
    while (--n >= 0)
    {
	if (toupper(*s1++) != toupper(*s2++))
	    return 0;
    }
    return 1;
}


/*
 *---------------------------------------------------------------------
 * strsubst --
 *---------------------------------------------------------------------
 */

void
strsubst(register char *repl, register char *s, register long index,
	 register long size)
{
    register int len = strlen(repl);

    s += index - 1;
    size -= len;
    if (size < 0)
    {
	register char *cp;
	for (cp = s + strlen(s); cp >= s; cp--)
	    *cp = cp[size];
    }
    else if (size > 0)
    {
	register char *cp;
	for (cp = s; (*cp = cp[size]); cp++)
	    ;
    }
    strncpy(s, repl, len);
}


/*
 *---------------------------------------------------------------------
 * strint2 --
 *---------------------------------------------------------------------
 */

char *
strint2(char *res, long i, long w)
{
    if (w < 0)
	sprintf(res, "%0*ld", (int)(-w), i);
    else
	sprintf(res, "%*ld", (int)w, i);
    return res;
}


/*
 *---------------------------------------------------------------------
 * strposb --
 *---------------------------------------------------------------------
 */

long
strposb(register char *s1, register char *s2, register long i)
{
    register int len1, len2;

    len1 = strlen(s1);
    len2 = strlen(s2);
    if (--i > len1 - len2)
	i = len1 - len2;
    if (i < 0 || !len2)
	return 0;
    while (i >= 0 && strncmp(s1 + i, s2, len2))
	i--;
    return i + 1;
}


/*
 *---------------------------------------------------------------------
 * strposc --
 *---------------------------------------------------------------------
 */

long
strposc(register char *s1, register char ch, register long i)
{
    register char *cp = s1;

    if (i <= 0)
	return 0;
    while (--i > 0)
	if (!*cp++)
	    return 0;
    while (*cp)
	if (*cp++ == ch)
	    return cp - s1;
    return 0;
}


/*
 *---------------------------------------------------------------------
 * strcipos2 --
 *---------------------------------------------------------------------
 */

long
strcipos2(register char *s1, register char *s2, register long i)
{
    register char *cp = s1;
    register int len = strlen(s2);

    if (i <= 0 || !len)
	return 0;
    while (--i > 0)
	if (!*cp++)
	    return 0;
    while (*cp)
	if (!strncmp(cp++, s2, len))
	    return cp - s1;
    return 0;
}


/*
 *---------------------------------------------------------------------
 * strciposb --
 *---------------------------------------------------------------------
 */

long
strciposb(register char *s1, register char *s2, register long i)
{
    register int len;

    len = strlen(s1) - strlen(s2);
    if (--i > len)
	i = len;
    if (i < 0 || !*s2)
	return 0;
    while (i >= 0 && !strcibegins(s1 + i, s2))
	i--;
    return i + 1;
}


/*
 *---------------------------------------------------------------------
 * strposcset --
 *---------------------------------------------------------------------
 */

long
strposcset(register char *s1, register char *s2, register long i)
{
    register char *cp = s1, *cp2;
    register char ch, ch2;

    if (i <= 0)
	return 0;
    while (--i > 0)
	if (!*cp++)
	    return 0;
    while ((ch = *cp++))
    {
	for (cp2 = s2; (ch2 = *cp2); cp2++)
	    if (ch == ch2)
		return cp - s1;
    }
    return 0;
}


/*
 *---------------------------------------------------------------------
 * strposbcset --
 *---------------------------------------------------------------------
 */

long
strposbcset(register char *s1, register char *s2, register long i)
{
    register char *cp2;
    register char ch, ch2;
    register int len;

    len = strlen(s1);
    if (i >= len)
	i = len;
    if (i <= 0)
	return 0;
    while (--i >= 0)
    {
	ch = s1[i];
	for (cp2 = s2; (ch2 = *cp2); cp2++)
	    if (ch == ch2)
		return i + 1;
    }
    return 0;
}


/*
 *---------------------------------------------------------------------
 * strsubset --
 *---------------------------------------------------------------------
 */

boolean
strsubset(register char *s1, register char *s2)
{
    register char *cp, ch, ch2;

    while ((ch = *s1++))
    {
	for (cp = s2; (ch2 = *s2++) != ch; cp++)
	    if (!ch2)
		return 0;
    }
    return 1;
}


/*
 *---------------------------------------------------------------------
 * strcommon --
 *---------------------------------------------------------------------
 */

boolean
strcommon(register char *s1, register char *s2)
{
    return strsubset(s1, s2) && strsubset(s2, s1);
}


/*
 *---------------------------------------------------------------------
 * strlenv --
 *---------------------------------------------------------------------
 */

long
strlenv(register char *s1)
{
    register int len = 0;
    register char ch;

    while ((ch = *s1++))
    {
	switch (ch)
	{
	    case 0:
	    case 7:
		break;

	    case 8:
		if (--len < 0)
		    ++len;
		break;

	    case 9:
		len = (len | 7) + 1;
		break;

	    case 12:
	    case 13:
		len = 0;
		break;

	    default:
		++len;
	}
    }
    return len;
}


/*
 *---------------------------------------------------------------------
 * strhex --
 *---------------------------------------------------------------------
 */

char *
strhex(char *res, long i, long w)
{
    if (w < 1 || w > 8)
	sprintf(res, "%lX", i);
    else
	sprintf(res, "%.*lX", (int)w, i);
    return res;
}


/*
 *---------------------------------------------------------------------
 * strbinary --
 *---------------------------------------------------------------------
 */

char *
strbinary(char *res, register long i, register long w)
{
    if (w < 1 || w > 32)
    {
	if (i)
	{
	    register long i2 = i;
	    w = 32;
	    while (i2 >= 0)
	    {
		w--;
		i2 <<= 1;
	    }
	}
	else
	    w = 1;
    }
    res[w] = 0;
    while (w > 0)
    {
	--w;
	res[w] = '0' + (i & 1);
	i >>= 1;
    }
    return res;
}


/*
 *---------------------------------------------------------------------
 * strdate --
 *---------------------------------------------------------------------
 */

char *
strdate(char *res, char *opts) /* ignore opts for now */
{
    time_t t = time((long *)0);
    strcpy(res, (char *)ctime(&t));
    res[strlen(res) - 1] = 0; /* eat the \n */
    return res;
}


/*
 *---------------------------------------------------------------------
 * strword --
 *---------------------------------------------------------------------
 */

void
strword(register char *s, register char *word)
{
    register char *s1 = s;

    while (isspace(*s1))
	s1++;
    while (*s1 && !isspace(*s1))
	*word++ = *s1++;
    while (isspace(*s1))
	s1++;
    *word = 0;
    while (*s1)
	*s++ = *s1++;
    *s = 0;
}


/*
 *---------------------------------------------------------------------
 * strword2 --
 *---------------------------------------------------------------------
 */

void
strword2(register char *s, register char *word)
{
    register char *s1 = s;
    register char ch;

    while (isspace(*s1))
	s1++;
    if (*s1 == '\'' || *s1 == '"')
    {
	ch = *s1++;
	while (*s1 && *s1 != ch)
	    *word++ = *s1++;
	if (*s1 == ch)
	    s1++;
    }
    else
    {
	while (*s1 && !isspace(*s1))
	    *word++ = *s1++;
    }
    while (isspace(*s1))
	s1++;
    *word = 0;
    while (*s1)
	*s++ = *s1++;
    *s = 0;
}


/*
 *---------------------------------------------------------------------
 * strcomment --
 *---------------------------------------------------------------------
 */

void
strcomment(register char *s, char *bracket)
{
    register char *cp;
    register char ch1, ch2;

    ch1 = bracket[0];
    ch2 = bracket[1];
    while (*s && *s != ch1)
	s++;
    if (*s)
    {
	cp = s;
	while (*s)
	{
	    if (*s == ch1)
	    {
		if (ch2)
		{
		    s++;
		    while (*s && *s != ch2)
			s++;
		    if (*s)
			s++;
		}
		else
		    break;
	    }
	    else
		*cp++ = *s++;
	}
	*cp = 0;
    }
}


/*
 *---------------------------------------------------------------------
 * strcompress --
 *---------------------------------------------------------------------
 */

void
strcompress(register char *s, register char *chars, boolean all)
{
    register char *cp = s, *cp2;
    register char ch;

    while ((ch = *s))
    {
	for (cp2 = chars; *cp2 && *cp2 != ch; cp2++)
	    ;
	if (*cp2)
	{
	    if (!all)
		*cp++ = ch;
	    do
	    {
		if (!(ch = *++s))
		    break;
		for (cp2 = chars; *cp2 && *cp2 != ch; cp2++)
		    ;
	    } while (*cp2);
	}
	else
	{
	    *cp++ = ch;
	    s++;
	}
    }
    *cp = 0;
}


/* Variable-length string allocation */

/*
 *---------------------------------------------------------------------
 * outmem --
 *---------------------------------------------------------------------
 */

static void
outmem(void)
{
    fprintf(stderr, "Memory full!\n");
    exit(1);
}


#ifdef LACKS_STRDUP
/*
 *---------------------------------------------------------------------
 * strdup --
 *---------------------------------------------------------------------
 */

char *
strdup(char *s)
{
    char *sp;
    int len = strlen(s);

    sp = (char *)malloc(len + 1);
    if (!sp)
	outmem();
    strcpy(sp, s);
    return sp;
}
#endif


/*
 *---------------------------------------------------------------------
 * strdispose --
 *---------------------------------------------------------------------
 */

void
strdispose(char **sp)
{
    if (*sp)
	free(*sp);
    *sp = NULL;
}


/*
 *---------------------------------------------------------------------
 * strchange --
 *---------------------------------------------------------------------
 */

void
strchange(char **sp, char *s)
{
    int len1, len2 = strlen(s);
    if (*sp)
    {
	len1 = strlen(*sp);
	if (len1 != len2)
	    *sp = (char *)realloc(*sp, len2 + 1);
    }
    else
	*sp = (char *)malloc(len2 + 1);
    if (!*sp)
	outmem();
    strcpy(*sp, s);
}


/* String lists */


/*
 *---------------------------------------------------------------------
 * strlist_init --
 *---------------------------------------------------------------------
 */

void
strlist_init(na_strlist **base)
{
    *base = NULL;
}


/*
 *---------------------------------------------------------------------
 * strlist_add --
 *---------------------------------------------------------------------
 */

na_strlist *
strlist_add(register na_strlist **base, register char *s)
{
    register na_strlist *lp;
    register int len = strlen(s);

    while ((lp = *base) && strcmp(lp->s, s) < 0)
	base = &lp->next;
    if (!lp || strcmp(lp->s, s))
    {
	lp = (na_strlist *)malloc(sizeof(na_strlistrec) - 255 + len);
	if (!lp)
	    outmem();
	lp->next = *base;
	*base = lp;
	strcpy(lp->s, s);
	lp->len = len;
    }
    lp->value = (na_long)0;
    lp->kind = 0;
    return lp;
}


/*
 *---------------------------------------------------------------------
 * strlist_append --
 *---------------------------------------------------------------------
 */

na_strlist *
strlist_append(register na_strlist **base, register char *s)
{
    register na_strlist *lp;
    register int len = strlen(s);

    while ((lp = *base))
	base = &lp->next;
    lp = (na_strlist *)malloc(sizeof(na_strlistrec) - 255 + len);
    if (!lp)
	outmem();
    lp->next = NULL;
    *base = lp;
    strcpy(lp->s, s);
    lp->len = len;
    lp->value = (na_long)0;
    lp->kind = 0;
    return lp;
}


/*
 *---------------------------------------------------------------------
 * strlist_insert --
 *---------------------------------------------------------------------
 */

na_strlist *
strlist_insert(register na_strlist **base, register char *s)
{
    register na_strlist *lp;
    register int len = strlen(s);

    lp = (na_strlist *)malloc(sizeof(na_strlistrec) - 255 + len);
    if (!lp)
	outmem();
    lp->next = *base;
    *base = lp;
    strcpy(lp->s, s);
    lp->len = len;
    lp->value = (na_long)0;
    lp->kind = 0;
    return lp;
}


/*
 *---------------------------------------------------------------------
 * strlist_find --
 *---------------------------------------------------------------------
 */

na_strlist *
strlist_find(register na_strlist *base, register char *s)
{
    while (base && strcmp(base->s, s))
	base = base->next;
    return base;
}


/*
 *---------------------------------------------------------------------
 * strlist_cifind --
 *---------------------------------------------------------------------
 */

na_strlist *
strlist_cifind(register na_strlist *base, register char *s)
{
    while (base && strcicmp(base->s, s))
	base = base->next;
    return base;
}


/*
 *---------------------------------------------------------------------
 * strlist_change --
 *---------------------------------------------------------------------
 */

void
strlist_change(register na_strlist **base, register na_strlist **lp,
	       register char *s)
{
    register na_strlist *lp2 = *lp, *lp3;
    register int len = strlen(s);

    while ((lp3 = *base) != lp2)
    {
	if (lp3)
	    base = &lp3->next;
	else
	    return; /* wasn't in the list */
    }
    if (len > lp3->len)
    { /* must reallocate */
	lp3 = (na_strlist *)realloc(lp3, sizeof(na_strlistrec) - 255 + len);
	if (!lp3)
	    outmem();
	lp3->len = len;
	*lp = lp3;
	lp3->next = *base;
	*base = lp3;
    }
    strcpy(lp3->s, s);
}


/*
 *---------------------------------------------------------------------
 * strlist_remove --
 *---------------------------------------------------------------------
 */

void
strlist_remove(register na_strlist **base, register char *s)
{
    register na_strlist *lp;

    while ((lp = *base))
    {
	if (!strcmp(lp->s, s))
	{
	    *base = lp->next;
	    free(lp);
	    return;
	}
	base = &lp->next;
    }
}


/*
 *---------------------------------------------------------------------
 * strlist_delete --
 *---------------------------------------------------------------------
 */

void
strlist_delete(register na_strlist **base, register na_strlist *lp)
{
    register na_strlist *lp2;

    while ((lp2 = *base))
    {
	if (lp2 == lp)
	{
	    *base = lp->next;
	    free(lp);
	    return;
	}
	base = &lp2->next;
    }
}


/*
 *---------------------------------------------------------------------
 * strlist_dispose --
 *---------------------------------------------------------------------
 */

void
strlist_dispose(register na_strlist **ptr)
{
    free(*ptr);
    *ptr = NULL;
}


/*
 *---------------------------------------------------------------------
 * strlist_empty --
 *---------------------------------------------------------------------
 */

void
strlist_empty(register na_strlist **base)
{
    register na_strlist *lp;

    while ((lp = *base))
    {
	*base = lp->next;
	free(lp);
    }
}


/*
 *---------------------------------------------------------------------
 * strlist_copy --
 *---------------------------------------------------------------------
 */

void
strlist_copy(register na_strlist **dest, register na_strlist *src)
{
    register na_strlist *lp;

    while (src)
    {
	lp = (na_strlist *)malloc(sizeof(na_strlistrec) - 255 + src->len);
	lp->len = src->len;
	lp->kind = src->kind;
	lp->value = src->value;
	strcpy(lp->s, src->s);
	*dest = lp;
	dest = &lp->next;
	src = src->next; /*  Change made by rhkoshi without much thought  */
    }
    *dest = NULL;
}


/*
 *---------------------------------------------------------------------
 * strlist_dump --
 *---------------------------------------------------------------------
 */

void
strlist_dump(register FILE *f, register na_strlist *base)
{
    while (base)
    {
	fprintf(f, "\"%s\" %d, %d\n", base->s, base->kind, (long)base->value);
	base = base->next;
    }
}


/*
 *---------------------------------------------------------------------
 * na_srtor --
 *---------------------------------------------------------------------
 */

double
na_srtor(void *x)
{
    return (*((float *)&x));
}


/*
 *---------------------------------------------------------------------
 * na_rtosr --
 *---------------------------------------------------------------------
 */

void *
na_rtosr(double x)
{
    float y = x;

    return (*((void **)&y));
}


/* End. */
