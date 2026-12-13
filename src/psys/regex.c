/* Output from p2c, the Pascal-to-C translator */
/* From input file "regex.text" */


/* Regular expression search & replace */


#include <p2c/p2c.h>


#include <p2c/regex.h>


#define checking false

/* what the characters in re_defchars mean */
#define quote 0
#define bunch 1
#define close_bunch 2
#define invert 3
#define through 4
#define kleene 5
#define occur 6
#define some 7
#define eol 8
#define all 9
#define alternative 10
#define qnot 11
#define left_paren 12
#define right_paren 13
#define count 14
#define close_count 15
#define continue_ 16
#define star 17
#define begword 18
#define endword 19
#define charsmax 20 /* how many there are */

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


/*
 * In a compiled pattern, the number of ranges in a set (after bunch_), and
 * the smallest and largest number of repeats (after count_), are stored as
 * a character.  One is added, as 0 would end the string.
 */
#define MAXCOUNT 254 /* also means "any number" */
#define PUTCOUNT(n) ((char)((n) + 1))
#define GETCOUNT(c) ((long)(uchar)(c) - 1)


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
 *
 *	Compile a set such as [a-z_] or [^0-9] to a count and that many
 *	pairs of characters, the first and last of each range.
 *---------------------------------------------------------------------
 */

static char *
parsebunch(char *rval, struct compile_ctx *ctx)
{
    boolean set[256];
    long j;
    uchar ch;
    boolean inverted, flag;
    char s[256];

    inverted =
	    (ctx->ex[ctx->i] == ctx->chars[invert] && ctx->ex[ctx->i] != ' ');
    if (inverted)
	ctx->i++;
    for (j = 0; j < 256; j++)
    {
	set[j] = inverted;
    }
    while (ctx->ex[ctx->i] != '\0' &&
	   ctx->ex[ctx->i] != ctx->chars[close_bunch])
    {
	ch = ctx->ex[ctx->i];
	ctx->i++;
	if (ctx->ex[ctx->i] == ctx->chars[through] && ctx->ex[ctx->i] != ' ' &&
	    (uchar)ctx->ex[ctx->i + 1] >= ch)
	{
	    for (j = ch; j <= (uchar)ctx->ex[ctx->i + 1]; j++)
	    {
		set[j] = !inverted;
	    }
	    ctx->i += 2;
	}
	else
	{
	    set[ch] = !inverted;
	}
    }
    if (ctx->cimode)
    {
	for (j = 'a'; j <= 'z'; j++)
	{
	    if (set[j])
		set[j - 32] = true;
	    set[j] = false;
	}
    }
    if (ctx->ex[ctx->i] != '\0')
	ctx->i++;
    flag = false;
    *s = '\0';
    /* not from 0, which a string cannot contain */
    for (j = 1; j < 256; j++)
    {
	if (set[j] != flag)
	{
	    if (flag)
		sprintf(s + strlen(s), "%c", (char)(j - 1));
	    else
		sprintf(s + strlen(s), "%c", (char)j);
	    flag = set[j];
	}
    }
    if (flag)
	strcat(s, "\377");
    sprintf(rval, "%c%s", PUTCOUNT(strlen(s) / 2), s);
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
    char *end;

    min = 0;
    max = MAXCOUNT;
    if (strchr(ctx->ex + ctx->i, ctx->chars[close_count]) != NULL)
    {
	if (isdigit(ctx->ex[ctx->i]))
	{
	    min = strtol(ctx->ex + ctx->i, &end, 10);
	    ctx->i = end - ctx->ex;
	}
	if (ctx->ex[ctx->i] == ctx->chars[continue_] &&
	    ctx->chars[continue_] != ' ')
	{
	    ctx->i++;
	    if (isdigit(ctx->ex[ctx->i]))
	    {
		max = strtol(ctx->ex + ctx->i, &end, 10);
		ctx->i = end - ctx->ex;
	    }
	}
	else
	    max = min;
	if (ctx->ex[ctx->i] == ctx->chars[close_count])
	    ctx->i++;
    }
    if (max > MAXCOUNT)
	max = MAXCOUNT;
    if (min > max)
	min = max;
    sprintf(rval, "%s%c%c", count_, PUTCOUNT(min), PUTCOUNT(max));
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

    if (ctx->ex[ctx->i] == '\0')
	return;
    ch = ctx->ex[ctx->i];
    ctx->i++;
    if (ch == ' ')
    {
	sprintf(ctx->rex + strlen(ctx->rex), "%c", ch);
	return;
    }
    if (ch == ctx->chars[quote] && ch != ' ' && ctx->ex[ctx->i] != '\0')
    {
	if (isalpha(ctx->ex[ctx->i]))
	{
	    strcat(ctx->rex, "\002");
	    sprintf(ctx->rex + strlen(ctx->rex), "%c",
		    toupper(ctx->ex[ctx->i]));
	    ctx->i++;
	    return;
	}
	if (isdigit(ctx->ex[ctx->i]))
	{
	    strcat(ctx->rex, "\016");
	    if (ctx->ex[ctx->i] == '0')
		strcat(ctx->rex, "\n");
	    else
		sprintf(ctx->rex + strlen(ctx->rex), "%c",
			ctx->ex[ctx->i] - 48);
	    ctx->i++;
	    return;
	}
	if (ctx->ex[ctx->i] < ' ')
	    strcat(ctx->rex, "\001");
	sprintf(ctx->rex + strlen(ctx->rex), "%c", ctx->ex[ctx->i]);
	ctx->i++;
	return;
    }
    if (ch == ctx->chars[bunch] && ctx->ex[ctx->i] != '\0' &&
	ctx->chars[close_bunch] != ' ')
    {
	strcat(ctx->rex, "\003");
	strcat(ctx->rex, parsebunch(text, ctx));
	return;
    }
    if (ch == ctx->chars[all])
    {
	strcat(ctx->rex, "\004");
	return;
    }
    if (ch == ctx->chars[eol])
    {
	strcat(ctx->rex, "\005");
	return;
    }
    if (ch == ctx->chars[begword])
    {
	strcat(ctx->rex, "\017");
	return;
    }
    if (ch == ctx->chars[endword])
    {
	strcat(ctx->rex, "\020");
	return;
    }
    if (ch == ctx->chars[left_paren] && ctx->chars[right_paren] != ' ')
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
	if (ctx->ex[ctx->i] != '\0' &&
	    ctx->ex[ctx->i] == ctx->chars[right_paren])
	    ctx->i++;
	return;
    }
    if (ch == ctx->chars[kleene] || ch == ctx->chars[star])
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

    while (outer->ex[outer->i] != '\0' &&
	   (outer->ex[outer->i] != outer->chars[alternative] ||
	    outer->ex[outer->i] == ' ') &&
	   (outer->ex[outer->i] != outer->chars[right_paren] || !parenflag))
    {
	notflag = false;
	while (outer->ex[outer->i] != '\0' &&
	       outer->ex[outer->i] == outer->chars[qnot] &&
	       outer->ex[outer->i] != ' ')
	{
	    notflag = !notflag;
	    outer->i++;
	}
	if (outer->ex[outer->i] == '\0')
	{
	    notflag = !notflag;
	    outer->i--;
	}
	if (notflag)
	    strcat(outer->rex, "\n");
	save = strlen(outer->rex);
	factor(parenflag, outer);
	while (outer->ex[outer->i] != '\0' && outer->ex[outer->i] != ' ' &&
	       (outer->ex[outer->i] == outer->chars[kleene] ||
		outer->ex[outer->i] == outer->chars[occur] ||
		outer->ex[outer->i] == outer->chars[some] ||
		outer->ex[outer->i] == outer->chars[count]))
	{
	    ch = outer->ex[outer->i];
	    outer->i++;
	    if (ch == outer->chars[kleene])
	    {
		sprintf(text, "%s%s", kleene_, outer->rex + save);
		strcpy(outer->rex + save, text);
	    }
	    else if (ch == outer->chars[occur])
	    {
		sprintf(text, "%s%s", occur_, outer->rex + save);
		strcpy(outer->rex + save, text);
	    }
	    else if (ch == outer->chars[some])
	    {
		sprintf(text, "%s%s", some_, outer->rex + save);
		strcpy(outer->rex + save, text);
	    }
	    else
	    {
		sprintf(text, "%s%s", parsecount(text2, outer),
			outer->rex + save);
		strcpy(outer->rex + save, text);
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

    save = strlen(outer->rex);
    term(parenflag, outer);
    if (outer->ex[outer->i] == '\0' ||
	outer->ex[outer->i] != outer->chars[alternative] ||
	outer->ex[outer->i] == ' ')
	return;
    sprintf(text, "%s%s", alternative_, outer->rex + save);
    strcpy(outer->rex + save, text);
    strcat(outer->rex, "\022");
    while (outer->ex[outer->i] != '\0' &&
	   outer->ex[outer->i] == outer->chars[alternative])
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
    ctx.i = 0;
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
    long *p; /* position in s */
    long i;  /* position in rex or rpl */
    long savep;
    long countleft, countright; /* what was repeated; -1 if nothing was */
    long par[2][10];            /* start and end of each (...), or -1 */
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
    while (rex[ctx->i] != *end_)
    {
	switch (rex[ctx->i])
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
		ctx->i += GETCOUNT(rex[ctx->i + 1]) * 2 + 2;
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
    char text3[256], text4[256];

    ctx.outer = outer;
    /*      write('Comp "', strsub(s,p,999), '" against "'); re_dump(strsub(rex,i,999)); writeln('"'); {****/
    ctx.wrong = false;
    savei = outer->i;
    savep = *outer->p;
    while (outer->rex[outer->i] != *end_ && !ctx.wrong)
    {
	ch = outer->rex[outer->i];
	outer->i++;
	if (ch >= ' ')
	{
	    if (outer->s[*outer->p] == '\0')
	    {
		ctx.wrong = true;
		break;
	    }
	    if (outer->cimode)
		ctx.wrong = (toupper(outer->s[*outer->p]) != toupper(ch));
	    else
		ctx.wrong = (outer->s[*outer->p] != ch);
	    (*outer->p)++;
	    continue;
	}
	switch (ch)
	{
	    case '\001':
		ch = outer->rex[outer->i];
		outer->i++;
		if (outer->s[*outer->p] == '\0')
		    ctx.wrong = true;
		else
		{
		    ctx.wrong = (outer->s[*outer->p] != ch);
		    (*outer->p)++;
		}
		break;

	    case '\002':
		ch = outer->rex[outer->i];
		outer->i++;
		if (outer->s[*outer->p] == '\0')
		    ctx.wrong = true;
		else
		{
		    ctx.wrong = (toupper(outer->s[*outer->p]) != ch);
		    (*outer->p)++;
		}
		break;

	    case '\003':
		n = GETCOUNT(outer->rex[outer->i]);
		outer->i++;
		if (outer->s[*outer->p] == '\0')
		    ctx.wrong = true;
		else
		{
		    if (outer->cimode)
			ch1 = toupper(outer->s[*outer->p]);
		    else
			ch1 = outer->s[*outer->p];
		    /* as uchar, since a range can go up to 255 */
		    while (n > 0 &&
			   (uchar)ch1 > (uchar)outer->rex[outer->i + 1])
		    {
			outer->i += 2;
			n--;
		    }
		    if (n == 0 || (uchar)ch1 < (uchar)outer->rex[outer->i])
			ctx.wrong = true;
		    else
			(*outer->p)++;
		}
		outer->i += n + n;
		break;

	    case '\004':
		if (outer->s[*outer->p] == '\0')
		    ctx.wrong = true;
		else
		{
		    outer->matchchar = outer->s[*outer->p];
		    (*outer->p)++;
		}
		break;

	    case '\005':
		if (*outer->p != 0 && outer->s[*outer->p] != '\0')
		    ctx.wrong = true;
		break;

	    case '\017':
		if ((*outer->p != 0 && (outer->s[*outer->p - 1] == '_' ||
					isalnum(outer->s[*outer->p - 1]))) ||
		    (outer->s[*outer->p] != '\0' &&
		     !(outer->s[*outer->p] == '_' ||
		       isalnum(outer->s[*outer->p]))))
		    ctx.wrong = true;
		break;

	    case '\020':
		if (outer->s[*outer->p] != '\0' &&
		    (outer->s[*outer->p] == '_' ||
		     isalnum(outer->s[*outer->p])))
		    ctx.wrong = true;
		break;

	    case '\006':
		count__(0L, (long)MAXCOUNT, &ctx);
		break;

	    case '\007':
		count__(0L, 1L, &ctx);
		break;

	    case '\b':
		count__(1L, (long)MAXCOUNT, &ctx);
		break;

	    case '\t':
		outer->i += 2;
		count__(GETCOUNT(outer->rex[outer->i - 2]),
			GETCOUNT(outer->rex[outer->i - 1]), &ctx);
		break;

	    case '\n':
		ctx.wrong = comp(outer);
		if (!ctx.wrong)
		    skiprex(outer->rex, outer);
		break;

	    case '\013':
		flag = false;
		outer->i--;
		while (outer->rex[outer->i] == *alternative_)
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
		    for (j = 0; j < 10; j++)
		    {
			outer->par[0][j] = -1;
			outer->par[1][j] = -1;
		    }
		    outer->parflag = true;
		}
		n = outer->rex[outer->i];
		outer->i++;
		outer->par[0][n - 1] = *outer->p;
		break;

	    case '\015':
		n = outer->rex[outer->i];
		outer->i++;
		outer->par[1][n - 1] = *outer->p;
		break;

	    case '\016':
		n = outer->rex[outer->i];
		outer->i++;
		if (outer->parflag && outer->par[1][n - 1] != -1)
		{
		    j = outer->par[1][n - 1] - outer->par[0][n - 1];
		    if (j + *outer->p <= strlen(outer->s))
		    {
			sprintf(text3, "%.*s", (int)j, outer->s + *outer->p);
			sprintf(text4, "%.*s", (int)j,
				outer->s + outer->par[0][n - 1]);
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
 * addrepl --
 *
 *	Append n characters to the replacement, as far as there is room.
 *---------------------------------------------------------------------
 */

static void
addrepl(char *temps, char *s, long n)
{
    long room = 255 - strlen(temps);

    if (n > 0)
	strncat(temps, s, P_imin2(n, room));
}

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

    while (ctx->rpl[ctx->i] != *end_)
    {
	ch = ctx->rpl[ctx->i];
	ctx->i++;
	if (ch >= ' ')
	{
	    addrepl(temps, &ch, 1L);
	    continue;
	}
	switch (ch)
	{
	    case '\001':
	    case '\002':
		addrepl(temps, &ctx->rpl[ctx->i], 1L);
		ctx->i++;
		break;

	    case '\003':
		n = GETCOUNT(ctx->rpl[ctx->i]);
		ctx->i++;
		while (n > 0)
		{
		    for (j = (uchar)ctx->rpl[ctx->i];
			 j <= (uchar)ctx->rpl[ctx->i + 1]; j++)
		    {
			ch = j;
			addrepl(temps, &ch, 1L);
		    }
		    ctx->i += 2;
		    n--;
		}
		break;

	    case '\004':
		addrepl(temps, &ctx->matchchar, 1L);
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
		if (ctx->countright >= 0)
		    addrepl(temps, ctx->s + ctx->countleft,
			    ctx->countright - ctx->countleft);
		break;

	    case '\t':
		n = GETCOUNT(ctx->rpl[ctx->i]);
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
		if (ctx->rpl[ctx->i] == *nparen_ &&
		    ctx->rpl[ctx->i + 2] == *end_)
		    *notnum = ctx->rpl[ctx->i + 1];
		skiprex(ctx->rpl, ctx);
		break;

	    case '\f':
	    case '\015':
		ctx->i++;
		break;

	    case '\016':
		n = ctx->rpl[ctx->i];
		ctx->i++;
		if (ctx->parflag && ctx->par[1][n - 1] != -1)
		    addrepl(temps, ctx->s + ctx->par[0][n - 1],
			    ctx->par[1][n - 1] - ctx->par[0][n - 1]);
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
    char temps[1024];
    long notnum;
    char text[256];
    char text2[1024];

    outer->i = 0;
    *temps = '\0';
    notnum = 0;
    getrepl(outer, temps, &notnum);
    if (notnum > 0 && outer->parflag && outer->par[1][notnum - 1] != -1)
    {
	sprintf(temps, "%s%s",
		strsub(text, outer->s, (int)(outer->savep + 1),
		       (int)(outer->par[0][notnum - 1] - outer->savep)),
		strcpy(text2, temps));
	strcat(temps,
	       strsub(text, outer->s, (int)(outer->par[1][notnum - 1] + 1),
		      (int)(*outer->p - outer->par[1][notnum - 1])));
    }
    strcpy(outer->s + outer->savep, outer->s + *outer->p);
    sprintf(text2, "%s%s", temps, outer->s + outer->savep);
    /* a string has at most 255 characters */
    sprintf(outer->s + outer->savep, "%.*s", (int)(255 - outer->savep), text2);
    *outer->p = P_imin2(outer->savep + (long)strlen(temps), 255L);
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
    ctx.i = 0;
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
 *
 *	Find the first match at or after *pos, or before it if dir is -1.
 *	Set *pos and *last to the positions of its first and last
 *	character, or to -1 if there is none.
 *---------------------------------------------------------------------
 */

void
re_search(char *s, char *rex, long *pos, long *last, long dir)
{
    boolean found, fast, vfast;
    char rpl[2];
    char *next;

    found = false;
    fast = (rex[0] >= ' ');
    vfast = (fast && dir == 1);
    rpl[0] = '\0';
    while (!found && *pos >= 0 && *pos < strlen(s))
    {
	*last = *pos;
	if (!fast || s[*pos] == rex[0])
	{
	    compare(s, rex, rpl, last, &found);
	    if (*last == *pos) /*don't match null strings in search*/
		found = false;
	}
	if (found)
	    break;
	if (vfast)
	{
	    next = strchr(s + *pos + 1, rex[0]);
	    *pos = (next == NULL) ? -1 : next - s;
	}
	else
	    *pos += dir;
    }
    if (!found)
    {
	*pos = -1;
	*last = -1;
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

    p = 0;
    rpl[0] = '\0';
    compare(s, rex, rpl, &p, &found);
    return (found && s[p] == '\0');
}


/*
 *---------------------------------------------------------------------
 * re_replace --
 *
 *	Replace the match that starts at *pos, if there is one.  Set *last
 *	to the last character of the replacement; if there is no match, set
 *	*pos and *last to -1.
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
	*pos = -1;
	*last = -1;
    }
    else
	(*last)--;
}


/* End. */
