/* Output from p2c, the Pascal-to-C translator */
/* From input file "logsimed.text" */


/* "LOG", the circuit editing and simulation system,
   "DigLOG", the digital simulator for LOG.
   Copyright (C) 1985, 1990 David Gillespie.
   Author's address: daveg@csvax.caltech.edu; 256-80 Caltech/Pasadena CA 91125.

   "AnaLOG", the analog simulator for LOG.
   Copyright (C) 1985, 1990 John Lazzaro.
   Author's address: lazzaro@csvax.caltech.edu; 256-80 Caltech.

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation (any version).

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; see the file COPYING.  If not, write to
the Free Software Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA. */


/*

      LOG 4.1   Digital logic simulator definition editor

      David Gillespie  7/18/88

      The following module is subject to change at any time.
*/


/* $debug$ {*/


#include <p2c/p2c.h>


#define LOGSIMED_G
#include "simed.h"


/* Context shared by dasm_16() and its nested helper functions */
struct dasm_16_ctx
{
    char *buf;
    int bufsiz;
    uchar *proc;
    long *pc;
};

static void dasmop(struct dasm_16_ctx *outer);

/* Context shared by dasmop() and its nested helper functions */
struct dasmop_ctx
{
    struct dasm_16_ctx *outer;
};

static void append(struct dasm_16_ctx *ctx, char *s);

/* append to the local buffer. */
/*
 *---------------------------------------------------------------------
 * append --
 *---------------------------------------------------------------------
 */

/* the buf and bufsiz are initialized in dasm_16() */
static void
append(struct dasm_16_ctx *ctx, char *s)
{
#define GROW_SIZE 1024
    char *tmp;

    if (strlen(ctx->buf) + strlen(s) + 1 > ctx->bufsiz)
    {
	tmp = strdup(ctx->buf);
	Free(ctx->buf);
	ctx->bufsiz = strlen(tmp) + strlen(s) + 1 + GROW_SIZE;
	ctx->buf = (char *)Malloc(ctx->bufsiz);
	strcpy(ctx->buf, tmp);
	Free(tmp);
    }

    strcat(ctx->buf, s);
    return;
}


/*
 *---------------------------------------------------------------------
 * vr --
 *---------------------------------------------------------------------
 */

static char
vr(long i, struct dasmop_ctx *ctx)
{
    return ((char)((i & 15) + 65));
}

/*
 *---------------------------------------------------------------------
 * getpseudo --
 *---------------------------------------------------------------------
 */

static long
getpseudo(struct dasmop_ctx *ctx)
{
    long Result;

    if (ctx->outer->proc[*ctx->outer->pc - 1] < 128)
    {
	Result = ctx->outer->proc[*ctx->outer->pc - 1] - 64;
	(*ctx->outer->pc)++;
    }
    else
    {
	Result = ctx->outer->proc[*ctx->outer->pc - 1] +
		 (ctx->outer->proc[*ctx->outer->pc] - 32) * 128 - 64;
	*ctx->outer->pc += 2;
    }
    return Result;
}

/*
 *---------------------------------------------------------------------
 * dasmoppar --
 *---------------------------------------------------------------------
 */

static void
dasmoppar(uchar z, struct dasmop_ctx *ctx)
{
    uchar ch;

    ch = ctx->outer->proc[*ctx->outer->pc - 1];
    if (160 > ch || ch > 164 || ch == z)
    {
	dasmop(ctx->outer);
	return;
    }
    append(ctx->outer, "(");
    dasmop(ctx->outer);
    append(ctx->outer, ")");
}

/*
 *---------------------------------------------------------------------
 * dasmop --
 *---------------------------------------------------------------------
 */

static void
dasmop(struct dasm_16_ctx *outer)
{
    struct dasmop_ctx ctx;
    uchar ch;
    long i;
    char STR1[256];

    ctx.outer = outer;
    ch = outer->proc[*outer->pc - 1];
    i = ch;
    (*outer->pc)++;
    switch (i / 16)
    {
	case 0:
	    switch (i)
	    {
		case 0:
		    (*outer->pc)--;
		    break;

		case 1:
		    /* blank case */
		    break;

		case 2:
		    append(outer, "END");
		    break;

		case 3:
		    append(outer, "IF ");
		    dasmop(outer);
		    break;

		case 4:
		    append(outer, "IFNONE ");
		    dasmop(outer);
		    break;

		case 5:
		    append(outer, "IFZERO ");
		    dasmop(outer);
		    break;

		case 6:
		    append(outer, "IFONE ");
		    dasmop(outer);
		    break;

		case 7:
		    append(outer, "IFCONN ");
		    dasmop(outer);
		    break;

		case 8:
		    append(outer, "IFZN ");
		    dasmop(outer);
		    break;

		case 15:
		    append(outer, "ELSE");
		    break;

		default:
		    sprintf(STR1, "<%ld>", i);
		    append(outer, STR1);
		    break;
	    }
	    break;

	case 1:
	    switch (i & 15)
	    {
		case 0:
		    append(outer, "##");
		    i = getpseudo(&ctx);
		    sprintf(STR1, "%ld", i);
		    append(outer, STR1);
		    append(outer, " = ");
		    dasmop(outer);
		    break;

		case 1:
		    append(outer, "##");
		    i = getpseudo(&ctx);
		    sprintf(STR1, "%ld", i);
		    append(outer, STR1);
		    append(outer, " < ");
		    dasmop(outer);
		    break;

		case 2:
		    append(outer, "CALL ");
		    i = outer->proc[*outer->pc];
		    *outer->pc += 2;
		    while (i > 128)
		    {
			sprintf(STR1, "%c", outer->proc[*outer->pc - 1]);
			append(outer, STR1);
			(*outer->pc)++;
			i--;
		    }
		    break;

		case 6:
		    append(outer, "# ");
		    i = outer->proc[*outer->pc - 1];
		    (*outer->pc)++;
		    while (i > 32)
		    {
			sprintf(STR1, "%c", outer->proc[*outer->pc - 1]);
			append(outer, STR1);
			(*outer->pc)++;
			i--;
		    }
		    break;

		case 7:
		    append(outer, "INST");
		    if (outer->proc[*outer->pc - 1] > '"')
		    {
			append(outer, " ");
			sprintf(STR1, "%ld",
				(outer->proc[*outer->pc + 1] - 32L) * 128 +
					outer->proc[*outer->pc] - 64);
			append(outer, STR1);
		    }
		    if (outer->proc[*outer->pc - 1] > '$')
		    {
			append(outer, ",");
			sprintf(STR1, "%ld",
				(outer->proc[*outer->pc + 3] - 32L) * 128 +
					outer->proc[*outer->pc + 2] - 64);
			append(outer, STR1);
		    }
		    *outer->pc += outer->proc[*outer->pc - 1] - 33;
		    break;

		case 8:
		    append(outer, "V");
		    i = getpseudo(&ctx);
		    sprintf(STR1, "%ld", i);
		    append(outer, STR1);
		    append(outer, " = ");
		    dasmop(outer);
		    break;

		case 9:
		    append(outer, "V");
		    i = getpseudo(&ctx);
		    sprintf(STR1, "%ld", i);
		    append(outer, STR1);
		    append(outer, " = NOT V");
		    sprintf(STR1, "%ld", i);
		    append(outer, STR1);
		    break;

		case 10:
		    append(outer, "V");
		    i = getpseudo(&ctx);
		    sprintf(STR1, "%ld", i);
		    append(outer, STR1);
		    append(outer, " = ZERO");
		    break;

		case 11:
		    append(outer, "V");
		    i = getpseudo(&ctx);
		    sprintf(STR1, "%ld", i);
		    append(outer, STR1);
		    append(outer, " = ONE");
		    break;

		case 12:
		    dasmop(outer);
		    append(outer, " = PULLDN");
		    break;

		case 13:
		    dasmop(outer);
		    append(outer, " = PULLUP");
		    break;

		case 14:
		    append(outer, "#");
		    sprintf(STR1, "%ld", outer->proc[*outer->pc - 1] + 1L);
		    append(outer, STR1);
		    (*outer->pc)++;
		    append(outer, " = ");
		    dasmop(outer);
		    break;

		case 15:
		    append(outer, "#");
		    sprintf(STR1, "%ld", outer->proc[*outer->pc - 1] + 1L);
		    append(outer, STR1);
		    (*outer->pc)++;
		    append(outer, " < ");
		    dasmop(outer);
		    break;

		default:
		    sprintf(STR1, "<%ld>", i);
		    append(outer, STR1);
		    break;
	    }
	    break;

	case 2:
	case 3:
	    append(outer, "#");
	    sprintf(STR1, "%ld", (i & 31) + 1);
	    append(outer, STR1);
	    append(outer, " = ");
	    dasmop(outer);
	    break;

	case 4:
	case 5:
	    append(outer, "#");
	    sprintf(STR1, "%ld", (i & 31) + 1);
	    append(outer, STR1);
	    append(outer, " < ");
	    dasmop(outer);
	    break;

	case 6:
	    sprintf(STR1, "%c", vr(i, &ctx));
	    append(outer, STR1);
	    append(outer, " = ");
	    dasmop(outer);
	    break;

	case 7:
	    sprintf(STR1, "%c", vr(i, &ctx));
	    append(outer, STR1);
	    append(outer, " = NOT ");
	    sprintf(STR1, "%c", vr(i, &ctx));
	    append(outer, STR1);
	    break;

	case 8:
	    sprintf(STR1, "%c", vr(i, &ctx));
	    append(outer, STR1);
	    append(outer, " = ZERO");
	    break;

	case 9:
	    sprintf(STR1, "%c", vr(i, &ctx));
	    append(outer, STR1);
	    append(outer, " = ONE");
	    break;

	case 10:
	case 11:
	    switch (i & 31)
	    {
		case 0:
		    dasmoppar(ch, &ctx);
		    append(outer, " AND ");
		    dasmoppar(ch, &ctx);
		    break;

		case 1:
		    dasmoppar('\0', &ctx);
		    while (outer->proc[*outer->pc - 1] == i - 1)
		    {
			(*outer->pc)++;
			append(outer, " NAND ");
			dasmoppar('\0', &ctx);
		    }
		    append(outer, " NAND ");
		    dasmoppar('\0', &ctx);
		    break;

		case 2:
		    dasmoppar(ch, &ctx);
		    append(outer, " OR ");
		    dasmoppar(ch, &ctx);
		    break;

		case 3:
		    dasmoppar('\0', &ctx);
		    while (outer->proc[*outer->pc - 1] == i - 1)
		    {
			(*outer->pc)++;
			append(outer, " NOR ");
			dasmoppar('\0', &ctx);
		    }
		    append(outer, " NOR ");
		    dasmoppar('\0', &ctx);
		    break;

		case 4:
		    dasmoppar(ch, &ctx);
		    append(outer, " XOR ");
		    dasmoppar(ch, &ctx);
		    break;

		case 5:
		    append(outer, "NOT ");
		    dasmoppar('\0', &ctx);
		    break;

		case 6:
		    append(outer, "RISE ");
		    dasmoppar('\0', &ctx);
		    break;

		case 7:
		    append(outer, "FALL ");
		    dasmoppar('\0', &ctx);
		    break;

		case 8:
		    append(outer, "ZERO");
		    break;

		case 9:
		    append(outer, "ONE");
		    break;

		case 10:
		    dasmop(outer);
		    append(outer, " SAME ");
		    dasmop(outer);
		    break;

		case 11:
		    append(outer, "##");
		    i = getpseudo(&ctx);
		    sprintf(STR1, "%ld", i);
		    append(outer, STR1);
		    break;

		case 12:
		    append(outer, "V");
		    i = getpseudo(&ctx);
		    sprintf(STR1, "%ld", i);
		    append(outer, STR1);
		    break;

		case 13:
		    append(outer, "FIX ");
		    dasmoppar('\0', &ctx);
		    break;

		case 14:
		    append(outer, "AMP ");
		    dasmoppar('\0', &ctx);
		    break;

		case 15:
		    append(outer, "WONE");
		    break;

		case 16:
		    append(outer, "#");
		    sprintf(STR1, "%ld", outer->proc[*outer->pc - 1] + 1L);
		    append(outer, STR1);
		    (*outer->pc)++;
		    break;

		case 17:
		    append(outer, "STRONG ");
		    dasmoppar('\0', &ctx);
		    break;

		default:
		    sprintf(STR1, "<%ld>", i);
		    append(outer, STR1);
		    break;
	    }
	    break;

	case 12:
	case 13:
	    append(outer, "#");
	    sprintf(STR1, "%ld", (i & 31) + 1);
	    append(outer, STR1);
	    break;

	case 14:
	    sprintf(STR1, "%c", vr(i, &ctx));
	    append(outer, STR1);
	    break;

	case 15:
	    append(outer, "NOT ");
	    sprintf(STR1, "%c", vr(i, &ctx));
	    append(outer, STR1);
	    break;
    }
}


/* The following routine forms the interface between simtype 16 and LOGED.


      This is the format of simtype 16 program strings:

         instr1 instr2 instr3 instr4 <0>

      The ASSEM and DASMINST procedures symbolically manipulate the
      Gate Definition Language used by the digital simulator.
      The GDL language is as follows:


                    GDL - Gate Definition Language

         Instruction  LOGED Syntax     Meaning of instruction
         -----------  ----- ------     ------- -- -----------
         00000000     end-of-program
         00000001     blank-line       Ignored
         00000010     END              End of IF section
         00000011     IF      x        Do if ONE or NONE
         00000100     IFNONE  x        Do if NONE
         00000101     IFZERO  x        Do if ZERO
         00000110     IFONE   x        Do if ONE
         00000111     IFCONN  x        Do if ZERO or ONE
         00001000     IFZN    x        Do if ZERO or NONE
         00001001                        (unused IF)
         0000101x                        (unused IF's)
         0000110x                        (unused IF's)
         00001110                        (unused IF's)
         00001111     ELSE             Beginning of ELSE section
         00010000     ppin =  x        Output to pseudo-pin
         00010001     ppin <  x        Open collector output to pseudo-pin
         00010010     CALL    name     Pascal procedure for gate
         00010011                        (unused)
         00010100                        (unused)
         00010101
         00010110     #                Comment
         00010111     INST             Instance-gate header
         00011000     pvar =  x        Store in pseudo-variable
         00011001     pvar =  NOT pvar
         00011010     pvar =  ZERO
         00011011     pvar =  ONE
         00011100     pin =   PULLDN   Pull-down pin or pseudo-pin
         00011101     pin =   PULLUP   Pull-up pin or pseudo-pin
         00011110     pin =   x        Output to high-numbered pin
         00011111     pin <   x        Open collector output to high pin
         001ppppp     pin =   x        Output to pin
         010ppppp     pin <   x        Open collector output
         0110vvvv     var =   x        Store in variable (NONE => ONE)
         0111vvvv     var =   NOT var  Short for 0110vvvv 10100101 1110vvvv
         1000vvvv     var =   ZERO     Short for 0110vvvv 10101000
         1001vvvv     var =   ONE      Short for 0110vvvv 10101001
         10100000   * AND     x,y      Logical AND, etc.
         10100001   * NAND    x,y
         10100010   * OR      x,y
         10100011   * NOR     x,y
         10100100   * XOR     x,y
         10100101   * NOT     x
         10100110   * RISE    p        ONE if pin has rising edge, else ZERO
         10100111   * FALL    p        Falling edge on pin
         10101000   * ZERO             Constants
         10101001   * ONE
         10101010   * SAME    p,q      ONE if pins are on same node
         10101011   * ppin             Input from pseudo-pin
         10101100   * pvar             Value of pseudo-variable
         10101101   * FIX     x        Fix (NONE => ZERO, others stay same)
         10101110   * AMP     x          (obsolete, copies x)
         10101111   *                    (obsolete, same as ONE)
         10110000   * pin              Input high-numbered pin
         10110001   * STRONG  p        Value of pin, NONE if weakly driven
         1011001x                        (unused)
         101101xx                        (unused)
         10111xxx                        (unused)
         110ppppp   * pin              Input pin
         1110vvvv   * var              Value of variable, ONE or ZERO
         1111vvvv   * NOT     var      Short for 10100101 1110vvvv

      Those codes marked with  *  are functions; those without are opcodes.
      A statement consists of an opcode followed by necessary functions
      and/or pin numbers.  Functions may take other functions as arguments.
      In the ASSEM procedure, two-argument codes are taken as infix operators.

      The simulator uses three-state logic.  ONE and ZERO are as usual.
      NONE means "no connection," or no current flowing.  Pins are numbered
      #1 through #255.  Internal variables are A through P, and store only
      ZERO or ONE.

      Gates which are compiled instances of circuits may include "pseudo-pins",
      which are referred to by number, ##0 through ##28735.  Pseudo-pin P is
      compiled as an opcode followed by the byte (64 + P) if P <= 63, or
      by bytes (128+P1) and (32+P2) where P1 = (P-64) MOD 128 and
      P2 = (P-64) DIV 128.

      The codes for operating on high-numbered pins are followed by a single
      byte P >= 32; the pin number is P+1.

      The "pull-up", "pull-down", "rise", "fall", "same", and "strong"
      instructions take one or two pins as arguments; these arguments
      should be one of the codes for reading pins or pseudo-pins.

      Instance gates may also include "pseudo-variables", which are referred
      to as V0 through V28735.  Pseudo-variables act just like the regular
      variables A through P, and are compiled in the same way as
      pseudo-pins (but with the appropriate opcodes).

      Instance gates contain INST as the first opcode of their program.
      This opcode is followed by the byte 32+N, where N is the total number
      of bytes in the INST instruction.  (For a fully-specified
      instruction, this will by 32+6=38.) The next two bytes, if specified,
      are the number of pseudo-pins; then comes the two-byte number of
      pseudo-variables used by the gate.  The two-byte numbers are stored
      in the same format as the operands of pseudo-pin and -variable
      references, where the one-byte form is padded out by adding a 32
      byte.

      The CALL opcode is followed by a byte 255, then a byte (128 + N),
      then an N-character symbol name.  During execution, the 255 byte is
      used to store a hash code identifying the procedure.

      The "comment" opcode is followed by a 32+N byte, then by N text
      characters.

      For example,  00100000 10100001 11000001 11110001  means
                      #1  =   NAND of    #2,      B      or in LOGED:
                      #1 = #2 NAND B
*/


/* dasm_16() returns a pointer to allocated memory. */
/*
 *---------------------------------------------------------------------
 * dasm_16 --
 *---------------------------------------------------------------------
 */

/* the caller must ensure it is freed. */
char *
dasm_16(uchar *proc_, long *pc_)
{
    struct dasm_16_ctx ctx;

    ctx.bufsiz = 256;
    ctx.buf = (char *)Malloc(ctx.bufsiz);
    ctx.proc = proc_;
    ctx.pc = pc_;
    *ctx.buf = '\0';
    TRY(try1);
	dasmop(&ctx);
	if (ctx.proc[*ctx.pc - 1] == '\026')
	{ /*add comment*/
	    if (*ctx.buf != '\0')
		append(&ctx, "  ");
	    dasmop(&ctx);
	}
    RECOVER(try1);
	if (P_escapecode == -20)
	    _Escape(P_escapecode);
	*ctx.buf = '\0';
    ENDTRY(try1);
    return ctx.buf;
}


/*
 *---------------------------------------------------------------------
 * indent_16 --
 *---------------------------------------------------------------------
 */

long
indent_16(uchar *proc, long pc)
{
    long Result;

    switch (proc[pc - 1])
    {
	case 2:
	    Result = -3;
	    break;

	default:
	    if (proc[pc - 1] >= 3 && proc[pc - 1] <= 14)
		Result = 3;
	    else
		Result = 0;
	    break;
    }
    return Result;
}


/* Context shared by length_16() and its nested helper functions */
struct length_16_ctx
{
    uchar *proc;
    long pc;
};

/*
 *---------------------------------------------------------------------
 * instlen --
 *---------------------------------------------------------------------
 */

static void
instlen(struct length_16_ctx *ctx)
{
    uchar ch;

    ch = ctx->proc[ctx->pc - 1];
    ctx->pc++;
    switch (ch / 16)
    {
	case 0:
	    switch (ch)
	    {
		case 0:
		    ctx->pc--;
		    break;

		case 1:
		case 2:
		case 15:
		    /* blank case */
		    break;

		default:
		    if (ch >= 3 && ch <= 14)
			instlen(ctx);
		    break;
	    }
	    break;

	case 1:
	    switch (ch & 15)
	    {
		case 0:
		case 1:
		case 8:
		    ctx->pc += (ctx->proc[ctx->pc - 1] >= 128) + 1;
		    instlen(ctx);
		    break;

		case 9:
		case 10:
		case 11:
		    ctx->pc += (ctx->proc[ctx->pc - 1] >= 128) + 1;
		    break;

		case 6:
		    ctx->pc += ctx->proc[ctx->pc - 1] - 31;
		    break;

		case 7:
		    ctx->pc += ctx->proc[ctx->pc - 1] - 33;
		    break;

		case 2:
		    ctx->pc += ctx->proc[ctx->pc] - 126;
		    break;

		case 12:
		case 13:
		    instlen(ctx);
		    break;

		case 14:
		case 15:
		    ctx->pc++;
		    instlen(ctx);
		    break;
	    }
	    break;

	case 2:
	case 3:
	case 4:
	case 5:
	case 6:
	    instlen(ctx);
	    break;

	case 7:
	case 8:
	case 9:
	case 12:
	case 13:
	case 14:
	case 15:
	    /* blank case */
	    break;

	case 10:
	case 11:
	    switch (ch & 31)
	    {
		case 0:
		case 1:
		case 2:
		case 3:
		case 4:
		case 10:
		    instlen(ctx);
		    instlen(ctx);
		    break;

		case 5:
		case 6:
		case 7:
		case 13:
		case 14:
		case 17:
		    instlen(ctx);
		    break;

		case 8:
		case 9:
		case 15:
		    /* blank case */
		    break;

		case 16:
		    ctx->pc++;
		    break;

		case 11:
		case 12:
		    ctx->pc += (ctx->proc[ctx->pc - 1] >= 128) + 1;
		    break;
	    }
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * length_16 --
 *---------------------------------------------------------------------
 */

long
length_16(uchar *proc_, long pc_)
{
    struct length_16_ctx ctx;
    long savepc;

    ctx.proc = proc_;
    ctx.pc = pc_;
    savepc = ctx.pc;
    instlen(&ctx);
    if (ctx.proc[ctx.pc - 1] == '\026') /*comment*/
	instlen(&ctx);
    return (ctx.pc - savepc);
}


/* Context shared by assem_16() and its nested helper functions */
struct assem_16_ctx
{
    uchar *proc;
    long *pc;
    char *s;
    boolean snerr;
    long procsiz;
};

static void assem(struct assem_16_ctx *outer);

/*
 *---------------------------------------------------------------------
 * store --
 *---------------------------------------------------------------------
 */

static void
store(short b, struct assem_16_ctx *ctx)
{
    (*ctx->pc)++;
    ctx->proc[*ctx->pc - 1] = b;
}

/*
 *---------------------------------------------------------------------
 * strcheck --
 *---------------------------------------------------------------------
 */

static boolean
strcheck(char *s, char *pref, struct assem_16_ctx *ctx)
{
    if (strbegins(s, pref))
    {
	strcpy(s, s + strlen(pref));
	return true;
    }
    else
	return false;
}

/* Context shared by assem() and its nested helper functions */
struct assem_ctx
{
    struct assem_16_ctx *outer;
};

/*
 *---------------------------------------------------------------------
 * factor --
 *---------------------------------------------------------------------
 */

static void
factor(struct assem_ctx *ctx)
{
    long i, j, FORLIM;
    char STR2[6];
    char STR3[256];

    if (ctx->outer->s[0] == '\0')
    {
	ctx->outer->snerr = true;
	return;
    }
    if (strcheck(ctx->outer->s, "(", ctx->outer))
    {
	assem(ctx->outer);
	if (!strcheck(ctx->outer->s, ")", ctx->outer))
	    ctx->outer->snerr = true;
	return;
    }
    if (!strncmp(ctx->outer->s, "##", 2L) && isdigit(ctx->outer->s[2]))
    {
	strcpy(ctx->outer->s, ctx->outer->s + 2);
	i = 0;
	while (isdigit(ctx->outer->s[0]))
	{
	    i = i * 10 + ctx->outer->s[0] - 48;
	    strcpy(ctx->outer->s, ctx->outer->s + 1);
	}
	if (i > 28735)
	{
	    ctx->outer->snerr = true;
	    return;
	}
	store(171, ctx->outer);
	j = *ctx->outer->pc;
	if (i < 64)
	    store((int)(i + 64), ctx->outer);
	else
	{
	    store((int)(((i - 64) & 127) + 128), ctx->outer);
	    store((int)((i - 64) / 128 + 32), ctx->outer);
	}
	if (strcheck(ctx->outer->s, "=PULLDN", ctx->outer))
	{
	    for (i = *ctx->outer->pc; i >= j; i--)
		ctx->outer->proc[i] = ctx->outer->proc[i - 1];
	    (*ctx->outer->pc)++;
	    ctx->outer->proc[j - 1] = '\034';
	    return;
	}
	if (strcheck(ctx->outer->s, "=PULLUP", ctx->outer) ||
	    strcheck(ctx->outer->s, "=WONE", ctx->outer))
	{
	    for (i = *ctx->outer->pc; i >= j; i--)
		ctx->outer->proc[i] = ctx->outer->proc[i - 1];
	    (*ctx->outer->pc)++;
	    ctx->outer->proc[j - 1] = '\035';
	    return;
	}
	if (strcheck(ctx->outer->s, "=", ctx->outer))
	{
	    ctx->outer->proc[j - 1] = '\020';
	    assem(ctx->outer);
	    return;
	}
	if (strcheck(ctx->outer->s, "<", ctx->outer))
	{
	    ctx->outer->proc[j - 1] = '\021';
	    assem(ctx->outer);
	}
	return;
    }
    if (strcheck(ctx->outer->s, "#", ctx->outer))
    {
	i = 0;
	while (isdigit(ctx->outer->s[0]))
	{
	    i = i * 10 + ctx->outer->s[0] - 48;
	    strcpy(ctx->outer->s, ctx->outer->s + 1);
	}
	if (i < 1 || i > 256)
	{
	    ctx->outer->snerr = true;
	    return;
	}
	if (strcheck(ctx->outer->s, "=PULLDN", ctx->outer))
	{
	    store(28, ctx->outer);
	    if (i > 32)
	    {
		store(176, ctx->outer);
		store((int)(i - 1), ctx->outer);
	    }
	    else
		store((int)(i + 191), ctx->outer);
	    return;
	}
	if (strcheck(ctx->outer->s, "=PULLUP", ctx->outer) ||
	    strcheck(ctx->outer->s, "=WONE", ctx->outer))
	{
	    store(29, ctx->outer);
	    if (i > 32)
	    {
		store(176, ctx->outer);
		store((int)(i - 1), ctx->outer);
	    }
	    else
		store((int)(i + 191), ctx->outer);
	    return;
	}
	if (strcheck(ctx->outer->s, "=", ctx->outer))
	{
	    if (i > 32)
	    {
		store(30, ctx->outer);
		store((int)(i - 1), ctx->outer);
	    }
	    else
		store((int)(i + 31), ctx->outer);
	    assem(ctx->outer);
	    return;
	}
	if (strcheck(ctx->outer->s, "<", ctx->outer))
	{
	    if (i > 32)
	    {
		store(31, ctx->outer);
		store((int)(i - 1), ctx->outer);
	    }
	    else
		store((int)(i + 63), ctx->outer);
	    assem(ctx->outer);
	    return;
	}
	if (i > 32)
	{
	    store(176, ctx->outer);
	    store((int)(i - 1), ctx->outer);
	}
	else
	    store((int)(i + 191), ctx->outer);
	return;
    }
    if (strcheck(ctx->outer->s, "END", ctx->outer))
    {
	store(2, ctx->outer);
	return;
    }
    if (strcheck(ctx->outer->s, "ELSE", ctx->outer))
    {
	store(15, ctx->outer);
	return;
    }
    if (strcheck(ctx->outer->s, "IF", ctx->outer))
    {
	if (strcheck(ctx->outer->s, "NONE", ctx->outer))
	{
	    store(4, ctx->outer);
	    assem(ctx->outer);
	    return;
	}
	if (!strncmp(ctx->outer->s, "ZERO", 4L) && strlen(ctx->outer->s) > 4)
	{
	    strcpy(ctx->outer->s, ctx->outer->s + 4);
	    store(5, ctx->outer);
	    assem(ctx->outer);
	    return;
	}
	if (!strncmp(ctx->outer->s, "ONE", 3L) && strlen(ctx->outer->s) > 3)
	{
	    strcpy(ctx->outer->s, ctx->outer->s + 3);
	    store(6, ctx->outer);
	    assem(ctx->outer);
	    return;
	}
	if (strcheck(ctx->outer->s, "CONN", ctx->outer))
	{
	    store(7, ctx->outer);
	    assem(ctx->outer);
	    return;
	}
	if (strcheck(ctx->outer->s, "ZN", ctx->outer))
	{
	    store(8, ctx->outer);
	    assem(ctx->outer);
	}
	else
	{
	    store(3, ctx->outer);
	    assem(ctx->outer);
	}
	return;
    }
    if (strcheck(ctx->outer->s, "CALL", ctx->outer))
    {
	if (ctx->outer->s[0] == '\0')
	{
	    ctx->outer->snerr = true;
	    return;
	}
	store(18, ctx->outer);
	store(255, ctx->outer);
	store((int)(strlen(ctx->outer->s) + 128), ctx->outer);
	FORLIM = strlen(ctx->outer->s) - 1;
	for (i = 0; i <= FORLIM; i++)
	    store(ctx->outer->s[i], ctx->outer);
	strcpy(ctx->outer->s, "\0");
	return;
    }
    if (strcheck(ctx->outer->s, "INST", ctx->outer))
    {
	store(23, ctx->outer);
	store(34, ctx->outer);
	j = *ctx->outer->pc;
	if (ctx->outer->s[0] != '\0' && !ctx->outer->snerr)
	{
	    i = 0;
	    while (*ctx->outer->s != '\0' && isdigit(ctx->outer->s[0]))
	    {
		i = i * 10 + ctx->outer->s[0] - 48;
		strcpy(ctx->outer->s, ctx->outer->s + 1);
	    }
	    if (i > 28735)
		ctx->outer->snerr = true;
	    else
	    {
		if (i < 64)
		{
		    store((int)(i + 64), ctx->outer);
		    store(32, ctx->outer);
		}
		else
		{
		    store((int)(((i - 64) & 127) + 128), ctx->outer);
		    store((int)((i - 64) / 128 + 32), ctx->outer);
		}
	    }
	    ctx->outer->proc[j - 1] += 2;
	}
	if (!(strcheck(ctx->outer->s, ",", ctx->outer) &&
	      ctx->outer->s[0] != '\0') ||
	    ctx->outer->snerr)
	    return;
	i = 0;
	while (*ctx->outer->s != '\0' && isdigit(ctx->outer->s[0]))
	{
	    i = i * 10 + ctx->outer->s[0] - 48;
	    strcpy(ctx->outer->s, ctx->outer->s + 1);
	}
	if (i > 28735)
	    ctx->outer->snerr = true;
	else
	{
	    if (i < 64)
	    {
		store((int)(i + 64), ctx->outer);
		store(32, ctx->outer);
	    }
	    else
	    {
		store((int)(((i - 64) & 127) + 128), ctx->outer);
		store((int)((i - 64) / 128 + 32), ctx->outer);
	    }
	}
	ctx->outer->proc[j - 1] += 2;
	return;
    }
    if (strcheck(ctx->outer->s, "NOT", ctx->outer))
    {
	store(165, ctx->outer);
	i = *ctx->outer->pc;
	factor(ctx);
	if (*ctx->outer->pc == i + 1 &&
	    ctx->outer->proc[*ctx->outer->pc - 1] / 16 == 14)
	{
	    ctx->outer->proc[i - 1] =
		    ctx->outer->proc[*ctx->outer->pc - 1] + 16;
	    *ctx->outer->pc = i;
	}
	return;
    }
    if (strcheck(ctx->outer->s, "RISE", ctx->outer))
    {
	store(166, ctx->outer);
	factor(ctx);
	return;
    }
    if (strcheck(ctx->outer->s, "FALL", ctx->outer))
    {
	store(167, ctx->outer);
	factor(ctx);
	return;
    }
    if (strcheck(ctx->outer->s, "0", ctx->outer) ||
	strcheck(ctx->outer->s, "ZERO", ctx->outer) ||
	strcheck(ctx->outer->s, "FALSE", ctx->outer))
    {
	store(168, ctx->outer);
	return;
    }
    if (strcheck(ctx->outer->s, "1", ctx->outer) ||
	strcheck(ctx->outer->s, "ONE", ctx->outer) ||
	strcheck(ctx->outer->s, "TRUE", ctx->outer))
    {
	store(169, ctx->outer);
	return;
    }
    if (strcheck(ctx->outer->s, "FIX", ctx->outer))
    {
	store(173, ctx->outer);
	factor(ctx);
	return;
    }
    /*     else if strcheck(s, 'AMP') then
          begin
             store(174);
             factor;
          end
       else if strcheck(s, 'WONE') then
          begin
             store(175);
          end   */
    if (strcheck(ctx->outer->s, "STRONG", ctx->outer))
    {
	store(177, ctx->outer);
	factor(ctx);
	return;
    }
    if (ctx->outer->s[0] >= 'A' && ctx->outer->s[0] <= 'P')
    {
	i = ctx->outer->s[0] - 65;
	strcpy(ctx->outer->s, ctx->outer->s + 1);
	if (!strcheck(ctx->outer->s, "=", ctx->outer))
	{
	    store((int)(i + 224), ctx->outer);
	    return;
	}
	sprintf(STR2, "NOT%c", (char)(i + 65));
	if (strcheck(ctx->outer->s, STR2, ctx->outer))
	{
	    store((int)(i + 112), ctx->outer);
	    return;
	}
	if (strcheck(ctx->outer->s, "0", ctx->outer) ||
	    strcheck(ctx->outer->s, "ZERO", ctx->outer) ||
	    strcheck(ctx->outer->s, "FALSE", ctx->outer))
	{
	    store((int)(i + 128), ctx->outer);
	    return;
	}
	if (strcheck(ctx->outer->s, "1", ctx->outer) ||
	    strcheck(ctx->outer->s, "ONE", ctx->outer) ||
	    strcheck(ctx->outer->s, "TRUE", ctx->outer))
	    store((int)(i + 144), ctx->outer);
	else
	{
	    store((int)(i + 96), ctx->outer);
	    assem(ctx->outer);
	}
	return;
    }
    if (!(ctx->outer->s[0] == 'V' && isdigit(ctx->outer->s[1])))
    {
	ctx->outer->snerr = true;
	return;
    }
    i = 0;
    strcpy(ctx->outer->s, ctx->outer->s + 1);
    while (isdigit(ctx->outer->s[0]))
    {
	i = i * 10 + ctx->outer->s[0] - 48;
	strcpy(ctx->outer->s, ctx->outer->s + 1);
    }
    if (i > 28735)
    {
	ctx->outer->snerr = true;
	return;
    }
    store(172, ctx->outer);
    j = *ctx->outer->pc;
    if (i < 64)
	store((int)(i + 64), ctx->outer);
    else
    {
	store((int)(((i - 64) & 127) + 128), ctx->outer);
	store((int)((i - 64) / 128 + 32), ctx->outer);
    }
    if (!strcheck(ctx->outer->s, "=", ctx->outer))
	return;
    sprintf(STR3, "NOTV%ld", i);
    if (strcheck(ctx->outer->s, STR3, ctx->outer))
    {
	ctx->outer->proc[j - 1] = '\031';
	return;
    }
    if (strcheck(ctx->outer->s, "0", ctx->outer) ||
	strcheck(ctx->outer->s, "ZERO", ctx->outer) ||
	strcheck(ctx->outer->s, "FALSE", ctx->outer))
    {
	ctx->outer->proc[j - 1] = '\032';
	return;
    }
    if (strcheck(ctx->outer->s, "1", ctx->outer) ||
	strcheck(ctx->outer->s, "ONE", ctx->outer) ||
	strcheck(ctx->outer->s, "TRUE", ctx->outer))
	ctx->outer->proc[j - 1] = '\033';
    else
    {
	ctx->outer->proc[j - 1] = '\030';
	assem(ctx->outer);
    }
}

/*
 *---------------------------------------------------------------------
 * assem --
 *---------------------------------------------------------------------
 */

static void
assem(struct assem_16_ctx *outer)
{
    struct assem_ctx ctx;
    long i, j, i0;

    ctx.outer = outer;
    i = -1;
    i0 = -1;
    do
    {
	store(1, outer);
	if (i0 == -1)
	    i0 = i;
	i = *outer->pc;
	factor(&ctx);
	j = -1;
	if (strcheck(outer->s, "AND", outer))
	    j = 0;
	else if (strcheck(outer->s, "NAND", outer))
	    j = 1;
	else if (strcheck(outer->s, "OR", outer))
	    j = 2;
	else if (strcheck(outer->s, "NOR", outer))
	    j = 3;
	else if (strcheck(outer->s, "XOR", outer))
	    j = 4;
	else if (strcheck(outer->s, "SAME", outer))
	    j = 10;
	if (j != -1)
	{
	    if (i0 != -1 && outer->proc[i0 - 1] == j + 160)
	    {
		if (j == 1 || j == 3)
		    j--;
	    }
	    outer->proc[i - 1] = (char)(j + 160);
	}
    } while (j != -1);
}


/*
 *---------------------------------------------------------------------
 * assem_16 --
 *---------------------------------------------------------------------
 */

long
assem_16(char *buf_, uchar *proc_, long *pc_)
{
    struct assem_16_ctx ctx;
    long Result;
    char *buf;
    long i, j, savepc;
    char *STR2;
    long FORLIM;


    buf = strdup(buf_);
    ctx.s = strdup(buf_);
    ctx.proc = proc_;
    ctx.pc = pc_;
    (*ctx.pc)--;
    savepc = *ctx.pc;
    *ctx.s = '\0';
    i = 1;
    while (i <= strlen(buf) &&
	   (buf[i - 1] != '#' ||
	    (strlen(buf) > i &&
	     ((buf[i] == '#' && strlen(buf) > i + 1 && isdigit(buf[i + 1])) ||
	      isdigit(buf[i])))))
    {
	if (buf[i - 1] > ' ')
	    sprintf(ctx.s + strlen(ctx.s), "%c", toupper(buf[i - 1]));
	i++;
    }
    /* p2c: Note: Null character at end of sprintf control string */
    STR2 = strdup(buf + i - 1);
    strcpy(buf, STR2);
    Free(STR2);
    ctx.snerr = false;
    if (ctx.s[0] == '\0')
    {
	store(1, &ctx);
	Result = 1;
    }
    else
    {
	assem(&ctx);
	i = 1;
	while (strcheck(ctx.s, ";", &ctx))
	{
	    assem(&ctx);
	    i++;
	}
	Result = i;
	j = savepc;
	FORLIM = *ctx.pc;
	for (i = savepc; i < FORLIM; i++)
	{
	    if (ctx.proc[i] != '\001')
	    {
		j++;
		ctx.proc[j - 1] = ctx.proc[i];
	    }
	}
	*ctx.pc = j;
    }
    if (*buf != '\0')
    {
	strcpy(buf, buf + 1);
	strcheck(buf, " ", &ctx);
	store(22, &ctx);
	store((int)(strlen(buf) + 32), &ctx);
	FORLIM = strlen(buf);
	for (i = 0; i < FORLIM; i++)
	    store(buf[i], &ctx);
    }
    if (ctx.s[0] != '\0' || ctx.snerr)
    {
	*ctx.pc = savepc;
	Result = 0;
    }
    ctx.proc[*ctx.pc] = '\0';
    Free(buf);
    Free(ctx.s);
    return Result;
}


/* Context shared by edit_16() and its nested helper functions */
struct edit_16_ctx
{
    uchar **proc;
    long *proclen;
    char name[9];
    long x, y, pc, pctop, indtop, indent, instrptr, height;
    uchar instr[1023];
    uchar ch;
};

/*
 *---------------------------------------------------------------------
 * resizeproc --
 *---------------------------------------------------------------------
 */

static void
resizeproc(long len, struct edit_16_ctx *ctx)
{
    long newlen;
    uchar *newproc;

    if (*ctx->proclen >= len)
	return;
    newlen = *ctx->proclen;
    while (newlen < len)
	newlen *= 2;
    newproc = (uchar *)Malloc(newlen);
    memmove((void *)newproc, (void *)(*ctx->proc), *ctx->proclen);
    Free(*ctx->proc);
    *ctx->proclen = newlen;
    *ctx->proc = newproc;
}

/*
 *---------------------------------------------------------------------
 * dasminst --
 *---------------------------------------------------------------------
 */

static void
dasminst(struct edit_16_ctx *ctx)
{
    long ind;
    char *buf;

    ind = indent_16(*ctx->proc, ctx->pc);
    if (ind < 0)
    {
	if (ctx->indent >= -ind)
	{
	    printf("\b\b\b");
	    ctx->indent += ind;
	}
    }
    else if (ind > 0)
	ctx->indent += ind;
    else if ((*ctx->proc)[ctx->pc - 1] == '\017' && ctx->indent >= 3)
	printf("\b\b\b");
    buf = dasm_16(*ctx->proc, &ctx->pc);
    printf("%s\t", buf);
    Free(buf);
}

/*
 *---------------------------------------------------------------------
 * showdef --
 *---------------------------------------------------------------------
 */

static void
showdef(struct edit_16_ctx *ctx)
{
    long i, pc0, FORLIM;

    ctx->x = 0;
    ctx->y = -1;
    pc0 = ctx->pc;
    ctx->pc = ctx->pctop;
    if ((*ctx->proc)[ctx->pctop - 1] == '\002')
	ctx->indent = ctx->indtop + 3;
    else
	ctx->indent = ctx->indtop;
    FORLIM = ctx->height;
    for (i = 0; i <= FORLIM; i++)
    {
	if (ctx->pc == pc0 && ctx->y < 0)
	{
	    if ((*ctx->proc)[ctx->pc - 1] == '\002')
		ctx->x = ctx->indent - 3;
	    else
		ctx->x = ctx->indent;
	    ctx->y = i;
	}
	nk_gotoxy(0, (int)i);
	if (ctx->indent != 0)
	    printf("%*c", (int)ctx->indent, ' ');
	dasminst(ctx);
	if (i == 0)
	{
	    nk_gotoxy(nc_curWindow->width - 10, 0);
	    fputs(ctx->name, stdout);
	}
    }
    if (ctx->y < 0)
	ctx->y = 0;
    ctx->pc = pc0;
}

/*
 *---------------------------------------------------------------------
 * insertinst --
 *---------------------------------------------------------------------
 */

static boolean
insertinst(long p, long n, struct edit_16_ctx *ctx)
{
    long i;

    i = p;
    while ((*ctx->proc)[i - 1] != '\0')
	i++;
    if (i + n <= 1023)
    {
	resizeproc(i + n, ctx);
	do
	{
	    (*ctx->proc)[i + n - 1] = (*ctx->proc)[i - 1];
	    i--;
	} while (i >= p);
	return true;
    }
    else
	return false;
}

/*
 *---------------------------------------------------------------------
 * deleteinst --
 *---------------------------------------------------------------------
 */

static void
deleteinst(long p, long n, struct edit_16_ctx *ctx)
{
    long i;

    i = p;
    do
    {
	(*ctx->proc)[i - 1] = (*ctx->proc)[i + n - 1];
	i++;
    } while ((*ctx->proc)[i - 2] != '\0');
}

/*
 *---------------------------------------------------------------------
 * doassem --
 *---------------------------------------------------------------------
 */

static long
doassem(char *s, boolean repl, struct edit_16_ctx *ctx)
{
    long Result, i, FORLIM;

    ctx->instrptr = 1;
    Result = assem_16(s, ctx->instr, &ctx->instrptr);
    if (ctx->instrptr == 0)
	return Result;
    if (repl)
	deleteinst(ctx->pc, length_16(*ctx->proc, ctx->pc), ctx);
    if (insertinst(ctx->pc, ctx->instrptr, ctx))
    {
	FORLIM = ctx->instrptr;
	for (i = 1; i <= FORLIM; i++)
	    (*ctx->proc)[i + ctx->pc - 2] = ctx->instr[i - 1];
    }
    return Result;
}

/*
 *---------------------------------------------------------------------
 * bogusreadln --
 *---------------------------------------------------------------------
 */

static void
bogusreadln(char *s, boolean hasdef, struct edit_16_ctx *ctx)
{
    long pos;

    if (s && !hasdef)
	*s = '\0';
    nk_ungetkey(ctx->ch);
    pos = 1;

    /* p2c: Warning: Type mismatch in VAR parameter term */
    newci_inputstring(s, im_keep, "\015\n\037\003\004", (char *)&ctx->ch, false,
		      &pos);
}


/*
 *---------------------------------------------------------------------
 * edit_16 --
 *---------------------------------------------------------------------
 */

void
edit_16(uchar **proc_, long *proclen_, char *name_)
{
    struct edit_16_ctx ctx;
    long x1, y1, sx, sy;
    long pc0, pc1;
    char *sbuf = NULL;
    char *recallbuf = NULL;
    boolean editing;
    char *STR1;
    char *STR2;

    ctx.proc = proc_;
    ctx.proclen = proclen_;
    strcpy(ctx.name, name_);
    ctx.height = nc_curWindow->height - 1;
    ctx.pc = 1;
    ctx.pctop = 1;
    ctx.indtop = 0;
    showdef(&ctx);
    do
    {
	newci_inputmap();
	if ((*ctx.proc)[ctx.pc - 1] == '\017')
	    nc_gotoXY((int)P_imax2(ctx.x - 3, 0L), (int)ctx.y);
	else
	    nc_gotoXY((int)ctx.x, (int)ctx.y);
	ctx.ch = nk_getkey();
	if (ctx.ch == '?')
	{
	    pc0 = 1;
	    while ((*ctx.proc)[pc0 - 1] != '\0')
		pc0++;
	    nc_gotoXY(0,
		      (int)P_imax2(nc_curWindow->height - (pc0 + 15) / 16 - 1,
				   0L));
	    putchar('\013');
	    pc0 = 1;
	    pc1 = length_16(*ctx.proc, pc0);
	    while ((*ctx.proc)[pc0 - 1] != '\0')
	    {
		if ((pc0 & 15) == 1 && pc0 > 1)
		    putchar('\n');
		if (pc0 == ctx.pc)
		    putchar(137);
		printf("%.2X", (*ctx.proc)[pc0 - 1] & 0xff);
		if (pc0 == ctx.pc)
		    putchar(136);
		pc0++;
		pc1--;
		if (pc1 <= 0)
		{
		    putchar('|');
		    pc1 = length_16(*ctx.proc, pc0);
		}
		else
		    putchar(' ');
	    }
	    if (pc0 == ctx.pc)
		printf("\21100\210\n");
	    else
		printf("00\n");
	    printf("Press any key to continue...");
	    ctx.ch = nk_getkey();
	    ctx.ch = '\0';
	    showdef(&ctx); /* was 152 */
	}
	else if (ctx.ch == 25)
	{ /* changed to 25 for recall buffer == ^Y */
	    if (recallbuf && *recallbuf != '\0')
	    {
		STR2 = (char *)Malloc(strlen(recallbuf));
		x1 = strposb(recallbuf, "\0", strlen(recallbuf) - 1L);
		y1 = doassem(strpart(STR2, recallbuf, (int)(x1 + 1),
				     (int)(strlen(recallbuf) - 1L)),
			     false, &ctx);
		recallbuf[x1] = '\0';
		/* p2c: Note: Modification of string length may translate incorrectly */
		Free(STR2);
		showdef(&ctx);
	    }
	}
	else if (ctx.ch == '\b' || ctx.ch >= 150 && ctx.ch <= 162 ||
		 ctx.ch >= ' ' && ctx.ch <= '\177')
	{
	    editing = (ctx.ch == '\b' || ctx.ch >= 157 && ctx.ch <= 162 ||
		       ctx.ch == 154 || ctx.ch == 153 || ctx.ch == 151 ||
		       ctx.ch == 150);
	    if (editing)
	    {
		pc0 = ctx.pc;
		if (sbuf)
		    Free(sbuf);
		sbuf = dasm_16(*ctx.proc, &pc0);
		if (ctx.ch == 161)
		{ /*EDIT key*/
		    ctx.ch = 150;
		}
	    }
	    else
	    {
		nc_getXY(&sx, &sy);
		nc_insLine((int)sy, 1);
	    }
	    if (sbuf == NULL)
	    {
		sbuf = (char *)Malloc(1024);
	    }
	    bogusreadln(sbuf, editing, &ctx);
	    y1 = doassem(sbuf, editing, &ctx);
	    if (y1 == 0)
	    {
		putchar('\007');
		STR1 = (char *)Malloc(strlen(sbuf) + strlen("# ") + 1);
		sprintf(STR1, "# %s", sbuf);
		y1 = doassem(STR1, false, &ctx);
		Free(STR1);
	    }
	    while (ctx.ch == '\015' && y1 > 1)
	    {
		nk_ungetkey('\015');
		y1--;
	    }
	    showdef(&ctx);
	}
	if (ctx.ch < 32 && ((1L << ctx.ch) & 0x2400) != 0 &&
	    (*ctx.proc)[ctx.pc - 1] != '\0')
	{
	    ctx.y++;
	    if ((*ctx.proc)[ctx.pc - 1] < 32 &&
		((1L << (*ctx.proc)[ctx.pc - 1]) & 0x7ff8) != 0)
		ctx.x += 3;
	    ctx.pc += length_16(*ctx.proc, ctx.pc);
	    if ((*ctx.proc)[ctx.pc - 1] == '\002')
		ctx.x -= 3;
	    if (ctx.x < 0)
		ctx.x = 0;
	    if (ctx.y >= ctx.height)
	    {
		nk_gotoxy(0, (int)ctx.height);
		putchar('\n');
		if ((*ctx.proc)[ctx.pctop - 1] < 32 &&
		    ((1L << (*ctx.proc)[ctx.pctop - 1]) & 0x7ff8) != 0)
		    ctx.indtop += 3;
		ctx.pctop += length_16(*ctx.proc, ctx.pctop);
		if ((*ctx.proc)[ctx.pctop - 1] == '\002')
		    ctx.indtop -= 3;
		if (ctx.indtop < 0)
		    ctx.indtop = 0;
		ctx.y = ctx.height - 1;
		if ((*ctx.proc)[ctx.pc - 1] < 32 &&
		    ((1L << (*ctx.proc)[ctx.pc - 1]) & 0x7ff8) != 0)
		    nk_gotoxy((int)(ctx.x + 3), (int)ctx.height);
		else
		    nk_gotoxy((int)ctx.x, (int)ctx.height);
		pc0 = ctx.pc;
		ctx.pc += length_16(*ctx.proc, ctx.pc);
		ctx.indent = ctx.x;
		showdef(&ctx);
		ctx.pc = pc0;
	    }
	}
	else if (ctx.ch == '\037' && ctx.pc > 1)
	{
	    ctx.y--;
	    if (ctx.y < 1 && ctx.pctop > 1)
	    {
		ctx.x = ctx.indtop;
		if ((*ctx.proc)[ctx.pctop - 1] == '\002')
		    ctx.indtop += 3;
		pc0 = ctx.pctop;
		ctx.pc = 1;
		ctx.pctop = 1;
		while (ctx.pc < pc0)
		{
		    ctx.pctop = ctx.pc;
		    ctx.pc += length_16(*ctx.proc, ctx.pc);
		}
		if ((*ctx.proc)[ctx.pctop - 1] < 32 &&
		    ((1L << (*ctx.proc)[ctx.pctop - 1]) & 0x7ff8) != 0)
		    ctx.indtop -= 3;
		if (ctx.indtop < 0)
		    ctx.indtop = 0;
		if (ctx.pctop == 1 && ctx.indtop != 0)
		{
		    ctx.indtop = 0;
		    showdef(&ctx);
		}
		else
		{
		    nk_gotoxy(nc_curWindow->width - 10, 0);
		    printf("%8c", ' ');
		    nk_gotoxy(0, 0);
		    putchar('\037');
		    ctx.y = 1;
		    nk_gotoxy((int)ctx.indtop, 0);
		    if ((*ctx.proc)[ctx.pctop - 1] == '\002')
			printf("   ");
		    ctx.pc = ctx.pctop;
		    ctx.indent = ctx.indtop + 3;
		    showdef(&ctx);
		}
	    }
	    else
	    {
		if ((*ctx.proc)[ctx.pc - 1] == '\002')
		    ctx.x += 3;
		pc0 = ctx.pc;
		ctx.pc = ctx.pctop;
		pc1 = ctx.pctop;
		while (pc1 < pc0)
		{
		    ctx.pc = pc1;
		    pc1 += length_16(*ctx.proc, pc1);
		}
		if ((*ctx.proc)[ctx.pc - 1] < 32 &&
		    ((1L << (*ctx.proc)[ctx.pc - 1]) & 0x7ff8) != 0)
		    ctx.x -= 3;
		if (ctx.x < 0)
		    ctx.x = 0;
	    }
	}
	else if (ctx.ch == 9)
	{ /* was 163, now 9 (^I), insert */
	    if (insertinst(ctx.pc, 1L, &ctx))
		(*ctx.proc)[ctx.pc - 1] = '\001';
	    showdef(&ctx);
	}
	else if (ctx.ch == 11)
	{ /* was 165, now 11 (^K), delete */
	    if ((*ctx.proc)[ctx.pc - 1] != '\0')
	    {
		pc0 = ctx.pc;
		if (sbuf)
		    Free(sbuf);
		sbuf = dasm_16(*ctx.proc, &pc0);
		if (recallbuf == NULL)
		{
		    recallbuf = strdup(sbuf);
		}
		else
		{
		    STR2 = strdup(recallbuf);
		    Free(recallbuf);
		    recallbuf = (char *)Malloc(strlen(STR2) + strlen(sbuf) + 1);
		    strcpy(recallbuf, STR2);
		    strcat(recallbuf, sbuf);
		    Free(STR2);
		}
		deleteinst(ctx.pc, length_16(*ctx.proc, ctx.pc), &ctx);
		showdef(&ctx);
	    }
	}
    } while (ctx.ch != '\003' && ctx.ch != '\004');
    newci_inputunmap();

    if (sbuf)
	Free(sbuf);
    if (recallbuf)
	Free(recallbuf);
    /*RECALL*/
    /*INS LN*/
    /*DEL LN*/
}


/*
 *---------------------------------------------------------------------
 * dump_16 --
 *---------------------------------------------------------------------
 */

void
dump_16(uchar **proc, na_strlist **sl, boolean indenting)
{
    long pc, indent, oindent, proclen;
    na_strlist *l1;
    char *buf;
    char *STR1;
    char STR2[256];

    proclen = 1;
    while ((*proc)[proclen - 1] != '\0')
	proclen++;
    pc = 1;
    indent = 0;
    oindent = 0;
    while (pc < proclen)
    {
	if ((*proc)[pc - 1] < 32 && ((1L << (*proc)[pc - 1]) & 0x8004L) != 0)
	    indent -= 3;
	if (indenting)
	    oindent = indent;
	if ((*proc)[pc - 1] < 32 && ((1L << (*proc)[pc - 1]) & 0xfff8L) != 0)
	    indent += 3;
	buf = dasm_16(*proc, &pc);
	STR1 = (char *)Malloc(strlen(buf) + oindent + 1);
	sprintf(STR1, "%*s%s", (int)oindent, "", buf);
	l1 = strlist_append(sl, STR1);
	Free(STR1);
	Free(buf);
    }
    if (!indenting)
	return;
    if (pc != proclen)
	l1 = strlist_append(sl, "# Warning: terminator is not #0");
    if (indent != 0)
    {
	sprintf(STR2, "# Warning: final indentation level was %ld", indent / 3);
	l1 = strlist_append(sl, STR2);
    }
}


/*
 *---------------------------------------------------------------------
 * read_16 --
 *---------------------------------------------------------------------
 */

void
read_16(uchar **proc, long *proclen, na_strlist *sl)
{
    long pc, instrptr, i, newlen;
    uchar instr[1023];
    na_strlist *l1;
    char *STR1;

    pc = 1;
    l1 = sl;
    while (l1 != NULL)
    {
	instrptr = 1;
	i = assem_16(l1->s, instr, &instrptr);
	if (instrptr != 0)
	    pc += instrptr;
	else
	{
	    instrptr = 1;
	    STR1 = (char *)Malloc(strlen(l1->s) + strlen("# ") + 1);
	    sprintf(STR1, "# %s", l1->s);
	    i = assem_16(STR1, instr, &instrptr);
	    pc += instrptr;
	    Free(STR1);
	}
	l1 = l1->next;
    }
    newlen = 32;
    while (newlen < pc)
	newlen *= 2;
    if (newlen > *proclen)
    {
	if (*proclen > 0)
	    Free(*proc);
	*proclen = newlen;
	*proc = (uchar *)Malloc(*proclen);
    }
    pc = 1;
    l1 = sl;
    while (l1 != NULL)
    {
	instrptr = pc;
	i = assem_16(l1->s, *proc, &instrptr);
	if (instrptr < pc)
	{
	    instrptr = pc;
	    STR1 = (char *)Malloc(strlen(l1->s) + 2 + 1);
	    sprintf(STR1, "# %s", l1->s);
	    i = assem_16(STR1, *proc, &instrptr);
	    Free(STR1);
	}
	pc = instrptr + 1;
	l1 = l1->next;
    }
    (*proc)[pc - 1] = '\0';
}


/* End. */
