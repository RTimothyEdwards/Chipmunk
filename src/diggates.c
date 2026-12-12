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
#define attr_mode 1
#define attr_addrhex 2
#define attr_addrdec 3
#define attr_valhex 4
#define attr_valdec 5
#define attr_saveit 6
#define attr_loadname 7
#define attr_savename 8
#define attr_savemin 9
#define attr_savemax 10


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
    if (n != actgate->attr[attr_addrhex - 1].i1)
	actgate->attr[attr_addrhex - 1].changed = true;
    if (n != actgate->attr[attr_addrdec - 1].i1)
	actgate->attr[attr_addrdec - 1].changed = true;
    if (ram[n] != actgate->attr[attr_valhex - 1].i1)
	actgate->attr[attr_valhex - 1].changed = true;
    if (ram[n] != actgate->attr[attr_valdec - 1].i1)
	actgate->attr[attr_valdec - 1].changed = true;
    actgate->attr[attr_addrhex - 1].i1 = n;
    actgate->attr[attr_addrdec - 1].i1 = n;
    actgate->attr[attr_valhex - 1].i1 = ram[n];
    actgate->attr[attr_valdec - 1].i1 = ram[n];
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
    ram[actgate->attr[attr_addrdec - 1].i1] = n;
    if (actgate->attr[attr_mode - 1].nv != 1)
    {
	peek(actgate->attr[attr_addrdec - 1].i1 + 1, act);
	return;
    }
    actgate->attr[attr_valdec - 1].i1 = n;
    actgate->attr[attr_valdec - 1].changed = true;
    actgate->attr[attr_valhex - 1].i1 = n;
    actgate->attr[attr_valhex - 1].changed = true;
}

/*
 *---------------------------------------------------------------------
 * configchgate --
 *---------------------------------------------------------------------
 */

static void
configchgate(log_16_action *act)
{
    long index_;
    boolean lineflag;
    char buf[256];
    FILE *textfile;
    log_action *lact;
    log_grec *actgate;
    uchar *ram;
    log_gattrrec *gattr;
    char text[256];
    char *TEMP;

    textfile = NULL;
    lact = act->lact;
    actgate = lact->actgate;
    ram = (uchar *)actgate->info;
    gattr = &actgate->attr[lact->actx - 1];
    switch (lact->actx)
    {
	case attr_addrdec:
	case attr_addrhex:
	    peek(gattr->i1, act);
	    break;

	case attr_valdec:
	case attr_valhex:
	    if (actgate->attr[attr_mode - 1].nv != 0)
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
		for (index_ = actgate->attr[attr_savemin - 1].i1;
		     index_ <= actgate->attr[attr_savemax - 1].i1; index_++)
		{
		    if (lineflag)
			fprintf(textfile, "%.4lX:", index_ & 0xffffL);
		    lineflag = false;
		    fprintf(textfile, "%.2X", ram[index_] & 0xff);
		    if ((index_ & 15) == 15)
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
		    TEMP = (char *)strchr(buf, '\n');
		    if (TEMP != NULL)
			*TEMP = 0;
		    sprintf(text, "%.4s", buf);
		    index_ = P_mod(strtol(text, NULL, 16), ramsize + 1L);
		    while (strlen(buf) > 6)
		    {
			ram[index_] =
				strtol(strpart(text, buf, 6, 7), NULL, 16);
			strcpy(buf, buf + 2);
			index_ = (index_ + 1) % (ramsize + 1);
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
	    peek(actgate->attr[attr_addrdec - 1].i1, act);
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
    log_action *lact;
    log_grec *actgate;
    int TEMP;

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
	    if ((((unsigned long)actgate->vars) & (1L << 13)) == 0)
	    {
		ram = (uchar *)actgate->info;
		/*   addr := vars.u1 div 8;  */
		addr = ((((unsigned long)actgate->vars) & (1L << 0)) != 0) *
			       4096 +
		       ((((unsigned long)actgate->vars) & (1L << 1)) != 0) *
			       2048 +
		       ((((unsigned long)actgate->vars) & (1L << 2)) != 0) *
			       1024 +
		       ((((unsigned long)actgate->vars) & (1L << 3)) != 0) *
			       512 +
		       ((((unsigned long)actgate->vars) & (1L << 4)) != 0) *
			       256 +
		       ((((unsigned long)actgate->vars) & (1L << 5)) != 0) *
			       128;
		addr += ((((unsigned long)actgate->vars) & (1L << 6)) != 0) *
				64 +
			((((unsigned long)actgate->vars) & (1L << 7)) != 0) *
				32 +
			((((unsigned long)actgate->vars) & (1L << 8)) != 0) *
				16 +
			((((unsigned long)actgate->vars) & (1L << 9)) != 0) *
				8 +
			((((unsigned long)actgate->vars) & (1L << 10)) != 0) *
				4 +
			((((unsigned long)actgate->vars) & (1L << 11)) != 0) *
				2 +
			((((unsigned long)actgate->vars) & (1L << 12)) != 0);
		if ((((unsigned long)actgate->vars) & (1L << 14)) != 0 &&
		    (((unsigned long)actgate->vars) & (1L << 15)) == 0)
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
		else if ((((unsigned long)actgate->vars) & (1L << 14)) == 0)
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
	    peek(actgate->attr[attr_addrdec - 1].i1, act);
	    break;

	case act_16_configchgate:
	    ram = (uchar *)actgate->info;
	    configchgate(act);
	    break;

	case act_16_write:
	    if (actgate->attr[attr_saveit - 1].b)
	    {
		ram = (uchar *)actgate->info;
		for (addr = actgate->attr[attr_savemin - 1].i1;
		     addr <= actgate->attr[attr_savemax - 1].i1; addr++)
		    fprintf(*lact->actfile, "%d\n", ram[addr]);
	    }
	    break;

	case act_16_read:
	    if (actgate->attr[attr_saveit - 1].b)
	    {
		ram = (uchar *)actgate->info;
		for (addr = actgate->attr[attr_savemin - 1].i1;
		     addr <= actgate->attr[attr_savemax - 1].i1; addr++)
		{
		    fscanf(*lact->actfile, "%d%*[^\n]", &TEMP);
		    getc(*lact->actfile);
		    ram[addr] = TEMP;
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


#define width_ 64
#define height_ 16
#define xspc 6
#define yspc 9
#define xtoff 0
#define ytoff 0


typedef struct dispinfo
{
    long xpos, ypos;
    boolean savetrig, saveclr, chgflag;
    char scrn[height_][width_];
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
    *yorg = ty - yspc * height_ + 22;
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
    m_fillrect(xorg - 2, yorg - 2, xorg + xspc * width_ + 1,
	       yorg + yspc * height_ + 1);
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
    m_drawrect(xorg - 2, yorg - 2, xorg + xspc * width_ + 1,
	       yorg + yspc * height_ + 1);
    for (y = 0; y < height_; y++)
    {
	yy = yorg + y * yspc;
	m_color((long)lact->color.backgr);
	m_fillrect(xorg, yy, xorg + xspc * width_ - 1, yy + yspc - 1);
	m_color((long)crtcolor);
	for (x = 0; x < width_; x++)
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
    memset((void *)dip->scrn, ' ', (long)(width_ * height_));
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
	    width_ * (height_ - 1L));
    memset((void *)dip->scrn[height_ - 1], ' ', (long)width_);
    dip->chgflag = true;
}

/*
 *---------------------------------------------------------------------
 * drawchar --
 *---------------------------------------------------------------------
 */

static void
drawchar(char ch, log_16_action *act, dispinfo *dip)
{
    short attrnum;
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
		    (*lact->hook2->findattrnum)(lact->actgate->kind, "erase-bs",
						"B", &attrnum);
		    if (attrnum != 0 && lact->actgate->attr[attrnum - 1].b)
			dip->scrn[dip->ypos][dip->xpos] = ' ';
		}
		break;

	    case '\t':
		memset((void *)(&dip->scrn[dip->ypos][dip->xpos]), ' ',
		       width_ - dip->xpos);
		dip->chgflag = true;
		break;

	    case '\n':
		if (dip->ypos < height_ - 1)
		{
		    dip->ypos++;
		    dip->chgflag = true;
		}
		else
		    scrollup(dip);
		break;

	    case '\013':
		memset((void *)(&dip->scrn[dip->ypos][dip->xpos]), ' ',
		       width_ * height_ - dip->ypos * width_ - dip->xpos);
		dip->chgflag = true;
		break;

	    case '\f':
		cleardisp(dip);
		break;

	    case '\015':
		dip->xpos = 0;
		dip->chgflag = true;
		(*lact->hook2->findattrnum)(lact->actgate->kind, "auto-lf", "B",
					    &attrnum);
		if (attrnum != 0 && lact->actgate->attr[attrnum - 1].b)
		    drawchar('\n', act, dip);
		break;

	    case '\034':
		if (dip->xpos < width_ - 1)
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
    if (dip->xpos >= width_)
    {
	(*lact->hook2->findattrnum)(lact->actgate->kind, "auto-wrap", "B",
				    &attrnum);
	if (attrnum != 0 && lact->actgate->attr[attrnum - 1].b)
	{
	    dip->xpos = 0;
	    if (dip->ypos < height_ - 1)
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
	    if ((((unsigned long)actgate->vars) & (1L << 6)) != 0)
	    {
		if (!dip->saveclr)
		    cleardisp(dip);
	    }
	    else if ((((unsigned long)actgate->vars) & (1L << 7)) != 0 &&
		     !dip->savetrig)
		drawchar((char)byte_reverse(((long)actgate->vars / 256L) & 255),
			 act, dip);
	    dip->saveclr = ((((unsigned long)actgate->vars) & (1L << 6)) != 0);
	    dip->savetrig = ((((unsigned long)actgate->vars) & (1L << 7)) != 0);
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

#undef width_
#undef height_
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
    int TEMP;

    lact = act->lact;
    actgate = lact->actgate;
    switch (act->action)
    {
	case act_16_sim:
	    if ((long)actgate->info <= 0)
	    {
		if ((((unsigned long)actgate->vars) & (1L << 7)) != 0)
		    actgate->info = (na_long)6;
	    }
	    else
	    {
		actgate->info = (na_long)((long)actgate->info - 1);
		if ((long)actgate->info <= 0)
		    actgate->vars = (na_long)(((unsigned long)actgate->vars) &
					      (~(1L << 7)));
	    }
	    break;

	case act_16_touch:
	    if (P_ibetween(-11L, lact->actx, 12L) &&
		P_ibetween(-5L, lact->acty, 4L))
	    {
		keyx = (lact->actx + 11) / 2;
		keyy = (lact->acty + 5) / 2;
		if (keyy != 4 ||
		    (unsigned long)keyx < 32 && ((1L << keyx) & 0x1f9) != 0)
		{
		    asciimode = (actgate->attr[0].nv == 0);
		    if (asciimode && keyy == 3 && keyx == 10)
		    {
			TEMP = ((((unsigned long)actgate->vars) & (1L << 6)) ==
				0);
			actgate->vars =
				(na_long)(((unsigned long)actgate->vars) &
					  (~(1L << 6)));
			actgate->vars =
				(na_long)(((unsigned long)actgate->vars) |
					  (((long)TEMP) << 6));
			/*shift key*/
			actgate->vars =
				(na_long)(((unsigned long)actgate->vars) &
					  (~(1L << 5)));
		    }
		    else if (asciimode && keyy == 4 && keyx == 0)
		    {
			TEMP = ((((unsigned long)actgate->vars) & (1L << 5)) ==
				0);
			actgate->vars =
				(na_long)(((unsigned long)actgate->vars) &
					  (~(1L << 5)));
			actgate->vars =
				(na_long)(((unsigned long)actgate->vars) |
					  (((long)TEMP) << 5));
			/*ctrl key*/
			actgate->vars =
				(na_long)(((unsigned long)actgate->vars) &
					  (~(1L << 6)));
		    }
		    else
		    {
			if (keyy == 4 && keyx >= 3 && keyx <= 8)
			    keyx = 3;
			if (asciimode)
			{
			    if ((((unsigned long)actgate->vars) & (1L << 5)) !=
				0)
				ch = map_c[keyy * 12 + keyx];
			    else if ((((unsigned long)actgate->vars) &
				      (1L << 6)) != 0)
				ch = map_s[keyy * 12 + keyx];
			    else
				ch = map[keyy * 12 + keyx];
			}
			else
			    ch = (char)(keyy * 16 + keyx);
			actgate->vars =
				(na_long)(byte_reverse((long)ch) * 256 + 128);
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
