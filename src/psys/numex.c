#include <p2c/p2c.h>


#include <p2c/numex.h>

/* Global variables declared in numex.h */
na_quadword *ne_argarray;


typedef ne_datatype typetab[76];


static const typetab types = {
    ne_notype,  ne_integer, ne_real,    ne_string,  ne_integer, ne_real,
    ne_string,  ne_integer, ne_real,    ne_string,  ne_integer, ne_real,
    ne_string,  ne_integer, ne_integer, ne_integer, ne_integer, ne_integer,
    ne_real,    ne_real,    ne_real,    ne_real,    ne_real,    ne_real,
    ne_string,  ne_real,    ne_integer, ne_integer, ne_integer, ne_integer,
    ne_integer, ne_integer, ne_integer, ne_integer, ne_integer, ne_integer,
    ne_integer, ne_integer, ne_integer, ne_integer, ne_integer, ne_integer,
    ne_integer, ne_integer, ne_integer, ne_integer, ne_integer, ne_integer,
    ne_integer, ne_integer, ne_integer, ne_integer, ne_integer, ne_integer,
    ne_integer, ne_real,    ne_string,  ne_integer, ne_real,    ne_string,
    ne_integer, ne_real,    ne_string,  ne_integer, ne_integer, ne_real,
    ne_real,    ne_integer, ne_real,    ne_real,    ne_real,    ne_real,
    ne_real,    ne_real,    ne_real,    ne_real
};


#define numbuiltins 11


typedef struct builtinrec
{
    char name[9];
    char kind;
    ne_opkind op;
} builtinrec;

typedef builtinrec builtintab[numbuiltins];

static builtintab builtins;


#define numopersyms 22


typedef struct opersymrec
{
    char name;
    uchar lprec, rprec;
    unsigned int iop : 7;
    unsigned int rop : 7;
    unsigned int sop : 7;
} opersymrec;

typedef opersymrec opersymtab[numopersyms];


static const opersymtab opers = {
    { '?', 30, 29, ne_icond, ne_rcond, ne_scond },
    { '\b', 40, 40, ne_error, ne_rxor, ne_error },
    { '\005', 40, 40, ne_ior, ne_ror, ne_sor },
    { '\004', 50, 50, ne_iand, ne_rand, ne_sand },
    { '|', 60, 60, ne_or, ne_error, ne_error },
    { '@', 70, 70, ne_xor, ne_error, ne_error },
    { '&', 80, 80, ne_and, ne_error, ne_error },
    { '=', 90, 90, ne_ieq, ne_req, ne_seq },
    { '\001', 90, 90, ne_ine, ne_rne, ne_sne },
    { '<', 100, 100, ne_ilt, ne_rlt, ne_slt },
    { '>', 100, 100, ne_igt, ne_rgt, ne_sgt },
    { '\002', 100, 100, ne_ile, ne_rle, ne_sle },
    { '\003', 100, 100, ne_ige, ne_rge, ne_sge },
    { '\006', 110, 110, ne_lsh, ne_error, ne_error },
    { '\007', 110, 110, ne_rsh, ne_error, ne_error },
    { '+', 120, 120, ne_iadd, ne_radd, ne_sadd },
    { '-', 120, 120, ne_isub, ne_rsub, ne_error },
    { '*', 130, 130, ne_imul, ne_rmul, ne_error },
    { '/', 130, 130, ne_error, ne_rdiv, ne_error },
    { '\\', 130, 130, ne_idiv, ne_error, ne_error },
    { '%', 130, 130, ne_imod, ne_error, ne_error },
    { '^', 135, 134, ne_error, ne_rpow, ne_error }
};

#define neg_prec 140
#define not_prec 140
#define lnot_prec 140


/*
 *---------------------------------------------------------------------
 * divide --
 *
 *	Division as in Pascal.  b must not be 0.
 *---------------------------------------------------------------------
 */

static long
divide(long a, long b)
{
    if (b == -1)
	return (long)(-(unsigned long)a); /* LONG_MIN / -1 traps */
    return a / b;
}


/*
 *---------------------------------------------------------------------
 * dividesbyzero --
 *
 *	Is y^x a division by zero?
 *---------------------------------------------------------------------
 */

static boolean
dividesbyzero(double y, double x)
{
    return (y == 0 && x <= 0 && x == floor(x));
}


/*
 *---------------------------------------------------------------------
 * shiftleft --
 *
 *	Arithmetic shift of x by n bits.  Unlike C's <<, a negative n
 *	shifts right, and n may exceed the size of a long.
 *---------------------------------------------------------------------
 */

static long
shiftleft(long x, long n)
{
    if (n >= 0)
	return (n > 63) ? 0 : (long)((unsigned long)x << n);
    else
	return (n < -63) ? ((x < 0) ? -1 : 0) : x >> -n;
}


/*
 *---------------------------------------------------------------------
 * shiftright --
 *---------------------------------------------------------------------
 */

static long
shiftright(long x, long n)
{
    return shiftleft(x, -P_ibound(-64L, n, 64L));
}


/*
 *---------------------------------------------------------------------
 * readreal --
 *---------------------------------------------------------------------
 */

static boolean
readreal(char *s, long *i, double *r, ne_desc *desc)
{
    boolean Result;
    long j;
    char ch;
    char buf[256];
    char *end;
    char text[256];

    while (s[*i] == ' ')
	(*i)++;
    j = *i;
    if (s[*i] == '-' || s[*i] == '+')
	(*i)++;
    while (isdigit(s[*i]))
	(*i)++;
    if (s[*i] == '.' && isdigit(s[*i + 1]))
    {
	do
	{
	    (*i)++;
	} while (isdigit(s[*i]));
    }
    if ((s[*i] == 'E' || s[*i] == 'e') &&
	(isdigit(s[*i + 1]) ||
	 (s[*i + 1] == '-' || s[*i + 1] == '+') && isdigit(s[*i + 2])))
    {
	(*i)++;
	if (s[*i] == '-' || s[*i] == '+')
	    (*i)++;
	while (isdigit(s[*i]))
	    (*i)++;
    }
    if (*i <= j)
	return false;
    buf[*i - j] = '\0';
    memmove((void *)buf, (void *)(&s[j]), *i - j);
    *r = strtod(buf, &end);
    j = end - buf + 1;
    Result = true;
    if (!P_inset(s[*i], desc->startident))
	return Result;
    *buf = '\0';
    while (P_inset(s[*i], desc->ident) || P_inset(s[*i], desc->startident))
    {
	sprintf(buf + strlen(buf), "%c", s[*i]);
	(*i)++;
    }
    strupper(buf, buf);
    if (strends(buf, strupper(text, desc->units)))
    {
	buf[strlen(buf) - strlen(desc->units)] = '\0';
    }
    if (*buf == '\0')
	return Result;
    ch = buf[0];
    if (ch == 'F')
    {
	*r *= 1e-15;
	return Result;
    }
    if (ch == 'P')
    {
	*r *= 1e-12;
	return Result;
    }
    if (ch == 'N')
    {
	*r *= 1e-9;
	return Result;
    }
    if (ch == 'U')
    {
	*r *= 1e-6;
	return Result;
    }
    if (ch == 'K')
    {
	*r *= 1e3;
	return Result;
    }
    if (ch == 'G')
    {
	*r *= 1e9;
	return Result;
    }
    if (ch == 'T')
    {
	*r *= 1e12;
	return Result;
    }
    if (ch != 'M')
	return Result;
    if (buf[1] == 'E' && buf[2] == 'G')
	*r *= 1e6;
    else
	*r *= 1e-3;
    return Result;
}


/*
 *---------------------------------------------------------------------
 * realunit --
 *---------------------------------------------------------------------
 */

static char *
realunit(char *Result, double r, char *u)
{
    char s[256];
    char text[256];

    if (r == 0 || fabs(r) >= 1e15 || fabs(r) < 1e-16)
	*s = '\0';
    else if (fabs(r) >= 1e12)
    {
	strcpy(s, "T");
	r /= 1e12;
    }
    else if (fabs(r) >= 1e9)
    {
	strcpy(s, "G");
	r /= 1e9;
    }
    else if (fabs(r) >= 1e6)
    {
	strcpy(s, "Meg");
	r /= 1e6;
    }
    else if (fabs(r) >= 1e3)
    {
	strcpy(s, "K");
	r /= 1e3;
    }
    else if (fabs(r) >= 0.1)
	*s = '\0';
    else if (fabs(r) >= 1e-3)
    {
	strcpy(s, "m");
	r *= 1e3;
    }
    else if (fabs(r) >= 1e-6)
    {
	strcpy(s, "u");
	r *= 1e6;
    }
    else if (fabs(r) >= 1e-9)
    {
	strcpy(s, "n");
	r *= 1e9;
    }
    else if (fabs(r) >= 1e-12)
    {
	strcpy(s, "p");
	r *= 1e12;
    }
    else
    {
	strcpy(s, "f");
	r *= 1e15;
    }
    sprintf(s, "%g%s", r, strcpy(text, s));
    sprintf(Result, "%s%s", s, u);
    return Result;
}


/*
 *---------------------------------------------------------------------
 * dummysymproc --
 *---------------------------------------------------------------------
 */

static void
dummysymproc(char *name, ne_desc *desc, na_strlist **symptr)
{
    *symptr = strlist_find(desc->symtab, name);
}


/*
 *---------------------------------------------------------------------
 * ne_init --
 *---------------------------------------------------------------------
 */

void
ne_init(ne_desc *desc)
{
    strcpy(builtins[0].name, "ROUND");
    builtins[0].kind = 'A';
    builtins[0].op = ne_round;
    strcpy(builtins[1].name, "TRUNC");
    builtins[1].kind = 'A';
    builtins[1].op = ne_trunc;
    strcpy(builtins[2].name, "LN");
    builtins[2].kind = 'B';
    builtins[2].op = ne_ln;
    strcpy(builtins[3].name, "EXP");
    builtins[3].kind = 'B';
    builtins[3].op = ne_exp;
    strcpy(builtins[4].name, "ABS");
    builtins[4].kind = 'C';
    builtins[4].op = ne_iabs; /* ne_rabs for a real */
    strcpy(builtins[5].name, "SQRT");
    builtins[5].kind = 'B';
    builtins[5].op = ne_sqrt;
    strcpy(builtins[6].name, "SIN");
    builtins[6].kind = 'B';
    builtins[6].op = ne_sin;
    strcpy(builtins[7].name, "COS");
    builtins[7].kind = 'B';
    builtins[7].op = ne_cos;
    strcpy(builtins[8].name, "TAN");
    builtins[8].kind = 'B';
    builtins[8].op = ne_tan;
    strcpy(builtins[9].name, "ARCTAN");
    builtins[9].kind = 'B';
    builtins[9].op = ne_arctan;
    strcpy(builtins[10].name, "PI");
    builtins[10].kind = 'P';
    builtins[10].op = ne_error; /* not used */
    desc->symtab = NULL;
    desc->casesens = false;
    desc->builtin = true;
    *desc->units = '\0';
    desc->scaled = false;
    desc->doubleeq = false;
    desc->error = (unsigned int)ne_noerror;
    P_addsetr(P_expset(desc->startident, 0L), 'A', 'Z');
    P_addsetr(desc->startident, 'a', 'z');
    P_addset(desc->startident, '_');
    P_addsetr(P_expset(desc->ident, 0L), 'A', 'Z');
    P_addsetr(desc->ident, 'a', 'z');
    P_addsetr(desc->ident, '0', '9');
    P_addset(desc->ident, '_');
    desc->symproc.proc = (void *)dummysymproc;
    desc->symproc.link = (void *)NULL;
    desc->isfunc = false;
}


/*
 *---------------------------------------------------------------------
 * newnexrec --
 *---------------------------------------------------------------------
 */

static void
newnexrec(ne_nexrec **nex, long nargs, ne_opkind op)
{
    *nex = (ne_nexrec *)Malloc(sizeof(ne_nexrec));
    (*nex)->nargs = nargs;
    (*nex)->op = (unsigned int)op;
}


/*
 *---------------------------------------------------------------------
 * disposenexrec --
 *---------------------------------------------------------------------
 */

static void
disposenexrec(ne_nexrec **nex)
{
    Free(*nex);
}


/*
 *---------------------------------------------------------------------
 * ne_copy --
 *---------------------------------------------------------------------
 */

void
ne_copy(ne_nexrec *nex, ne_nexrec **newnex)
{
    ne_opkind op;
    long i, nargs;

    if (nex == NULL)
    {
	*newnex = NULL;
	return;
    }
    op = (ne_opkind)nex->op;
    newnexrec(newnex, (long)nex->nargs, op);
    (*newnex)->qw = nex->qw;
    nargs = nex->nargs;
    for (i = 0; i < nargs; i++)
	ne_copy(nex->pvals[i], &(*newnex)->pvals[i]);
    if (op == ne_sc)
	nex->s = (char *)strdup((*newnex)->s);
}


/*
 *---------------------------------------------------------------------
 * ne_dispose --
 *---------------------------------------------------------------------
 */

void
ne_dispose(ne_nexrec **nex)
{
    long i, nargs;

    if (*nex == NULL)
	return;
    if ((ne_opkind)(*nex)->op == ne_sc)
	strdispose(&(*nex)->s);
    nargs = (*nex)->nargs;
    for (i = 0; i < nargs; i++)
	ne_dispose(&(*nex)->pvals[i]);
    disposenexrec(nex);
}


static char *ne_errorkind_NAMES[] = {
    "NE_NOERROR", "NE_SYNTAX",   "NE_OVERFLOW", "NE_UNDERFLOW", "NE_DIVZERO",
    "NE_STRLONG", "NE_BADTYPES", "NE_UNDEF",    "NE_BADVAL"
};


/*
 *---------------------------------------------------------------------
 * integerp --
 *---------------------------------------------------------------------
 */

static boolean
integerp(ne_nexrec *nex)
{
    return (nex != NULL && types[nex->op] == ne_integer);
}


/*
 *---------------------------------------------------------------------
 * realp --
 *---------------------------------------------------------------------
 */

static boolean
realp(ne_nexrec *nex)
{
    return (nex != NULL && types[nex->op] == ne_real);
}


/*
 *---------------------------------------------------------------------
 * stringp --
 *---------------------------------------------------------------------
 */

static boolean
stringp(ne_nexrec *nex)
{
    return (nex != NULL && types[nex->op] == ne_string);
}


/*
 *---------------------------------------------------------------------
 * ne_makeerror --
 *---------------------------------------------------------------------
 */

ne_nexrec *
ne_makeerror(ne_errorkind err)
{
    ne_nexrec *nex;

    newnexrec(&nex, 0L, ne_error);
    nex->err = (unsigned int)err;
    return nex;
}


static void optimize(ne_nexrec **nex, ne_desc *desc, na_strlist *which,
		     long mode);

/* Context shared by optimize() and its nested helper functions */
struct optimize_ctx
{
    ne_desc *desc;
    na_strlist *which;
    long mode;
    ne_errorkind err;
    long ires;
    double rres;
    char sres[256];
};

/*
 *---------------------------------------------------------------------
 * makeconstant --
 *---------------------------------------------------------------------
 */

static boolean
makeconstant(char *name, struct optimize_ctx *ctx)
{
    if (ctx->mode == 1 || ctx->mode == 2)
	return ((strlist_find(ctx->which, name) != NULL) == (ctx->mode == 1));
    else
	return false;
}

/*
 *---------------------------------------------------------------------
 * error --
 *
 *	Note an error found by opt().  Only the first one counts.  The tree
 *	stays valid, until optimize() replaces it.
 *---------------------------------------------------------------------
 */

static void
error(ne_errorkind errk, struct optimize_ctx *ctx)
{
    if (ctx->err == ne_noerror)
	ctx->err = errk;
}

/*
 *---------------------------------------------------------------------
 * collapsehalf --
 *---------------------------------------------------------------------
 */

static void
collapsehalf(ne_nexrec *px, ne_nexrec *py, ne_nexrec **nexp)
{
    /*keep px, dispose py*/
    disposenexrec(nexp);
    ne_dispose(&py);
    *nexp = px;
}

/*
 *---------------------------------------------------------------------
 * collapsecond --
 *---------------------------------------------------------------------
 */

static void
collapsecond(ne_nexrec *px, ne_nexrec *py, ne_nexrec *pz, ne_nexrec **nexp)
{
    /*keep py, dispose px/pz*/
    disposenexrec(nexp);
    ne_dispose(&px);
    ne_dispose(&pz);
    *nexp = py;
}

/*
 *---------------------------------------------------------------------
 * collapseint --
 *---------------------------------------------------------------------
 */

static void
collapseint(long res, ne_nexrec **nexp)
{
    ne_dispose(nexp);
    newnexrec(nexp, 0L, ne_ic);
    (*nexp)->i = res;
}

/*
 *---------------------------------------------------------------------
 * collapsereal --
 *---------------------------------------------------------------------
 */

static void
collapsereal(double res, ne_nexrec **nexp, struct optimize_ctx *ctx)
{
    if (!isfinite(res))
    {
	error(ne_overflow, ctx);
	return;
    }
    ne_dispose(nexp);
    newnexrec(nexp, 0L, ne_rc);
    (*nexp)->r = res;
}

/*
 *---------------------------------------------------------------------
 * collapsestr --
 *---------------------------------------------------------------------
 */

static void
collapsestr(char *res, ne_nexrec **nexp)
{
    ne_dispose(nexp);
    newnexrec(nexp, 0L, ne_sc);
    (*nexp)->s = (char *)strdup(res);
}

/*
 *---------------------------------------------------------------------
 * istrue --
 *---------------------------------------------------------------------
 */

static boolean
istrue(ne_nexrec *nex)
{
    boolean Result;

    switch ((ne_opkind)nex->op)
    {
	case ne_ic:
	    Result = (nex->i != 0);
	    break;

	case ne_rc:
	    Result = (nex->r != 0);
	    break;

	case ne_sc:
	    Result = (*nex->s != '\0');
	    break;

	default:
	    Result = false;
	    break;
    }
    return Result;
}

/*
 *---------------------------------------------------------------------
 * isfalse --
 *---------------------------------------------------------------------
 */

static boolean
isfalse(ne_nexrec *nex)
{
    boolean Result;

    switch ((ne_opkind)nex->op)
    {
	case ne_error:
	    Result = ((ne_errorkind)nex->err == ne_badval);
	    break;

	case ne_ic:
	    Result = (nex->i == 0);
	    break;

	case ne_rc:
	    Result = (nex->r == 0);
	    break;

	case ne_sc:
	    Result = (*nex->s == '\0');
	    break;

	default:
	    Result = false;
	    break;
    }
    return Result;
}

/*
 *---------------------------------------------------------------------
 * foldfunction --
 *---------------------------------------------------------------------
 */

static boolean
foldfunction(ne_nexrec **nexp)
{
    boolean Result;
    long i1;
    ne_nexrec *nex;

    nex = *nexp;
    if (!nex->fp->is_static || nex->fp->subnex)
	return false;
    Result = true;
    for (i1 = 0; i1 < nex->nargs; i1++)
    {
	if (nex->pvals[i1]->op != ne_ic && nex->pvals[i1]->op != ne_rc &&
	    nex->pvals[i1]->op != ne_sc)
	    Result = false;
    }
    return Result;
}

/*
 *---------------------------------------------------------------------
 * opt --
 *---------------------------------------------------------------------
 */

static ne_nexrec *
opt(ne_nexrec **nex_, struct optimize_ctx *outer)
{
    ne_nexrec **nexp;
    long i1;
    ne_nexrec *nex2;
    long nargs;
    char text[256];

    nexp = nex_;
    if (*nexp == NULL)
	return (*nexp);
    nex2 = *nexp;
    if ((ne_opkind)nex2->op != (int)ne_scond &&
	(ne_opkind)nex2->op != (int)ne_sor &&
	(ne_opkind)nex2->op != (int)ne_sand &&
	(ne_opkind)nex2->op != (int)ne_rcond &&
	(ne_opkind)nex2->op != (int)ne_ror &&
	(ne_opkind)nex2->op != (int)ne_rand &&
	(ne_opkind)nex2->op != (int)ne_icond &&
	(ne_opkind)nex2->op != (int)ne_ior &&
	(ne_opkind)nex2->op != (int)ne_iand &&
	(ne_opkind)nex2->op != (int)ne_rxor &&
	(ne_opkind)nex2->op != (int)ne_lnot)
    {
	nargs = nex2->nargs;
	for (i1 = 0; i1 < nargs; i1++)
	    nex2->pvals[i1] = opt(&nex2->pvals[i1], outer);
	if (outer->err != ne_noerror)
	    return (*nexp);
    }
    /* optimize(pvals[i1], desc, which, mode); */
    switch ((ne_opkind)nex2->op)
    {
	case ne_error:
	    error((ne_errorkind)nex2->err, outer);
	    break;

	case ne_ip:
	    if (nex2->ips != NULL && makeconstant(nex2->ips->s, outer))
	    {
		nex2->op = (unsigned int)ne_ic;
		nex2->i = *nex2->ip;
	    }
	    break;

	case ne_rp:
	case ne_rxp:
	    if (nex2->rps != NULL && makeconstant(nex2->rps->s, outer))
	    {
		nex2->op = (unsigned int)ne_rc;
		nex2->r = *nex2->rp;
		if ((ne_opkind)nex2->op == ne_rxp && nex2->r == ne_badvalue)
		    error(ne_badval, outer);
	    }
	    break;

	case ne_sp:
	    if (nex2->sps != NULL && makeconstant(nex2->sps->s, outer))
	    {
		nex2->op = (unsigned int)ne_sc;
		nex2->s = (char *)strdup(*nex2->sp);
	    }
	    break;

	case ne_if:
	    if (foldfunction(nexp))
	    {
		if (nex2->fp->ipr.link != NULL)
		    (*(void (*)(ne_nexrec *nex, long *res,
				void *_link))nex2->fp->ipr.proc)(
			    *nexp, &outer->ires, nex2->fp->ipr.link);
		else
		    (*(void (*)(ne_nexrec *nex, long *res))nex2->fp->ipr.proc)(
			    *nexp, &outer->ires);
		collapseint(outer->ires, nexp);
	    }
	    break;

	case ne_rf:
	    if (foldfunction(nexp))
	    {
		if (nex2->fp->rpr.link != NULL)
		    (*(void (*)(ne_nexrec *nex, double *res,
				void *_link))nex2->fp->rpr.proc)(
			    *nexp, &outer->rres, nex2->fp->rpr.link);
		else
		    (*(void (*)(ne_nexrec *nex,
				double *res))nex2->fp->rpr.proc)(*nexp,
								 &outer->rres);
		collapsereal(outer->rres, nexp, outer);
	    }
	    break;

	case ne_sf:
	    if (foldfunction(nexp))
	    {
		if (nex2->fp->spr.link != NULL)
		    (*(void (*)(ne_nexrec *nex, char *res,
				void *_link))nex2->fp->spr.proc)(
			    *nexp, outer->sres, nex2->fp->spr.link);
		else
		    (*(void (*)(ne_nexrec *nex, char *res))nex2->fp->spr.proc)(
			    *nexp, outer->sres);
		collapsestr(outer->sres, nexp);
	    }
	    break;

	case ne_iadd:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint(nex2->p1->i + nex2->p2->i, nexp);
	    else if ((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == 0)
		collapsehalf(nex2->p2, nex2->p1, nexp);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0)
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    break;

	case ne_isub:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint(nex2->p1->i - nex2->p2->i, nexp);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0)
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    break;

	case ne_imul:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint(nex2->p1->i * nex2->p2->i, nexp);
	    else if ((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == 1)
		collapsehalf(nex2->p2, nex2->p1, nexp);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 1)
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    else if ((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == 0)
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0)
		collapsehalf(nex2->p2, nex2->p1, nexp);
	    break;

	case ne_idiv:
	    if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0)
		error(ne_divzero, outer);
	    else if ((ne_opkind)nex2->p1->op == ne_ic &&
		     (ne_opkind)nex2->p2->op == ne_ic)
		collapseint(divide(nex2->p1->i, nex2->p2->i), nexp);
	    else if ((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == 0)
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 1)
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    break;

	case ne_ineg:
	    if ((ne_opkind)nex2->p1->op == ne_ic)
		collapseint(-nex2->p1->i, nexp);
	    break;

	case ne_radd:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapsereal(nex2->p1->r + nex2->p2->r, nexp, outer);
	    else if ((ne_opkind)nex2->p1->op == ne_rc && nex2->p1->r == 0)
		collapsehalf(nex2->p2, nex2->p1, nexp);
	    else if ((ne_opkind)nex2->p2->op == ne_rc && nex2->p2->r == 0)
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    break;

	case ne_rsub:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapsereal(nex2->p1->r - nex2->p2->r, nexp, outer);
	    else if ((ne_opkind)nex2->p2->op == ne_rc && nex2->p2->r == 0)
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    break;

	case ne_rmul:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapsereal(nex2->p1->r * nex2->p2->r, nexp, outer);
	    else if ((ne_opkind)nex2->p1->op == ne_rc && nex2->p1->r == 1)
		collapsehalf(nex2->p2, nex2->p1, nexp);
	    else if ((ne_opkind)nex2->p2->op == ne_rc && nex2->p2->r == 1)
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    else if ((ne_opkind)nex2->p1->op == ne_rc && nex2->p1->r == 0)
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    else if ((ne_opkind)nex2->p2->op == ne_rc && nex2->p2->r == 0)
		collapsehalf(nex2->p2, nex2->p1, nexp);
	    break;

	case ne_rdiv:
	    if ((ne_opkind)nex2->p2->op == ne_rc && nex2->p2->r == 0)
		error(ne_divzero, outer);
	    else if ((ne_opkind)nex2->p1->op == ne_rc &&
		     (ne_opkind)nex2->p2->op == ne_rc)
		collapsereal(nex2->p1->r / nex2->p2->r, nexp, outer);
	    else if ((ne_opkind)nex2->p1->op == ne_rc && nex2->p1->r == 0)
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    else if ((ne_opkind)nex2->p2->op == ne_rc && nex2->p2->r == 1)
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    break;

	case ne_rpow:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
	    {
		if (dividesbyzero(nex2->p1->r, nex2->p2->r))
		    error(ne_divzero, outer);
		else
		    collapsereal(ma_ytox(nex2->p1->r, nex2->p2->r), nexp,
				 outer);
	    }
	    break;

	case ne_rneg:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapsereal(-nex2->p1->r, nexp, outer);
	    break;

	case ne_sadd:
	    if ((ne_opkind)nex2->p1->op == ne_sc &&
		(ne_opkind)nex2->p2->op == ne_sc)
	    {
		if (strlen(nex2->p1->s) + strlen(nex2->p2->s) > 255)
		    error(ne_strlong, outer);
		else
		{
		    sprintf(text, "%s%s", nex2->p1->s, nex2->p2->s);
		    collapsestr(text, nexp);
		}
	    }
	    else if ((ne_opkind)nex2->p1->op == ne_sc && *nex2->p1->s == '\0')
		collapsehalf(nex2->p2, nex2->p1, nexp);
	    else if ((ne_opkind)nex2->p2->op == ne_sc && *nex2->p2->s == '\0')
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    break;

	case ne_itor:
	    if ((ne_opkind)nex2->p1->op == ne_ic)
		collapsereal((double)nex2->p1->i, nexp, outer);
	    break;

	case ne_imod:
	    if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0)
		error(ne_divzero, outer);
	    else if ((ne_opkind)nex2->p1->op == ne_ic &&
		     (ne_opkind)nex2->p2->op == ne_ic)
	    {
		collapseint(P_mod(nex2->p1->i, nex2->p2->i), nexp);
	    }
	    break;

	case ne_rbool:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapseint((long)(nex2->p1->r != 0), nexp);
	    break;

	case ne_sbool:
	    if ((ne_opkind)nex2->p1->op == ne_sc)
		collapseint((long)(*nex2->p1->s != '\0'), nexp);
	    break;

	case ne_ieq:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint((long)(nex2->p1->i == nex2->p2->i), nexp);
	    break;

	case ne_ine:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint((long)(nex2->p1->i != nex2->p2->i), nexp);
	    break;

	case ne_ilt:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint((long)(nex2->p1->i < nex2->p2->i), nexp);
	    break;

	case ne_ile:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint((long)(nex2->p1->i <= nex2->p2->i), nexp);
	    break;

	case ne_igt:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint((long)(nex2->p1->i > nex2->p2->i), nexp);
	    break;

	case ne_ige:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint((long)(nex2->p1->i >= nex2->p2->i), nexp);
	    break;

	case ne_req:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapseint((long)(nex2->p1->r == nex2->p2->r), nexp);
	    break;

	case ne_rne:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapseint((long)(nex2->p1->r != nex2->p2->r), nexp);
	    break;

	case ne_rlt:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapseint((long)(nex2->p1->r < nex2->p2->r), nexp);
	    break;

	case ne_rle:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapseint((long)(nex2->p1->r <= nex2->p2->r), nexp);
	    break;

	case ne_rgt:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapseint((long)(nex2->p1->r > nex2->p2->r), nexp);
	    break;

	case ne_rge:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapseint((long)(nex2->p1->r >= nex2->p2->r), nexp);
	    break;

	case ne_seq:
	    if ((ne_opkind)nex2->p1->op == ne_sc &&
		(ne_opkind)nex2->p2->op == ne_sc)
		collapseint((long)(strcmp(nex2->p1->s, nex2->p2->s) == 0),
			    nexp);
	    break;

	case ne_sne:
	    if ((ne_opkind)nex2->p1->op == ne_sc &&
		(ne_opkind)nex2->p2->op == ne_sc)
		collapseint((long)(strcmp(nex2->p1->s, nex2->p2->s) != 0),
			    nexp);
	    break;

	case ne_slt:
	    if ((ne_opkind)nex2->p1->op == ne_sc &&
		(ne_opkind)nex2->p2->op == ne_sc)
		collapseint((long)(strcmp(nex2->p1->s, nex2->p2->s) < 0), nexp);
	    break;

	case ne_sle:
	    if ((ne_opkind)nex2->p1->op == ne_sc &&
		(ne_opkind)nex2->p2->op == ne_sc)
		collapseint((long)(strcmp(nex2->p1->s, nex2->p2->s) <= 0),
			    nexp);
	    break;

	case ne_sgt:
	    if ((ne_opkind)nex2->p1->op == ne_sc &&
		(ne_opkind)nex2->p2->op == ne_sc)
		collapseint((long)(strcmp(nex2->p1->s, nex2->p2->s) > 0), nexp);
	    break;

	case ne_sge:
	    if ((ne_opkind)nex2->p1->op == ne_sc &&
		(ne_opkind)nex2->p2->op == ne_sc)
		collapseint((long)(strcmp(nex2->p1->s, nex2->p2->s) >= 0),
			    nexp);
	    break;

	case ne_not:
	    if ((ne_opkind)nex2->p1->op == ne_ic)
		collapseint(~nex2->p1->i, nexp);
	    break;

	case ne_and:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint(nex2->p1->i & nex2->p2->i, nexp);
	    else if ((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == -1)
		collapsehalf(nex2->p2, nex2->p1, nexp);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == -1)
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    else if ((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == 0)
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0)
		collapsehalf(nex2->p2, nex2->p1, nexp);
	    break;

	case ne_or:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint(nex2->p1->i | nex2->p2->i, nexp);
	    else if ((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == 0)
		collapsehalf(nex2->p2, nex2->p1, nexp);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0)
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    else if ((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == -1)
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == -1)
		collapsehalf(nex2->p2, nex2->p1, nexp);
	    break;

	case ne_xor:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint(nex2->p1->i ^ nex2->p2->i, nexp);
	    else if ((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == 0)
		collapsehalf(nex2->p2, nex2->p1, nexp);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0)
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    break;

	case ne_lsh:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint(shiftleft(nex2->p1->i, nex2->p2->i), nexp);
	    else if (((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == 0) ||
		     ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0))
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    break;

	case ne_rsh:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint(shiftright(nex2->p1->i, nex2->p2->i), nexp);
	    else if (((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == 0) ||
		     ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0))
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    break;

	case ne_lnot:
	    optimize(&nex2->p1, outer->desc, outer->which, outer->mode);
	    if (istrue(nex2->p1))
		collapseint(0L, nexp);
	    else if (isfalse(nex2->p1))
		collapseint(1L, nexp);
	    break;

	case ne_iand:
	    optimize(&nex2->p1, outer->desc, outer->which, outer->mode);
	    if (istrue(nex2->p1))
		collapsehalf(opt(&nex2->p2, outer), nex2->p1, nexp);
	    else if (isfalse(nex2->p1))
		collapseint(0L, nexp);
	    break;

	case ne_ior:
	    optimize(&nex2->p1, outer->desc, outer->which, outer->mode);
	    if (isfalse(nex2->p1))
		collapsehalf(opt(&nex2->p2, outer), nex2->p1, nexp);
	    else if (istrue(nex2->p1))
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    break;

	case ne_rand:
	    optimize(&nex2->p1, outer->desc, outer->which, outer->mode);
	    if (istrue(nex2->p1))
		collapsehalf(opt(&nex2->p2, outer), nex2->p1, nexp);
	    else if (isfalse(nex2->p1))
		collapsereal(0.0, nexp, outer);
	    break;

	case ne_ror:
	    optimize(&nex2->p1, outer->desc, outer->which, outer->mode);
	    if (isfalse(nex2->p1))
		collapsehalf(opt(&nex2->p2, outer), nex2->p1, nexp);
	    else if (istrue(nex2->p1))
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    break;

	case ne_rxor:
	    optimize(&nex2->p1, outer->desc, outer->which, outer->mode);
	    if ((ne_opkind)nex2->p1->op == ne_error &&
		(ne_errorkind)nex2->p1->err == ne_badval)
		collapsehalf(opt(&nex2->p2, outer), nex2->p1, nexp);
	    else if (istrue(nex2->p1))
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    break;

	case ne_sand:
	    optimize(&nex2->p1, outer->desc, outer->which, outer->mode);
	    if (istrue(nex2->p1))
		collapsehalf(opt(&nex2->p2, outer), nex2->p1, nexp);
	    else if (isfalse(nex2->p1))
		collapsestr("", nexp);
	    break;

	case ne_sor:
	    optimize(&nex2->p1, outer->desc, outer->which, outer->mode);
	    if (isfalse(nex2->p1))
		collapsehalf(opt(&nex2->p2, outer), nex2->p1, nexp);
	    else if (istrue(nex2->p1))
		collapsehalf(nex2->p1, nex2->p2, nexp);
	    break;

	case ne_icond:
	case ne_rcond:
	case ne_scond:
	    optimize(&nex2->p1, outer->desc, outer->which, outer->mode);
	    if (isfalse(nex2->p1))
		collapsecond(nex2->p1, opt(&nex2->p3, outer), nex2->p2, nexp);
	    else if (istrue(nex2->p1))
		collapsecond(nex2->p1, opt(&nex2->p2, outer), nex2->p3, nexp);
	    break;

	case ne_round:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapseint((long)floor(nex2->p1->r + 0.5), nexp);
	    break;

	case ne_trunc:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapseint((long)nex2->p1->r, nexp);
	    break;

	case ne_ln:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapsereal(log(nex2->p1->r), nexp, outer);
	    break;

	case ne_exp:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapsereal(exp(nex2->p1->r), nexp, outer);
	    break;

	case ne_iabs:
	    if ((ne_opkind)nex2->p1->op == ne_ic)
		collapseint(labs(nex2->p1->i), nexp);
	    break;

	case ne_rabs:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapsereal(fabs(nex2->p1->r), nexp, outer);
	    break;

	case ne_sqrt:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapsereal(sqrt(nex2->p1->r), nexp, outer);
	    break;

	case ne_sin:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapsereal(sin(nex2->p1->r), nexp, outer);
	    break;

	case ne_cos:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapsereal(cos(nex2->p1->r), nexp, outer);
	    break;

	case ne_tan:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapsereal(ma_tan(nex2->p1->r), nexp, outer);
	    break;

	case ne_arctan:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapsereal(atan(nex2->p1->r), nexp, outer);
	    break;
    }
    return (*nexp);
}


/*
 *---------------------------------------------------------------------
 * optimize --
 *---------------------------------------------------------------------
 */

static void
optimize(ne_nexrec **nex, ne_desc *desc, na_strlist *which, long mode)
{
    struct optimize_ctx ctx;

    ctx.desc = desc;
    ctx.which = which;
    ctx.mode = mode;
    ctx.err = ne_noerror;
    *nex = opt(nex, &ctx);
    if (ctx.err != ne_noerror)
    {
	ne_dispose(nex);
	*nex = ne_makeerror(ctx.err);
    }
    if ((ne_opkind)(*nex)->op == ne_error)
	ctx.desc->error = (unsigned int)((ne_errorkind)(*nex)->err);
    else
	ctx.desc->error = (unsigned int)ne_noerror;
}


/*
 *---------------------------------------------------------------------
 * ne_constantlist --
 *---------------------------------------------------------------------
 */

void
ne_constantlist(ne_nexrec **nex, ne_desc *desc, na_strlist *which)
{
    optimize(nex, desc, which, 1L);
}


/*
 *---------------------------------------------------------------------
 * make2 --
 *---------------------------------------------------------------------
 */

static ne_nexrec *
make2(ne_opkind op, ne_nexrec *nex, ne_nexrec *nex2)
{
    ne_nexrec *n;

    newnexrec(&n, (long)((nex != NULL) + (nex2 != NULL)), op);
    if (nex != NULL)
	n->p1 = nex;
    if (nex2 != NULL)
	n->p2 = nex2;
    return n;
}


/*
 *---------------------------------------------------------------------
 * make3 --
 *---------------------------------------------------------------------
 */

static ne_nexrec *
make3(ne_opkind op, ne_nexrec *nex, ne_nexrec *nex2, ne_nexrec *nex3)
{
    ne_nexrec *n;

    newnexrec(&n, 3L, op);
    n->p1 = nex;
    n->p2 = nex2;
    n->p3 = nex3;
    return n;
}


/*
 *---------------------------------------------------------------------
 * ne_typecast --
 *---------------------------------------------------------------------
 */

ne_nexrec *
ne_typecast(ne_nexrec *nex, ne_datatype typ)
{
    switch (typ)
    {
	case ne_notype:
	    ne_dispose(&nex);
	    nex = ne_makeerror(ne_badtypes);
	    break;

	case ne_integer:
	    if (realp(nex))
		nex = make2(ne_round, nex, NULL);
	    else if (!integerp(nex))
	    {
		ne_dispose(&nex);
		nex = ne_makeerror(ne_badtypes);
	    }
	    break;

	case ne_real:
	    if (integerp(nex))
		nex = make2(ne_itor, nex, NULL);
	    else if (!realp(nex))
	    {
		ne_dispose(&nex);
		nex = ne_makeerror(ne_badtypes);
	    }
	    break;

	case ne_string:
	    if (!stringp(nex))
	    {
		ne_dispose(&nex);
		nex = ne_makeerror(ne_badtypes);
	    }
	    break;

	case ne_boolean:
	    if (realp(nex))
		nex = make2(ne_rbool, nex, NULL);
	    else if (stringp(nex))
		nex = make2(ne_sbool, nex, NULL);
	    break;
    }
    return nex;
}


/* Context shared by ne_intcompile() and its nested helper functions */
struct ne_intcompile_ctx
{
    char *ex;
    ne_desc *desc;
    long p;
};

static ne_nexrec *expr(long prec, struct ne_intcompile_ctx *outer);

/*
 *---------------------------------------------------------------------
 * seterror --
 *---------------------------------------------------------------------
 */

static void
seterror(ne_errorkind errk, struct ne_intcompile_ctx *ctx)
{
    if ((ne_errorkind)ctx->desc->error == ne_noerror)
	ctx->desc->error = (unsigned int)errk;
    ctx->p = strlen(ctx->ex);
}

/*
 *---------------------------------------------------------------------
 * compile_error --
 *---------------------------------------------------------------------
 */

static void
compile_error(ne_errorkind errk, ne_nexrec **nex1, ne_nexrec *nex2,
	      struct ne_intcompile_ctx *ctx)
{
    ne_dispose(nex1);
    ne_dispose(&nex2);
    seterror(errk, ctx);
}

/*
 *---------------------------------------------------------------------
 * skipspc --
 *---------------------------------------------------------------------
 */

static char
skipspc(struct ne_intcompile_ctx *ctx)
{
    while (ctx->ex[ctx->p] == ' ')
	ctx->p++;
    return (ctx->ex[ctx->p]);
}

/*
 *---------------------------------------------------------------------
 * parexp --
 *---------------------------------------------------------------------
 */

static ne_nexrec *
parexp(struct ne_intcompile_ctx *ctx)
{
    ne_nexrec *nex;
    char ch, ch2;

    nex = NULL;
    ch = skipspc(ctx);
    if (ch != '(' && ch != '[')
    {
	compile_error(ne_syntax, &nex, NULL, ctx);
	return nex;
    }
    ctx->p++;
    nex = expr(0L, ctx);
    ch2 = skipspc(ctx);
    if (ch == '(' && ch2 == ')' || ch == '[' && ch2 == ']')
	ctx->p++;
    else
	compile_error(ne_syntax, &nex, NULL, ctx);
    return nex;
}

/*
 *---------------------------------------------------------------------
 * factor --
 *---------------------------------------------------------------------
 */

static ne_nexrec *
factor(struct ne_intcompile_ctx *ctx)
{
    char ch, ch2, kind;
    char name[256];
    ne_nexrec *nex;
    ne_nexrec **args;
    ne_datatype atype;
    na_long value;
    na_strlist *l1;
    double *rp;
    ne_functionrec *fp;
    long i, p0;
    double r;
    boolean done;
    char next;
    int allocdone; /* flag for deallocation */
    void *tryalloc;

    nex = NULL;
    allocdone = 0;
    ch = skipspc(ctx);
    if (P_inset(ch, ctx->desc->startident))
    {
	*name = '\0';
	while (P_inset(ctx->ex[ctx->p], ctx->desc->ident) ||
	       P_inset(ctx->ex[ctx->p], ctx->desc->startident))
	{
	    sprintf(name + strlen(name), "%c", ctx->ex[ctx->p]);
	    ctx->p++;
	}
	if (!ctx->desc->casesens)
	    strupper(name, name);
	ch = skipspc(ctx);
	ctx->desc->isfunc = (ch == '[' || ch == '(');
	kind = ' ';
	l1 = NULL;
	if (ctx->desc->symproc.link != NULL)
	    (*(void (*)(char *name, ne_desc *desc, na_strlist **symptr,
			void *_link))ctx->desc->symproc.proc)(
		    name, ctx->desc, &l1, ctx->desc->symproc.link);
	else
	    (*(void (*)(char *name, ne_desc *desc, na_strlist **symptr))
		      ctx->desc->symproc.proc)(name, ctx->desc, &l1);
	if (l1 != NULL)
	{
	    kind = l1->kind;
	    value = l1->value;
	}
	else
	{
	    kind = 255;
	}
	switch (kind)
	{
	    case ne_kind_intconst:
		nex = make2(ne_ic, NULL, NULL);
		nex->i = (long)value;
		break;

	    case ne_kind_intvalue:
		nex = make2(ne_ip, NULL, NULL);
		nex->ip = (long *)(&l1->value);
		nex->ips = l1;
		break;

	    case ne_kind_intptr:
		nex = make2(ne_ip, NULL, NULL);
		nex->ip = (long *)value;
		nex->ips = l1;
		break;

	    case ne_kind_realconst:
		nex = make2(ne_rc, NULL, NULL);
		rp = (double *)value;
		nex->r = *rp;
		break;

	    case ne_kind_srealconst:
		nex = make2(ne_rc, NULL, NULL);
		nex->r = na_srtor(value);
		break;

	    case ne_kind_realptr:
		nex = make2(ne_rp, NULL, NULL);
		nex->rp = (double *)value;
		nex->rps = l1;
		break;

	    case ne_kind_realxptr:
		nex = make2(ne_rxp, NULL, NULL);
		nex->rp = (double *)value;
		nex->rps = l1;
		break;

	    case ne_kind_strconst:
		nex = make2(ne_sc, NULL, NULL);
		nex->s = (char *)strdup((char *)value);
		break;

	    case ne_kind_strvalue:
		nex = make2(ne_sp, NULL, NULL);
		nex->sp = (char **)(&l1->value);
		nex->sps = l1;
		break;

	    case ne_kind_strptr:
		nex = make2(ne_sp, NULL, NULL);
		nex->sp = (char **)value;
		nex->sps = l1;
		break;

	    case ne_kind_intfunc:
	    case ne_kind_realfunc:
	    case ne_kind_strfunc:
		fp = (ne_functionrec *)value;
		tryalloc = (void **)(&args); /*G. Liu + */
		/* na_alloc(&args, fp->maxargs * sizeof(ne_nexrec *));*/
		na_alloc(tryalloc,
			 fp->maxargs * sizeof(ne_nexrec *)); /* G. Liu + */
		allocdone = 1;
		i = 0;
		if (ch == '[' || ch == '(')
		{
		    ctx->p++;
		    next = skipspc(ctx);
		    if (!(next == ']' || next == ')'))
		    {
			done = false;
			while (!done && i < fp->maxargs)
			{
			    if (fp->nargs > 0)
			    {
				atype = fp->ptypes[P_imin2(i, fp->nargs - 1L)];
				args[i] = ne_typecast(expr(0L, ctx), atype);
			    }
			    else if (fp->subnex)
				args[i] = ne_typecast(expr(0L, ctx), ne_real);
			    else
				args[i] = expr(0L, ctx);
			    if ((ne_opkind)args[i]->op == ne_error)
				compile_error((ne_errorkind)args[i]->err,
					      &args[i], NULL, ctx);
			    i++;
			    if (skipspc(ctx) == ',')
				ctx->p++;
			    else
				done = true;
			}
			if (!done)
			    seterror(ne_syntax, ctx);
		    }
		    ch2 = skipspc(ctx);
		    if (ch == '(' && ch2 == ')' || ch == '[' && ch2 == ']')
			ctx->p++;
		    else
			seterror(ne_syntax, ctx);
		}
		if (i < fp->minargs)
		    seterror(ne_syntax, ctx);
		if ((ne_errorkind)ctx->desc->error == ne_noerror)
		{
		    switch (kind)
		    {
			case ne_kind_intfunc:
			    newnexrec(&nex, i, ne_if);
			    break;

			case ne_kind_realfunc:
			    newnexrec(&nex, i, ne_rf);
			    break;

			case ne_kind_strfunc:
			    newnexrec(&nex, i, ne_sf);
			    break;
		    }
		    for (i = 0; i < nex->nargs; i++)
			nex->pvals[i] = args[i];
		    nex->fp = fp;
		    nex->fps = l1;
		}
		break;

	    case ne_kind_intarg:
		nex = make2(ne_iarg, NULL, NULL);
		nex->i = (long)value;
		break;

	    case ne_kind_realarg:
		nex = make2(ne_rarg, NULL, NULL);
		nex->i = (long)value;
		break;

	    case ne_kind_strarg:
		nex = make2(ne_sarg, NULL, NULL);
		nex->i = (long)value;
		break;

	    case ne_kind_nex:
		if (value == NULL)
		    compile_error(ne_undef, &nex, NULL, ctx);
		else
		    ne_copy((ne_nexrec *)value, &nex);
		break;

	    default:
		if (ctx->desc->builtin)
		{
		    i = numbuiltins - 1;
		    while (i >= 0 && strcmp(builtins[i].name, name))
			i--;
		}
		else
		    i = -1;
		if (i >= 0)
		{
		    switch (builtins[i].kind)
		    {
			case 'A':
			    nex = parexp(ctx);
			    if (realp(nex))
				nex = make2(builtins[i].op, nex, NULL);
			    else if (!integerp(nex))
				compile_error(ne_badtypes, &nex, NULL, ctx);
			    break;

			case 'B':
			    nex = ne_typecast(parexp(ctx), ne_real);
			    if ((ne_opkind)nex->op == ne_error)
				compile_error((ne_errorkind)nex->err, &nex,
					      NULL, ctx);
			    nex = make2(builtins[i].op, nex, NULL);
			    break;

			case 'C':
			    nex = parexp(ctx);
			    if (integerp(nex))
				nex = make2(builtins[i].op, nex, NULL);
			    else if (realp(nex))
				nex = make2(
					(ne_opkind)((long)builtins[i].op + 1),
					nex, NULL);
			    else
				compile_error(ne_badtypes, &nex, NULL, ctx);
			    break;

			case 'P':
			    nex = make2(ne_rc, NULL, NULL);
			    nex->r = 3.1415926536;
			    break;
		    }
		}
		else
		    compile_error(ne_undef, &nex, NULL, ctx);
		break;
	}
	if (allocdone)
	    na_free((void *)&args);
	return nex;
    }
    if (ch == '+')
    {
	ctx->p++;
	nex = expr((long)neg_prec, ctx);
	if (allocdone)
	    na_free((void *)&args);
	return nex;
    }
    if (ch == '-')
    {
	ctx->p++;
	nex = expr((long)neg_prec, ctx);
	if (realp(nex))
	{
	    nex = make2(ne_rneg, nex, NULL);
	    if (allocdone)
		na_free((void *)&args);
	    return nex;
	}
	if (integerp(nex))
	    nex = make2(ne_ineg, nex, NULL);
	else
	    compile_error(ne_badtypes, &nex, NULL, ctx);
	if (allocdone)
	    na_free((void *)&args);
	return nex;
    }
    if (ch == '!')
    {
	ctx->p++;
	nex = ne_typecast(expr((long)lnot_prec, ctx), ne_boolean);
	nex = make2(ne_lnot, nex, NULL);
	if (allocdone)
	    na_free((void *)&args);
	return nex;
    }
    if (ch == '~')
    {
	ctx->p++;
	nex = expr((long)not_prec, ctx);
	if (realp(nex))
	    nex = make2(ne_round, nex, NULL);
	if (integerp(nex))
	    nex = make2(ne_not, nex, NULL);
	else
	    compile_error(ne_badtypes, &nex, NULL, ctx);
	if (allocdone)
	    na_free((void *)&args);
	return nex;
    }
    if (ch == '#' || ch == '\'' || ch == '"')
    {
	*name = '\0';
	done = false;
	do
	{
	    ch = skipspc(ctx);
	    if (ch == '#')
	    {
		ch = toupper(ctx->ex[ctx->p + 1]);
		if (ch >= '@' && ch <= '_')
		{
		    sprintf(name + strlen(name), "%c", ch - 64);
		    ctx->p += 2;
		}
		else if (isdigit(ch))
		{
		    i = 0;
		    ctx->p++;
		    while (isdigit(ctx->ex[ctx->p]))
		    {
			i = i * 10 + ctx->ex[ctx->p] - 48;
			ctx->p++;
		    }
		    sprintf(name + strlen(name), "%c", (char)(i & 255));
		}
		else
		    done = true;
	    }
	    else if (ch == '\'' || ch == '"')
	    {
		done = false;
		do
		{
		    ctx->p++;
		    if (ctx->ex[ctx->p] == ch)
		    {
			if (ctx->ex[ctx->p + 1] == ch)
			{
			    sprintf(name + strlen(name), "%c", ch);
			    ctx->p++;
			}
			else
			    done = true;
		    }
		    else if (ctx->ex[ctx->p] == '\0')
			done = true;
		    else
			sprintf(name + strlen(name), "%c", ctx->ex[ctx->p]);
		} while (!done);
		if (ctx->ex[ctx->p] == ch)
		    ctx->p++;
		done = false;
	    }
	    else
		done = true;
	} while (!done);
	nex = make2(ne_sc, nex, NULL);
	nex->s = (char *)strdup(name);
	if (allocdone)
	    na_free((void *)&args);
	return nex;
    }
    if (ch == '[' || ch == '(')
    {
	nex = parexp(ctx);
	if (allocdone)
	    na_free((void *)&args);
	return nex;
    }
    if (!(ch == '.' || isdigit(ch)))
    {
	compile_error(ne_syntax, &nex, NULL, ctx);
	if (allocdone)
	    na_free((void *)&args);
	return nex;
    }
    i = 0;
    p0 = ctx->p;
    while (isdigit(ctx->ex[ctx->p]) && i < 214748364L ||
	   (i == 214748364L && ctx->ex[ctx->p] >= '0' &&
	    ctx->ex[ctx->p] <= '7'))
    {
	i = i * 10 + ctx->ex[ctx->p] - '0';
	ctx->p++;
    }
    next = skipspc(ctx);
    if (!(next == '.' || isalnum(next)))
    {
	nex = make2(ne_ic, NULL, NULL);
	nex->i = i;
	if (allocdone)
	    na_free((void *)&args);
	return nex;
    }
    ctx->p = p0;
    if (readreal(ctx->ex, &ctx->p, &r, ctx->desc))
    {
	nex = make2(ne_rc, NULL, NULL);
	nex->r = r;
    }
    else
	compile_error(ne_syntax, &nex, NULL, ctx);
    if (allocdone)
	na_free((void *)&args);
    return nex;
}

/*
 *---------------------------------------------------------------------
 * expr --
 *---------------------------------------------------------------------
 */

static ne_nexrec *
expr(long prec, struct ne_intcompile_ctx *outer)
{
    ne_nexrec *nex, *nex2, *nex3;
    char ch;
    long opn, dp;

    nex = factor(outer);
    do
    {
	ch = skipspc(outer);
	dp = 1;
	if (ch == '=' && outer->ex[outer->p + 1] == '=')
	    dp = 2;
	else if (ch == '!' && outer->ex[outer->p + 1] == '=')
	{
	    ch = '\001'; /*ne*/
	    dp = 2;
	}
	else if (ch == '<')
	{
	    if (outer->ex[outer->p + 1] == '>')
	    {
		ch = '\001'; /*ne*/
		dp = 2;
	    }
	    else if (outer->ex[outer->p + 1] == '=')
	    {
		ch = '\002'; /*le*/
		dp = 2;
	    }
	    else if (outer->ex[outer->p + 1] == '<')
	    {
		ch = '\006'; /*lsh*/
		dp = 2;
	    }
	}
	else if (ch == '>')
	{
	    if (outer->ex[outer->p + 1] == '=')
	    {
		ch = '\003'; /*ge*/
		dp = 2;
	    }
	    else if (outer->ex[outer->p + 1] == '>')
	    {
		ch = '\007'; /*rsh*/
		dp = 2;
	    }
	}
	else if (ch == '&' && outer->ex[outer->p + 1] == '&')
	{
	    ch = '\004'; /*log. and*/
	    dp = 2;
	}
	else if (ch == '|' && outer->ex[outer->p + 1] == '|')
	{
	    ch = '\005'; /*log. or*/
	    dp = 2;
	}
	else if (ch == '!' && outer->ex[outer->p + 1] == '!')
	{
	    ch = '\b'; /*log. X-checking or*/
	    dp = 2;
	}
	opn = numopersyms - 1; /* -1 if it is not an operator */
	while (opn >= 0 && opers[opn].name != ch)
	    opn--;
	if (opn >= 0 && opers[opn].lprec > prec)
	{
	    if (ch == '?')
	    {
		outer->p++;
		nex = ne_typecast(nex, ne_boolean);
		nex2 = expr(0L, outer);
		if (skipspc(outer) == ':')
		{
		    outer->p++;
		    nex3 = expr((long)opers[opn].rprec, outer);
		    if (stringp(nex2) && stringp(nex3))
			nex = make3(ne_scond, nex, nex2, nex3);
		    else if (!stringp(nex2) && !stringp(nex3))
		    {
			if (realp(nex2) || realp(nex3))
			    nex = make3(ne_rcond, nex,
					ne_typecast(nex2, ne_real),
					ne_typecast(nex3, ne_real));
			else
			    nex = make3(ne_icond, nex, nex2, nex3);
		    }
		    else
		    {
			ne_dispose(&nex3);
			compile_error(ne_badtypes, &nex, nex2, outer);
		    }
		}
		else
		    compile_error(ne_syntax, &nex, nex2, outer);
	    }
	    else
	    {
		outer->p += dp;
		nex2 = expr((long)opers[opn].rprec, outer);
		if (stringp(nex) && stringp(nex2) &&
		    (ne_opkind)opers[opn].sop != ne_error)
		    nex = make2((ne_opkind)opers[opn].sop, nex, nex2);
		else if (stringp(nex) || stringp(nex2))
		    compile_error(ne_badtypes, &nex, nex2, outer);
		else if (integerp(nex) && integerp(nex2) &&
			 (ne_opkind)opers[opn].iop != ne_error)
		    nex = make2((ne_opkind)opers[opn].iop, nex, nex2);
		else if ((ne_opkind)opers[opn].rop != ne_error)
		{
		    if (integerp(nex))
			nex = make2(ne_itor, nex, NULL);
		    if (integerp(nex2))
			nex2 = make2(ne_itor, nex2, NULL);
		    nex = make2((ne_opkind)opers[opn].rop, nex, nex2);
		}
		else
		{
		    if (realp(nex))
			nex = make2(ne_round, nex, NULL);
		    if (realp(nex2))
			nex2 = make2(ne_round, nex2, NULL);
		    nex = make2((ne_opkind)opers[opn].iop, nex, nex2);
		}
	    }
	}
    } while (opn >= 0 && opers[opn].lprec > prec);
    return nex;
}


/*
 *---------------------------------------------------------------------
 * ne_intcompile --
 *---------------------------------------------------------------------
 */

void
ne_intcompile(char *ex, long *endp, ne_nexrec **nex, ne_desc *desc)
{
    struct ne_intcompile_ctx ctx;
    long startp;

    ctx.ex = ex;
    ctx.desc = desc;
    *nex = NULL;
    ctx.desc->error = (unsigned int)ne_noerror;
    ctx.p = *endp;
    startp = *endp;
    *nex = expr(0L, &ctx);
    if ((ne_errorkind)ctx.desc->error == ne_noerror)
    {
	*endp = ctx.p;
	return;
    }
    ne_dispose(nex);
    *nex = ne_makeerror((ne_errorkind)ctx.desc->error);
    *endp = startp;
}


/*
 *---------------------------------------------------------------------
 * ne_compile --
 *---------------------------------------------------------------------
 */

void
ne_compile(char *ex_, ne_nexrec **nex, ne_desc *desc)
{
    char ex[256];
    long len, endp;

    strcpy(ex, ex_);
    if (strlen(ex) == 255)
    {
	desc->error = (unsigned int)ne_strlong;
	*nex = ne_makeerror(ne_strlong);
	return;
    }
    len = strlen(ex);
    endp = 0;
    ne_intcompile(ex, &endp, nex, desc);
    if (endp == len)
    {
	if ((ne_errorkind)desc->error == ne_noerror)
	    optimize(nex, desc, NULL, 0L);
	return;
    }
    desc->error = (unsigned int)ne_syntax;
    ne_dispose(nex);
    *nex = ne_makeerror(ne_syntax);
}


/* Context shared by ne_uncompile() and its nested helper functions */
struct ne_uncompile_ctx
{
    char *ex;
    ne_desc *desc;
    ne_opkind lastop;
    char ch;
    boolean flag;
};

static void uncompile(ne_nexrec *nex_, short prec,
		      struct ne_uncompile_ctx *outer);

/*
 *---------------------------------------------------------------------
 * append --
 *---------------------------------------------------------------------
 */

static void
append(char *s, struct ne_uncompile_ctx *ctx)
{
    long room;

    room = 255 - strlen(ctx->ex);
    if ((long)strlen(s) <= room)
    {
	strcat(ctx->ex, s);
	return;
    }
    sprintf(ctx->ex + strlen(ctx->ex), "%.*s", (int)room, s);
    ctx->desc->error = (unsigned int)ne_strlong;
}

/*
 *---------------------------------------------------------------------
 * appendc --
 *---------------------------------------------------------------------
 */

static void
appendc(char ch, struct ne_uncompile_ctx *ctx)
{
    if (strlen(ctx->ex) < 255)
	sprintf(ctx->ex + strlen(ctx->ex), "%c", ch);
    else
	ctx->desc->error = (unsigned int)ne_strlong;
}

/*
 *---------------------------------------------------------------------
 * appenderrname --
 *---------------------------------------------------------------------
 */

static void
appenderrname(ne_nexrec *nex, struct ne_uncompile_ctx *ctx)
{
    char text[256];

    append(strlower(text, ne_errorkind_NAMES[nex->err] + 3), ctx);
}

/*
 *---------------------------------------------------------------------
 * uncompileargs --
 *---------------------------------------------------------------------
 */

static void
uncompileargs(struct ne_uncompile_ctx *ctx, ne_nexrec *expr)
{
    long i1;
    long nargs;

    if (expr->nargs == 0)
	return;
    appendc('(', ctx);
    nargs = expr->nargs;
    for (i1 = 0; i1 < nargs; i1++)
    {
	if (i1 > 0)
	    appendc(',', ctx);
	uncompile(expr->pvals[i1], 0, ctx);
    }
    appendc(')', ctx);
}

/*
 *---------------------------------------------------------------------
 * uncompilefunc --
 *---------------------------------------------------------------------
 */

static void
uncompilefunc(char *name, struct ne_uncompile_ctx *ctx, ne_nexrec *expr)
{
    append(name, ctx);
    uncompileargs(ctx, expr);
}

/*
 *---------------------------------------------------------------------
 * uncompile --
 *---------------------------------------------------------------------
 */

static void
uncompile(ne_nexrec *nex_, short prec, struct ne_uncompile_ctx *outer)
{
    ne_nexrec *expr;
    ne_nexrec *nex2;
    long j;
    char text[256];
    long len;

    expr = nex_;
    outer->lastop = (ne_opkind)expr->op;
    switch ((ne_opkind)expr->op)
    {
	case ne_error:
	    append("error(", outer);
	    appenderrname(expr, outer);
	    appendc(')', outer);
	    break;

	case ne_ic:
	    if (outer->desc->scaled)
		append(realunit(text, (double)expr->i, outer->desc->units),
		       outer);
	    else
	    {
		sprintf(text, "%ld", expr->i);
		append(text, outer);
	    }
	    break;

	case ne_rc:
	    if (outer->desc->scaled)
		append(realunit(text, expr->r, outer->desc->units), outer);
	    else
	    {
		sprintf(text, "%g", expr->r);
		append(text, outer);
	    }
	    break;

	case ne_sc:
	    if (*expr->s == '\0')
		append("''", outer);
	    else
	    {
		outer->flag = false;
		len = strlen(expr->s);
		for (j = 0; j < len; j++)
		{
		    if (expr->s[j] < ' ' || expr->s[j] > '~')
		    {
			if (outer->flag)
			    appendc('\'', outer);
			appendc('#', outer);
			sprintf(text, "%d", expr->s[j]);
			append(text, outer);
			outer->flag = false;
		    }
		    else
		    {
			if (!outer->flag)
			    appendc('\'', outer);
			appendc(expr->s[j], outer);
			if (expr->s[j] == '\'')
			    appendc('\'', outer);
			outer->flag = true;
		    }
		}
		if (outer->flag)
		    appendc('\'', outer);
	    }
	    break;

	case ne_ip:
	case ne_rp:
	case ne_sp:
	case ne_rxp:
	    if (expr->ips != NULL)
		append(expr->ips->s, outer);
	    else
		append("(var)", outer);
	    break;

	case ne_if:
	case ne_rf:
	case ne_sf:
	    if (expr->ips != NULL)
		append(expr->fps->s, outer);
	    else
		append("(func)", outer);
	    uncompileargs(outer, expr);
	    break;

	case ne_itor:
	case ne_rbool:
	case ne_sbool:
	    uncompile(expr->p1, prec, outer);
	    break;

	case ne_iarg:
	    sprintf(text, "i_arg(%ld)", expr->i);
	    append(text, outer);
	    break;

	case ne_rarg:
	    sprintf(text, "r_arg(%ld)", expr->i);
	    append(text, outer);
	    break;

	case ne_sarg:
	    sprintf(text, "s_arg(%ld)", expr->i);
	    append(text, outer);
	    break;

	case ne_ineg:
	case ne_rneg:
	    if (neg_prec < prec)
		appendc('(', outer);
	    appendc('-', outer);
	    uncompile(expr->p1, (int)(neg_prec + 1), outer);
	    if (neg_prec < prec)
		appendc(')', outer);
	    break;

	case ne_not:
	    if (not_prec < prec)
		appendc('(', outer);
	    appendc('~', outer);
	    uncompile(expr->p1, (int)(not_prec + 1), outer);
	    if (not_prec < prec)
		appendc(')', outer);
	    break;

	case ne_lnot:
	    if (lnot_prec < prec)
		appendc('(', outer);
	    appendc('!', outer);
	    uncompile(expr->p1, (int)(lnot_prec + 1), outer);
	    if (lnot_prec < prec)
		appendc(')', outer);
	    break;

	case ne_round:
	    uncompilefunc("round", outer, expr);
	    break;

	case ne_trunc:
	    uncompilefunc("trunc", outer, expr);
	    break;

	case ne_ln:
	    uncompilefunc("ln", outer, expr);
	    break;

	case ne_exp:
	    uncompilefunc("exp", outer, expr);
	    break;

	case ne_iabs:
	case ne_rabs:
	    uncompilefunc("abs", outer, expr);
	    break;

	case ne_sqrt:
	    uncompilefunc("sqrt", outer, expr);
	    break;

	case ne_sin:
	    uncompilefunc("sin", outer, expr);
	    break;

	case ne_cos:
	    uncompilefunc("cos", outer, expr);
	    break;

	case ne_tan:
	    uncompilefunc("tan", outer, expr);
	    break;

	case ne_arctan:
	    uncompilefunc("arctan", outer, expr);
	    break;

	default:
	    j = numopersyms - 1;
	    while (j >= 0 && (ne_opkind)opers[j].iop != (ne_opkind)expr->op &&
		   (ne_opkind)opers[j].rop != (ne_opkind)expr->op &&
		   (ne_opkind)opers[j].sop != (ne_opkind)expr->op)
		j--;
	    if (opers[j].lprec < prec)
		appendc('(', outer);
	    if (opers[j].lprec == opers[j].rprec)
		uncompile(expr->p1, opers[j].lprec, outer);
	    else
		uncompile(expr->p1, opers[j].lprec + 1, outer);
	    outer->ch = opers[j].name;
	    nex2 = expr->p2;
	    switch (outer->ch)
	    {
		case '\001':
		    if (outer->desc->doubleeq)
			append("!=", outer);
		    else
			append("<>", outer);
		    break;

		case '\002':
		    append("<=", outer);
		    break;

		case '\003':
		    append(">=", outer);
		    break;

		case '\004':
		    append("&&", outer);
		    break;

		case '\005':
		    append("||", outer);
		    break;

		case '\006':
		    append("<<", outer);
		    break;

		case '\007':
		    append(">>", outer);
		    break;

		case '\b':
		    append("!!", outer);
		    break;

		case '?':
		    appendc(outer->ch, outer);
		    uncompile(expr->p2, 0, outer);
		    appendc(':', outer);
		    nex2 = expr->p3;
		    break;

		default:
		    if (outer->ch == '=' && outer->desc->doubleeq)
			appendc(outer->ch, outer);
		    appendc(outer->ch, outer);
		    break;
	    }
	    if (opers[j].lprec == opers[j].rprec)
		uncompile(nex2, opers[j].lprec + 1, outer);
	    else
		uncompile(nex2, opers[j].lprec, outer);
	    if (opers[j].lprec < prec)
		appendc(')', outer);
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * ne_uncompile --
 *---------------------------------------------------------------------
 */

void
ne_uncompile(ne_nexrec *nex, char *ex, ne_desc *desc)
{
    struct ne_uncompile_ctx ctx;

    ctx.ex = ex;
    ctx.desc = desc;
    ctx.desc->error = (unsigned int)ne_noerror;
    *ctx.ex = '\0';
    if (nex == NULL)
    {
	append("(nil)", &ctx);
	return;
    }
    uncompile(nex, 0, &ctx);
    if (*ctx.desc->units != '\0' &&
	(ctx.lastop == ne_ic || ctx.lastop == ne_rc))
	append(ctx.desc->units, &ctx);
}


/*
 * The first error in the expression that is being evaluated.  After an
 * error nothing more is evaluated: intvalue(), realvalue() and
 * stringvalue() give 0 or "".  The kind ne_badval means that a variable has
 * no value; this is no error if it is the first operand of "and" or "or",
 * or a condition.
 */
static ne_errorkind evalerror;

static long intvalue(ne_nexrec *nex);
static double realvalue(ne_nexrec *nex);
static char *stringvalue(char *Result, ne_nexrec *nex);


/*
 *---------------------------------------------------------------------
 * setevalerror --
 *---------------------------------------------------------------------
 */

static void
setevalerror(ne_errorkind err)
{
    if (evalerror == ne_noerror)
	evalerror = err;
}


/*
 *---------------------------------------------------------------------
 * novalue --
 *
 *	Return true if the operand that was evaluated last has no value, and
 *	forget this error.
 *---------------------------------------------------------------------
 */

static boolean
novalue(void)
{
    if (evalerror != ne_badval)
	return false;
    evalerror = ne_noerror;
    return true;
}


#define framesize 4 /*for na_outeralloc*/


/*
 *---------------------------------------------------------------------
 * evalargs --
 *---------------------------------------------------------------------
 */

static void
evalargs(ne_nexrec *nex)
{
    long i;
    char buf[256];
    long nargs;

    na_outeralloc((void **)(&ne_argarray), nex->nargs * sizeof(na_quadword),
		  (long)framesize);
    nargs = nex->nargs;
    for (i = 0; i < nargs; i++)
    {
	if (nex->fp->nargs == 0)
	    ne_argarray[i].r = realvalue(nex->pvals[i]);
	else
	{
	    switch (nex->fp->ptypes[P_imin2(i, nex->fp->nargs - 1L)])
	    {
		case ne_integer:
		case ne_boolean:
		    ne_argarray[i].i1 = intvalue(nex->pvals[i]);
		    break;

		case ne_real:
		    ne_argarray[i].r = realvalue(nex->pvals[i]);
		    break;

		case ne_string:
		    stringvalue(buf, nex->pvals[i]);
		    na_outeralloc((void **)(&ne_argarray[i].sp1),
				  strlen(buf) + 1L, (long)framesize);
		    strcpy(ne_argarray[i].sp1, buf);
		    break;
	    }
	}
    }
}

#undef framesize


/*
 *---------------------------------------------------------------------
 * condition --
 *---------------------------------------------------------------------
 */

static boolean
condition(ne_nexrec *nex)
{
    boolean Result;

    Result = (intvalue(nex) != 0);
    if (novalue())
	return false;
    return Result;
}


/*
 *---------------------------------------------------------------------
 * intvalue --
 *---------------------------------------------------------------------
 */

static long
intvalue(ne_nexrec *nex)
{
    long Result, i1, i2;
    na_quadword *saveargarr;
    char text[256], text2[256];

    if (evalerror != ne_noerror)
	return 0;
    switch ((ne_opkind)nex->op)
    {
	case ne_ic:
	    Result = nex->i;
	    break;

	case ne_ip:
	    Result = *nex->ip;
	    break;

	case ne_if:
	    if (nex->fp->subnex)
	    {
		saveargarr = ne_argarray;
		evalargs(nex);
		switch ((int)types[(*nex->fp->nexp)->op])
		{
		    case ne_integer:
			Result = intvalue(*nex->fp->nexp);
			break;

		    case ne_real: /*in case of $range off$*/
			Result = (long)floor(realvalue(*nex->fp->nexp) + 0.5);
			break;

		    default:
			setevalerror(ne_badtypes);
			Result = 0;
			break;
		}
		ne_argarray = saveargarr;
	    }
	    else
	    {
		if (nex->fp->ipr.link != NULL)
		    (*(void (*)(ne_nexrec *nex, long *res, void *_link))
			      nex->fp->ipr.proc)(nex, &i1, nex->fp->ipr.link);
		else
		    (*(void (*)(ne_nexrec *nex, long *res))nex->fp->ipr.proc)(
			    nex, &i1);
		Result = i1;
	    }
	    break;

	case ne_iarg:
	    if (ne_argarray == NULL)
		Result = 0;
	    else
		Result = ne_argarray[nex->i - 1].i1;
	    break;

	case ne_iadd:
	    Result = intvalue(nex->p1) + intvalue(nex->p2);
	    break;

	case ne_isub:
	    Result = intvalue(nex->p1) - intvalue(nex->p2);
	    break;

	case ne_imul:
	    Result = intvalue(nex->p1) * intvalue(nex->p2);
	    break;

	case ne_idiv:
	    i2 = intvalue(nex->p2);
	    i1 = intvalue(nex->p1);
	    if (i2 == 0)
	    {
		setevalerror(ne_divzero);
		return 0;
	    }
	    Result = divide(i1, i2);
	    break;

	case ne_ineg:
	    Result = -intvalue(nex->p1);
	    break;

	case ne_imod:
	    i2 = intvalue(nex->p2);
	    i1 = intvalue(nex->p1);
	    if (i2 == 0)
	    {
		setevalerror(ne_divzero);
		return 0;
	    }
	    Result = P_mod(i1, i2);
	    break;

	case ne_rbool:
	    Result = (realvalue(nex->p1) != 0);
	    if (novalue())
		Result = 0;
	    break;

	case ne_sbool:
	    Result = (*stringvalue(text, nex->p1) != '\0');
	    if (novalue())
		Result = 0;
	    break;

	case ne_ieq:
	    Result = (intvalue(nex->p1) == intvalue(nex->p2));
	    break;

	case ne_ine:
	    Result = (intvalue(nex->p1) != intvalue(nex->p2));
	    break;

	case ne_ilt:
	    Result = (intvalue(nex->p1) < intvalue(nex->p2));
	    break;

	case ne_ile:
	    Result = (intvalue(nex->p1) <= intvalue(nex->p2));
	    break;

	case ne_igt:
	    Result = (intvalue(nex->p1) > intvalue(nex->p2));
	    break;

	case ne_ige:
	    Result = (intvalue(nex->p1) >= intvalue(nex->p2));
	    break;

	case ne_req:
	    Result = (realvalue(nex->p1) == realvalue(nex->p2));
	    break;

	case ne_rne:
	    Result = (realvalue(nex->p1) != realvalue(nex->p2));
	    break;

	case ne_rlt:
	    Result = (realvalue(nex->p1) < realvalue(nex->p2));
	    break;

	case ne_rle:
	    Result = (realvalue(nex->p1) <= realvalue(nex->p2));
	    break;

	case ne_rgt:
	    Result = (realvalue(nex->p1) > realvalue(nex->p2));
	    break;

	case ne_rge:
	    Result = (realvalue(nex->p1) >= realvalue(nex->p2));
	    break;

	case ne_seq:
	    Result = (strcmp(stringvalue(text, nex->p1),
			     stringvalue(text2, nex->p2)) == 0);
	    break;

	case ne_sne:
	    Result = (strcmp(stringvalue(text, nex->p1),
			     stringvalue(text2, nex->p2)) != 0);
	    break;

	case ne_slt:
	    Result = (strcmp(stringvalue(text, nex->p1),
			     stringvalue(text2, nex->p2)) < 0);
	    break;

	case ne_sle:
	    Result = (strcmp(stringvalue(text, nex->p1),
			     stringvalue(text2, nex->p2)) <= 0);
	    break;

	case ne_sgt:
	    Result = (strcmp(stringvalue(text, nex->p1),
			     stringvalue(text2, nex->p2)) > 0);
	    break;

	case ne_sge:
	    Result = (strcmp(stringvalue(text, nex->p1),
			     stringvalue(text2, nex->p2)) >= 0);
	    break;

	case ne_not:
	    Result = ~intvalue(nex->p1);
	    break;

	case ne_and:
	    Result = intvalue(nex->p1) & intvalue(nex->p2);
	    break;

	case ne_or:
	    Result = intvalue(nex->p1) | intvalue(nex->p2);
	    break;

	case ne_xor:
	    Result = intvalue(nex->p1) ^ intvalue(nex->p2);
	    break;

	case ne_lsh:
	    Result = shiftleft(intvalue(nex->p1), intvalue(nex->p2));
	    break;

	case ne_rsh:
	    Result = shiftright(intvalue(nex->p1), intvalue(nex->p2));
	    break;

	case ne_lnot:
	    Result = !condition(nex->p1);
	    break;

	case ne_iand:
	    if (condition(nex->p1))
		Result = intvalue(nex->p2);
	    else
		Result = 0;
	    break;

	case ne_ior:
	    i1 = intvalue(nex->p1);
	    if (novalue())
		i1 = 0;
	    if (i1 == 0)
		Result = intvalue(nex->p2);
	    else
		Result = i1;
	    break;

	case ne_icond:
	    if (condition(nex->p1))
		Result = intvalue(nex->p2);
	    else
		Result = intvalue(nex->p3);
	    break;

	case ne_round:
	    Result = (long)floor(realvalue(nex->p1) + 0.5);
	    break;

	case ne_trunc:
	    Result = (long)realvalue(nex->p1);
	    break;

	case ne_iabs:
	    Result = labs(intvalue(nex->p1));
	    break;

	default:
	    /* an error that the compiler found in part of the expression */
	    setevalerror((ne_opkind)nex->op == ne_error ? (ne_errorkind)nex->err
							: ne_badtypes);
	    Result = 0;
	    break;
    }
    return Result;
}


/*
 *---------------------------------------------------------------------
 * realvalue --
 *
 *	Evaluate an expression.  Any result that is not a finite number is an
 *	error.
 *---------------------------------------------------------------------
 */

static double
realvalue(ne_nexrec *nex)
{
    double Result, r1, r2;
    na_quadword *saveargarr;

    if (evalerror != ne_noerror)
	return 0.0;
    switch ((ne_opkind)nex->op)
    {
	case ne_rc:
	    Result = nex->r;
	    break;

	case ne_rp:
	    Result = *nex->rp;
	    break;

	case ne_rxp:
	    if (*nex->rp == ne_badvalue)
		setevalerror(ne_badval);
	    Result = *nex->rp;
	    break;

	case ne_rf:
	    if (nex->fp->subnex)
	    {
		saveargarr = ne_argarray;
		evalargs(nex);
		switch ((int)types[(*nex->fp->nexp)->op])
		{
		    case ne_integer:
			Result = intvalue(*nex->fp->nexp);
			break;

		    case ne_real: /*in case of $range off$*/
			Result = realvalue(*nex->fp->nexp);
			break;

		    default:
			setevalerror(ne_badtypes);
			Result = 0;
			break;
		}
		ne_argarray = saveargarr;
	    }
	    else
	    {
		if (nex->fp->rpr.link != NULL)
		    (*(void (*)(ne_nexrec *nex, double *res, void *_link))
			      nex->fp->rpr.proc)(nex, &r1, nex->fp->rpr.link);
		else
		    (*(void (*)(ne_nexrec *nex, double *res))nex->fp->rpr.proc)(
			    nex, &r1);
		Result = r1;
	    }
	    break;

	case ne_rarg:
	    if (ne_argarray == NULL)
		Result = 0.0;
	    else
		Result = ne_argarray[nex->i - 1].r;
	    break;

	case ne_radd:
	    Result = realvalue(nex->p1) + realvalue(nex->p2);
	    break;

	case ne_rsub:
	    Result = realvalue(nex->p1) - realvalue(nex->p2);
	    break;

	case ne_rmul:
	    Result = realvalue(nex->p1) * realvalue(nex->p2);
	    break;

	case ne_rdiv:
	    r1 = realvalue(nex->p2);
	    if (r1 == 0)
	    {
		setevalerror(ne_divzero);
		return 0.0;
	    }
	    Result = realvalue(nex->p1) / r1;
	    break;

	case ne_rneg:
	    Result = -realvalue(nex->p1);
	    break;

	case ne_rpow:
	    r2 = realvalue(nex->p2);
	    r1 = realvalue(nex->p1);
	    if (dividesbyzero(r1, r2))
	    {
		setevalerror(ne_divzero);
		return 0.0;
	    }
	    Result = ma_ytox(r1, r2);
	    break;

	case ne_itor:
	    Result = intvalue(nex->p1);
	    break;

	case ne_ln:
	    Result = log(realvalue(nex->p1));
	    break;

	case ne_exp:
	    Result = exp(realvalue(nex->p1));
	    break;

	case ne_rabs:
	    Result = fabs(realvalue(nex->p1));
	    break;

	case ne_sqrt:
	    Result = sqrt(realvalue(nex->p1));
	    break;

	case ne_sin:
	    Result = sin(realvalue(nex->p1));
	    break;

	case ne_cos:
	    Result = cos(realvalue(nex->p1));
	    break;

	case ne_tan:
	    Result = ma_tan(realvalue(nex->p1));
	    break;

	case ne_arctan:
	    Result = atan(realvalue(nex->p1));
	    break;

	case ne_rand:
	    r1 = realvalue(nex->p1);
	    if (novalue())
		r1 = 0.0;
	    if (r1 != 0)
		Result = realvalue(nex->p2);
	    else
		Result = 0.0;
	    break;

	case ne_ror:
	    r1 = realvalue(nex->p1);
	    if (novalue())
		r1 = 0.0;
	    if (r1 == 0)
		Result = realvalue(nex->p2);
	    else
		Result = r1;
	    break;

	case ne_rxor:
	    Result = realvalue(nex->p1);
	    if (novalue())
		Result = realvalue(nex->p2);
	    break;

	case ne_rcond:
	    if (condition(nex->p1))
		Result = realvalue(nex->p2);
	    else
		Result = realvalue(nex->p3);
	    break;

	default:
	    /* an error that the compiler found in part of the expression */
	    setevalerror((ne_opkind)nex->op == ne_error ? (ne_errorkind)nex->err
							: ne_badtypes);
	    Result = 0.0;
	    break;
    }
    /* C gives an infinity or NaN where Pascal stopped with an error */
    if (!isfinite(Result))
    {
	setevalerror(ne_overflow);
	return 0.0;
    }
    return Result;
}


/*
 *---------------------------------------------------------------------
 * stringvalue --
 *---------------------------------------------------------------------
 */

static char *
stringvalue(char *Result, ne_nexrec *nex)
{
    char s1[256];
    na_quadword *saveargarr;
    char text[256], text2[256];

    if (evalerror != ne_noerror)
	return strcpy(Result, "");
    switch ((ne_opkind)nex->op)
    {
	case ne_sc:
	    strcpy(Result, nex->s);
	    break;

	case ne_sp:
	    strcpy(Result, *nex->sp);
	    break;

	case ne_sf:
	    if (nex->fp->subnex)
	    {
		saveargarr = ne_argarray;
		evalargs(nex);
		stringvalue(Result, *nex->fp->nexp);
		ne_argarray = saveargarr;
	    }
	    else
	    {
		if (nex->fp->spr.link != NULL)
		    (*(void (*)(ne_nexrec *nex, char *res, void *_link))
			      nex->fp->spr.proc)(nex, s1, nex->fp->spr.link);
		else
		    (*(void (*)(ne_nexrec *nex, char *res))nex->fp->spr.proc)(
			    nex, s1);
		strcpy(Result, s1);
	    }
	    break;

	case ne_sarg:
	    if (ne_argarray == NULL)
		strcpy(Result, "");
	    else
		strcpy(Result, ne_argarray[nex->i - 1].sp1);
	    break;

	case ne_sadd:
	    stringvalue(text, nex->p1);
	    stringvalue(text2, nex->p2);
	    if (strlen(text) + strlen(text2) > 255)
	    {
		setevalerror(ne_strlong);
		strcpy(Result, "");
	    }
	    else
		sprintf(Result, "%s%s", text, text2);
	    break;

	case ne_sand:
	    stringvalue(s1, nex->p1);
	    if (novalue())
		*s1 = '\0';
	    if (*s1 != '\0')
		stringvalue(Result, nex->p2);
	    else
		strcpy(Result, "");
	    break;

	case ne_sor:
	    stringvalue(s1, nex->p1);
	    if (novalue())
		*s1 = '\0';
	    if (*s1 == '\0')
		stringvalue(Result, nex->p2);
	    else
		strcpy(Result, s1);
	    break;

	case ne_scond:
	    if (condition(nex->p1))
		stringvalue(Result, nex->p2);
	    else
		stringvalue(Result, nex->p3);
	    break;

	default:
	    /* an error that the compiler found in part of the expression */
	    setevalerror((ne_opkind)nex->op == ne_error ? (ne_errorkind)nex->err
							: ne_badtypes);
	    *Result = '\0';
	    break;
    }
    return Result;
}


/*
 *---------------------------------------------------------------------
 * ne_revaluate --
 *
 *	Evaluate a compiled expression.  If this fails, return false; the kind of
 *	error is in desc->error.
 *---------------------------------------------------------------------
 */

boolean
ne_revaluate(ne_nexrec *nex, ne_desc *desc, double *r)
{
    evalerror = ne_noerror;
    if (integerp(nex))
	*r = intvalue(nex);
    else
	*r = realvalue(nex);
    desc->error = (unsigned int)evalerror;
    return (evalerror == ne_noerror);
}


/*
 *---------------------------------------------------------------------
 * ne_revalexpr --
 *
 *	Compile and evaluate an expression.  If this fails, return false; the
 *	kind of error is in desc->error.
 *---------------------------------------------------------------------
 */

boolean
ne_revalexpr(char *ex, ne_desc *desc, double *r)
{
    boolean Result;
    ne_nexrec *nex;

    ne_compile(ex, &nex, desc);
    Result = ne_revaluate(nex, desc, r);
    ne_dispose(&nex);
    return Result;
}


/*
 *---------------------------------------------------------------------
 * ne_makerealvar --
 *---------------------------------------------------------------------
 */

void
ne_makerealvar(na_strlist *sym, double *r)
{
    sym->kind = ne_kind_realptr;
    sym->value = (void *)r;
}


/*
 *---------------------------------------------------------------------
 * ne_disposesym --
 *---------------------------------------------------------------------
 */

void
ne_disposesym(na_strlist *sym)
{
    double *rp;
    ne_functionrec *fp;

    switch (sym->kind)
    {
	case ne_kind_realconst:
	    rp = (double *)sym->value;
	    Free(rp);
	    break;

	case ne_kind_intfunc:
	case ne_kind_realfunc:
	case ne_kind_strfunc:
	    fp = (ne_functionrec *)sym->value;
	    Free(fp);
	    break;
    }
    sym->kind = '\0';
    sym->value = (na_long)0;
}


/*
 *---------------------------------------------------------------------
 * ne_disposesymtab --
 *---------------------------------------------------------------------
 */

void
ne_disposesymtab(na_strlist **symtab)
{
    na_strlist *l1;

    l1 = *symtab;
    while (l1 != NULL)
    {
	ne_disposesym(l1);
	l1 = l1->next;
    }
    strlist_empty(symtab);
}


/* End. */
