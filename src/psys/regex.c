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
#define count_range 16
#define star 17
#define begword 18
#define endword 19
#define charsmax 20 /* how many there are */

/* Codes in a compiled pattern.  Other characters stand for themselves. */
#define RX_END '\022'      /* end of a group, or of the pattern */
#define RX_QUOTE '\001'    /* the next character itself */
#define RX_LETTER '\002'   /* the next letter, upper or lower case */
#define RX_SET '\003'      /* [...]: number of ranges, ranges */
#define RX_ANY '\004'      /* any character */
#define RX_EOL '\005'      /* end of the line */
#define RX_STAR '\006'     /* *: any number of times */
#define RX_OPTIONAL '\007' /* ?: once or not at all */
#define RX_PLUS '\b'       /* +: at least once */
#define RX_COUNT '\t'      /* {...}: smallest and largest number */
#define RX_NOT '\n'        /* ~: if what follows does not match */
#define RX_OR '\013'       /* | */
#define RX_LPAREN '\f'     /* (, with its number */
#define RX_RPAREN '\015'   /* ), with its number */
#define RX_GROUP '\016'    /* same text as the group with a number */
#define RX_BEGWORD '\017'  /* beginning of a word */
#define RX_ENDWORD '\020'  /* end of a word */
#define RX_NOCASE '\021'   /* upper and lower case are the same */


/*
 * In a compiled pattern, the number of ranges in a set (after RX_SET), and
 * the smallest and largest number of repeats (after RX_COUNT), are stored as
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
    sprintf(rval, "%c%.254s", PUTCOUNT(strlen(s) / 2), s);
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
	if (ctx->ex[ctx->i] == ctx->chars[count_range] &&
	    ctx->chars[count_range] != ' ')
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
    sprintf(rval, "%c%c%c", RX_COUNT, PUTCOUNT(min), PUTCOUNT(max));
    return rval;
}

/*
 *---------------------------------------------------------------------
 * addchar --
 *
 *	Append a character to a string.
 *---------------------------------------------------------------------
 */

static void
addchar(char *s, char ch)
{
    strncat(s, &ch, 1);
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
	addchar(ctx->rex, ch);
	return;
    }
    if (ch == ctx->chars[quote] && ch != ' ' && ctx->ex[ctx->i] != '\0')
    {
	if (isalpha(ctx->ex[ctx->i]))
	{
	    addchar(ctx->rex, RX_LETTER);
	    addchar(ctx->rex, toupper(ctx->ex[ctx->i]));
	    ctx->i++;
	    return;
	}
	if (isdigit(ctx->ex[ctx->i]))
	{
	    addchar(ctx->rex, RX_GROUP);
	    if (ctx->ex[ctx->i] == '0')
		strcat(ctx->rex, "\n"); /* group 10 */
	    else
		addchar(ctx->rex, ctx->ex[ctx->i] - 48);
	    ctx->i++;
	    return;
	}
	if (ctx->ex[ctx->i] < ' ')
	    addchar(ctx->rex, RX_QUOTE);
	addchar(ctx->rex, ctx->ex[ctx->i]);
	ctx->i++;
	return;
    }
    if (ch == ctx->chars[bunch] && ctx->ex[ctx->i] != '\0' &&
	ctx->chars[close_bunch] != ' ')
    {
	addchar(ctx->rex, RX_SET);
	strcat(ctx->rex, parsebunch(text, ctx));
	return;
    }
    if (ch == ctx->chars[all])
    {
	addchar(ctx->rex, RX_ANY);
	return;
    }
    if (ch == ctx->chars[eol])
    {
	addchar(ctx->rex, RX_EOL);
	return;
    }
    if (ch == ctx->chars[begword])
    {
	addchar(ctx->rex, RX_BEGWORD);
	return;
    }
    if (ch == ctx->chars[endword])
    {
	addchar(ctx->rex, RX_ENDWORD);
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
	    addchar(ctx->rex, RX_LPAREN);
	    addchar(ctx->rex, (char)save);
	    expr(true, ctx);
	    addchar(ctx->rex, RX_RPAREN);
	    addchar(ctx->rex, (char)save);
	}
	if (ctx->ex[ctx->i] != '\0' &&
	    ctx->ex[ctx->i] == ctx->chars[right_paren])
	    ctx->i++;
	return;
    }
    if (ch == ctx->chars[kleene] || ch == ctx->chars[star])
    {
	sprintf(ctx->rex + strlen(ctx->rex), "%c%c%c", RX_STAR, RX_ANY, RX_END);
	return;
    }
    if (ch < ' ')
	addchar(ctx->rex, RX_QUOTE);
    addchar(ctx->rex, ch);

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
	    addchar(outer->rex, RX_NOT);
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
		sprintf(text, "%c%s", RX_STAR, outer->rex + save);
		strcpy(outer->rex + save, text);
	    }
	    else if (ch == outer->chars[occur])
	    {
		sprintf(text, "%c%s", RX_OPTIONAL, outer->rex + save);
		strcpy(outer->rex + save, text);
	    }
	    else if (ch == outer->chars[some])
	    {
		sprintf(text, "%c%s", RX_PLUS, outer->rex + save);
		strcpy(outer->rex + save, text);
	    }
	    else
	    {
		sprintf(text, "%s%s", parsecount(text2, outer),
			outer->rex + save);
		strcpy(outer->rex + save, text);
	    }
	    addchar(outer->rex, RX_END);
	}
	if (notflag)
	    addchar(outer->rex, RX_END);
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
    sprintf(text, "%c%s", RX_OR, outer->rex + save);
    strcpy(outer->rex + save, text);
    addchar(outer->rex, RX_END);
    while (outer->ex[outer->i] != '\0' &&
	   outer->ex[outer->i] == outer->chars[alternative])
    {
	outer->i++;
	addchar(outer->rex, RX_OR);
	term(parenflag, outer);
	addchar(outer->rex, RX_END);
    }
} /*expr*/


/*
 *---------------------------------------------------------------------
 * compile --
 *---------------------------------------------------------------------
 */

static void
compile(char *ex, char *rex, char *chars_, boolean cimode)
{
    struct compile_ctx ctx;

    ctx.ex = ex;
    ctx.rex = rex;
    strcpy(ctx.chars, chars_);
    ctx.cimode = cimode;
    if (*ctx.chars == '\0')
	strcpy(ctx.chars, re_defchars);
    while (strlen(ctx.chars) < charsmax)
	strcat(ctx.chars, " ");
    ctx.parcnt = 0;
    if (ctx.cimode)
	sprintf(ctx.rex, "%c", RX_NOCASE);
    else
	*ctx.rex = '\0';
    ctx.i = 0;
    expr(false, &ctx);
    addchar(ctx.rex, RX_END);
}


/*
 *---------------------------------------------------------------------
 * re_compile --
 *---------------------------------------------------------------------
 */

void
re_compile(char *ex_, char *rex, char *chars)
{
    char ex[256]; /* the caller may use the same string for ex and rex */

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
    char ex[256]; /* the caller may use the same string for ex and rex */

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
    while (rex[ctx->i] != RX_END)
    {
	switch (rex[ctx->i])
	{
	    case RX_STAR:
	    case RX_OPTIONAL:
	    case RX_PLUS:
	    case RX_NOT:
	    case RX_OR:
		ctx->i++;
		skiprex(rex, ctx);
		break;

	    case RX_COUNT:
		ctx->i += 3;
		skiprex(rex, ctx);
		break;

	    case RX_QUOTE:
	    case RX_LPAREN:
	    case RX_RPAREN:
	    case RX_GROUP:
		ctx->i += 2;
		break;

	    case RX_SET:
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

/* Context shared by matchcount() and its nested helper functions */
struct matchcount_ctx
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
subcount(long num, struct matchcount_ctx *ctx)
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
 * matchcount --
 *---------------------------------------------------------------------
 */

static void
matchcount(long min, long max, struct comp_ctx *outer)
{
    struct compare_ctx *cmp = outer->outer;
    struct matchcount_ctx ctx;

    ctx.outer = outer;
    ctx.min = min;
    ctx.max = max;
    cmp->countleft = *cmp->p;
    outer->tempright = -1;
    ctx.i1 = cmp->i;
    outer->wrong = subcount(0, &ctx);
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
    while (outer->rex[outer->i] != RX_END && !ctx.wrong)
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
	    case RX_QUOTE:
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

	    case RX_LETTER:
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

	    case RX_SET:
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

	    case RX_ANY:
		if (outer->s[*outer->p] == '\0')
		    ctx.wrong = true;
		else
		{
		    outer->matchchar = outer->s[*outer->p];
		    (*outer->p)++;
		}
		break;

	    case RX_EOL:
		if (*outer->p != 0 && outer->s[*outer->p] != '\0')
		    ctx.wrong = true;
		break;

	    case RX_BEGWORD:
		if ((*outer->p != 0 && (outer->s[*outer->p - 1] == '_' ||
					isalnum(outer->s[*outer->p - 1]))) ||
		    (outer->s[*outer->p] != '\0' &&
		     !(outer->s[*outer->p] == '_' ||
		       isalnum(outer->s[*outer->p]))))
		    ctx.wrong = true;
		break;

	    case RX_ENDWORD:
		if (outer->s[*outer->p] != '\0' &&
		    (outer->s[*outer->p] == '_' ||
		     isalnum(outer->s[*outer->p])))
		    ctx.wrong = true;
		break;

	    case RX_STAR:
		matchcount(0, MAXCOUNT, &ctx);
		break;

	    case RX_OPTIONAL:
		matchcount(0, 1, &ctx);
		break;

	    case RX_PLUS:
		matchcount(1, MAXCOUNT, &ctx);
		break;

	    case RX_COUNT:
		outer->i += 2;
		matchcount(GETCOUNT(outer->rex[outer->i - 2]),
			   GETCOUNT(outer->rex[outer->i - 1]), &ctx);
		break;

	    case RX_NOT:
		ctx.wrong = comp(outer);
		if (!ctx.wrong)
		    skiprex(outer->rex, outer);
		break;

	    case RX_OR:
		flag = false;
		outer->i--;
		while (outer->rex[outer->i] == RX_OR)
		{
		    outer->i++;
		    if (!flag)
			flag = comp(outer);
		    skiprex(outer->rex, outer);
		}
		ctx.wrong = !flag;
		break;

	    case RX_LPAREN:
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

	    case RX_RPAREN:
		n = outer->rex[outer->i];
		outer->i++;
		outer->par[1][n - 1] = *outer->p;
		break;

	    case RX_GROUP:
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

	    case RX_NOCASE:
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

    while (ctx->rpl[ctx->i] != RX_END)
    {
	ch = ctx->rpl[ctx->i];
	ctx->i++;
	if (ch >= ' ')
	{
	    addrepl(temps, &ch, 1);
	    continue;
	}
	switch (ch)
	{
	    case RX_QUOTE:
	    case RX_LETTER:
		addrepl(temps, &ctx->rpl[ctx->i], 1);
		ctx->i++;
		break;

	    case RX_SET:
		n = GETCOUNT(ctx->rpl[ctx->i]);
		ctx->i++;
		while (n > 0)
		{
		    for (j = (uchar)ctx->rpl[ctx->i];
			 j <= (uchar)ctx->rpl[ctx->i + 1]; j++)
		    {
			ch = j;
			addrepl(temps, &ch, 1);
		    }
		    ctx->i += 2;
		    n--;
		}
		break;

	    case RX_ANY:
		addrepl(temps, &ctx->matchchar, 1);
		break;

	    case RX_EOL:
	    case RX_BEGWORD:
	    case RX_ENDWORD:
	    case RX_NOCASE:
		/* blank case */
		break;

	    case RX_STAR:
	    case RX_OPTIONAL:
	    case RX_PLUS:
		skiprex(ctx->rpl, ctx);
		if (ctx->countright >= 0)
		    addrepl(temps, ctx->s + ctx->countleft,
			    ctx->countright - ctx->countleft);
		break;

	    case RX_COUNT:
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

	    case RX_NOT:
		if (ctx->rpl[ctx->i] == RX_GROUP &&
		    ctx->rpl[ctx->i + 2] == RX_END)
		    *notnum = ctx->rpl[ctx->i + 1];
		skiprex(ctx->rpl, ctx);
		break;

	    case RX_LPAREN:
	    case RX_RPAREN:
		ctx->i++;
		break;

	    case RX_GROUP:
		n = ctx->rpl[ctx->i];
		ctx->i++;
		if (ctx->parflag && ctx->par[1][n - 1] != -1)
		    addrepl(temps, ctx->s + ctx->par[0][n - 1],
			    ctx->par[1][n - 1] - ctx->par[0][n - 1]);
		break;

	    case RX_OR:
		break;
		/* process up to RX_END, ignore other alternatives */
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
    *outer->p = P_imin2(outer->savep + strlen(temps), 255);
} /*replace*/


/*
 *---------------------------------------------------------------------
 * compare --
 *---------------------------------------------------------------------
 */

static void
compare(char *s, char *rex, char *rpl, long *p, boolean *found)
{
    struct compare_ctx ctx;

    ctx.s = s;
    ctx.rex = rex;
    ctx.rpl = rpl;
    ctx.p = p;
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
