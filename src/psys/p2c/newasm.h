#ifndef NEWASM_H
#define NEWASM_H


#define na_scale 65536L

#define na_rbias 1023


/* 32 bits */


typedef union na_word
{
    short i;
    unsigned short u;
    struct
    {
	char c1, c2;
    };
    struct
    {
	uchar ub1, ub2;
    };
    struct
    {
	char sb1, sb2;
    };
    unsigned short b4;
    unsigned short b2;
    unsigned short b;
    char str[2];
} na_word;


typedef void *na_long;
#define na_long na_longword

typedef union na_long
{
    long i;
    struct
    {
	short i1, i2;
    };
    struct
    {
	short x, y;
    };
    struct
    {
	unsigned short u1, u2;
    };
    struct
    {
	char fill1;
	signed int s3 : 24;
    };
    struct
    {
	uchar fill2;
	unsigned int u3 : 24;
    };
    char c[4];
    uchar ub[4];
    long sb;
    unsigned long b4;
    unsigned long b2;
    unsigned long b;
    void *sr;
    char str[4];
    char *sp;
    void *p;
    double *rp;
    na_word *wp;
    union na_long *lp;
    union na_quadword *qp;
    struct na_strlistrec *sl;
    char *cap;
    na_word *wap;
    union na_long *lap;
    union na_quadword *qap;
    struct
    {
	unsigned int sign : 1;
	unsigned int mag : 31;
    };
    long *setp;
    struct
    {
	na_word w1, w2;
    };
} na_long;

#undef na_long

typedef union na_quadword
{
    struct
    {
	long i1, i2;
    };
    short si[4];
    unsigned short su[4];
    char c[8];
    uchar ub[8];
    short sb[4];
    uchar b4[8];
    uchar b2[8];
    uchar b[8];
    struct
    {
	void *sr1, *sr2;
    };
    double r;
    char str[8];
    struct
    {
	char *sp1, *sp2;
    };
    struct
    {
	void *p1, *p2;
    };
    struct
    {
	double *rp1, *rp2;
    };
    struct
    {
	na_word *wp1, *wp2;
    };
    struct
    {
	na_long *lp1, *lp2;
    };
    struct
    {
	union na_quadword *qp1, *qp2;
    };
    struct
    {
	struct na_strlistrec *sl1, *sl2;
    };
    struct
    {
	char *cap1, *cap2;
    };
    struct
    {
	na_word *wap1, *wap2;
    };
    struct
    {
	na_long *lap1, *lap2;
    };
    struct
    {
	union na_quadword *qap1, *qap2;
    };
    _PROCEDURE pr;
    struct
    {
	unsigned int rsign : 1;
	unsigned int rexp : 11;
	unsigned int rmant1 : 20;
	long rmant2;
    };
    na_word w[4];
    struct
    {
	na_long l1, l2;
    };
} na_quadword;


typedef struct na_strlistrec
{
    struct na_strlistrec *next;
    na_long value; /*user-defined*/
    char kind;     /*user-defined*/
    char len;      /*for internal use*/
    char s[256];   /*not entirely allocated*/
} na_strlistrec;


extern void **P_nil2;


typedef na_strlistrec na_strlist;

extern void na_fillbyte(long *d, long w, long n);
extern void na_fillp(void *d, long w, long n);
extern void na_move(long *s, long *d, long size);
extern void na_movep(void *s, void *d, long size);
extern void na_exch(long *s, long *d, long size);
extern void na_exchp(void *s, void *d, long size);
extern long na_comp(long *a, long *b, long size);
extern long na_compp(void *a, void *b, long size);
extern long na_scaneqp(void *s, long what, long size);

extern long na_scannep(void *s, long what, long size);
extern void na_new(void **p, long s);
extern void na_dispose(void **p, long s);
extern void na_alloc(void **p, long s);
extern void na_outeralloc(void **p, long s, long parframe);
extern void na_free(void **p);

extern long na_memavail(void);
extern long na_and(long x, long y);
extern long na_bic(long x, long y);
extern long na_or(long x, long y);
extern long na_xor(long x, long y);
extern long na_not(long x);
extern boolean na_mask(long x, long y);
extern long na_log2(long n);
extern long na_po2(long n);


extern long na_setcard(long *s);

extern long P_imax(long a, long b);
extern long P_imin(long a, long b);

extern long P_imax2(long a, long b);
extern long P_imin2(long a, long b);
extern void P_iswap2(long *a, long *b);
extern long P_ibound(long min, long i, long max);
extern boolean P_ibetween(long min, long i, long max);
extern boolean P_ibetweenm(long min, long i, long max, long margin);


extern long na_add(long a, long b);
extern long na_sub(long a, long b);
extern void na_udiv64(na_quadword *q, long *r, na_quadword a, long b);

extern void na_sdiv64(na_quadword *q, long *r, na_quadword a, long b);
extern void P_return(void);
extern void P_returnb(int b);
extern void P_returnc(int c);
extern void P_returni(long i);
extern void P_returnp(void *p);

extern void P_returnr(double r);
extern void *na_rtosr(double r);

extern double na_srtor(void *sr);
extern double na_stor(long s);
extern long na_rtos(double r);
extern long na_sm(long a, long b);
extern long na_sd(long a, long b);
extern long na_strunc(long s);
extern long na_sround(long s);
extern long na_sint(long s);
extern long na_sfrac(long s);
extern long na_itos(long s);

extern long na_ssqrt(long s);
extern void na_compint(na_long a, na_long b, long *res);
extern void na_compstr(na_long a, na_long b, long *res);


extern void strsafeappend(char *s, char *s2);
extern void strappendc(char *s, int ch);
extern char *strupper(char *Result, char *s);
extern char *strlower(char *Result, char *s);
extern char charupper(int ch);
extern char charlower(int ch);
extern char *substring(char *dst, char *src, int first, int end);
extern char *strpart(char *Result, char *s, long first, long last);
extern char *strljust(char *Result, char *s, long wid);
extern char *strrjust(char *Result, char *s, long wid);
extern char *strcjust(char *Result, char *s, long wid);
extern boolean strbegins(char *s1, char *s2);
extern boolean strends(char *s1, char *s2);
extern boolean strciends(char *s1, char *s2);
extern boolean strequal(char *s1, char *s2);
extern char *strint(char *Result, long i);
extern char *strreal(char *Result, double r);
extern char *strchar(char *Result, int ch);
extern long strreadint(char *s);
extern double strreadreal(char *s);
extern long strposb(char *s1, char *s2, long i);
extern long strposc(register char *s1, register char ch, register long i);
extern long strcipos2(char *s1, char *s2, long i);
extern boolean strcontains(char *s1, char *s2);
extern boolean strsubset(char *s1, char *s2);
extern char *strhex(char *Result, long i, long w);
extern char *strdate(char *Result, char *opts);
extern void strword(char *s, char *word);
extern void strword2(char *s, char *word);
extern void strcomment(char *s, char *bracket);
extern void strcompress(register char *s, register char *chars, boolean all);
extern void strdispose(char **sp);

extern void strchange(char **sp, char *s);
extern void strlist_init(na_strlistrec **base);
extern na_strlistrec *strlist_find(na_strlistrec *base, char *s);
extern na_strlistrec *strlist_cifind(na_strlistrec *base, char *s);
extern void strlist_remove(na_strlistrec **base, char *s);
extern void strlist_delete(na_strlistrec **base, na_strlistrec *ptr);
extern void strlist_empty(na_strlistrec **base);
extern void strlist_copy(na_strlistrec **dest, na_strlistrec *src);

extern char *strnew(char *s);
extern na_strlist *strlist_add(na_strlist **base, char *s);
extern na_strlist *strlist_append(na_strlist **base, char *s);
extern na_strlist *strlist_insert(na_strlist **base, char *s);


#endif /* NEWASM_H */

/* End. */
