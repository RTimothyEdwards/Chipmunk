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

#define ASR_L(v, n) ((v) >> (n)) /* assuming shifts are signed */
#define VASR_L(v, n) ((v) = ASR_L(v, n))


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


/*
 *---------------------------------------------------------------------
 * na_bfset --
 *---------------------------------------------------------------------
 */


/*
 *---------------------------------------------------------------------
 * na_bfchg --
 *---------------------------------------------------------------------
 */


/*
 *---------------------------------------------------------------------
 * na_bftst --
 *---------------------------------------------------------------------
 */


/*
 *---------------------------------------------------------------------
 * na_bffill --
 *---------------------------------------------------------------------
 */


/*
 *---------------------------------------------------------------------
 * na_bfmove --
 *---------------------------------------------------------------------
 */


/*
 *---------------------------------------------------------------------
 * na_bfand --
 *---------------------------------------------------------------------
 */


/*
 *---------------------------------------------------------------------
 * na_bfbic --
 *---------------------------------------------------------------------
 */


/*
 *---------------------------------------------------------------------
 * na_bfor --
 *---------------------------------------------------------------------
 */


/*
 *---------------------------------------------------------------------
 * na_bfxor --
 *---------------------------------------------------------------------
 */


/*
 *---------------------------------------------------------------------
 * na_bfrev --
 *---------------------------------------------------------------------
 */


/*
 *---------------------------------------------------------------------
 * na_bfins --
 *---------------------------------------------------------------------
 */


/*
 *---------------------------------------------------------------------
 * na_bfextu --
 *---------------------------------------------------------------------
 */


/*
 *---------------------------------------------------------------------
 * na_bfexts --
 *---------------------------------------------------------------------
 */


/*
 *---------------------------------------------------------------------
 * na_bfffo --
 *---------------------------------------------------------------------
 */


/*
 *---------------------------------------------------------------------
 * na_bfffz --
 *---------------------------------------------------------------------
 */


/*
 *---------------------------------------------------------------------
 * na_bfcount --
 *---------------------------------------------------------------------
 */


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


/*
 *---------------------------------------------------------------------
 * na_setnext --
 *---------------------------------------------------------------------
 */


/*
 *---------------------------------------------------------------------
 * na_setnextnot --
 *---------------------------------------------------------------------
 */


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


/* Quick-sort */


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
 * substring --
 *
 *	Copy src[first] up to, but not including, src[end].  The result is
 *	empty if end <= first.  (Like strpart(), but counting from 0.)
 *---------------------------------------------------------------------
 */

char *
substring(char *dst, char *src, int first, int end)
{
    return strsub(dst, src, first + 1, end - first);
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
 * na_srtor --
 *---------------------------------------------------------------------
 */

double
na_srtor(void *x)
{
    float y;

    memcpy(&y, &x, sizeof(y));
    return y;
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
    void *result = NULL; /* longer than a float */

    memcpy(&result, &y, sizeof(y));
    return result;
}


/* End. */
