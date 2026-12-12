/* Output from p2c, the Pascal-to-C translator */
/* From input file "regex.text" */


/* Regular expression search & replace */


#include <p2c/p2c.h>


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
	    for (j = ch; j <= ctx->ex[ctx->i]; j++)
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
    char text[2];
    char *end;

    min = 0;
    max = 255;
    sprintf(text, "%c", ctx->chars[close_count - 1]);
    if (strpos2(ctx->ex, text, ctx->i) > 0)
    {
	if (isdigit(ctx->ex[ctx->i - 1]))
	{
	    min = strtol(ctx->ex + ctx->i - 1, &end, 10);
	    ctx->i = end - ctx->ex + 1;
	}
	if (ctx->ex[ctx->i - 1] == ctx->chars[continue_ - 1] &&
	    ctx->chars[continue_ - 1] != ' ')
	{
	    ctx->i++;
	    if (isdigit(ctx->ex[ctx->i - 1]))
	    {
		max = strtol(ctx->ex + ctx->i - 1, &end, 10);
		ctx->i = end - ctx->ex + 1;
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

/*
 *---------------------------------------------------------------------
 * factor --
 *---------------------------------------------------------------------
 */

static void
factor(boolean parenflag, struct compile_ctx *ctx)
{
    long save;
    char ch;
    char text[256];

    if (ctx->i > strlen(ctx->ex))
	return;
    ch = ctx->ex[ctx->i - 1];
    ctx->i++;
    if (ch == ' ')
    {
	sprintf(ctx->rex + strlen(ctx->rex), "%c", ch);
	return;
    }
    if (ch == ctx->chars[quote - 1] && ch != ' ' && ctx->i <= strlen(ctx->ex))
    {
	if (isalpha(ctx->ex[ctx->i - 1]))
	{
	    strcat(ctx->rex, "\002");
	    sprintf(ctx->rex + strlen(ctx->rex), "%c",
		    toupper(ctx->ex[ctx->i - 1]));
	    ctx->i++;
	    return;
	}
	if (isdigit(ctx->ex[ctx->i - 1]))
	{
	    strcat(ctx->rex, "\016");
	    if (ctx->ex[ctx->i - 1] == '0')
		strcat(ctx->rex, "\n");
	    else
		sprintf(ctx->rex + strlen(ctx->rex), "%c",
			ctx->ex[ctx->i - 1] - 48);
	    ctx->i++;
	    return;
	}
	if (ctx->ex[ctx->i - 1] < ' ')
	    strcat(ctx->rex, "\001");
	sprintf(ctx->rex + strlen(ctx->rex), "%c", ctx->ex[ctx->i - 1]);
	ctx->i++;
	return;
    }
    if (ch == ctx->chars[bunch - 1] && ctx->i <= strlen(ctx->ex) &&
	ctx->chars[close_bunch - 1] != ' ')
    {
	strcat(ctx->rex, "\003");
	strcat(ctx->rex, parsebunch(text, ctx));
	return;
    }
    if (ch == ctx->chars[all - 1])
    {
	strcat(ctx->rex, "\004");
	return;
    }
    if (ch == ctx->chars[eol - 1])
    {
	strcat(ctx->rex, "\005");
	return;
    }
    if (ch == ctx->chars[begword - 1])
    {
	strcat(ctx->rex, "\017");
	return;
    }
    if (ch == ctx->chars[endword - 1])
    {
	strcat(ctx->rex, "\020");
	return;
    }
    if (ch == ctx->chars[left_paren - 1] && ctx->chars[right_paren - 1] != ' ')
    {
	ctx->parcnt++;
	if (ctx->parcnt > 10)
	    expr(true, ctx);
	else
	{
	    save = ctx->parcnt;
	    strcat(ctx->rex, "\f");
	    sprintf(ctx->rex + strlen(ctx->rex), "%c", (char)save);
	    expr(true, ctx);
	    strcat(ctx->rex, "\015");
	    sprintf(ctx->rex + strlen(ctx->rex), "%c", (char)save);
	}
	if (ctx->i <= strlen(ctx->ex) &&
	    ctx->ex[ctx->i - 1] == ctx->chars[right_paren - 1])
	    ctx->i++;
	return;
    }
    if (ch == ctx->chars[kleene - 1] || ch == ctx->chars[star - 1])
    {
	sprintf(ctx->rex + strlen(ctx->rex), "%s%s%s", kleene_, all_, end_);
	return;
    }
    if (ch < ' ')
	strcat(ctx->rex, "\001");
    sprintf(ctx->rex + strlen(ctx->rex), "%c", ch);

    /*end of line*/
} /*factor*/

/*
 *---------------------------------------------------------------------
 * term --
 *---------------------------------------------------------------------
 */

static void
term(boolean parenflag, struct compile_ctx *outer)
{
    long save;
    char ch;
    boolean notflag;
    char text[256];
    char text2[256];

    while (outer->i <= strlen(outer->ex) &&
	   (outer->ex[outer->i - 1] != outer->chars[alternative - 1] ||
	    outer->ex[outer->i - 1] == ' ') &&
	   (outer->ex[outer->i - 1] != outer->chars[right_paren - 1] ||
	    !parenflag))
    {
	notflag = false;
	while (outer->i <= strlen(outer->ex) &&
	       outer->ex[outer->i - 1] == outer->chars[qnot - 1] &&
	       outer->ex[outer->i - 1] != ' ')
	{
	    notflag = !notflag;
	    outer->i++;
	}
	if (outer->i > strlen(outer->ex))
	{
	    notflag = !notflag;
	    outer->i--;
	}
	if (notflag)
	    strcat(outer->rex, "\n");
	save = strlen(outer->rex) + 1;
	factor(parenflag, outer);
	while (outer->i <= strlen(outer->ex) &&
	       outer->ex[outer->i - 1] != ' ' &&
	       (outer->ex[outer->i - 1] == outer->chars[kleene - 1] ||
		outer->ex[outer->i - 1] == outer->chars[occur - 1] ||
		outer->ex[outer->i - 1] == outer->chars[some - 1] ||
		outer->ex[outer->i - 1] == outer->chars[count - 1]))
	{
	    ch = outer->ex[outer->i - 1];
	    outer->i++;
	    if (ch == outer->chars[kleene - 1])
	    {
		sprintf(text, "%s%s", kleene_, outer->rex + save - 1);
		strcpy(outer->rex + save - 1, text);
	    }
	    else if (ch == outer->chars[occur - 1])
	    {
		sprintf(text, "%s%s", occur_, outer->rex + save - 1);
		strcpy(outer->rex + save - 1, text);
	    }
	    else if (ch == outer->chars[some - 1])
	    {
		sprintf(text, "%s%s", some_, outer->rex + save - 1);
		strcpy(outer->rex + save - 1, text);
	    }
	    else
	    {
		sprintf(text, "%s%s", parsecount(text2, outer),
			outer->rex + save - 1);
		strcpy(outer->rex + save - 1, text);
	    }
	    strcat(outer->rex, "\022");
	}
	if (notflag)
	    strcat(outer->rex, "\022");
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
    long save;
    char text[256];

    save = strlen(outer->rex) + 1;
    term(parenflag, outer);
    if (outer->i > strlen(outer->ex) ||
	outer->ex[outer->i - 1] != outer->chars[alternative - 1] ||
	outer->ex[outer->i - 1] == ' ')
	return;
    sprintf(text, "%s%s", alternative_, outer->rex + save - 1);
    strcpy(outer->rex + save - 1, text);
    strcat(outer->rex, "\022");
    while (outer->i <= strlen(outer->ex) &&
	   outer->ex[outer->i - 1] == outer->chars[alternative - 1])
    {
	outer->i++;
	strcat(outer->rex, "\013");
	term(parenflag, outer);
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
    char text[256];

    while (strcmp((sprintf(text, "%c", rex[ctx->i - 1]), text), end_))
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
    struct compare_ctx *cmp = ctx->outer->outer;
    long savep, savei;

    savep = *cmp->p;
    savei = cmp->i;
    cmp->i = ctx->i1;
    if (num < ctx->max && comp(cmp))
    {
	cmp->i++;
	if (subcount(num + 1, ctx))
	{
	    ctx->outer->tempright = *cmp->p;
	    ctx->flag = (num + 1 < ctx->min || !comp(cmp));
	}
	else
	    ctx->flag = false;
    }
    else
	ctx->flag = true;
    if (ctx->flag)
    {
	*cmp->p = savep;
	cmp->i = savei;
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
    struct compare_ctx *cmp = outer->outer;
    struct count___ctx ctx;

    ctx.outer = outer;
    ctx.min = min_;
    ctx.max = max_;
    cmp->countleft = *cmp->p;
    outer->tempright = -1;
    ctx.i1 = cmp->i;
    outer->wrong = subcount(0L, &ctx);
    if (outer->wrong && ctx.min == 0)
    {
	skiprex(cmp->rex, cmp);
	outer->tempright = *cmp->p;
	outer->wrong = !comp(cmp);
    }
    if (!outer->wrong)
	cmp->countright = outer->tempright;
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
    char text[256], text2[256];
    char text3[256], text4[256];

    ctx.outer = outer;
    /*      write('Comp "', strsub(s,p,999), '" against "'); re_dump(strsub(rex,i,999)); writeln('"'); {****/
    ctx.wrong = false;
    savei = outer->i;
    savep = *outer->p;
    while (strcmp((sprintf(text, "%c", outer->rex[outer->i - 1]), text),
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
			(sprintf(text2, "%c", outer->rex[outer->i - 1]), text2),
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
			sprintf(text3, "%.*s", (int)j,
				outer->s + *outer->p - 1);
			sprintf(text4, "%.*s", (int)j,
				outer->s + outer->par[0][n - 1] - 1);
			ctx.wrong = (strcmp(text3, text4) != 0);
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

/*
 *---------------------------------------------------------------------
 * getrepl --
 *---------------------------------------------------------------------
 */

static void
getrepl(struct compare_ctx *ctx, char *temps, long *notnum)
{
    char ch;
    long j, n;
    char text[256], text2[256], text3[256];

    while (strcmp((sprintf(text, "%c", ctx->rpl[ctx->i - 1]), text), end_))
    {
	ch = ctx->rpl[ctx->i - 1];
	ctx->i++;
	if (ch >= ' ')
	{
	    sprintf(temps + strlen(temps), "%c", ch);
	    continue;
	}
	switch (ch)
	{
	    case '\001':
	    case '\002':
		sprintf(temps + strlen(temps), "%c", ctx->rpl[ctx->i - 1]);
		ctx->i++;
		break;

	    case '\003':
		n = ctx->rpl[ctx->i - 1];
		ctx->i++;
		while (n > 0)
		{
		    for (ch = ctx->rpl[ctx->i - 1]; ch <= ctx->rpl[ctx->i];
			 ch++)
			sprintf(temps + strlen(temps), "%c", ch);
		    ctx->i += 2;
		    n--;
		}
		break;

	    case '\004':
		sprintf(temps + strlen(temps), "%c", ctx->matchchar);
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
		skiprex(ctx->rpl, ctx);
		if (ctx->countright > 0)
		    sprintf(temps + strlen(temps), "%.*s",
			    (int)(ctx->countright - ctx->countleft),
			    ctx->s + ctx->countleft - 1);
		break;

	    case '\t':
		n = ctx->rpl[ctx->i - 1];
		j = ctx->i + 2;
		do
		{
		    ctx->i = j;
		    getrepl(ctx, temps, notnum);
		    n--;
		} while (n > 0);
		ctx->i++;
		break;

	    case '\n':
		sprintf(text3, "%c", ctx->rpl[ctx->i - 1]);
		if (!strcmp(text3, nparen_) &&
		    !strcmp((sprintf(text2, "%c", ctx->rpl[ctx->i + 1]), text2),
			    end_))
		    *notnum = ctx->rpl[ctx->i];
		skiprex(ctx->rpl, ctx);
		break;

	    case '\f':
	    case '\015':
		ctx->i++;
		break;

	    case '\016':
		n = ctx->rpl[ctx->i - 1];
		ctx->i++;
		if (ctx->parflag && ctx->par[1][n - 1] != -1)
		    sprintf(temps + strlen(temps), "%.*s",
			    (int)(ctx->par[1][n - 1] - ctx->par[0][n - 1]),
			    ctx->s + ctx->par[0][n - 1] - 1);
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
    char temps[256];
    long notnum;
    char text[256];
    char text2[256];

    outer->i = 1;
    *temps = '\0';
    notnum = 0;
    getrepl(outer, temps, &notnum);
    if (notnum > 0 && outer->parflag && outer->par[1][notnum - 1] != -1)
    {
	sprintf(temps, "%s%s",
		strpart(text, outer->s, (int)outer->savep,
			(int)(outer->par[0][notnum - 1] - 1)),
		strcpy(text2, temps));
	strcat(temps, strpart(text, outer->s, (int)outer->par[1][notnum - 1],
			      (int)(*outer->p - 1)));
    }
    strcpy(outer->s + outer->savep - 1, outer->s + *outer->p - 1);
    sprintf(text2, "%s%s", temps, outer->s + outer->savep - 1);
    strcpy(outer->s + outer->savep - 1, text2);
    *outer->p = outer->savep + strlen(temps);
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


/* End. */
