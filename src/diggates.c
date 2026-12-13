/* Output from p2c, the Pascal-to-C translator */
/* From input file "diggates.text" */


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


/* Pascal module for SRAM8K and other gates */

/*$debug${*/


#include <p2c/p2c.h>


#include "mygates.h"


static short crtcolor;
static m_chpicrec **crtfont;


#define ramsize 8191
#define attr_mode 0
#define attr_addrhex 1
#define attr_addrdec 2
#define attr_valhex 3
#define attr_valdec 4
#define attr_saveit 5
#define attr_loadname 6
#define attr_savename 7
#define attr_savemin 8
#define attr_savemax 9


typedef uchar ramarray[ramsize + 1];


/*
 *---------------------------------------------------------------------
 * peek --
 *---------------------------------------------------------------------
 */

static void
peek(long n, log_16_action *act)
{
    log_action *lact;
    log_grec *actgate;
    uchar *ram;

    lact = act->lact;
    actgate = lact->actgate;
    ram = (uchar *)actgate->info;
    if (n < 0)
	n = 0;
    else if (n > ramsize)
	n = ramsize;
    if (n != actgate->attr[attr_addrhex].i1)
	actgate->attr[attr_addrhex].changed = true;
    if (n != actgate->attr[attr_addrdec].i1)
	actgate->attr[attr_addrdec].changed = true;
    if (ram[n] != actgate->attr[attr_valhex].i1)
	actgate->attr[attr_valhex].changed = true;
    if (ram[n] != actgate->attr[attr_valdec].i1)
	actgate->attr[attr_valdec].changed = true;
    actgate->attr[attr_addrhex].i1 = n;
    actgate->attr[attr_addrdec].i1 = n;
    actgate->attr[attr_valhex].i1 = ram[n];
    actgate->attr[attr_valdec].i1 = ram[n];
}

/*
 *---------------------------------------------------------------------
 * poke --
 *---------------------------------------------------------------------
 */

static void
poke(long n, log_16_action *act)
{
    log_action *lact;
    log_grec *actgate;
    uchar *ram;

    lact = act->lact;
    actgate = lact->actgate;
    ram = (uchar *)actgate->info;
    if (n < 0)
	n = 0;
    else if (n > 255)
	n = 255;
    ram[actgate->attr[attr_addrdec].i1] = n;
    if (actgate->attr[attr_mode].nv != 1)
    {
	peek(actgate->attr[attr_addrdec].i1 + 1, act);
	return;
    }
    actgate->attr[attr_valdec].i1 = n;
    actgate->attr[attr_valdec].changed = true;
    actgate->attr[attr_valhex].i1 = n;
    actgate->attr[attr_valhex].changed = true;
}

/*
 *---------------------------------------------------------------------
 * configchgate --
 *---------------------------------------------------------------------
 */

static void
configchgate(log_16_action *act)
{
    long ramaddr, attrnum;
    boolean lineflag;
    char buf[256];
    FILE *textfile;
    log_action *lact;
    log_grec *actgate;
    uchar *ram;
    log_gattrrec *gattr;
    char text[256];

    textfile = NULL;
    lact = act->lact;
    actgate = lact->actgate;
    ram = (uchar *)actgate->info;
    attrnum = lact->actx - 1; /* actx counts from 1 */
    gattr = &actgate->attr[attrnum];
    switch (attrnum)
    {
	case attr_addrdec:
	case attr_addrhex:
	    peek(gattr->i1, act);
	    break;

	case attr_valdec:
	case attr_valhex:
	    if (actgate->attr[attr_mode].nv != 0)
		poke(gattr->i1, act);
	    else
		lact->actflag = false;
	    break;

	case attr_savename:
	    strcpy(buf, gattr->c);
	    newci_fixfname(buf, "ram", "");
	    TRY(try1);
		if (textfile != NULL)
		    textfile = freopen(buf, "w", textfile);
		else
		    textfile = fopen(buf, "w");
		if (textfile == NULL)
		{
		    P_escapecode = -10;
		    P_ioresult = FileNotFound;
		    goto _Ltry1;
		}
		lineflag = true;
		for (ramaddr = actgate->attr[attr_savemin].i1;
		     ramaddr <= actgate->attr[attr_savemax].i1; ramaddr++)
		{
		    if (lineflag)
			fprintf(textfile, "%.4lX:", ramaddr & 0xffffL);
		    lineflag = false;
		    fprintf(textfile, "%.2X", ram[ramaddr] & 0xff);
		    if ((ramaddr & 15) == 15)
		    {
			putc('\n', textfile);
			lineflag = true;
		    }
		}
		if (!lineflag)
		    putc('\n', textfile);
		if (textfile != NULL)
		    fclose(textfile);
		textfile = NULL;
	    RECOVER2(try1, _Ltry1);
		if (P_escapecode == -20)
		    _Escape(P_escapecode);
	    ENDTRY(try1);
	    *gattr->c = '\0';
	    break;

	case attr_loadname:
	    strcpy(buf, gattr->c);
	    newci_fixfname(buf, "ram", "");
	    TRY(try2);
		if (textfile != NULL)
		    textfile = freopen(buf, "r", textfile);
		else
		    textfile = fopen(buf, "r");
		if (textfile == NULL)
		{
		    P_escapecode = -10;
		    P_ioresult = FileNotFound;
		    goto _Ltry2;
		}
		while (fgets(buf, 256, textfile) != NULL)
		{
		    strip_newline(buf);
		    sprintf(text, "%.4s", buf);
		    ramaddr = P_mod(strtol(text, NULL, 16), ramsize + 1L);
		    while (strlen(buf) > 6)
		    {
			ram[ramaddr] =
				strtol(strpart(text, buf, 6, 7), NULL, 16);
			strcpy(buf, buf + 2);
			ramaddr = (ramaddr + 1) % (ramsize + 1);
		    }
		}
		if (textfile != NULL)
		    fclose(textfile);
		textfile = NULL;
	    RECOVER2(try2, _Ltry2);
		if (P_escapecode == -20)
		    _Escape(P_escapecode);
	    ENDTRY(try2);
	    *gattr->c = '\0';
	    peek(actgate->attr[attr_addrdec].i1, act);
	    break;
    }
    if (textfile != NULL)
	fclose(textfile);
}


/*
 *---------------------------------------------------------------------
 * Log_mygates_sram8k --
 *---------------------------------------------------------------------
 */

void
Log_mygates_sram8k(log_16_action *act)
{ /*sram8k*/
    uchar *ram;
    log_16_value v;
    uchar *ram2;
    long addr, ramval;
    int i;
    log_action *lact;
    log_grec *actgate;
    int value;

    lact = act->lact;
    actgate = lact->actgate;
    switch (act->action)
    {
	case act_16_new:
	    ram = (uchar *)Malloc(sizeof(ramarray));
	    actgate->info = (void *)ram;
	    break;

	case act_16_copy:
	    ram = (uchar *)Malloc(sizeof(ramarray));
	    actgate->info = (void *)ram;
	    ram2 = (uchar *)lact->actgate2->info;
	    memcpy(ram, ram2, sizeof(ramarray));
	    break;

	case act_16_dispose:
	    ram = (uchar *)actgate->info;
	    Free(ram);
	    break;

	case act_16_sim:
	    if (!(actgate->vars & REG_C))
	    {
		ram = (uchar *)actgate->info;
		/* address bits 12 to 0 are in registers P (bit 12) to D */
		addr = 0;
		for (i = 0; i <= 12; i++)
		    if (actgate->vars & (REG_P << i))
			addr |= 4096 >> i;
		if ((actgate->vars & REG_B) && !(actgate->vars & REG_A))
		{
		    ramval = ram[addr];
		    (*act->hook_output)(
			    act->lact, actgate->pin[13],
			    log_16_bv[((ramval / 128) & 1) - false]);
		    (*act->hook_output)(act->lact, actgate->pin[14],
					log_16_bv[((ramval / 64) & 1) - false]);
		    (*act->hook_output)(act->lact, actgate->pin[15],
					log_16_bv[((ramval / 32) & 1) - false]);
		    (*act->hook_output)(act->lact, actgate->pin[16],
					log_16_bv[((ramval / 16) & 1) - false]);
		    (*act->hook_output)(act->lact, actgate->pin[17],
					log_16_bv[((ramval / 8) & 1) - false]);
		    (*act->hook_output)(act->lact, actgate->pin[18],
					log_16_bv[((ramval / 4) & 1) - false]);
		    (*act->hook_output)(act->lact, actgate->pin[19],
					log_16_bv[((ramval / 2) & 1) - false]);
		    (*act->hook_output)(act->lact, actgate->pin[20],
					log_16_bv[(ramval & 1) - false]);
		}
		else if (!(actgate->vars & REG_B))
		{
		    (*act->hook_input)(act->lact, actgate->pin[13], &v);
		    ramval = log_16_vb[(long)v - (long)log_none];
		    (*act->hook_input)(act->lact, actgate->pin[14], &v);
		    ramval = ramval * 2 + log_16_vb[(long)v - (long)log_none];
		    (*act->hook_input)(act->lact, actgate->pin[15], &v);
		    ramval = ramval * 2 + log_16_vb[(long)v - (long)log_none];
		    (*act->hook_input)(act->lact, actgate->pin[16], &v);
		    ramval = ramval * 2 + log_16_vb[(long)v - (long)log_none];
		    (*act->hook_input)(act->lact, actgate->pin[17], &v);
		    ramval = ramval * 2 + log_16_vb[(long)v - (long)log_none];
		    (*act->hook_input)(act->lact, actgate->pin[18], &v);
		    ramval = ramval * 2 + log_16_vb[(long)v - (long)log_none];
		    (*act->hook_input)(act->lact, actgate->pin[19], &v);
		    ramval = ramval * 2 + log_16_vb[(long)v - (long)log_none];
		    (*act->hook_input)(act->lact, actgate->pin[20], &v);
		    ramval = ramval * 2 + log_16_vb[(long)v - (long)log_none];
		    ram[addr] = ramval;
		}
	    }
	    break;

	case act_16_configgate:
	    peek(actgate->attr[attr_addrdec].i1, act);
	    break;

	case act_16_configchgate:
	    ram = (uchar *)actgate->info;
	    configchgate(act);
	    break;

	case act_16_write:
	    if (actgate->attr[attr_saveit].b)
	    {
		ram = (uchar *)actgate->info;
		for (addr = actgate->attr[attr_savemin].i1;
		     addr <= actgate->attr[attr_savemax].i1; addr++)
		    fprintf(*lact->actfile, "%d\n", ram[addr]);
	    }
	    break;

	case act_16_read:
	    if (actgate->attr[attr_saveit].b)
	    {
		ram = (uchar *)actgate->info;
		for (addr = actgate->attr[attr_savemin].i1;
		     addr <= actgate->attr[attr_savemax].i1; addr++)
		{
		    fscanf(*lact->actfile, "%d%*[^\n]", &value);
		    getc(*lact->actfile);
		    ram[addr] = value;
		}
	    }
	    break;
    }
}

#undef ramsize
#undef attr_mode
#undef attr_addrhex
#undef attr_addrdec
#undef attr_valhex
#undef attr_valdec
#undef attr_saveit
#undef attr_loadname
#undef attr_savename
#undef attr_savemin
#undef attr_savemax


/*
 *---------------------------------------------------------------------
 * byte_reverse --
 *---------------------------------------------------------------------
 */

static long
byte_reverse(long n)
{
    return (((n / 128) & 1) + ((n / 64) & 1) * 2 + ((n / 32) & 1) * 4 +
	    ((n / 16) & 1) * 8 + ((n / 8) & 1) * 16 + ((n / 4) & 1) * 32 +
	    ((n / 2) & 1) * 64 + (n & 1) * 128);
}


#define SCRNWIDTH 64
#define SCRNHEIGHT 16
#define xspc 6
#define yspc 9
#define xtoff 0
#define ytoff 0


typedef struct dispinfo
{
    long xpos, ypos;
    boolean savetrig, saveclr, chgflag;
    char scrn[SCRNHEIGHT][SCRNWIDTH];
} dispinfo;


/*
 *---------------------------------------------------------------------
 * findorg --
 *---------------------------------------------------------------------
 */

static void
findorg(long *xorg, long *yorg, log_16_action *act)
{
    short tx, ty;
    log_action *lact;

    lact = act->lact;
    tx = 0;
    ty = 0;
    (*lact->hook.xform)(lact->actgate, &tx, &ty);
    *xorg = tx - 21;
    *yorg = ty - yspc * SCRNHEIGHT + 22;
}

/*
 *---------------------------------------------------------------------
 * xorcursor --
 *---------------------------------------------------------------------
 */

static void
xorcursor(log_16_action *act, dispinfo *dip)
{
    long xorg, yorg;

    findorg(&xorg, &yorg, act);
    m_color((long)crtcolor);
    m_colormode((long)m_xor);
    m_fillrect(xorg + dip->xpos * xspc, yorg + dip->ypos * yspc,
	       xorg + (dip->xpos + 1) * xspc - 1,
	       yorg + (dip->ypos + 1) * yspc - 1);
    m_colormode((long)m_normal);
}

/*
 *---------------------------------------------------------------------
 * erasedisp --
 *---------------------------------------------------------------------
 */

static void
erasedisp(log_16_action *act)
{
    long xorg, yorg;
    log_action *lact;

    lact = act->lact;
    (*lact->hook.hidecursor)();
    findorg(&xorg, &yorg, act);
    m_color((long)lact->color.backgr);
    m_fillrect(xorg - 2, yorg - 2, xorg + xspc * SCRNWIDTH + 1,
	       yorg + yspc * SCRNHEIGHT + 1);
    (*lact->hook.unhidecursor)();
}

/*
 *---------------------------------------------------------------------
 * refrdisp --
 *---------------------------------------------------------------------
 */

static void
refrdisp(log_16_action *act, dispinfo *dip)
{
    long x, y, yy, xorg, yorg;
    log_action *lact;
    char text[2];

    lact = act->lact;
    (*lact->hook.hidecursor)();
    findorg(&xorg, &yorg, act);
    m_color((long)lact->color.gate);
    m_drawrect(xorg - 2, yorg - 2, xorg + xspc * SCRNWIDTH + 1,
	       yorg + yspc * SCRNHEIGHT + 1);
    for (y = 0; y < SCRNHEIGHT; y++)
    {
	yy = yorg + y * yspc;
	m_color((long)lact->color.backgr);
	m_fillrect(xorg, yy, xorg + xspc * SCRNWIDTH - 1, yy + yspc - 1);
	m_color((long)crtcolor);
	for (x = 0; x < SCRNWIDTH; x++)
	{
	    if (dip->scrn[y][x] != ' ')
	    {
		sprintf(text, "%c", dip->scrn[y][x]);
		m_drawstr(xorg + x * xspc, yy, (char *)crtfont, text);
	    }
	}
    }
    xorcursor(act, dip);
    (*lact->hook.unhidecursor)();
}

/*
 *---------------------------------------------------------------------
 * cleardisp --
 *---------------------------------------------------------------------
 */

static void
cleardisp(dispinfo *dip)
{
    memset((void *)dip->scrn, ' ', (long)(SCRNWIDTH * SCRNHEIGHT));
    dip->xpos = 0;
    dip->ypos = 0;
    dip->chgflag = true;
}

/*
 *---------------------------------------------------------------------
 * scrollup --
 *---------------------------------------------------------------------
 */

static void
scrollup(dispinfo *dip)
{
    memmove((void *)dip->scrn[0], (void *)dip->scrn[1],
	    SCRNWIDTH * (SCRNHEIGHT - 1L));
    memset((void *)dip->scrn[SCRNHEIGHT - 1], ' ', (long)SCRNWIDTH);
    dip->chgflag = true;
}

/*
 *---------------------------------------------------------------------
 * dispoption --
 *
 *	True if the display has a Yes/No attribute of this name, set to Yes.
 *---------------------------------------------------------------------
 */

static boolean
dispoption(log_action *lact, char *name)
{
    short attrnum; /* counts from 1; 0 if there is none */

    (*lact->hook2->findattrnum)(lact->actgate->kind, name, "B", &attrnum);
    return (attrnum != 0 && lact->actgate->attr[attrnum - 1].b);
}

/*
 *---------------------------------------------------------------------
 * drawchar --
 *---------------------------------------------------------------------
 */

static void
drawchar(char ch, log_16_action *act, dispinfo *dip)
{
    log_action *lact;

    lact = act->lact;
    if (ch < ' ')
    {
	switch (ch)
	{
	    case '\001':
		dip->xpos = 0;
		dip->ypos = 0;
		dip->chgflag = true;
		break;

	    case '\007':
		putchar('\007');
		break;

	    case '\b':
		if (dip->xpos > 0)
		{
		    dip->xpos--;
		    dip->chgflag = true;
		    if (dispoption(lact, "erase-bs"))
			dip->scrn[dip->ypos][dip->xpos] = ' ';
		}
		break;

	    case '\t':
		memset((void *)(&dip->scrn[dip->ypos][dip->xpos]), ' ',
		       SCRNWIDTH - dip->xpos);
		dip->chgflag = true;
		break;

	    case '\n':
		if (dip->ypos < SCRNHEIGHT - 1)
		{
		    dip->ypos++;
		    dip->chgflag = true;
		}
		else
		    scrollup(dip);
		break;

	    case '\013':
		memset((void *)(&dip->scrn[dip->ypos][dip->xpos]), ' ',
		       SCRNWIDTH * SCRNHEIGHT - dip->ypos * SCRNWIDTH -
			       dip->xpos);
		dip->chgflag = true;
		break;

	    case '\f':
		cleardisp(dip);
		break;

	    case '\015':
		dip->xpos = 0;
		dip->chgflag = true;
		if (dispoption(lact, "auto-lf"))
		    drawchar('\n', act, dip);
		break;

	    case '\034':
		if (dip->xpos < SCRNWIDTH - 1)
		{
		    dip->xpos++;
		    dip->chgflag = true;
		}
		break;

	    case '\037':
		if (dip->ypos > 0)
		{
		    dip->ypos--;
		    dip->chgflag = true;
		}
		break;
	}
	return;
    }
    if ((ch & (~127)) != 0)
	return;
    dip->scrn[dip->ypos][dip->xpos] = ch;
    dip->xpos++;
    if (dip->xpos >= SCRNWIDTH)
    {
	if (dispoption(lact, "auto-wrap"))
	{
	    dip->xpos = 0;
	    if (dip->ypos < SCRNHEIGHT - 1)
		dip->ypos++;
	    else
		scrollup(dip);
	}
	else
	    dip->xpos--;
    }
    dip->chgflag = true;
}


/*
 *---------------------------------------------------------------------
 * Log_mygates_ascdisp --
 *---------------------------------------------------------------------
 */

void
Log_mygates_ascdisp(log_16_action *act)
{ /*ascdisp*/
    dispinfo *dip;
    dispinfo *dip2;
    m_chpicrec **savef;
    log_action *lact;
    log_grec *actgate;

    lact = act->lact;
    actgate = lact->actgate;
    switch (act->action)
    {
	case act_16_new:
	    (*lact->hook.getcolor)("CRT", &crtcolor, log_green);
	    m_seefont(&savef);
	    m_choosefont(0L);
	    m_seefont(&crtfont);
	    m_setfont(savef);
	    dip = (dispinfo *)Malloc(sizeof(dispinfo));
	    actgate->info = (void *)dip;
	    cleardisp(dip);
	    dip->savetrig = true;
	    dip->saveclr = true;
	    break;

	case act_16_copy:
	    dip = (dispinfo *)Malloc(sizeof(dispinfo));
	    actgate->info = (void *)dip;
	    dip2 = (dispinfo *)lact->actgate2->info;
	    *dip = *dip2;
	    break;

	case act_16_dispose:
	    dip = (dispinfo *)actgate->info;
	    Free(dip);
	    break;

	case act_16_sim:
	    dip = (dispinfo *)actgate->info;
	    if ((actgate->vars & REG_J))
	    {
		if (!dip->saveclr)
		    cleardisp(dip);
	    }
	    else if ((actgate->vars & REG_I) && !dip->savetrig)
		drawchar((char)byte_reverse(actgate->vars >> 8 & 255), act,
			 dip);
	    dip->saveclr = ((actgate->vars & REG_J));
	    dip->savetrig = ((actgate->vars & REG_I));
	    break;

	case act_16_draw:
	    dip = (dispinfo *)actgate->info;
	    if (lact->refrflag || dip->chgflag)
	    {
		refrdisp(act, dip);
		dip->chgflag = false;
	    }
	    break;

	case act_16_erase:
	    dip = (dispinfo *)actgate->info;
	    erasedisp(act);
	    break;
    }
}

#undef SCRNWIDTH
#undef SCRNHEIGHT
#undef xspc
#undef yspc
#undef xtoff
#undef ytoff


#define map "1234567890-=qwertyuiop[]asdfghjkl;'\015zxcvbnm,./ \b            "
#define map_s \
    "!@#$%^&*()_+QWERTYUIOP{}ASDFGHJKL:\"\015ZXCVBNM<>? \177            "
#define map_c                                                                  \
    "12345\036789\0\037\036\021\027\005\022\024\031\025\t\017\020\033\035\001" \
    "\023\004\006\007\b\n\013\f~`\015"                                         \
    "\032\030\003\026\002\016\015,./ \b            "


/* Registers of Log_mygates_asckbd.  The character is in A (bit 0) to H. */
#define KBD_STROBE REG_I
#define KBD_SHIFT REG_J
#define KBD_CTRL REG_K

/*
 *---------------------------------------------------------------------
 * Log_mygates_asckbd --
 *---------------------------------------------------------------------
 */

void
Log_mygates_asckbd(log_16_action *act)
{
    char ch;
    long keyx, keyy;
    boolean asciimode;
    log_action *lact;
    log_grec *actgate;

    lact = act->lact;
    actgate = lact->actgate;
    switch (act->action)
    {
	case act_16_sim:
	    if ((long)actgate->info <= 0)
	    {
		if ((actgate->vars & KBD_STROBE))
		    actgate->info = (na_long)6;
	    }
	    else
	    {
		actgate->info = (na_long)((long)actgate->info - 1);
		if ((long)actgate->info <= 0)
		    actgate->vars &= ~KBD_STROBE;
	    }
	    break;

	case act_16_touch:
	    if (P_ibetween(-11L, lact->actx, 12L) &&
		P_ibetween(-5L, lact->acty, 4L))
	    {
		keyx = (lact->actx + 11) / 2;
		keyy = (lact->acty + 5) / 2;
		if (keyy != 4 || keyx == 0 || (keyx >= 3 && keyx <= 8))
		{
		    asciimode = (actgate->attr[0].nv == 0);
		    if (asciimode && keyy == 3 && keyx == 10)
		    {
			/*shift key*/
			actgate->vars ^= KBD_SHIFT;
			actgate->vars &= ~KBD_CTRL;
		    }
		    else if (asciimode && keyy == 4 && keyx == 0)
		    {
			/*ctrl key*/
			actgate->vars ^= KBD_CTRL;
			actgate->vars &= ~KBD_SHIFT;
		    }
		    else
		    {
			if (keyy == 4 && keyx >= 3 && keyx <= 8)
			    keyx = 3;
			if (asciimode)
			{
			    if ((actgate->vars & KBD_CTRL))
				ch = map_c[keyy * 12 + keyx];
			    else if ((actgate->vars & KBD_SHIFT))
				ch = map_s[keyy * 12 + keyx];
			    else
				ch = map[keyy * 12 + keyx];
			}
			else
			    ch = (char)(keyy * 16 + keyx);
			actgate->vars =
				byte_reverse((long)ch) << 8 | KBD_STROBE;
		    }
		    lact->actflag = true;
		}
	    }
	    break;
    }
}

#undef map
#undef map_s
#undef map_c


/* End. */
