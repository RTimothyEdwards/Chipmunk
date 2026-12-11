/* Output from p2c, the Pascal-to-C translator */
/* From input file "regex.text" */


/* Regular expression search & replace */


#include <p2c/p2c.h>


#define REGEX_G
#include <p2c/regex.h>


#define checking false

#define quote 1
#define bunch 2
#define close_bunch 3
#define invert 4
#define through 5
#define kleene 6
#define occur 7
#define some 8
#define eol 9
#define all 10
#define alternative 11
#define qnot 12
#define left_paren 13
#define right_paren 14
#define count 15
#define close_count 16
#define continue_ 17
#define star 18
#define begword 19
#define endword 20
#define charsmax 20

#define end_ "\022"
#define quote_ "\001"
#define letter_ "\002"
#define bunch_ "\003"
#define all_ "\004"
#define eol_ "\005"
#define kleene_ "\006"
#define occur_ "\007"
#define some_ "\b"
#define count_ "\t"
#define not_ "\n"
#define alternative_ "\013"
#define lparen_ "\f"
#define rparen_ "\015"
#define nparen_ "\016"
#define begword_ "\017"
#define endword_ "\020"
#define ci_ "\021"


/* Context shared by compile() and its nested helper functions */
struct compile_ctx
{
    char *ex, *rex;
    char chars[256];
    boolean cimode;
    long i, parcnt;
};

static void expr(boolean parenflag, struct compile_ctx *outer);

/*
 *---------------------------------------------------------------------
 * parsebunch --
 *---------------------------------------------------------------------
 */

static char *
parsebunch(char *rval, struct compile_ctx *ctx)
{
    uchar a[32];
    long j;
    char ch;
    boolean inverted, flag;
    char s[256];
    long FORLIM;
    int TEMP;

    inverted = (ctx->ex[ctx->i - 1] == ctx->chars[invert - 1] &&
		ctx->ex[ctx->i - 1] != ' ');
    if (inverted)
	ctx->i++;
    for (j = 0; j <= 255; j++)
    {
	P_clrbits_B(a, j, 0, 3);
	P_putbits_UB(a, j, inverted, 0, 3);
    }
    while (ctx->i <= strlen(ctx->ex) &&
	   ctx->ex[ctx->i - 1] != ctx->chars[close_bunch - 1])
    {
	ch = ctx->ex[ctx->i - 1];
	ctx->i++;
	if (ctx->ex[ctx->i - 1] == ctx->chars[through - 1] &&
	    ctx->ex[ctx->i - 1] != ' ' && ctx->ex[ctx->i] >= ch)
	{
	    FORLIM = ctx->ex[ctx->i];
	    for (j = ch; j <= FORLIM; j++)
	    {
		P_clrbits_B(a, j, 0, 3);
		P_putbits_UB(a, j, (int)(!inverted), 0, 3);
	    }
	    ctx->i += 2;
	}
	else
	{
	    P_clrbits_B(a, ch, 0, 3);
	    P_putbits_UB(a, ch, (int)(!inverted), 0, 3);
	}
    }
    if (ctx->cimode)
    {
	for (j = 'a'; j <= 'z'; j++)
	{
	    TEMP = (P_getbits_UB(a, j - 32, 0, 3) || P_getbits_UB(a, j, 0, 3));
	    P_clrbits_B(a, j - 32, 0, 3);
	    P_putbits_UB(a, j - 32, TEMP, 0, 3);
	    P_clrbits_B(a, j, 0, 3);
	}
    }
    if (ctx->i <= strlen(ctx->ex))
	ctx->i++;
    flag = false;
    *s = '\0';
    for (j = 0; j <= 255; j++)
    {
	if (P_getbits_UB(a, j, 0, 3) != flag)
	{
	    if (flag)
		sprintf(s + strlen(s), "%c", (char)(j - 1));
	    else
		sprintf(s + strlen(s), "%c", (char)j);
	    flag = P_getbits_UB(a, j, 0, 3);
	}
    }
    if (flag)
	strcat(s, "\377");
    sprintf(rval, "%c%s", (char)(strlen(s) / 2), s);
    return rval;
}

/*
 *---------------------------------------------------------------------
 * parsecount --
 *---------------------------------------------------------------------
 */

static char *
parsecount(char *rval, struct compile_ctx *ctx)
{
    long min, max;
    char STR1[2];
    char *STR2;

    min = 0;
    max = 255;
    sprintf(STR1, "%c", ctx->chars[close_count - 1]);
    if (strpos2(ctx->ex, STR1, ctx->i) > 0)
    {
	if (isdigit(ctx->ex[ctx->i - 1]))
	{
	    min = strtol(ctx->ex + ctx->i - 1, &STR2, 10);
	    ctx->i = STR2 - ctx->ex + 1;
	}
	if (ctx->ex[ctx->i - 1] == ctx->chars[continue_ - 1] &&
	    ctx->chars[continue_ - 1] != ' ')
	{
	    ctx->i++;
	    if (isdigit(ctx->ex[ctx->i - 1]))
	    {
		max = strtol(ctx->ex + ctx->i - 1, &STR2, 10);
		ctx->i = STR2 - ctx->ex + 1;
	    }
	}
	else
	    max = min;
	if (ctx->ex[ctx->i - 1] == ctx->chars[close_count - 1])
	    ctx->i++;
    }
    if (max > 255)
	max = 255;
    if (min > max)
	min = max;
    sprintf(rval, "%s%c%c", count_, (char)min, (char)max);
    return rval;
}

/* Context shared by expr() and its nested helper functions */
struct expr_ctx
{
    struct compile_ctx *outer;
};

/* Context shared by term() and its nested helper functions */
struct term_ctx
{
    struct expr_ctx *outer;
};

/*
 *---------------------------------------------------------------------
 * factor --
 *---------------------------------------------------------------------
 */

static void
factor(boolean parenflag, struct term_ctx *ctx)
{
    long save;
    char ch;
    char STR1[256];

    if (ctx->outer->outer->i > strlen(ctx->outer->outer->ex))
	return;
    ch = ctx->outer->outer->ex[ctx->outer->outer->i - 1];
    ctx->outer->outer->i++;
    if (ch == ' ')
    {
	sprintf(ctx->outer->outer->rex + strlen(ctx->outer->outer->rex), "%c",
		ch);
	return;
    }
    if (ch == ctx->outer->outer->chars[quote - 1] && ch != ' ' &&
	ctx->outer->outer->i <= strlen(ctx->outer->outer->ex))
    {
	if (isalpha(ctx->outer->outer->ex[ctx->outer->outer->i - 1]))
	{
	    strcat(ctx->outer->outer->rex, "\002");
	    sprintf(ctx->outer->outer->rex + strlen(ctx->outer->outer->rex),
		    "%c",
		    toupper(ctx->outer->outer->ex[ctx->outer->outer->i - 1]));
	    ctx->outer->outer->i++;
	    return;
	}
	if (isdigit(ctx->outer->outer->ex[ctx->outer->outer->i - 1]))
	{
	    strcat(ctx->outer->outer->rex, "\016");
	    if (ctx->outer->outer->ex[ctx->outer->outer->i - 1] == '0')
		strcat(ctx->outer->outer->rex, "\n");
	    else
		sprintf(ctx->outer->outer->rex + strlen(ctx->outer->outer->rex),
			"%c",
			ctx->outer->outer->ex[ctx->outer->outer->i - 1] - 48);
	    ctx->outer->outer->i++;
	    return;
	}
	if (ctx->outer->outer->ex[ctx->outer->outer->i - 1] < ' ')
	    strcat(ctx->outer->outer->rex, "\001");
	sprintf(ctx->outer->outer->rex + strlen(ctx->outer->outer->rex), "%c",
		ctx->outer->outer->ex[ctx->outer->outer->i - 1]);
	ctx->outer->outer->i++;
	return;
    }
    if (ch == ctx->outer->outer->chars[bunch - 1] &&
	ctx->outer->outer->i <= strlen(ctx->outer->outer->ex) &&
	ctx->outer->outer->chars[close_bunch - 1] != ' ')
    {
	strcat(ctx->outer->outer->rex, "\003");
	strcat(ctx->outer->outer->rex, parsebunch(STR1, ctx->outer->outer));
	return;
    }
    if (ch == ctx->outer->outer->chars[all - 1])
    {
	strcat(ctx->outer->outer->rex, "\004");
	return;
    }
    if (ch == ctx->outer->outer->chars[eol - 1])
    {
	strcat(ctx->outer->outer->rex, "\005");
	return;
    }
    if (ch == ctx->outer->outer->chars[begword - 1])
    {
	strcat(ctx->outer->outer->rex, "\017");
	return;
    }
    if (ch == ctx->outer->outer->chars[endword - 1])
    {
	strcat(ctx->outer->outer->rex, "\020");
	return;
    }
    if (ch == ctx->outer->outer->chars[left_paren - 1] &&
	ctx->outer->outer->chars[right_paren - 1] != ' ')
    {
	ctx->outer->outer->parcnt++;
	if (ctx->outer->outer->parcnt > 10)
	    expr(true, ctx->outer->outer);
	else
	{
	    save = ctx->outer->outer->parcnt;
	    strcat(ctx->outer->outer->rex, "\f");
	    sprintf(ctx->outer->outer->rex + strlen(ctx->outer->outer->rex),
		    "%c", (char)save);
	    expr(true, ctx->outer->outer);
	    strcat(ctx->outer->outer->rex, "\015");
	    sprintf(ctx->outer->outer->rex + strlen(ctx->outer->outer->rex),
		    "%c", (char)save);
	}
	if (ctx->outer->outer->i <= strlen(ctx->outer->outer->ex) &&
	    ctx->outer->outer->ex[ctx->outer->outer->i - 1] ==
		    ctx->outer->outer->chars[right_paren - 1])
	    ctx->outer->outer->i++;
	return;
    }
    if (ch == ctx->outer->outer->chars[kleene - 1] ||
	ch == ctx->outer->outer->chars[star - 1])
    {
	sprintf(ctx->outer->outer->rex + strlen(ctx->outer->outer->rex),
		"%s%s%s", kleene_, all_, end_);
	return;
    }
    if (ch < ' ')
	strcat(ctx->outer->outer->rex, "\001");
    sprintf(ctx->outer->outer->rex + strlen(ctx->outer->outer->rex), "%c", ch);

    /*end of line*/
} /*factor*/

/*
 *---------------------------------------------------------------------
 * term --
 *---------------------------------------------------------------------
 */

static void
term(boolean parenflag, struct expr_ctx *outer)
{
    struct term_ctx ctx;
    long save;
    char ch;
    boolean notflag;
    char STR1[256];
    char STR2[256];

    ctx.outer = outer;
    while (outer->outer->i <= strlen(outer->outer->ex) &&
	   (outer->outer->ex[outer->outer->i - 1] !=
		    outer->outer->chars[alternative - 1] ||
	    outer->outer->ex[outer->outer->i - 1] == ' ') &&
	   (outer->outer->ex[outer->outer->i - 1] !=
		    outer->outer->chars[right_paren - 1] ||
	    !parenflag))
    {
	notflag = false;
	while (outer->outer->i <= strlen(outer->outer->ex) &&
	       outer->outer->ex[outer->outer->i - 1] ==
		       outer->outer->chars[qnot - 1] &&
	       outer->outer->ex[outer->outer->i - 1] != ' ')
	{
	    notflag = !notflag;
	    outer->outer->i++;
	}
	if (outer->outer->i > strlen(outer->outer->ex))
	{
	    notflag = !notflag;
	    outer->outer->i--;
	}
	if (notflag)
	    strcat(outer->outer->rex, "\n");
	save = strlen(outer->outer->rex) + 1;
	factor(parenflag, &ctx);
	while (outer->outer->i <= strlen(outer->outer->ex) &&
	       outer->outer->ex[outer->outer->i - 1] != ' ' &&
	       (outer->outer->ex[outer->outer->i - 1] ==
			outer->outer->chars[kleene - 1] ||
		outer->outer->ex[outer->outer->i - 1] ==
			outer->outer->chars[occur - 1] ||
		outer->outer->ex[outer->outer->i - 1] ==
			outer->outer->chars[some - 1] ||
		outer->outer->ex[outer->outer->i - 1] ==
			outer->outer->chars[count - 1]))
	{
	    ch = outer->outer->ex[outer->outer->i - 1];
	    outer->outer->i++;
	    if (ch == outer->outer->chars[kleene - 1])
	    {
		sprintf(STR1, "%s%s", kleene_, outer->outer->rex + save - 1);
		strcpy(outer->outer->rex + save - 1, STR1);
	    }
	    else if (ch == outer->outer->chars[occur - 1])
	    {
		sprintf(STR1, "%s%s", occur_, outer->outer->rex + save - 1);
		strcpy(outer->outer->rex + save - 1, STR1);
	    }
	    else if (ch == outer->outer->chars[some - 1])
	    {
		sprintf(STR1, "%s%s", some_, outer->outer->rex + save - 1);
		strcpy(outer->outer->rex + save - 1, STR1);
	    }
	    else
	    {
		sprintf(STR1, "%s%s", parsecount(STR2, outer->outer),
			outer->outer->rex + save - 1);
		strcpy(outer->outer->rex + save - 1, STR1);
	    }
	    strcat(outer->outer->rex, "\022");
	}
	if (notflag)
	    strcat(outer->outer->rex, "\022");
    }

    /*count*/
} /*term*/

/*
 *---------------------------------------------------------------------
 * expr --
 *---------------------------------------------------------------------
 */

static void
expr(boolean parenflag, struct compile_ctx *outer)
{
    struct expr_ctx ctx;
    long save;
    char STR1[256];

    ctx.outer = outer;
    save = strlen(outer->rex) + 1;
    term(parenflag, &ctx);
    if (outer->i > strlen(outer->ex) ||
	outer->ex[outer->i - 1] != outer->chars[alternative - 1] ||
	outer->ex[outer->i - 1] == ' ')
	return;
    sprintf(STR1, "%s%s", alternative_, outer->rex + save - 1);
    strcpy(outer->rex + save - 1, STR1);
    strcat(outer->rex, "\022");
    while (outer->i <= strlen(outer->ex) &&
	   outer->ex[outer->i - 1] == outer->chars[alternative - 1])
    {
	outer->i++;
	strcat(outer->rex, "\013");
	term(parenflag, &ctx);
	strcat(outer->rex, "\022");
    }
} /*expr*/


/*
 *---------------------------------------------------------------------
 * compile --
 *---------------------------------------------------------------------
 */

static void
compile(char *ex_, char *rex_, char *chars_, boolean cimode_)
{
    struct compile_ctx ctx;

    ctx.ex = ex_;
    ctx.rex = rex_;
    strcpy(ctx.chars, chars_);
    ctx.cimode = cimode_;
    if (*ctx.chars == '\0')
	strcpy(ctx.chars, re_defchars);
    while (strlen(ctx.chars) < charsmax)
	strcat(ctx.chars, " ");
    ctx.parcnt = 0;
    if (ctx.cimode)
	strcpy(ctx.rex, ci_);
    else
	*ctx.rex = '\0';
    ctx.i = 1;
    expr(false, &ctx);
    strcat(ctx.rex, end_);
}


/*
 *---------------------------------------------------------------------
 * re_compile --
 *---------------------------------------------------------------------
 */

void
re_compile(char *ex_, char *rex, char *chars)
{
    char ex[256];

    strcpy(ex, ex_);
    compile(ex, rex, chars, false);
}


/*
 *---------------------------------------------------------------------
 * re_cicompile --
 *---------------------------------------------------------------------
 */

void
re_cicompile(char *ex_, char *rex, char *chars)
{
    char ex[256];

    strcpy(ex, ex_);
    compile(ex, rex, chars, true);
}


/*
 *---------------------------------------------------------------------
 * charconv --
 *---------------------------------------------------------------------
 */

static char *
charconv(char *rval, char ch)
{
    if (ch > ' ' && (ch & (~127)) == 0)
    {
	sprintf(rval, "%c", ch);
	return rval;
    }
    else if (ch == ' ')
	return strcpy(rval, "sp");
    else
    {
	sprintf(rval, "#%d", ch);
	return rval;
    }
}


/*
 *---------------------------------------------------------------------
 * re_dump --
 *---------------------------------------------------------------------
 */

void
re_dump(char *rex)
{
    long i, n;
    char STR2[256], STR3[256];

    if (*rex == '\0')
	printf("<null>");
    i = 1;
    while (i <= strlen(rex))
    {
	if (i != 1)
	    putchar(' ');
	if (rex[i - 1] > ' ')
	    putchar(rex[i - 1]);
	else if (rex[i - 1] == ' ')
	    printf("sp");
	else
	{
	    putchar('<');
	    switch (rex[i - 1])
	    {
		case '\022':
		    printf("end");
		    break;

		case '\001':
		    i++;
		    printf("quote %s", charconv(STR2, rex[i - 1]));
		    break;

		case '\002':
		    printf("letter");
		    break;

		case '\003':
		    printf("bunch");
		    i++;
		    n = rex[i - 1];
		    while (n > 0)
		    {
			printf(" %s-%s", charconv(STR2, rex[i]),
			       charconv(STR3, rex[i + 1]));
			i += 2;
			n--;
		    }
		    break;

		case '\004':
		    printf("all");
		    break;

		case '\005':
		    printf("eol");
		    break;

		case '\017':
		    printf("begword");
		    break;

		case '\020':
		    printf("endword");
		    break;

		case '\006':
		    printf("kleene");
		    break;

		case '\007':
		    printf("occur");
		    break;

		case '\b':
		    printf("some");
		    break;

		case '\t':
		    printf("count %d:%d", rex[i], rex[i + 1]);
		    i += 2;
		    break;

		case '\n':
		    printf("not");
		    break;

		case '\013':
		    printf("alt");
		    break;

		case '\f':
		case '\015':
		case '\016':
		    switch (rex[i - 1])
		    {
			case '\f':
			    printf("lparen ");
			    break;

			case '\015':
			    printf("rparen ");
			    break;

			case '\016':
			    printf("nparen ");
			    break;
		    }
		    printf("%d", rex[i]);
		    i++;
		    break;

		case '\021':
		    printf("ci");
		    break;
	    }
	    putchar('>');
	}
	i++;
    }
}


/* Context shared by compare() and its nested helper functions */
struct compare_ctx
{
    char *s, *rex, *rpl;
    long *p, i, savep, countleft, countright;
    long par[2][10];
    boolean parflag, cimode;
    char matchchar;
};

static boolean comp(struct compare_ctx *outer);


/*
 *---------------------------------------------------------------------
 * skiprex --
 *---------------------------------------------------------------------
 */

static void
skiprex(char *rex, struct compare_ctx *ctx)
{
    char STR1[256];

    while (strcmp((sprintf(STR1, "%c", rex[ctx->i - 1]), STR1), end_))
    {
	switch (rex[ctx->i - 1])
	{
	    case '\006':
	    case '\007':
	    case '\b':
	    case '\n':
	    case '\013':
		ctx->i++;
		skiprex(rex, ctx);
		break;

	    case '\t':
		ctx->i += 3;
		skiprex(rex, ctx);
		break;

	    case '\001':
	    case '\f':
	    case '\015':
	    case '\016':
		ctx->i += 2;
		break;

	    case '\003':
		ctx->i += rex[ctx->i] * 2 + 2;
		break;

	    default:
		ctx->i++;
		break;
	}
    }
    ctx->i++;
}

/* Context shared by comp() and its nested helper functions */
struct comp_ctx
{
    struct compare_ctx *outer;
    boolean wrong;
    long tempright;
};

/* Context shared by count__() and its nested helper functions */
struct count___ctx
{
    struct comp_ctx *outer;
    long min, max, i1;
    boolean flag;
};

/*
 *---------------------------------------------------------------------
 * subcount --
 *---------------------------------------------------------------------
 */

static boolean
subcount(long num, struct count___ctx *ctx)
{
    long savep, savei;

    savep = *ctx->outer->outer->p;
    savei = ctx->outer->outer->i;
    ctx->outer->outer->i = ctx->i1;
    if (num < ctx->max && comp(ctx->outer->outer))
    {
	ctx->outer->outer->i++;
	if (subcount(num + 1, ctx))
	{
	    ctx->outer->tempright = *ctx->outer->outer->p;
	    ctx->flag = (num + 1 < ctx->min || !comp(ctx->outer->outer));
	}
	else
	    ctx->flag = false;
    }
    else
	ctx->flag = true;
    if (ctx->flag)
    {
	*ctx->outer->outer->p = savep;
	ctx->outer->outer->i = savei;
    }
    return ctx->flag;
} /*subcount*/

/*
 *---------------------------------------------------------------------
 * count__ --
 *---------------------------------------------------------------------
 */

static void
count__(long min_, long max_, struct comp_ctx *outer)
{
    struct count___ctx ctx;

    ctx.outer = outer;
    ctx.min = min_;
    ctx.max = max_;
    outer->outer->countleft = *outer->outer->p;
    outer->tempright = -1;
    ctx.i1 = outer->outer->i;
    outer->wrong = subcount(0L, &ctx);
    if (outer->wrong && ctx.min == 0)
    {
	skiprex(outer->outer->rex, outer->outer);
	outer->tempright = *outer->outer->p;
	outer->wrong = !comp(outer->outer);
    }
    if (!outer->wrong)
	outer->outer->countright = outer->tempright;
} /*count*/

/*
 *---------------------------------------------------------------------
 * comp --
 *---------------------------------------------------------------------
 */

static boolean
comp(struct compare_ctx *outer)
{
    struct comp_ctx ctx;
    boolean flag;
    char ch, ch1;
    long j, n, savei, savep;
    char STR1[256], STR2[256];
    char STR3[256], STR4[256];

    ctx.outer = outer;
    /*      write('Comp "', strsub(s,p,999), '" against "'); re_dump(strsub(rex,i,999)); writeln('"'); {****/
    ctx.wrong = false;
    savei = outer->i;
    savep = *outer->p;
    while (strcmp((sprintf(STR1, "%c", outer->rex[outer->i - 1]), STR1),
		  end_) &&
	   !ctx.wrong)
    {
	ch = outer->rex[outer->i - 1];
	outer->i++;
	if (ch >= ' ')
	{
	    if (*outer->p > strlen(outer->s))
	    {
		ctx.wrong = true;
		break;
	    }
	    if (outer->cimode)
		ctx.wrong = (toupper(outer->s[*outer->p - 1]) != toupper(ch));
	    else
		ctx.wrong = (outer->s[*outer->p - 1] != ch);
	    (*outer->p)++;
	    continue;
	}
	switch (ch)
	{
	    case '\001':
		ch = outer->rex[outer->i - 1];
		outer->i++;
		if (*outer->p > strlen(outer->s))
		    ctx.wrong = true;
		else
		{
		    ctx.wrong = (outer->s[*outer->p - 1] != ch);
		    (*outer->p)++;
		}
		break;

	    case '\002':
		ch = outer->rex[outer->i - 1];
		outer->i++;
		if (*outer->p > strlen(outer->s))
		    ctx.wrong = true;
		else
		{
		    ctx.wrong = (toupper(outer->s[*outer->p - 1]) != ch);
		    (*outer->p)++;
		}
		break;

	    case '\003':
		n = outer->rex[outer->i - 1];
		outer->i++;
		if (*outer->p > strlen(outer->s))
		    ctx.wrong = true;
		else
		{
		    if (outer->cimode)
			ch1 = toupper(outer->s[*outer->p - 1]);
		    else
			ch1 = outer->s[*outer->p - 1];
		    while (n > 0 && ch1 > outer->rex[outer->i])
		    {
			outer->i += 2;
			n--;
		    }
		    if (n == 0 || ch1 < outer->rex[outer->i - 1])
			ctx.wrong = true;
		    else
			(*outer->p)++;
		}
		outer->i += n + n;
		break;

	    case '\004':
		if (*outer->p > strlen(outer->s))
		    ctx.wrong = true;
		else
		{
		    outer->matchchar = outer->s[*outer->p - 1];
		    (*outer->p)++;
		}
		break;

	    case '\005':
		if (*outer->p != 1 && *outer->p != strlen(outer->s) + 1)
		    ctx.wrong = true;
		break;

	    case '\017':
		if ((*outer->p != 1 && (outer->s[*outer->p - 2] == '_' ||
					isalnum(outer->s[*outer->p - 2]))) ||
		    (*outer->p <= strlen(outer->s) &&
		     !(outer->s[*outer->p - 1] == '_' ||
		       isalnum(outer->s[*outer->p - 1]))))
		    ctx.wrong = true;
		break;

	    case '\020':
		if (*outer->p <= strlen(outer->s) &&
		    (outer->s[*outer->p - 1] == '_' ||
		     isalnum(outer->s[*outer->p - 1])))
		    ctx.wrong = true;
		break;

	    case '\006':
		count__(0L, 255L, &ctx);
		break;

	    case '\007':
		count__(0L, 1L, &ctx);
		break;

	    case '\b':
		count__(1L, 255L, &ctx);
		break;

	    case '\t':
		outer->i += 2;
		count__((long)outer->rex[outer->i - 3],
			(long)outer->rex[outer->i - 2], &ctx);
		break;

	    case '\n':
		ctx.wrong = comp(outer);
		if (!ctx.wrong)
		    skiprex(outer->rex, outer);
		break;

	    case '\013':
		flag = false;
		outer->i--;
		while (!strcmp(
			(sprintf(STR2, "%c", outer->rex[outer->i - 1]), STR2),
			alternative_))
		{
		    outer->i++;
		    if (!flag)
			flag = comp(outer);
		    skiprex(outer->rex, outer);
		}
		ctx.wrong = !flag;
		break;

	    case '\f':
		if (!outer->parflag)
		{
		    for (j = 0; j <= 9; j++)
		    {
			outer->par[0][j] = -1;
			outer->par[1][j] = -1;
		    }
		    outer->parflag = true;
		}
		n = outer->rex[outer->i - 1];
		outer->i++;
		outer->par[0][n - 1] = *outer->p;
		break;

	    case '\015':
		n = outer->rex[outer->i - 1];
		outer->i++;
		outer->par[1][n - 1] = *outer->p;
		break;

	    case '\016':
		n = outer->rex[outer->i - 1];
		outer->i++;
		if (outer->parflag && outer->par[1][n - 1] != -1)
		{
		    j = outer->par[1][n - 1] - outer->par[0][n - 1];
		    if (j + *outer->p - 1 <= strlen(outer->s))
		    {
			sprintf(STR3, "%.*s", (int)j, outer->s + *outer->p - 1);
			sprintf(STR4, "%.*s", (int)j,
				outer->s + outer->par[0][n - 1] - 1);
			ctx.wrong = (strcmp(STR3, STR4) != 0);
			*outer->p += j;
		    }
		    else
			ctx.wrong = true;
		}
		else
		    ctx.wrong = true;
		break;

	    case '\021':
		outer->cimode = true;
		break;
	}
    }
    if (ctx.wrong)
    {
	outer->i = savei;
	*outer->p = savep;
    }
    return (!ctx.wrong);
} /*comp*/

/* Context shared by replace() and its nested helper functions */
struct replace_ctx
{
    struct compare_ctx *outer;
    char temps[256];
    long notnum;
};

/*
 *---------------------------------------------------------------------
 * getrepl --
 *---------------------------------------------------------------------
 */

static void
getrepl(struct replace_ctx *ctx)
{
    char ch;
    long j, n;
    char STR1[256], STR2[256], STR3[256];
    char FORLIM;

    while (strcmp(
	    (sprintf(STR1, "%c", ctx->outer->rpl[ctx->outer->i - 1]), STR1),
	    end_))
    {
	ch = ctx->outer->rpl[ctx->outer->i - 1];
	ctx->outer->i++;
	if (ch >= ' ')
	{
	    sprintf(ctx->temps + strlen(ctx->temps), "%c", ch);
	    continue;
	}
	switch (ch)
	{
	    case '\001':
	    case '\002':
		sprintf(ctx->temps + strlen(ctx->temps), "%c",
			ctx->outer->rpl[ctx->outer->i - 1]);
		ctx->outer->i++;
		break;

	    case '\003':
		n = ctx->outer->rpl[ctx->outer->i - 1];
		ctx->outer->i++;
		while (n > 0)
		{
		    FORLIM = ctx->outer->rpl[ctx->outer->i];
		    for (ch = ctx->outer->rpl[ctx->outer->i - 1]; ch <= FORLIM;
			 ch++)
			sprintf(ctx->temps + strlen(ctx->temps), "%c", ch);
		    ctx->outer->i += 2;
		    n--;
		}
		break;

	    case '\004':
		sprintf(ctx->temps + strlen(ctx->temps), "%c",
			ctx->outer->matchchar);
		break;

	    case '\005':
	    case '\017':
	    case '\020':
	    case '\021':
		/* blank case */
		break;

	    case '\006':
	    case '\007':
	    case '\b':
		skiprex(ctx->outer->rpl, ctx->outer);
		if (ctx->outer->countright > 0)
		    sprintf(ctx->temps + strlen(ctx->temps), "%.*s",
			    (int)(ctx->outer->countright -
				  ctx->outer->countleft),
			    ctx->outer->s + ctx->outer->countleft - 1);
		break;

	    case '\t':
		n = ctx->outer->rpl[ctx->outer->i - 1];
		j = ctx->outer->i + 2;
		do
		{
		    ctx->outer->i = j;
		    getrepl(ctx);
		    n--;
		} while (n > 0);
		ctx->outer->i++;
		break;

	    case '\n':
		sprintf(STR3, "%c", ctx->outer->rpl[ctx->outer->i - 1]);
		if (!strcmp(STR3, nparen_) &&
		    !strcmp((sprintf(STR2, "%c",
				     ctx->outer->rpl[ctx->outer->i + 1]),
			     STR2),
			    end_))
		    ctx->notnum = ctx->outer->rpl[ctx->outer->i];
		skiprex(ctx->outer->rpl, ctx->outer);
		break;

	    case '\f':
	    case '\015':
		ctx->outer->i++;
		break;

	    case '\016':
		n = ctx->outer->rpl[ctx->outer->i - 1];
		ctx->outer->i++;
		if (ctx->outer->parflag && ctx->outer->par[1][n - 1] != -1)
		    sprintf(ctx->temps + strlen(ctx->temps), "%.*s",
			    (int)(ctx->outer->par[1][n - 1] -
				  ctx->outer->par[0][n - 1]),
			    ctx->outer->s + ctx->outer->par[0][n - 1] - 1);
		break;

	    case '\013':
		break;
		/* process up to end_, ignore other alternatives */
	}
    }
} /*getrepl*/


/*
 *---------------------------------------------------------------------
 * replace --
 *---------------------------------------------------------------------
 */

static void
replace(struct compare_ctx *outer)
{
    struct replace_ctx ctx;
    char STR1[256];
    char STR2[256];

    ctx.outer = outer;
    outer->i = 1;
    *ctx.temps = '\0';
    ctx.notnum = 0;
    getrepl(&ctx);
    if (ctx.notnum > 0 && outer->parflag && outer->par[1][ctx.notnum - 1] != -1)
    {
	sprintf(ctx.temps, "%s%s",
		strpart(STR1, outer->s, (int)outer->savep,
			(int)(outer->par[0][ctx.notnum - 1] - 1)),
		strcpy(STR2, ctx.temps));
	strcat(ctx.temps,
	       strpart(STR1, outer->s, (int)outer->par[1][ctx.notnum - 1],
		       (int)(*outer->p - 1)));
    }
    strcpy(outer->s + outer->savep - 1, outer->s + *outer->p - 1);
    sprintf(STR2, "%s%s", ctx.temps, outer->s + outer->savep - 1);
    strcpy(outer->s + outer->savep - 1, STR2);
    *outer->p = outer->savep + strlen(ctx.temps);
} /*replace*/


/*
 *---------------------------------------------------------------------
 * compare --
 *---------------------------------------------------------------------
 */

static void
compare(char *s_, char *rex_, char *rpl_, long *p_, boolean *found)
{
    struct compare_ctx ctx;

    ctx.s = s_;
    ctx.rex = rex_;
    ctx.rpl = rpl_;
    ctx.p = p_;
    ctx.i = 1;
    ctx.parflag = false;
    ctx.cimode = false;
    if (*ctx.rex == '\0')
    {
	*found = false;
	return;
    }
    if (*ctx.rpl == '\0')
    {
	*found = comp(&ctx);
	return;
    }
    ctx.countright = -1;
    ctx.matchchar = ' ';
    ctx.savep = *ctx.p;
    *found = comp(&ctx);
    if (*found)
	replace(&ctx);
} /*compare*/


/*
 *---------------------------------------------------------------------
 * re_search --
 *---------------------------------------------------------------------
 */

void
re_search(char *s, char *rex, long *pos, long *last, long dir)
{
    boolean found, fast, vfast;
    char rpl[2];

    found = false;
    fast = (rex[0] >= ' ');
    vfast = (fast && dir == 1);
    rpl[0] = '\0';
    while (!found && *pos <= strlen(s) && *pos >= 1)
    {
	*last = *pos;
	if (!fast || s[*pos - 1] == rex[0])
	{
	    compare(s, rex, rpl, last, &found);
	    if (*last == *pos) /*don't match null strings in search*/
		found = false;
	}
	if (found)
	    break;
	if (vfast)
	    *pos = strposc(s, rex[0], *pos + 1);
	else
	    *pos += dir;
    }
    if (!found)
    {
	*pos = 0;
	*last = 0;
    }
    else
	(*last)--;
}


/*
 *---------------------------------------------------------------------
 * re_compare --
 *---------------------------------------------------------------------
 */

boolean
re_compare(char *s, char *rex)
{
    long p;
    boolean found;
    char rpl[2];

    p = 1;
    rpl[0] = '\0';
    compare(s, rex, rpl, &p, &found);
    return (found && p == strlen(s) + 1);
}


/*
 *---------------------------------------------------------------------
 * re_replace --
 *---------------------------------------------------------------------
 */

void
re_replace(char *s, char *rex, char *rpl, long *pos, long *last)
{
    boolean found;

    *last = *pos;
    compare(s, rex, rpl, last, &found);
    if (!found)
    {
	*pos = 0;
	*last = 0;
    }
    else
	(*last)--;
}


/*
 *---------------------------------------------------------------------
 * re_matchstr --
 *---------------------------------------------------------------------
 */

boolean
re_matchstr(char *s_, char *pat)
{
    char s[256], rex[256];

    strcpy(s, s_);
    re_compile(pat, rex, "");
    return (re_compare(s, rex));
}


/*
 *---------------------------------------------------------------------
 * re_matchsubstr --
 *---------------------------------------------------------------------
 */

boolean
re_matchsubstr(char *s_, char *pat, long start, long *last)
{
    char s[256], rex[256], rpl[256];

    strcpy(s, s_);
    re_compile(pat, rex, "");
    *rpl = '\0';
    re_replace(s, rex, rpl, &start, last);
    return (*last > 0);
}


/*
 *---------------------------------------------------------------------
 * re_grepl --
 *---------------------------------------------------------------------
 */

void
re_grepl(char *s, char *pat, char *rpl)
{
    char srex[256], rrex[256];
    long pos, last;

    pos = 1;
    re_compile(pat, srex, "");
    re_compile(rpl, rrex, "");
    do
    {
	re_search(s, srex, &pos, &last, 1L);
	if (pos > 0)
	{
	    re_replace(s, srex, rrex, &pos, &last);
	    pos = last + 1;
	}
    } while (pos != 0);
}


/* End. */
