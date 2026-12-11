/* Output from p2c, the Pascal-to-C translator */
/* From input file "numex.text" */


/* $debug$ {*/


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
    unsigned iop : 7, rop : 7, sop : 7;
    /* p2c: Note: Field width for IOP assumes enum ne_opkind has 76 elements */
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
    char *STR1;
    char STR2[256];

    while (s[*i - 1] == ' ')
	(*i)++;
    j = *i;
    if (s[*i - 1] == '-' || s[*i - 1] == '+')
	(*i)++;
    while (isdigit(s[*i - 1]))
	(*i)++;
    if (s[*i - 1] == '.' && isdigit(s[*i]))
    {
	do
	{
	    (*i)++;
	} while (isdigit(s[*i - 1]));
    }
    if ((s[*i - 1] == 'E' || s[*i - 1] == 'e') &&
	(isdigit(s[*i]) ||
	 (s[*i] == '-' || s[*i] == '+') && isdigit(s[*i + 1])))
    {
	(*i)++;
	if (s[*i - 1] == '-' || s[*i - 1] == '+')
	    (*i)++;
	while (isdigit(s[*i - 1]))
	    (*i)++;
    }
    if (*i <= j)
	return false;
    buf[*i - j] = '\0';
    /* p2c: Note: Modification of string length may translate incorrectly */
    memmove((void *)buf, (void *)(&s[j - 1]), *i - j);
    *r = strtod(buf, &STR1);
    j = STR1 - buf + 1;
    Result = true;
    if (!P_inset(s[*i - 1], desc->startident))
	return Result;
    *buf = '\0';
    while (P_inset(s[*i - 1], desc->ident) ||
	   P_inset(s[*i - 1], desc->startident))
    {
	sprintf(buf + strlen(buf), "%c", s[*i - 1]);
	(*i)++;
    }
    strupper(buf, buf);
    if (strends(buf, strupper(STR2, desc->units)))
    {
	buf[strlen(buf) - strlen(desc->units)] = '\0';
	/* p2c: Note: Modification of string length may translate incorrectly */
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
 * ne_readreal --
 *---------------------------------------------------------------------
 */

boolean
ne_readreal(char *s_, double *r, ne_desc *desc)
{
    char s[256];
    long i;
    char STR1[256];

    /* p2c: Note: Null character at end of sprintf control string */
    strcpy(s, s_);
    strcpy(STR1, s);
    strcpy(s, STR1);
    i = 1;
    return (readreal(s, &i, r, desc));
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
    char STR2[256];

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
    sprintf(s, "%g%s", r, strcpy(STR2, s));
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
    builtins[0].op = ne_error;
    strcpy(builtins[1].name, "TRUNC");
    builtins[1].kind = 'A';
    builtins[1].op = ne_error;
    strcpy(builtins[2].name, "LN");
    builtins[2].kind = 'B';
    builtins[2].op = ne_error;
    strcpy(builtins[3].name, "EXP");
    builtins[3].kind = 'B';
    builtins[3].op = ne_error;
    strcpy(builtins[4].name, "ABS");
    builtins[4].kind = 'C';
    builtins[4].op = ne_error;
    strcpy(builtins[5].name, "SQRT");
    builtins[5].kind = 'B';
    builtins[5].op = ne_error;
    strcpy(builtins[6].name, "SIN");
    builtins[6].kind = 'B';
    builtins[6].op = ne_error;
    strcpy(builtins[7].name, "COS");
    builtins[7].kind = 'B';
    builtins[7].op = ne_error;
    strcpy(builtins[8].name, "TAN");
    builtins[8].kind = 'B';
    builtins[8].op = ne_error;
    strcpy(builtins[9].name, "ARCTAN");
    builtins[9].kind = 'B';
    builtins[9].op = ne_error;
    strcpy(builtins[10].name, "PI");
    builtins[10].kind = 'P';
    builtins[10].op = ne_error;
    desc->symtab = NULL;
    desc->casesens = false;
    desc->builtin = true;
    *desc->units = '\0';
    desc->scaled = false;
    desc->doubleeq = false;
    desc->error = (unsigned)ne_noerror;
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
    /* p2c: Note: No SpecialSizeOf form known for NE_NEXREC.1 */
    /* p2c: Note: Suspicious mixture of sizes in NA_NEW */
    *nex = (ne_nexrec *)Malloc(sizeof(ne_nexrec) + nargs * 4);
    (*nex)->nargs = nargs;
    (*nex)->op = (unsigned)op;
}


/*
 *---------------------------------------------------------------------
 * disposenexrec --
 *---------------------------------------------------------------------
 */

static void
disposenexrec(ne_nexrec **nex)
{
    /* p2c: Note: No SpecialSizeOf form known for NE_NEXREC.1 */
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
    long i, FORLIM;

    if (nex == NULL)
    {
	*newnex = NULL;
	return;
    }
    op = (ne_opkind)nex->op;
    newnexrec(newnex, (long)nex->nargs, op);
    (*newnex)->qw = nex->qw;
    FORLIM = nex->nargs;
    for (i = 0; i < FORLIM; i++)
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
    long i, FORLIM;

    if (*nex == NULL)
	return;
    if ((ne_opkind)(*nex)->op == ne_sc)
	strdispose(&(*nex)->s);
    FORLIM = (*nex)->nargs;
    for (i = 0; i < FORLIM; i++)
	ne_dispose(&(*nex)->pvals[i]);
    disposenexrec(nex);
}


static char *ne_errorkind_NAMES[] = {
    "NE_NOERROR", "NE_SYNTAX",   "NE_OVERFLOW", "NE_UNDERFLOW", "NE_DIVZERO",
    "NE_STRLONG", "NE_BADTYPES", "NE_UNDEF",    "NE_BADVAL"
};


static char *ne_opkind_NAMES[] = {
    "NE_ERROR", "NE_IC",     "NE_RC",    "NE_SC",    "NE_IP",    "NE_RP",
    "NE_SP",    "NE_IF",     "NE_RF",    "NE_SF",    "NE_IARG",  "NE_RARG",
    "NE_SARG",  "NE_IADD",   "NE_ISUB",  "NE_IMUL",  "NE_IDIV",  "NE_INEG",
    "NE_RADD",  "NE_RSUB",   "NE_RMUL",  "NE_RDIV",  "NE_RNEG",  "NE_RPOW",
    "NE_SADD",  "NE_ITOR",   "NE_IMOD",  "NE_RBOOL", "NE_SBOOL", "NE_IEQ",
    "NE_INE",   "NE_ILT",    "NE_ILE",   "NE_IGT",   "NE_IGE",   "NE_REQ",
    "NE_RNE",   "NE_RLT",    "NE_RLE",   "NE_RGT",   "NE_RGE",   "NE_SEQ",
    "NE_SNE",   "NE_SLT",    "NE_SLE",   "NE_SGT",   "NE_SGE",   "NE_NOT",
    "NE_AND",   "NE_OR",     "NE_XOR",   "NE_LSH",   "NE_RSH",   "NE_LNOT",
    "NE_IOR",   "NE_ROR",    "NE_SOR",   "NE_IAND",  "NE_RAND",  "NE_SAND",
    "NE_ICOND", "NE_RCOND",  "NE_SCOND", "NE_ROUND", "NE_TRUNC", "NE_LN",
    "NE_EXP",   "NE_IABS",   "NE_RABS",  "NE_SQRT",  "NE_SIN",   "NE_COS",
    "NE_TAN",   "NE_ARCTAN", "NE_RXP",   "NE_RXOR"
};


/*
 *---------------------------------------------------------------------
 * ne_dump --
 *---------------------------------------------------------------------
 */

void
ne_dump(ne_nexrec *nex)
{
    char buf[256];
    long i;
    ne_opkind op;
    char STR1[256];
    long FORLIM;

    if (nex == NULL)
    {
	printf("(nil)");
	return;
    }
    op = (ne_opkind)nex->op;
    switch (op)
    {
	case ne_ic:
	    printf("%ld", nex->i);
	    break;

	case ne_rc:
	    sprintf(buf, "%g", nex->r);
	    if (strpos2(buf, ".", 1) == 0 && strpos2(buf, "E", 1) == 0)
		strcat(buf, ".");
	    fputs(buf, stdout);
	    break;

	case ne_sc:
	    printf("'%s'", nex->s);
	    break;

	case ne_ip:
	    if (nex->ips != NULL)
		fputs(nex->ips->s, stdout);
	    else
		printf("(i)");
	    break;

	case ne_rp:
	case ne_rxp:
	    if (nex->rps != NULL)
		fputs(nex->rps->s, stdout);
	    else
		printf("(r)");
	    break;

	case ne_sp:
	    if (nex->sps != NULL)
		fputs(nex->sps->s, stdout);
	    else
		printf("(s)");
	    break;

	case ne_if:
	case ne_rf:
	case ne_sf:
	    if (nex->fps != NULL)
		fputs(nex->fps->s, stdout);
	    else
		printf("func");
	    break;

	case ne_error:
	    printf("error(%s)", ne_errorkind_NAMES[nex->err]);
	    break;

	default:
	    strcpy(buf, ne_opkind_NAMES[(long)op]);
	    i = strlen(buf) + 1;
	    buf[i - 1] = '\0';
	    /* p2c: Note: Modification of string length may translate incorrectly */
	    strcpy(buf, buf + 3);
	    fputs(strlower(STR1, buf), stdout);
	    break;
    }
    if (nex->nargs <= 0)
	return;
    FORLIM = nex->nargs;
    for (i = 1; i <= FORLIM; i++)
    {
	if (i == 1)
	    putchar('[');
	else
	    putchar(',');
	ne_dump(nex->pvals[i - 1]);
    }
    putchar(']');
}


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
    nex->err = (unsigned)err;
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

/* Context shared by opt() and its nested helper functions */
struct opt_ctx
{
    struct optimize_ctx *outer;
    ne_nexrec **nex;
};

/*
 *---------------------------------------------------------------------
 * makeconstant --
 *---------------------------------------------------------------------
 */

static boolean
makeconstant(char *name, struct opt_ctx *ctx)
{
    if (ctx->outer->mode == 1 || ctx->outer->mode == 2)
	return ((strlist_find(ctx->outer->which, name) != NULL) ==
		(ctx->outer->mode == 1));
    else
	return false;
}

/*
 *---------------------------------------------------------------------
 * error --
 *---------------------------------------------------------------------
 */

static void
error(ne_errorkind errk, struct opt_ctx *ctx)
{
    ctx->outer->err = errk;
    _Escape(2345);
}

/*
 *---------------------------------------------------------------------
 * collapsehalf --
 *---------------------------------------------------------------------
 */

static void
collapsehalf(ne_nexrec *px, ne_nexrec *py, struct opt_ctx *ctx)
{
    /*keep px, dispose py*/
    disposenexrec(ctx->nex);
    ne_dispose(&py);
    *ctx->nex = px;
}

/*
 *---------------------------------------------------------------------
 * collapsecond --
 *---------------------------------------------------------------------
 */

static void
collapsecond(ne_nexrec *px, ne_nexrec *py, ne_nexrec *pz, struct opt_ctx *ctx)
{
    /*keep py, dispose px/pz*/
    disposenexrec(ctx->nex);
    ne_dispose(&px);
    ne_dispose(&pz);
    *ctx->nex = py;
}

/*
 *---------------------------------------------------------------------
 * collapseint --
 *---------------------------------------------------------------------
 */

static void
collapseint(long res, struct opt_ctx *ctx)
{
    ne_dispose(ctx->nex);
    newnexrec(ctx->nex, 0L, ne_ic);
    (*ctx->nex)->i = res;
}

/*
 *---------------------------------------------------------------------
 * collapsereal --
 *---------------------------------------------------------------------
 */

static void
collapsereal(double res, struct opt_ctx *ctx)
{
    ne_dispose(ctx->nex);
    newnexrec(ctx->nex, 0L, ne_rc);
    (*ctx->nex)->r = res;
}

/*
 *---------------------------------------------------------------------
 * collapsestr --
 *---------------------------------------------------------------------
 */

static void
collapsestr(char *res, struct opt_ctx *ctx)
{
    ne_dispose(ctx->nex);
    newnexrec(ctx->nex, 0L, ne_sc);
    (*ctx->nex)->s = (char *)strdup(res);
}

/*
 *---------------------------------------------------------------------
 * istrue --
 *---------------------------------------------------------------------
 */

static boolean
istrue(ne_nexrec *nex, struct opt_ctx *ctx)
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
isfalse(ne_nexrec *nex, struct opt_ctx *ctx)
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
foldfunction(struct opt_ctx *ctx)
{
    boolean Result;
    long i1;
    ne_nexrec *nex;
    long FORLIM;

    nex = *ctx->nex;
    if (!nex->fp->static_ || nex->fp->subnex)
	return false;
    Result = true;
    FORLIM = nex->nargs;
    for (i1 = 0; i1 < FORLIM; i1++)
    {
	if (nex->pvals[i1]->op >= 32 ||
	    ((1L << nex->pvals[i1]->op) &
	     ((1L << ((long)ne_ic)) | (1L << ((long)ne_rc)) |
	      (1L << ((long)ne_sc)))) == 0)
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
    struct opt_ctx ctx;
    long i1;
    ne_nexrec *nex2;
    long FORLIM;
    char STR1[256];

    ctx.outer = outer;
    ctx.nex = nex_;
    if (*ctx.nex == NULL)
	return (*ctx.nex);
    nex2 = *ctx.nex;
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
	FORLIM = nex2->nargs;
	for (i1 = 0; i1 < FORLIM; i1++)
	    nex2->pvals[i1] = opt(&nex2->pvals[i1], outer);
    }
    /* optimize(pvals[i1], desc, which, mode); */
    switch ((ne_opkind)nex2->op)
    {
	case ne_error:
	    error((ne_errorkind)nex2->err, &ctx);
	    break;

	case ne_ip:
	    if (nex2->ips != NULL && makeconstant(nex2->ips->s, &ctx))
	    {
		nex2->op = (unsigned)ne_ic;
		nex2->i = *nex2->ip;
	    }
	    break;

	case ne_rp:
	case ne_rxp:
	    if (nex2->rps != NULL && makeconstant(nex2->rps->s, &ctx))
	    {
		nex2->op = (unsigned)ne_rc;
		nex2->r = *nex2->rp;
		if ((ne_opkind)nex2->op == ne_rxp && nex2->r == ne_badvalue)
		    error(ne_badval, &ctx);
	    }
	    break;

	case ne_sp:
	    if (nex2->sps != NULL && makeconstant(nex2->sps->s, &ctx))
	    {
		nex2->op = (unsigned)ne_sc;
		nex2->s = (char *)strdup(*nex2->sp);
	    }
	    break;

	case ne_if:
	    if (foldfunction(&ctx))
	    {
		if (nex2->fp->ipr.link != NULL)
		    (*(void (*)(ne_nexrec *nex, long *res,
				void *_link))nex2->fp->ipr.proc)(
			    *ctx.nex, &outer->ires, nex2->fp->ipr.link);
		else
		    (*(void (*)(ne_nexrec *nex, long *res))nex2->fp->ipr.proc)(
			    *ctx.nex, &outer->ires);
		collapseint(outer->ires, &ctx);
	    }
	    break;

	case ne_rf:
	    if (foldfunction(&ctx))
	    {
		if (nex2->fp->rpr.link != NULL)
		    (*(void (*)(ne_nexrec *nex, double *res,
				void *_link))nex2->fp->rpr.proc)(
			    *ctx.nex, &outer->rres, nex2->fp->rpr.link);
		else
		    (*(void (*)(ne_nexrec *nex,
				double *res))nex2->fp->rpr.proc)(*ctx.nex,
								 &outer->rres);
		collapsereal(outer->rres, &ctx);
	    }
	    break;

	case ne_sf:
	    if (foldfunction(&ctx))
	    {
		if (nex2->fp->spr.link != NULL)
		    (*(void (*)(ne_nexrec *nex, char *res,
				void *_link))nex2->fp->spr.proc)(
			    *ctx.nex, outer->sres, nex2->fp->spr.link);
		else
		    (*(void (*)(ne_nexrec *nex, char *res))nex2->fp->spr.proc)(
			    *ctx.nex, outer->sres);
		collapsestr(outer->sres, &ctx);
	    }
	    break;

	case ne_iadd:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint(nex2->p1->i + nex2->p2->i, &ctx);
	    else if ((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == 0)
		collapsehalf(nex2->p2, nex2->p1, &ctx);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0)
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    break;

	case ne_isub:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint(nex2->p1->i - nex2->p2->i, &ctx);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0)
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    break;

	case ne_imul:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint(nex2->p1->i * nex2->p2->i, &ctx);
	    else if ((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == 1)
		collapsehalf(nex2->p2, nex2->p1, &ctx);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 1)
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    else if ((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == 0)
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0)
		collapsehalf(nex2->p2, nex2->p1, &ctx);
	    break;

	case ne_idiv:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint(nex2->p1->i / nex2->p2->i, &ctx);
	    else if ((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == 0)
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 1)
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0)
		error(ne_divzero, &ctx);
	    break;

	case ne_ineg:
	    if ((ne_opkind)nex2->p1->op == ne_ic)
		collapseint(-nex2->p1->i, &ctx);
	    break;

	case ne_radd:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapsereal(nex2->p1->r + nex2->p2->r, &ctx);
	    else if ((ne_opkind)nex2->p1->op == ne_rc && nex2->p1->r == 0)
		collapsehalf(nex2->p2, nex2->p1, &ctx);
	    else if ((ne_opkind)nex2->p2->op == ne_rc && nex2->p2->r == 0)
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    break;

	case ne_rsub:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapsereal(nex2->p1->r - nex2->p2->r, &ctx);
	    else if ((ne_opkind)nex2->p2->op == ne_rc && nex2->p2->r == 0)
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    break;

	case ne_rmul:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapsereal(nex2->p1->r * nex2->p2->r, &ctx);
	    else if ((ne_opkind)nex2->p1->op == ne_rc && nex2->p1->r == 1)
		collapsehalf(nex2->p2, nex2->p1, &ctx);
	    else if ((ne_opkind)nex2->p2->op == ne_rc && nex2->p2->r == 1)
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    else if ((ne_opkind)nex2->p1->op == ne_rc && nex2->p1->r == 0)
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    else if ((ne_opkind)nex2->p2->op == ne_rc && nex2->p2->r == 0)
		collapsehalf(nex2->p2, nex2->p1, &ctx);
	    break;

	case ne_rdiv:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapsereal(nex2->p1->r / nex2->p2->r, &ctx);
	    else if ((ne_opkind)nex2->p1->op == ne_rc && nex2->p1->r == 0)
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    else if ((ne_opkind)nex2->p2->op == ne_rc && nex2->p2->r == 1)
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    else if ((ne_opkind)nex2->p2->op == ne_rc && nex2->p2->r == 0)
		error(ne_divzero, &ctx);
	    break;

	case ne_rpow:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapsereal(ma_ytox(nex2->p1->r, nex2->p2->r), &ctx);
	    break;

	case ne_rneg:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapsereal(-nex2->p1->r, &ctx);
	    break;

	case ne_sadd:
	    if ((ne_opkind)nex2->p1->op == ne_sc &&
		(ne_opkind)nex2->p2->op == ne_sc)
	    {
		if (strlen(nex2->p1->s) + strlen(nex2->p2->s) > 255)
		    error(ne_strlong, &ctx);
		else
		{
		    sprintf(STR1, "%s%s", nex2->p1->s, nex2->p2->s);
		    collapsestr(STR1, &ctx);
		}
	    }
	    else if ((ne_opkind)nex2->p1->op == ne_sc && *nex2->p1->s == '\0')
		collapsehalf(nex2->p2, nex2->p1, &ctx);
	    else if ((ne_opkind)nex2->p2->op == ne_sc && *nex2->p2->s == '\0')
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    break;

	case ne_itor:
	    if ((ne_opkind)nex2->p1->op == ne_ic)
		collapsereal((double)nex2->p1->i, &ctx);
	    break;

	case ne_imod:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
	    {
		/* p2c: Note: Using % for possibly-negative arguments */
		collapseint(nex2->p1->i % nex2->p2->i, &ctx);
	    }
	    break;

	case ne_rbool:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapseint((long)(nex2->p1->r != 0), &ctx);
	    break;

	case ne_sbool:
	    if ((ne_opkind)nex2->p1->op == ne_sc)
		collapseint((long)(*nex2->p1->s != '\0'), &ctx);
	    break;

	case ne_ieq:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint((long)(nex2->p1->i == nex2->p2->i), &ctx);
	    break;

	case ne_ine:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint((long)(nex2->p1->i != nex2->p2->i), &ctx);
	    break;

	case ne_ilt:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint((long)(nex2->p1->i < nex2->p2->i), &ctx);
	    break;

	case ne_ile:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint((long)(nex2->p1->i <= nex2->p2->i), &ctx);
	    break;

	case ne_igt:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint((long)(nex2->p1->i > nex2->p2->i), &ctx);
	    break;

	case ne_ige:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint((long)(nex2->p1->i >= nex2->p2->i), &ctx);
	    break;

	case ne_req:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapseint((long)(nex2->p1->r == nex2->p2->r), &ctx);
	    break;

	case ne_rne:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapseint((long)(nex2->p1->r != nex2->p2->r), &ctx);
	    break;

	case ne_rlt:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapseint((long)(nex2->p1->r < nex2->p2->r), &ctx);
	    break;

	case ne_rle:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapseint((long)(nex2->p1->r <= nex2->p2->r), &ctx);
	    break;

	case ne_rgt:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapseint((long)(nex2->p1->r > nex2->p2->r), &ctx);
	    break;

	case ne_rge:
	    if ((ne_opkind)nex2->p1->op == ne_rc &&
		(ne_opkind)nex2->p2->op == ne_rc)
		collapseint((long)(nex2->p1->r >= nex2->p2->r), &ctx);
	    break;

	case ne_seq:
	    if ((ne_opkind)nex2->p1->op == ne_sc &&
		(ne_opkind)nex2->p2->op == ne_sc)
		collapseint((long)(strcmp(nex2->p1->s, nex2->p2->s) == 0),
			    &ctx);
	    break;

	case ne_sne:
	    if ((ne_opkind)nex2->p1->op == ne_sc &&
		(ne_opkind)nex2->p2->op == ne_sc)
		collapseint((long)(strcmp(nex2->p1->s, nex2->p2->s) != 0),
			    &ctx);
	    break;

	case ne_slt:
	    if ((ne_opkind)nex2->p1->op == ne_sc &&
		(ne_opkind)nex2->p2->op == ne_sc)
		collapseint((long)(strcmp(nex2->p1->s, nex2->p2->s) < 0), &ctx);
	    break;

	case ne_sle:
	    if ((ne_opkind)nex2->p1->op == ne_sc &&
		(ne_opkind)nex2->p2->op == ne_sc)
		collapseint((long)(strcmp(nex2->p1->s, nex2->p2->s) <= 0),
			    &ctx);
	    break;

	case ne_sgt:
	    if ((ne_opkind)nex2->p1->op == ne_sc &&
		(ne_opkind)nex2->p2->op == ne_sc)
		collapseint((long)(strcmp(nex2->p1->s, nex2->p2->s) > 0), &ctx);
	    break;

	case ne_sge:
	    if ((ne_opkind)nex2->p1->op == ne_sc &&
		(ne_opkind)nex2->p2->op == ne_sc)
		collapseint((long)(strcmp(nex2->p1->s, nex2->p2->s) >= 0),
			    &ctx);
	    break;

	case ne_not:
	    if ((ne_opkind)nex2->p1->op == ne_ic)
		collapseint(~nex2->p1->i, &ctx);
	    break;

	case ne_and:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint(nex2->p1->i & nex2->p2->i, &ctx);
	    else if ((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == -1)
		collapsehalf(nex2->p2, nex2->p1, &ctx);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == -1)
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    else if ((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == 0)
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0)
		collapsehalf(nex2->p2, nex2->p1, &ctx);
	    break;

	case ne_or:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint(nex2->p1->i | nex2->p2->i, &ctx);
	    else if ((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == 0)
		collapsehalf(nex2->p2, nex2->p1, &ctx);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0)
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    else if ((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == -1)
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == -1)
		collapsehalf(nex2->p2, nex2->p1, &ctx);
	    break;

	case ne_xor:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
		collapseint(nex2->p1->i ^ nex2->p2->i, &ctx);
	    else if ((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == 0)
		collapsehalf(nex2->p2, nex2->p1, &ctx);
	    else if ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0)
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    break;

	case ne_lsh:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
	    {
		/* p2c: Note: Assuming count for NA_ASL is positive */
		collapseint(nex2->p1->i << nex2->p2->i, &ctx);
	    }
	    else if (((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == 0) ||
		     ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0))
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    break;

	case ne_rsh:
	    if ((ne_opkind)nex2->p1->op == ne_ic &&
		(ne_opkind)nex2->p2->op == ne_ic)
	    {
		/* p2c: Note: Assuming count for NA_ASL is negative */
		/* p2c: Note: Assuming >> is an arithmetic shift */
		collapseint(nex2->p1->i >> nex2->p2->i, &ctx);
	    }
	    else if (((ne_opkind)nex2->p1->op == ne_ic && nex2->p1->i == 0) ||
		     ((ne_opkind)nex2->p2->op == ne_ic && nex2->p2->i == 0))
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    break;

	case ne_lnot:
	    optimize(&nex2->p1, outer->desc, outer->which, outer->mode);
	    if (istrue(nex2->p1, &ctx))
		collapseint(0L, &ctx);
	    else if (isfalse(nex2->p1, &ctx))
		collapseint(1L, &ctx);
	    break;

	case ne_iand:
	    optimize(&nex2->p1, outer->desc, outer->which, outer->mode);
	    if (istrue(nex2->p1, &ctx))
		collapsehalf(opt(&nex2->p2, outer), nex2->p1, &ctx);
	    else if (isfalse(nex2->p1, &ctx))
		collapseint(0L, &ctx);
	    break;

	case ne_ior:
	    optimize(&nex2->p1, outer->desc, outer->which, outer->mode);
	    if (isfalse(nex2->p1, &ctx))
		collapsehalf(opt(&nex2->p2, outer), nex2->p1, &ctx);
	    else if (istrue(nex2->p1, &ctx))
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    break;

	case ne_rand:
	    optimize(&nex2->p1, outer->desc, outer->which, outer->mode);
	    if (istrue(nex2->p1, &ctx))
		collapsehalf(opt(&nex2->p2, outer), nex2->p1, &ctx);
	    else if (isfalse(nex2->p1, &ctx))
		collapsereal(0.0, &ctx);
	    break;

	case ne_ror:
	    optimize(&nex2->p1, outer->desc, outer->which, outer->mode);
	    if (isfalse(nex2->p1, &ctx))
		collapsehalf(opt(&nex2->p2, outer), nex2->p1, &ctx);
	    else if (istrue(nex2->p1, &ctx))
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    break;

	case ne_rxor:
	    optimize(&nex2->p1, outer->desc, outer->which, outer->mode);
	    if ((ne_opkind)nex2->p1->op == ne_error &&
		(ne_errorkind)nex2->p1->err == ne_badval)
		collapsehalf(opt(&nex2->p2, outer), nex2->p1, &ctx);
	    else if (istrue(nex2->p1, &ctx))
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    break;

	case ne_sand:
	    optimize(&nex2->p1, outer->desc, outer->which, outer->mode);
	    if (istrue(nex2->p1, &ctx))
		collapsehalf(opt(&nex2->p2, outer), nex2->p1, &ctx);
	    else if (isfalse(nex2->p1, &ctx))
		collapsestr("", &ctx);
	    break;

	case ne_sor:
	    optimize(&nex2->p1, outer->desc, outer->which, outer->mode);
	    if (isfalse(nex2->p1, &ctx))
		collapsehalf(opt(&nex2->p2, outer), nex2->p1, &ctx);
	    else if (istrue(nex2->p1, &ctx))
		collapsehalf(nex2->p1, nex2->p2, &ctx);
	    break;

	case ne_icond:
	case ne_rcond:
	case ne_scond:
	    optimize(&nex2->p1, outer->desc, outer->which, outer->mode);
	    if (isfalse(nex2->p1, &ctx))
		collapsecond(nex2->p1, opt(&nex2->p3, outer), nex2->p2, &ctx);
	    else if (istrue(nex2->p1, &ctx))
		collapsecond(nex2->p1, opt(&nex2->p2, outer), nex2->p3, &ctx);
	    break;

	case ne_round:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapseint((long)floor(nex2->p1->r + 0.5), &ctx);
	    break;

	case ne_trunc:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapseint((long)nex2->p1->r, &ctx);
	    break;

	case ne_ln:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapsereal(log(nex2->p1->r), &ctx);
	    break;

	case ne_exp:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapsereal(exp(nex2->p1->r), &ctx);
	    break;

	case ne_iabs:
	    if ((ne_opkind)nex2->p1->op == ne_ic)
		collapseint(labs(nex2->p1->i), &ctx);
	    break;

	case ne_rabs:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapsereal(fabs(nex2->p1->r), &ctx);
	    break;

	case ne_sqrt:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapsereal(sqrt(nex2->p1->r), &ctx);
	    break;

	case ne_sin:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapsereal(sin(nex2->p1->r), &ctx);
	    break;

	case ne_cos:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapsereal(cos(nex2->p1->r), &ctx);
	    break;

	case ne_tan:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapsereal(ma_tan(nex2->p1->r), &ctx);
	    break;

	case ne_arctan:
	    if ((ne_opkind)nex2->p1->op == ne_rc)
		collapsereal(atan(nex2->p1->r), &ctx);
	    break;
    }
    return (*ctx.nex);
}


/*
 *---------------------------------------------------------------------
 * optimize --
 *---------------------------------------------------------------------
 */

static void
optimize(ne_nexrec **nex, ne_desc *desc_, na_strlist *which_, long mode_)
{
    struct optimize_ctx ctx;

    ctx.desc = desc_;
    ctx.which = which_;
    ctx.mode = mode_;
    ctx.err = ne_noerror;
    TRY(try1);
	*nex = opt(nex, &ctx);
    RECOVER(try1);
	if (P_escapecode == -20)
	    _Escape(P_escapecode);
	if (ctx.err == ne_noerror)
	{
	    switch (P_escapecode)
	    {
		case -5:
		    ctx.err = ne_divzero;
		    break;

		case -7:
		    ctx.err = ne_underflow;
		    break;

		default:
		    ctx.err = ne_overflow;
		    break;
	    }
	}
	ne_dispose(nex);
	*nex = ne_makeerror(ctx.err);
    ENDTRY(try1);
    if ((ne_opkind)(*nex)->op == ne_error)
	ctx.desc->error = (unsigned)((ne_errorkind)(*nex)->err);
    else
	ctx.desc->error = (unsigned)ne_noerror;
}


/*
 *---------------------------------------------------------------------
 * ne_constant --
 *---------------------------------------------------------------------
 */

void
ne_constant(ne_nexrec **nex, ne_desc *desc, char *which_)
{
    char which[256];
    na_strlist *l1, *l2;
    char buf[256];

    strcpy(which, which_);
    if (!desc->casesens)
	strupper(which, which);
    l1 = NULL;
    do
    {
	strword(which, buf);
	if (*buf != '\0')
	    l2 = strlist_add(&l1, buf);
    } while (*which != '\0');
    optimize(nex, desc, l1, 1L);
    strlist_empty(&l1);
}


/*
 *---------------------------------------------------------------------
 * ne_notconstant --
 *---------------------------------------------------------------------
 */

void
ne_notconstant(ne_nexrec **nex, ne_desc *desc, char *which_)
{
    char which[256];
    na_strlist *l1, *l2;
    char buf[256];

    strcpy(which, which_);
    if (!desc->casesens)
	strupper(which, which);
    l1 = NULL;
    do
    {
	strword(which, buf);
	if (*buf != '\0')
	    l2 = strlist_add(&l1, buf);
    } while (*which != '\0');
    optimize(nex, desc, l1, 2L);
    strlist_empty(&l1);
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
 * ne_notconstantlist --
 *---------------------------------------------------------------------
 */

void
ne_notconstantlist(ne_nexrec **nex, ne_desc *desc, na_strlist *which)
{
    optimize(nex, desc, which, 2L);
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
	ctx->desc->error = (unsigned)errk;
    ctx->p = 0;
    while (ctx->ex[ctx->p - 1] != '\0')
	ctx->p++;
}

/*
 *---------------------------------------------------------------------
 * error_ --
 *---------------------------------------------------------------------
 */

static void
error_(ne_errorkind errk, ne_nexrec **nex1, ne_nexrec *nex2,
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
    while (ctx->ex[ctx->p - 1] == ' ')
	ctx->p++;
    return (ctx->ex[ctx->p - 1]);
}

/* Context shared by expr() and its nested helper functions */
struct expr_ctx
{
    struct ne_intcompile_ctx *outer;
};

/*
 *---------------------------------------------------------------------
 * parexp --
 *---------------------------------------------------------------------
 */

static ne_nexrec *
parexp(struct expr_ctx *ctx)
{
    ne_nexrec *nex;
    char ch, ch2;

    nex = NULL;
    ch = skipspc(ctx->outer);
    if (ch != '(' && ch != '[')
    {
	error_(ne_syntax, &nex, NULL, ctx->outer);
	return nex;
    }
    ctx->outer->p++;
    nex = expr(0L, ctx->outer);
    ch2 = skipspc(ctx->outer);
    if (ch == '(' && ch2 == ')' || ch == '[' && ch2 == ']')
	ctx->outer->p++;
    else
	error_(ne_syntax, &nex, NULL, ctx->outer);
    return nex;
}

/*
 *---------------------------------------------------------------------
 * factor --
 *---------------------------------------------------------------------
 */

static ne_nexrec *
factor(struct expr_ctx *ctx)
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
    char TEMP;
    long FORLIM;
    int allocdone; /* flag for deallocation */
    void *tryalloc;

    nex = NULL;
    allocdone = 0;
    ch = skipspc(ctx->outer);
    if (P_inset(ch, ctx->outer->desc->startident))
    {
	*name = '\0';
	while (P_inset(ctx->outer->ex[ctx->outer->p - 1],
		       ctx->outer->desc->ident) ||
	       P_inset(ctx->outer->ex[ctx->outer->p - 1],
		       ctx->outer->desc->startident))
	{
	    sprintf(name + strlen(name), "%c",
		    ctx->outer->ex[ctx->outer->p - 1]);
	    ctx->outer->p++;
	}
	if (!ctx->outer->desc->casesens)
	    strupper(name, name);
	ch = skipspc(ctx->outer);
	ctx->outer->desc->isfunc = (ch == '[' || ch == '(');
	kind = ' ';
	l1 = NULL;
	if (ctx->outer->desc->symproc.link != NULL)
	    (*(void (*)(char *name, ne_desc *desc, na_strlist **symptr,
			void *_link))ctx->outer->desc->symproc.proc)(
		    name, ctx->outer->desc, &l1,
		    ctx->outer->desc->symproc.link);
	else
	    (*(void (*)(char *name, ne_desc *desc,
			na_strlist **symptr))ctx->outer->desc->symproc.proc)(
		    name, ctx->outer->desc, &l1);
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
		/* p2c: Note: Call to NA_ALLOC */
		tryalloc = (void **)(&args); /*G. Liu + */
		/* na_alloc(&args, fp->maxargs * sizeof(ne_nexrec *));*/
		na_alloc(tryalloc,
			 fp->maxargs * sizeof(ne_nexrec *)); /* G. Liu + */
		allocdone = 1;
		i = 0;
		if (ch == '[' || ch == '(')
		{
		    ctx->outer->p++;
		    TEMP = skipspc(ctx->outer);
		    if (!(TEMP == ']' || TEMP == ')'))
		    {
			done = false;
			while (!done && i < fp->maxargs)
			{
			    i++;
			    if (fp->nargs > 0)
			    {
				atype = fp->ptypes[P_imin2(i, (long)fp->nargs) -
						   1];
				args[i - 1] = ne_typecast(expr(0L, ctx->outer),
							  atype);
			    }
			    else if (fp->subnex)
				args[i - 1] = ne_typecast(expr(0L, ctx->outer),
							  ne_real);
			    else
				args[i - 1] = expr(0L, ctx->outer);
			    if ((ne_opkind)args[i - 1]->op == ne_error)
				error_((ne_errorkind)args[i - 1]->err,
				       &args[i - 1], NULL, ctx->outer);
			    if (skipspc(ctx->outer) == ',')
				ctx->outer->p++;
			    else
				done = true;
			}
			if (!done)
			    seterror(ne_syntax, ctx->outer);
		    }
		    ch2 = skipspc(ctx->outer);
		    if (ch == '(' && ch2 == ')' || ch == '[' && ch2 == ']')
			ctx->outer->p++;
		    else
			seterror(ne_syntax, ctx->outer);
		}
		if (i < fp->minargs)
		    seterror(ne_syntax, ctx->outer);
		if ((ne_errorkind)ctx->outer->desc->error == ne_noerror)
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
		    FORLIM = nex->nargs;
		    for (i = 0; i < FORLIM; i++)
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
		    error_(ne_undef, &nex, NULL, ctx->outer);
		else
		    ne_copy((ne_nexrec *)value, &nex);
		break;

	    default:
		if (ctx->outer->desc->builtin)
		{
		    i = numbuiltins;
		    while (i >= 1 && strcmp(builtins[i - 1].name, name))
			i--;
		}
		else
		    i = 0;
		if (i >= 1)
		{
		    switch (builtins[i - 1].kind)
		    {
			case 'A':
			    nex = parexp(ctx);
			    if (realp(nex))
				nex = make2(builtins[i - 1].op, nex, NULL);
			    else if (!integerp(nex))
				error_(ne_badtypes, &nex, NULL, ctx->outer);
			    break;

			case 'B':
			    nex = ne_typecast(parexp(ctx), ne_real);
			    if ((ne_opkind)nex->op == ne_error)
				error_((ne_errorkind)nex->err, &nex, NULL,
				       ctx->outer);
			    nex = make2(builtins[i - 1].op, nex, NULL);
			    break;

			case 'C':
			    nex = parexp(ctx);
			    if (integerp(nex))
				nex = make2(builtins[i - 1].op, nex, NULL);
			    else if (realp(nex))
				nex = make2(
					(ne_opkind)((long)builtins[i - 1].op +
						    1),
					nex, NULL);
			    else
				error_(ne_badtypes, &nex, NULL, ctx->outer);
			    break;

			case 'P':
			    nex = make2(ne_rc, NULL, NULL);
			    nex->r = 3.1415926536;
			    break;
		    }
		}
		else
		    error_(ne_undef, &nex, NULL, ctx->outer);
		break;
	}
	if (allocdone)
	    na_free((void *)&args);
	return nex;
    }
    if (ch == '+')
    {
	ctx->outer->p++;
	nex = expr((long)neg_prec, ctx->outer);
	if (allocdone)
	    na_free((void *)&args);
	return nex;
    }
    if (ch == '-')
    {
	ctx->outer->p++;
	nex = expr((long)neg_prec, ctx->outer);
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
	    error_(ne_badtypes, &nex, NULL, ctx->outer);
	if (allocdone)
	    na_free((void *)&args);
	return nex;
    }
    if (ch == '!')
    {
	ctx->outer->p++;
	nex = ne_typecast(expr((long)lnot_prec, ctx->outer), ne_boolean);
	nex = make2(ne_lnot, nex, NULL);
	if (allocdone)
	    na_free((void *)&args);
	return nex;
    }
    if (ch == '~')
    {
	ctx->outer->p++;
	nex = expr((long)not_prec, ctx->outer);
	if (realp(nex))
	    nex = make2(ne_round, nex, NULL);
	if (integerp(nex))
	    nex = make2(ne_not, nex, NULL);
	else
	    error_(ne_badtypes, &nex, NULL, ctx->outer);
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
	    ch = skipspc(ctx->outer);
	    if (ch == '#')
	    {
		ch = toupper(ctx->outer->ex[ctx->outer->p]);
		if (ch >= '@' && ch <= '_')
		{
		    sprintf(name + strlen(name), "%c", ch - 64);
		    ctx->outer->p += 2;
		}
		else if (isdigit(ch))
		{
		    i = 0;
		    ctx->outer->p++;
		    while (isdigit(ctx->outer->ex[ctx->outer->p - 1]))
		    {
			i = i * 10 + ctx->outer->ex[ctx->outer->p - 1] - 48;
			ctx->outer->p++;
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
		    ctx->outer->p++;
		    if (ctx->outer->ex[ctx->outer->p - 1] == ch)
		    {
			if (ctx->outer->ex[ctx->outer->p] == ch)
			{
			    sprintf(name + strlen(name), "%c", ch);
			    ctx->outer->p++;
			}
			else
			    done = true;
		    }
		    else if (ctx->outer->ex[ctx->outer->p - 1] == '\0')
			done = true;
		    else
			sprintf(name + strlen(name), "%c",
				ctx->outer->ex[ctx->outer->p - 1]);
		} while (!done);
		if (ctx->outer->ex[ctx->outer->p - 1] == ch)
		    ctx->outer->p++;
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
	error_(ne_syntax, &nex, NULL, ctx->outer);
	if (allocdone)
	    na_free((void *)&args);
	return nex;
    }
    i = 0;
    p0 = ctx->outer->p;
    while (isdigit(ctx->outer->ex[ctx->outer->p - 1]) && i < 214748364L ||
	   (i == 214748364L && ctx->outer->ex[ctx->outer->p - 1] >= '0' &&
	    ctx->outer->ex[ctx->outer->p - 1] <= '7'))
    {
	i = i * 10 + ctx->outer->ex[ctx->outer->p - 1] - '0';
	ctx->outer->p++;
    }
    TEMP = skipspc(ctx->outer);
    if (!(TEMP == '.' || isalnum(TEMP)))
    {
	nex = make2(ne_ic, NULL, NULL);
	nex->i = i;
	if (allocdone)
	    na_free((void *)&args);
	return nex;
    }
    ctx->outer->p = p0;
    if (readreal(ctx->outer->ex, &ctx->outer->p, &r, ctx->outer->desc))
    {
	nex = make2(ne_rc, NULL, NULL);
	nex->r = r;
    }
    else
	error_(ne_syntax, &nex, NULL, ctx->outer);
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
    struct expr_ctx ctx;
    ne_nexrec *nex, *nex2, *nex3;
    char ch;
    long opn, dp;

    ctx.outer = outer;
    nex = factor(&ctx);
    do
    {
	ch = skipspc(outer);
	dp = 1;
	if (ch == '=' && outer->ex[outer->p] == '=')
	    dp = 2;
	else if (ch == '!' && outer->ex[outer->p] == '=')
	{
	    ch = '\001'; /*ne*/
	    dp = 2;
	}
	else if (ch == '<')
	{
	    if (outer->ex[outer->p] == '>')
	    {
		ch = '\001'; /*ne*/
		dp = 2;
	    }
	    else if (outer->ex[outer->p] == '=')
	    {
		ch = '\002'; /*le*/
		dp = 2;
	    }
	    else if (outer->ex[outer->p] == '<')
	    {
		ch = '\006'; /*lsh*/
		dp = 2;
	    }
	}
	else if (ch == '>')
	{
	    if (outer->ex[outer->p] == '=')
	    {
		ch = '\003'; /*ge*/
		dp = 2;
	    }
	    else if (outer->ex[outer->p] == '>')
	    {
		ch = '\007'; /*rsh*/
		dp = 2;
	    }
	}
	else if (ch == '&' && outer->ex[outer->p] == '&')
	{
	    ch = '\004'; /*log. and*/
	    dp = 2;
	}
	else if (ch == '|' && outer->ex[outer->p] == '|')
	{
	    ch = '\005'; /*log. or*/
	    dp = 2;
	}
	else if (ch == '!' && outer->ex[outer->p] == '!')
	{
	    ch = '\b'; /*log. X-checking or*/
	    dp = 2;
	}
	opn = numopersyms;
	while (opn >= 1 && opers[opn - 1].name != ch)
	    opn--;
	if (opn >= 1 && opers[opn - 1].lprec > prec)
	{
	    if (ch == '?')
	    {
		outer->p++;
		nex = ne_typecast(nex, ne_boolean);
		nex2 = expr(0L, outer);
		if (skipspc(outer) == ':')
		{
		    outer->p++;
		    nex3 = expr((long)opers[opn - 1].rprec, outer);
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
			error_(ne_badtypes, &nex, nex2, outer);
		    }
		}
		else
		    error_(ne_syntax, &nex, nex2, outer);
	    }
	    else
	    {
		outer->p += dp;
		nex2 = expr((long)opers[opn - 1].rprec, outer);
		if (stringp(nex) && stringp(nex2) &&
		    (ne_opkind)opers[opn - 1].sop != ne_error)
		    nex = make2((ne_opkind)opers[opn - 1].sop, nex, nex2);
		else if (stringp(nex) || stringp(nex2))
		    error_(ne_badtypes, &nex, nex2, outer);
		else if (integerp(nex) && integerp(nex2) &&
			 (ne_opkind)opers[opn - 1].iop != ne_error)
		    nex = make2((ne_opkind)opers[opn - 1].iop, nex, nex2);
		else if ((ne_opkind)opers[opn - 1].rop != ne_error)
		{
		    if (integerp(nex))
			nex = make2(ne_itor, nex, NULL);
		    if (integerp(nex2))
			nex2 = make2(ne_itor, nex2, NULL);
		    nex = make2((ne_opkind)opers[opn - 1].rop, nex, nex2);
		}
		else
		{
		    if (realp(nex))
			nex = make2(ne_round, nex, NULL);
		    if (realp(nex2))
			nex2 = make2(ne_round, nex2, NULL);
		    nex = make2((ne_opkind)opers[opn - 1].iop, nex, nex2);
		}
	    }
	}
    } while (opn >= 1 && opers[opn - 1].lprec > prec);
    return nex;
}


/*
 *---------------------------------------------------------------------
 * ne_intcompile --
 *---------------------------------------------------------------------
 */

void
ne_intcompile(char *ex_, long *endp, ne_nexrec **nex, ne_desc *desc_)
{
    struct ne_intcompile_ctx ctx;
    long startp;

    ctx.ex = ex_;
    ctx.desc = desc_;
    *nex = NULL;
    ctx.desc->error = (unsigned)ne_noerror;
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
    char STR1[256];

    strcpy(ex, ex_);
    if (strlen(ex) == 255)
    {
	desc->error = (unsigned)ne_strlong;
	*nex = ne_makeerror(ne_strlong);
	return;
    }
    len = strlen(ex);
    /* p2c: Note: Null character at end of sprintf control string */
    strcpy(STR1, ex);
    strcpy(ex, STR1);
    endp = 1;
    ne_intcompile(ex, &endp, nex, desc);
    if (endp == len + 1)
    {
	if ((ne_errorkind)desc->error == ne_noerror)
	    optimize(nex, desc, NULL, 0L);
	return;
    }
    desc->error = (unsigned)ne_syntax;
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
    long i;

    i = strlen(ctx->ex) + strlen(s) - 255;
    /* p2c: Note: STRMAX of "ex" wants VarStrings=1 */
    if (i < 1)
    {
	strcat(ctx->ex, s);
	return;
    }
    if (i > 1)
	sprintf(ctx->ex + strlen(ctx->ex), "%.*s", (int)(i - 1), s);
    ctx->desc->error = (unsigned)ne_strlong;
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
	ctx->desc->error = (unsigned)ne_strlong;
    /* p2c: Note: STRMAX of "ex" wants VarStrings=1 */
}

/*
 *---------------------------------------------------------------------
 * appenderrname --
 *---------------------------------------------------------------------
 */

static void
appenderrname(ne_nexrec *nex, struct ne_uncompile_ctx *ctx)
{
    char buf[256];
    long i;
    char STR1[256];

    strcpy(buf, ne_errorkind_NAMES[nex->err]);
    i = strlen(buf) + 1;
    buf[i - 1] = '\0';
    /* p2c: Note: Modification of string length may translate incorrectly */
    strcpy(buf, buf + 3);
    append(strlower(STR1, buf), ctx);
}

/* Context shared by uncompile() and its nested helper functions */
struct uncompile_ctx
{
    struct ne_uncompile_ctx *outer;
    ne_nexrec *nex;
};

/*
 *---------------------------------------------------------------------
 * args --
 *---------------------------------------------------------------------
 */

static void
args(struct uncompile_ctx *ctx)
{
    long i1;
    ne_nexrec *nex;
    long FORLIM;

    nex = ctx->nex;
    if (nex->nargs == 0)
	return;
    appendc('(', ctx->outer);
    FORLIM = nex->nargs;
    for (i1 = 1; i1 <= FORLIM; i1++)
    {
	if (i1 > 1)
	    appendc(',', ctx->outer);
	uncompile(nex->pvals[nex->i - 1], 0, ctx->outer);
    }
    appendc(')', ctx->outer);
}

/*
 *---------------------------------------------------------------------
 * func --
 *---------------------------------------------------------------------
 */

static void
func(char *name, struct uncompile_ctx *ctx)
{
    append(name, ctx->outer);
    args(ctx);
}

/*
 *---------------------------------------------------------------------
 * uncompile --
 *---------------------------------------------------------------------
 */

static void
uncompile(ne_nexrec *nex_, short prec, struct ne_uncompile_ctx *outer)
{
    struct uncompile_ctx ctx;
    ne_nexrec *nex2;
    long j;
    ne_nexrec *nex;
    char STR1[256];
    long FORLIM;

    ctx.outer = outer;
    ctx.nex = nex_;
    nex = ctx.nex;
    outer->lastop = (ne_opkind)nex->op;
    switch ((ne_opkind)nex->op)
    {
	case ne_error:
	    append("error(", outer);
	    appenderrname(ctx.nex, outer);
	    appendc(')', outer);
	    break;

	case ne_ic:
	    if (outer->desc->scaled)
		append(realunit(STR1, (double)nex->i, outer->desc->units),
		       outer);
	    else
	    {
		sprintf(STR1, "%ld", nex->i);
		append(STR1, outer);
	    }
	    break;

	case ne_rc:
	    if (outer->desc->scaled)
		append(realunit(STR1, nex->r, outer->desc->units), outer);
	    else
	    {
		sprintf(STR1, "%g", nex->r);
		append(STR1, outer);
	    }
	    break;

	case ne_sc:
	    if (*nex->s == '\0')
		append("''", outer);
	    else
	    {
		outer->flag = false;
		FORLIM = strlen(nex->s);
		for (j = 0; j < FORLIM; j++)
		{
		    if (nex->s[j] < ' ' || nex->s[j] > '~')
		    {
			if (outer->flag)
			    appendc('\'', outer);
			appendc('#', outer);
			sprintf(STR1, "%d", nex->s[j]);
			append(STR1, outer);
			outer->flag = false;
		    }
		    else
		    {
			if (!outer->flag)
			    appendc('\'', outer);
			appendc(nex->s[j], outer);
			if (nex->s[j] == '\'')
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
	    if (nex->ips != NULL)
		append(nex->ips->s, outer);
	    else
		append("(var)", outer);
	    break;

	case ne_if:
	case ne_rf:
	case ne_sf:
	    if (nex->ips != NULL)
		append(nex->fps->s, outer);
	    else
		append("(func)", outer);
	    args(&ctx);
	    break;

	case ne_itor:
	case ne_rbool:
	case ne_sbool:
	    uncompile(nex->p1, prec, outer);
	    break;

	case ne_iarg:
	    sprintf(STR1, "i_arg(%ld)", nex->i);
	    append(STR1, outer);
	    break;

	case ne_rarg:
	    sprintf(STR1, "r_arg(%ld)", nex->i);
	    append(STR1, outer);
	    break;

	case ne_sarg:
	    sprintf(STR1, "s_arg(%ld)", nex->i);
	    append(STR1, outer);
	    break;

	case ne_ineg:
	case ne_rneg:
	    if (neg_prec < prec)
		appendc('(', outer);
	    appendc('-', outer);
	    uncompile(nex->p1, (int)(neg_prec + 1), outer);
	    if (neg_prec < prec)
		appendc(')', outer);
	    break;

	case ne_not:
	    if (not_prec < prec)
		appendc('(', outer);
	    appendc('~', outer);
	    uncompile(nex->p1, (int)(not_prec + 1), outer);
	    if (not_prec < prec)
		appendc(')', outer);
	    break;

	case ne_lnot:
	    if (lnot_prec < prec)
		appendc('(', outer);
	    appendc('!', outer);
	    uncompile(nex->p1, (int)(lnot_prec + 1), outer);
	    if (lnot_prec < prec)
		appendc(')', outer);
	    break;

	case ne_round:
	    func("round", &ctx);
	    break;

	case ne_trunc:
	    func("trunc", &ctx);
	    break;

	case ne_ln:
	    func("ln", &ctx);
	    break;

	case ne_exp:
	    func("exp", &ctx);
	    break;

	case ne_iabs:
	case ne_rabs:
	    func("abs", &ctx);
	    break;

	case ne_sqrt:
	    func("sqrt", &ctx);
	    break;

	case ne_sin:
	    func("sin", &ctx);
	    break;

	case ne_cos:
	    func("cos", &ctx);
	    break;

	case ne_tan:
	    func("tan", &ctx);
	    break;

	case ne_arctan:
	    func("arctan", &ctx);
	    break;

	default:
	    j = numopersyms;
	    while (j >= 1 &&
		   (ne_opkind)opers[j - 1].iop != (ne_opkind)nex->op &&
		   (ne_opkind)opers[j - 1].rop != (ne_opkind)nex->op &&
		   (ne_opkind)opers[j - 1].sop != (ne_opkind)nex->op)
		j--;
	    if (opers[j - 1].lprec < prec)
		appendc('(', outer);
	    if (opers[j - 1].lprec == opers[j - 1].rprec)
		uncompile(nex->p1, opers[j - 1].lprec, outer);
	    else
		uncompile(nex->p1, opers[j - 1].lprec + 1, outer);
	    outer->ch = opers[j - 1].name;
	    nex2 = nex->p2;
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
		    uncompile(nex->p2, 0, outer);
		    appendc(':', outer);
		    nex2 = nex->p3;
		    break;

		default:
		    if (outer->ch == '=' && outer->desc->doubleeq)
			appendc(outer->ch, outer);
		    appendc(outer->ch, outer);
		    break;
	    }
	    if (opers[j - 1].lprec == opers[j - 1].rprec)
		uncompile(nex2, opers[j - 1].lprec + 1, outer);
	    else
		uncompile(nex2, opers[j - 1].lprec, outer);
	    if (opers[j - 1].lprec < prec)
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
ne_uncompile(ne_nexrec *nex, char *ex_, ne_desc *desc_)
{
    struct ne_uncompile_ctx ctx;

    ctx.ex = ex_;
    ctx.desc = desc_;
    ctx.desc->error = (unsigned)ne_noerror;
    *ctx.ex = '\0';
    if (nex == NULL)
    {
	append("(nil)", &ctx);
	return;
    }
    uncompile(nex, 0, &ctx);
    if (*ctx.desc->units != '\0' && (unsigned long)ctx.lastop < 32 &&
	((1L << ((long)ctx.lastop)) &
	 ((1L << ((long)ne_ic)) | (1L << ((long)ne_rc)))) != 0)
	append(ctx.desc->units, &ctx);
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
    long FORLIM;

    /* p2c: Note: Call to NA_OUTERALLOC */
    na_outeralloc((void **)(&ne_argarray), nex->nargs * 8L, (long)framesize);
    FORLIM = nex->nargs;
    for (i = 0; i < FORLIM; i++)
    {
	if (nex->fp->nargs == 0)
	    ne_argarray[i].r = ne_reval(nex->pvals[i]);
	else
	{
	    switch (nex->fp->ptypes[P_imin2(i + 1, (long)nex->fp->nargs) - 1])
	    {
		case ne_integer:
		case ne_boolean:
		    ne_argarray[i].i1 = ne_ieval(nex->pvals[i]);
		    break;

		case ne_real:
		    ne_argarray[i].r = ne_reval(nex->pvals[i]);
		    break;

		case ne_string:
		    ne_seval(buf, nex->pvals[i]);
		    /* p2c: Note: Call to NA_OUTERALLOC */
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
 * ne_condeval --
 *---------------------------------------------------------------------
 */

boolean
ne_condeval(ne_nexrec *nex)
{
    boolean Result;

    TRY(try2);
	Result = (ne_ieval(nex) != 0);
    RECOVER(try2);
	if (P_escapecode == ne_badescape)
	    return false;
	else
	    _Escape(P_escapecode);
    ENDTRY(try2);
    return Result;
}


/*
 *---------------------------------------------------------------------
 * ne_ieval --
 *---------------------------------------------------------------------
 */

long
ne_ieval(ne_nexrec *nex)
{
    long Result, i1;
    na_quadword *saveargarr;
    char STR1[256], STR2[256];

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
		TRY(try3);
		    evalargs(nex);
		    switch ((int)types[(*nex->fp->nexp)->op])
		    {
			case ne_integer:
			    Result = ne_ieval(*nex->fp->nexp);
			    break;

			case ne_real: /*in case of $range off$*/
			    Result =
				    (long)floor(ne_reval(*nex->fp->nexp) + 0.5);
			    break;

			default:
			    P_escapecode = -9;
			    goto _Ltry3;
			    break;
		    }
		    ne_argarray = saveargarr;
		RECOVER2(try3, _Ltry3);
		    ne_argarray = saveargarr;
		    _Escape(P_escapecode);
		ENDTRY(try3);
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
	    Result = ne_ieval(nex->p1) + ne_ieval(nex->p2);
	    break;

	case ne_isub:
	    Result = ne_ieval(nex->p1) - ne_ieval(nex->p2);
	    break;

	case ne_imul:
	    Result = ne_ieval(nex->p1) * ne_ieval(nex->p2);
	    break;

	case ne_idiv:
	    Result = ne_ieval(nex->p1) / ne_ieval(nex->p2);
	    break;

	case ne_ineg:
	    Result = -ne_ieval(nex->p1);
	    break;

	case ne_imod:
	    Result = ne_ieval(nex->p1) % ne_ieval(nex->p2);
	    /* p2c: Note: Using % for possibly-negative arguments */
	    break;

	case ne_rbool:
	    TRY(try4);
		Result = (ne_reval(nex->p1) != 0);
	    RECOVER(try4);
		if (P_escapecode != ne_badescape)
		    _Escape(P_escapecode);
		Result = 0;
	    ENDTRY(try4);
	    break;

	case ne_sbool:
	    TRY(try5);
		Result = (*ne_seval(STR1, nex->p1) != '\0');
	    RECOVER(try5);
		if (P_escapecode != ne_badescape)
		    _Escape(P_escapecode);
		Result = 0;
	    ENDTRY(try5);
	    break;

	case ne_ieq:
	    Result = (ne_ieval(nex->p1) == ne_ieval(nex->p2));
	    break;

	case ne_ine:
	    Result = (ne_ieval(nex->p1) != ne_ieval(nex->p2));
	    break;

	case ne_ilt:
	    Result = (ne_ieval(nex->p1) < ne_ieval(nex->p2));
	    break;

	case ne_ile:
	    Result = (ne_ieval(nex->p1) <= ne_ieval(nex->p2));
	    break;

	case ne_igt:
	    Result = (ne_ieval(nex->p1) > ne_ieval(nex->p2));
	    break;

	case ne_ige:
	    Result = (ne_ieval(nex->p1) >= ne_ieval(nex->p2));
	    break;

	case ne_req:
	    Result = (ne_reval(nex->p1) == ne_reval(nex->p2));
	    break;

	case ne_rne:
	    Result = (ne_reval(nex->p1) != ne_reval(nex->p2));
	    break;

	case ne_rlt:
	    Result = (ne_reval(nex->p1) < ne_reval(nex->p2));
	    break;

	case ne_rle:
	    Result = (ne_reval(nex->p1) <= ne_reval(nex->p2));
	    break;

	case ne_rgt:
	    Result = (ne_reval(nex->p1) > ne_reval(nex->p2));
	    break;

	case ne_rge:
	    Result = (ne_reval(nex->p1) >= ne_reval(nex->p2));
	    break;

	case ne_seq:
	    Result = (strcmp(ne_seval(STR1, nex->p1),
			     ne_seval(STR2, nex->p2)) == 0);
	    break;

	case ne_sne:
	    Result = (strcmp(ne_seval(STR1, nex->p1),
			     ne_seval(STR2, nex->p2)) != 0);
	    break;

	case ne_slt:
	    Result = (strcmp(ne_seval(STR1, nex->p1), ne_seval(STR2, nex->p2)) <
		      0);
	    break;

	case ne_sle:
	    Result = (strcmp(ne_seval(STR1, nex->p1),
			     ne_seval(STR2, nex->p2)) <= 0);
	    break;

	case ne_sgt:
	    Result = (strcmp(ne_seval(STR1, nex->p1), ne_seval(STR2, nex->p2)) >
		      0);
	    break;

	case ne_sge:
	    Result = (strcmp(ne_seval(STR1, nex->p1),
			     ne_seval(STR2, nex->p2)) >= 0);
	    break;

	case ne_not:
	    Result = ~ne_ieval(nex->p1);
	    break;

	case ne_and:
	    Result = ne_ieval(nex->p1) & ne_ieval(nex->p2);
	    break;

	case ne_or:
	    Result = ne_ieval(nex->p1) | ne_ieval(nex->p2);
	    break;

	case ne_xor:
	    Result = ne_ieval(nex->p1) ^ ne_ieval(nex->p2);
	    break;

	case ne_lsh:
	    Result = ne_ieval(nex->p1) << ne_ieval(nex->p2);
	    /* p2c: Note: Assuming count for NA_ASL is positive */
	    break;

	case ne_rsh:
	    Result = ne_ieval(nex->p1) >> ne_ieval(nex->p2);
	    /* p2c: Note: Assuming count for NA_ASL is negative */
	    /* p2c: Note: Assuming >> is an arithmetic shift */
	    break;

	case ne_lnot:
	    Result = !ne_condeval(nex->p1);
	    break;

	case ne_iand:
	    if (ne_condeval(nex->p1))
		Result = ne_ieval(nex->p2);
	    else
		Result = 0;
	    break;

	case ne_ior:
	    TRY(try6);
		i1 = ne_ieval(nex->p1);
	    RECOVER(try6);
		if (P_escapecode != ne_badescape)
		    _Escape(P_escapecode);
		i1 = 0;
	    ENDTRY(try6);
	    if (i1 == 0)
		Result = ne_ieval(nex->p2);
	    else
		Result = i1;
	    break;

	case ne_icond:
	    if (ne_condeval(nex->p1))
		Result = ne_ieval(nex->p2);
	    else
		Result = ne_ieval(nex->p3);
	    break;

	case ne_round:
	    Result = (long)floor(ne_reval(nex->p1) + 0.5);
	    break;

	case ne_trunc:
	    Result = (long)ne_reval(nex->p1);
	    break;

	case ne_iabs:
	    Result = labs(ne_ieval(nex->p1));
	    break;

	default:
	    _Escape(-9);
	    break;
    }
    return Result;
}


/*
 *---------------------------------------------------------------------
 * ne_reval --
 *---------------------------------------------------------------------
 */

double
ne_reval(ne_nexrec *nex)
{
    double Result, r1;
    na_quadword *saveargarr;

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
		_Escape(ne_badescape);
	    Result = *nex->rp;
	    break;

	case ne_rf:
	    if (nex->fp->subnex)
	    {
		saveargarr = ne_argarray;
		TRY(try7);
		    evalargs(nex);
		    switch ((int)types[(*nex->fp->nexp)->op])
		    {
			case ne_integer:
			    Result = ne_ieval(*nex->fp->nexp);
			    break;

			case ne_real: /*in case of $range off$*/
			    Result = ne_reval(*nex->fp->nexp);
			    break;

			default:
			    P_escapecode = -9;
			    goto _Ltry7;
			    break;
		    }
		    ne_argarray = saveargarr;
		RECOVER2(try7, _Ltry7);
		    ne_argarray = saveargarr;
		    _Escape(P_escapecode);
		ENDTRY(try7);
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
	    Result = ne_reval(nex->p1) + ne_reval(nex->p2);
	    break;

	case ne_rsub:
	    Result = ne_reval(nex->p1) - ne_reval(nex->p2);
	    break;

	case ne_rmul:
	    Result = ne_reval(nex->p1) * ne_reval(nex->p2);
	    break;

	case ne_rdiv:
	    Result = ne_reval(nex->p1) / ne_reval(nex->p2);
	    break;

	case ne_rneg:
	    Result = -ne_reval(nex->p1);
	    break;

	case ne_rpow:
	    Result = ma_ytox(ne_reval(nex->p1), ne_reval(nex->p2));
	    break;

	case ne_itor:
	    Result = ne_ieval(nex->p1);
	    break;

	case ne_ln:
	    Result = log(ne_reval(nex->p1));
	    break;

	case ne_exp:
	    Result = exp(ne_reval(nex->p1));
	    break;

	case ne_rabs:
	    Result = fabs(ne_reval(nex->p1));
	    break;

	case ne_sqrt:
	    Result = sqrt(ne_reval(nex->p1));
	    break;

	case ne_sin:
	    Result = sin(ne_reval(nex->p1));
	    break;

	case ne_cos:
	    Result = cos(ne_reval(nex->p1));
	    break;

	case ne_tan:
	    Result = ma_tan(ne_reval(nex->p1));
	    break;

	case ne_arctan:
	    Result = atan(ne_reval(nex->p1));
	    break;

	case ne_rand:
	    TRY(try8);
		r1 = ne_reval(nex->p1);
	    RECOVER(try8);
		if (P_escapecode != ne_badescape)
		    _Escape(P_escapecode);
		r1 = 0.0;
	    ENDTRY(try8);
	    if (r1 != 0)
		Result = ne_reval(nex->p2);
	    else
		Result = 0.0;
	    break;

	case ne_ror:
	    TRY(try9);
		r1 = ne_reval(nex->p1);
	    RECOVER(try9);
		if (P_escapecode != ne_badescape)
		    _Escape(P_escapecode);
		r1 = 0.0;
	    ENDTRY(try9);
	    if (r1 == 0)
		Result = ne_reval(nex->p2);
	    else
		Result = r1;
	    break;

	case ne_rxor:
	    TRY(try10);
		Result = ne_reval(nex->p1);
	    RECOVER(try10);
		if (P_escapecode != ne_badescape)
		    _Escape(P_escapecode);
		Result = ne_reval(nex->p2);
	    ENDTRY(try10);
	    break;

	case ne_rcond:
	    if (ne_condeval(nex->p1))
		Result = ne_reval(nex->p2);
	    else
		Result = ne_reval(nex->p3);
	    break;

	default:
	    _Escape(-9);
	    break;
    }
    return Result;
}


/*
 *---------------------------------------------------------------------
 * ne_seval --
 *---------------------------------------------------------------------
 */

char *
ne_seval(char *Result, ne_nexrec *nex)
{
    char s1[256];
    na_quadword *saveargarr;
    char STR1[256], STR2[256];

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
		TRY(try11);
		    evalargs(nex);
		    ne_seval(Result, *nex->fp->nexp);
		    ne_argarray = saveargarr;
		RECOVER(try11);
		    ne_argarray = saveargarr;
		    _Escape(P_escapecode);
		ENDTRY(try11);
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
	    sprintf(Result, "%s%s", ne_seval(STR1, nex->p1),
		    ne_seval(STR2, nex->p2));
	    break;

	case ne_sand:
	    TRY(try12);
		ne_seval(s1, nex->p1);
	    RECOVER(try12);
		if (P_escapecode != ne_badescape)
		    _Escape(P_escapecode);
		*s1 = '\0';
	    ENDTRY(try12);
	    if (*s1 != '\0')
		ne_seval(Result, nex->p2);
	    else
		strcpy(Result, "");
	    break;

	case ne_sor:
	    TRY(try13);
		ne_seval(s1, nex->p1);
	    RECOVER(try13);
		if (P_escapecode != ne_badescape)
		    _Escape(P_escapecode);
		*s1 = '\0';
	    ENDTRY(try13);
	    if (*s1 == '\0')
		ne_seval(Result, nex->p2);
	    else
		strcpy(Result, s1);
	    break;

	case ne_scond:
	    if (ne_condeval(nex->p1))
		ne_seval(Result, nex->p2);
	    else
		ne_seval(Result, nex->p3);
	    break;

	default:
	    _Escape(-9);
	    break;
    }
    return Result;
}


/*
 *---------------------------------------------------------------------
 * ne_exprtype --
 *---------------------------------------------------------------------
 */

ne_datatype
ne_exprtype(ne_nexrec *nex)
{
    if (nex == NULL)
	return ne_notype;
    else
	return (types[nex->op]);
}


/*
 *---------------------------------------------------------------------
 * ne_evaluate --
 *---------------------------------------------------------------------
 */

void
ne_evaluate(ne_nexrec *nex, ne_nexrec *res)
{
    char STR1[256];

    TRY(try14);
	switch ((int)types[nex->op])
	{
	    case ne_notype:
		*res = *nex;
		break;

	    case ne_integer:
		res->op = (unsigned)ne_ic;
		res->i = ne_ieval(nex);
		break;

	    case ne_real:
		res->op = (unsigned)ne_rc;
		res->r = ne_reval(nex);
		break;

	    case ne_string:
		res->op = (unsigned)ne_sc;
		res->s = (char *)strdup(ne_seval(STR1, nex));
		break;
	}
    RECOVER(try14);
	if (P_escapecode == -20)
	    _Escape(P_escapecode);
	res->op = (unsigned)ne_error;
	switch (P_escapecode)
	{
	    case -3:
		res->err = (unsigned)ne_undef;
		break;

	    case -5:
		res->err = (unsigned)ne_divzero;
		break;

	    case -7:
		res->err = (unsigned)ne_underflow;
		break;

	    case ne_badescape:
		res->err = (unsigned)ne_badval;
		break;

	    default:
		res->err = (unsigned)ne_overflow;
		break;
	}
    ENDTRY(try14);
}


/*
 *---------------------------------------------------------------------
 * faileval --
 *---------------------------------------------------------------------
 */

static void
faileval(ne_nexrec *nex, ne_desc *desc, long esc)
{
    desc->error = (unsigned)ne_noerror;
    if (nex == NULL || (ne_opkind)nex->op != ne_error)
	_Escape((int)esc);
    desc->error = (unsigned)((ne_errorkind)nex->err);
    switch ((ne_errorkind)nex->err)
    {
	case ne_underflow:
	    _Escape(-7);
	    break;

	case ne_divzero:
	    _Escape(-5);
	    break;

	case ne_strlong:
	    _Escape(-8);
	    break;

	default:
	    _Escape((int)esc);
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * ne_ievaluate --
 *---------------------------------------------------------------------
 */

long
ne_ievaluate(ne_nexrec *nex, ne_desc *desc)
{
    if (integerp(nex))
	return (ne_ieval(nex));
    if (realp(nex))
	return ((long)floor(ne_reval(nex) + 0.5));
    faileval(nex, desc, -4L);
}


/*
 *---------------------------------------------------------------------
 * ne_revaluate --
 *---------------------------------------------------------------------
 */

double
ne_revaluate(ne_nexrec *nex, ne_desc *desc)
{
    if (realp(nex))
	return (ne_reval(nex));
    if (integerp(nex))
	return (ne_ieval(nex));
    faileval(nex, desc, -6L);
}


/*
 *---------------------------------------------------------------------
 * ne_sevaluate --
 *---------------------------------------------------------------------
 */

char *
ne_sevaluate(char *Result, ne_nexrec *nex, ne_desc *desc)
{
    if (stringp(nex))
	return (ne_seval(Result, nex));
    faileval(nex, desc, -8L);
    return Result;
}


/*
 *---------------------------------------------------------------------
 * ne_ievalexpr --
 *---------------------------------------------------------------------
 */

long
ne_ievalexpr(char *ex, ne_desc *desc)
{
    long Result;
    ne_nexrec *nex;
    long esc;

    ne_compile(ex, &nex, desc);
    TRY(try15);
	Result = ne_ievaluate(nex, desc);
	ne_dispose(&nex);
    RECOVER(try15);
	esc = P_escapecode;
	ne_dispose(&nex);
	_Escape((int)esc);
    ENDTRY(try15);
    return Result;
}


/*
 *---------------------------------------------------------------------
 * ne_revalexpr --
 *---------------------------------------------------------------------
 */

double
ne_revalexpr(char *ex, ne_desc *desc)
{
    double Result;
    ne_nexrec *nex;
    long esc;

    ne_compile(ex, &nex, desc);
    TRY(try16);
	Result = ne_revaluate(nex, desc);
	ne_dispose(&nex);
    RECOVER(try16);
	esc = P_escapecode;
	ne_dispose(&nex);
	_Escape((int)esc);
    ENDTRY(try16);
    return Result;
}


/*
 *---------------------------------------------------------------------
 * ne_sevalexpr --
 *---------------------------------------------------------------------
 */

char *
ne_sevalexpr(char *Result, char *ex, ne_desc *desc)
{
    ne_nexrec *nex;
    long esc;

    ne_compile(ex, &nex, desc);
    TRY(try17);
	ne_sevaluate(Result, nex, desc);
	ne_dispose(&nex);
    RECOVER(try17);
	esc = P_escapecode;
	ne_dispose(&nex);
	_Escape((int)esc);
    ENDTRY(try17);
    return Result;
}


/*
 *---------------------------------------------------------------------
 * ne_makeintconst --
 *---------------------------------------------------------------------
 */

void
ne_makeintconst(na_strlist *sym, long i)
{
    sym->kind = ne_kind_intconst;
    sym->value = (na_long)i;
}


/*
 *---------------------------------------------------------------------
 * ne_makesrealconst --
 *---------------------------------------------------------------------
 */

void
ne_makesrealconst(na_strlist *sym, double r)
{
    sym->kind = ne_kind_srealconst;
    sym->value = na_rtosr(r);
}


/*
 *---------------------------------------------------------------------
 * ne_makerealconst --
 *---------------------------------------------------------------------
 */

void
ne_makerealconst(na_strlist *sym, double r)
{
    double *rp;

    sym->kind = ne_kind_realconst;
    rp = (double *)Malloc(sizeof(double));
    *rp = r;
    sym->value = (void *)rp;
}


/*
 *---------------------------------------------------------------------
 * ne_makestrconst --
 *---------------------------------------------------------------------
 */

void
ne_makestrconst(na_strlist *sym, char *s)
{
    sym->kind = ne_kind_strconst;
    *(char **)((char **)(&sym->value)) = (char *)strdup(s);
}


/*
 *---------------------------------------------------------------------
 * ne_makeintvar --
 *---------------------------------------------------------------------
 */

void
ne_makeintvar(na_strlist *sym, long *i)
{
    sym->kind = ne_kind_intptr;
    sym->value = (void *)i;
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
 * ne_makerealxvar --
 *---------------------------------------------------------------------
 */

void
ne_makerealxvar(na_strlist *sym, double *r)
{
    sym->kind = ne_kind_realxptr;
    sym->value = (void *)r;
}


/*
 *---------------------------------------------------------------------
 * ne_makestrvar --
 *---------------------------------------------------------------------
 */

void
ne_makestrvar(na_strlist *sym, char *s)
{
    sym->kind = ne_kind_strvalue;
    sym->value = (void *)s;
}


/*
 *---------------------------------------------------------------------
 * ne_makestrptrvar --
 *---------------------------------------------------------------------
 */

void
ne_makestrptrvar(na_strlist *sym, char **sp)
{
    sym->kind = ne_kind_strptr;
    sym->value = (void *)sp;
}


/*
 *---------------------------------------------------------------------
 * setupfunc --
 *---------------------------------------------------------------------
 */

static void
setupfunc(na_strlist *sym, ne_functionrec **fp, long nargs, ne_datatype *args)
{
    long i;

    /* p2c: Note: No SpecialSizeOf form known for NE_FUNCTIONREC.1 */
    /* p2c: Note: Suspicious mixture of sizes in NA_NEW */
    *fp = (ne_functionrec *)Malloc(sizeof(ne_functionrec) + nargs * 2);
    (*fp)->nargs = nargs;
    for (i = 0; i < nargs; i++)
	(*fp)->ptypes[i] = args[i];
    (*fp)->static_ = false;
    (*fp)->minargs = nargs;
    (*fp)->maxargs = nargs;
    sym->value = (void *)(*fp);
}


/*
 *---------------------------------------------------------------------
 * ne_makeintmfunc --
 *---------------------------------------------------------------------
 */

void
ne_makeintmfunc(na_strlist *sym, long nargs, ne_datatype *args, _PROCEDURE pr)
{
    ne_functionrec *fp;

    sym->kind = ne_kind_intfunc;
    setupfunc(sym, &fp, nargs, args);
    fp->subnex = false;
    fp->ipr = pr;
}


/*
 *---------------------------------------------------------------------
 * ne_makerealmfunc --
 *---------------------------------------------------------------------
 */

void
ne_makerealmfunc(na_strlist *sym, long nargs, ne_datatype *args, _PROCEDURE pr)
{
    ne_functionrec *fp;

    sym->kind = ne_kind_realfunc;
    setupfunc(sym, &fp, nargs, args);
    fp->subnex = false;
    fp->rpr = pr;
}


/*
 *---------------------------------------------------------------------
 * ne_makestrmfunc --
 *---------------------------------------------------------------------
 */

void
ne_makestrmfunc(na_strlist *sym, long nargs, ne_datatype *args, _PROCEDURE pr)
{
    ne_functionrec *fp;

    sym->kind = ne_kind_strfunc;
    setupfunc(sym, &fp, nargs, args);
    fp->subnex = false;
    fp->spr = pr;
}


/*
 *---------------------------------------------------------------------
 * ne_makeintfunc --
 *---------------------------------------------------------------------
 */

void
ne_makeintfunc(na_strlist *sym, ne_datatype t1, ne_datatype t2, ne_datatype t3,
	       _PROCEDURE pr)
{
    ne_datatype args[3];

    args[0] = t1;
    args[1] = t2;
    args[2] = t3;
    ne_makeintmfunc(
	    sym,
	    (long)((t1 != ne_notype) + (t2 != ne_notype) + (t3 != ne_notype)),
	    args, pr);
}


/*
 *---------------------------------------------------------------------
 * ne_makerealfunc --
 *---------------------------------------------------------------------
 */

void
ne_makerealfunc(na_strlist *sym, ne_datatype t1, ne_datatype t2, ne_datatype t3,
		_PROCEDURE pr)
{
    ne_datatype args[3];

    args[0] = t1;
    args[1] = t2;
    args[2] = t3;
    ne_makerealmfunc(
	    sym,
	    (long)((t1 != ne_notype) + (t2 != ne_notype) + (t3 != ne_notype)),
	    args, pr);
}


/*
 *---------------------------------------------------------------------
 * ne_makestrfunc --
 *---------------------------------------------------------------------
 */

void
ne_makestrfunc(na_strlist *sym, ne_datatype t1, ne_datatype t2, ne_datatype t3,
	       _PROCEDURE pr)
{
    ne_datatype args[3];

    args[0] = t1;
    args[1] = t2;
    args[2] = t3;
    ne_makestrmfunc(
	    sym,
	    (long)((t1 != ne_notype) + (t2 != ne_notype) + (t3 != ne_notype)),
	    args, pr);
}


/*
 *---------------------------------------------------------------------
 * ne_makeintsfunc --
 *---------------------------------------------------------------------
 */

void
ne_makeintsfunc(na_strlist *sym, long nargs, ne_datatype *args, ne_nexrec **nex)
{
    ne_functionrec *fp;

    sym->kind = ne_kind_intfunc;
    setupfunc(sym, &fp, nargs, args);
    fp->subnex = true;
    fp->nexp = nex;
}


/*
 *---------------------------------------------------------------------
 * ne_makerealsfunc --
 *---------------------------------------------------------------------
 */

void
ne_makerealsfunc(na_strlist *sym, long nargs, ne_datatype *args,
		 ne_nexrec **nex)
{
    ne_functionrec *fp;

    sym->kind = ne_kind_realfunc;
    setupfunc(sym, &fp, nargs, args);
    fp->subnex = true;
    fp->nexp = nex;
}


/*
 *---------------------------------------------------------------------
 * ne_makestrsfunc --
 *---------------------------------------------------------------------
 */

void
ne_makestrsfunc(na_strlist *sym, long nargs, ne_datatype *args, ne_nexrec **nex)
{
    ne_functionrec *fp;

    sym->kind = ne_kind_strfunc;
    setupfunc(sym, &fp, nargs, args);
    fp->subnex = true;
    fp->nexp = nex;
}


/*
 *---------------------------------------------------------------------
 * ne_makeintarg --
 *---------------------------------------------------------------------
 */

void
ne_makeintarg(na_strlist *sym, long i)
{
    sym->kind = ne_kind_intarg;
    sym->value = (na_long)i;
}


/*
 *---------------------------------------------------------------------
 * ne_makerealarg --
 *---------------------------------------------------------------------
 */

void
ne_makerealarg(na_strlist *sym, long i)
{
    sym->kind = ne_kind_realarg;
    sym->value = (na_long)i;
}


/*
 *---------------------------------------------------------------------
 * ne_makestrarg --
 *---------------------------------------------------------------------
 */

void
ne_makestrarg(na_strlist *sym, long i)
{
    sym->kind = ne_kind_strarg;
    sym->value = (na_long)i;
}


/*
 *---------------------------------------------------------------------
 * ne_setminargs --
 *---------------------------------------------------------------------
 */

void
ne_setminargs(na_strlist *sym, long minargs)
{
    ne_functionrec *fp;

    fp = (ne_functionrec *)sym->value;
    fp->minargs = P_imin2((long)fp->nargs, minargs);
}


/*
 *---------------------------------------------------------------------
 * ne_setmaxargs --
 *---------------------------------------------------------------------
 */

void
ne_setmaxargs(na_strlist *sym, long maxargs)
{
    ne_functionrec *fp;

    fp = (ne_functionrec *)sym->value;
    fp->maxargs = P_imin2(P_imax2((long)fp->nargs, maxargs), (long)ne_maxargs);
}


/*
 *---------------------------------------------------------------------
 * ne_makestaticfunc --
 *---------------------------------------------------------------------
 */

void
ne_makestaticfunc(na_strlist *sym)
{
    ne_functionrec *fp;

    fp = (ne_functionrec *)sym->value;
    fp->static_ = true;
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
	    /* p2c: Note: No SpecialSizeOf form known for NE_FUNCTIONREC.1 */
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
