/* Output from p2c, the Pascal-to-C translator */
/* From input file "logcom.text" */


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

      LOG 4.0   Built-in tools module

      David Gillespie  7/15/85

*/


#include <p2c/p2c.h>

#ifndef LOGDEF_H
#include "def.h"
#endif

#ifndef SYSGLOBALS_H
#include <p2c/sysglobals.h>
#endif

#ifndef SYSDEVS_H
#include <p2c/sysdevs.h>
#endif

#ifndef RND_H
#include <p2c/rnd.h>
#endif

#ifndef MISC_H
#include <p2c/misc.h>
#endif

#ifndef NEWCI_H
#include <p2c/newci.h>
#endif

#ifndef FILEPACK_H
#include <p2c/filepack.h>
#endif

#ifndef CITINFOMOD_H
#include <p2c/citinfomod.h>
#endif

#ifndef IODECLARATIONS_H
#include <p2c/iodecl.h>
#endif

#ifndef GENERAL_1_H
#include <p2c/general_1.h>
#endif

#ifndef GENERAL_2_H
#include <p2c/general_2.h>
#endif

#ifndef GENERAL_3_H
#include <p2c/general_3.h>
#endif

#ifndef FS_H
#include <p2c/fs.h>
#endif

#ifndef MYLIB_H
#include <p2c/mylib.h>
#endif


#include "font.h"

#ifndef NEWKBD_H
#include <p2c/newkbd.h>
#endif

#ifndef NEWASM_H
#include <p2c/newasm.h>
#endif

#ifndef NEWCRT_H
#include <p2c/newcrt.h>
#endif


#define LOGCOM_G
#include "com.h"


#define newci_findprocedure findprocedure
extern boolean findprocedure(char *name, void (**start)());

#define attr_time 1
#define attr_tstep 2
#define attr_perf 3
#define attr_fast 4
#define attr_clock 5
#define attr_watch 6
#define timeattrs 6


typedef struct _REC_timeinfoarr
{
    short y, y0;
} _REC_timeinfoarr;

typedef _REC_timeinfoarr timeinfoarr[timeattrs];

typedef struct timeattrrec
{
    char *disp, *disp0;
    short dtype;
    union
    {
	struct
	{
	    long i, i0;
	};
	struct
	{
	    double r, r0;
	};
    };
} timeattrrec;

typedef timeattrrec timeattrarr[timeattrs];

typedef void (*procarray[256])(log_action *act);


static log_simstatekinds oldoldsimstate, old3simstate;
static short timecolor;
static boolean timeexists, timechanged, timeinit;
static timeattrarr timeattr;
static _REC_timeinfoarr *timeinfo;
static long oldperftime, perftime, watchtime;
static boolean watchflag, drawtime, refrtime;

static long numprocs_7;
static void (**procs_7)(log_action *act);
static log_krec *unfoundkind;
static boolean unfoundshown;


/*
 *---------------------------------------------------------------------
 * Log_0_proc --
 *---------------------------------------------------------------------
 */

void
Log_0_proc(act)
    log_action *act;
{
    switch (act->action)
    {
	case act_init:
	    act->acttool->simulator = true;
	    act->acttool->ready = true;
	    act->acttool->nostatus = true;
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * edit_1 --
 *---------------------------------------------------------------------
 */

static void
edit_1(proc, proclen, sl, mode)
    uchar *proc;
    long *proclen;
    na_strlist **sl;
    long mode;
{
    long i;
    na_strlist *l1;
    char buf[9];
    char ch;
    char STR1[22];
    char STR2[256];
    char STR3[256];
    char *TEMP;
    long FORLIM;

    *buf = '\0';
    i = 1;
    while (i <= 8 && proc[i - 1] != '\0')
    {
	if (proc[i - 1] < ' ')
	{
	    *buf = '\0';
	    i = 20;
	}
	else
	{
	    sprintf(buf + strlen(buf), "%c", proc[i - 1]);
	    i++;
	}
    }
    if ((unsigned long)mode < 32 && ((1L << mode) & 0x6) != 0)
    {
	if (mode == 1 && *buf == '\0')
	    strcpy(buf, "(none)");
	sprintf(STR1, "Signal name: %s", buf);
	l1 = strlist_insert(sl, STR1);
	return;
    }
    if (mode == 0)
    {
	printf("\f");
	printf("Common-node gate\n\n");
	printf("Current signal name: ");
	if (*buf == '\0')
	    printf("(no name)");
	else
	    fputs(buf, stdout);
	printf("\n\nChange this? ");
	ch = toupper(nk_getkey());
	if (ch == 'Y')
	{
	    printf("\nNew name: ");
	    fgets(buf, 9, stdin);
	    TEMP = (char *)strchr(buf, '\n');
	    if (TEMP != NULL)
		*TEMP = 0;
	}
    }
    else if (mode == 3)
    {
	if (*sl != NULL && !strncmp((*sl)->s, "Signal name: ", 13L))
	{
	    strsub(buf, (*sl)->s, 14, 8);
	    ch = 'Y';
	}
	else
	    ch = 'N';
    }
    else
	ch = 'N';
    if (ch != 'Y')
	return;
    strcpy(STR3, strltrim(strrtrim(strcpy(STR2, buf))));
    strcpy(buf, STR3);
    FORLIM = strlen(buf);
    for (i = 0; i < FORLIM; i++)
	proc[i] = buf[i];
    proc[strlen(buf)] = '\0';
}


/*
 *---------------------------------------------------------------------
 * Log_1_proc --
 *---------------------------------------------------------------------
 */

void
Log_1_proc(act)
    log_action *act;
{
    switch (act->action)
    {
	case act_init:
	    act->acttool->simulator = true;
	    act->acttool->ready = true;
	    act->acttool->nostatus = true;
	    break;

	case act_edit:
	    edit_1(act->actproc, &act->actx, &act->actstrlist, act->acty);
	    break;
    }
}


#define ystart 23
#define yincr 11


/* Local variables for Log_7_time: */
struct LOC_Log_7_time
{
    log_action *act;
    short x, y;
};

/*
 *---------------------------------------------------------------------
 * displaystate --
 *---------------------------------------------------------------------
 */

static void
displaystate(state, LINK)
    log_simstatekinds state;
    struct LOC_Log_7_time *LINK;
{
    switch (state)
    {
	case simst_off:
	    m_color((long)log_black);
	    break;

	case simst_notready:
	    m_color((long)log_red);
	    break;

	case simst_notactive:
	    m_color((long)log_orange);
	    break;

	case simst_running:
	    m_color((long)log_yellow);
	    break;

	default:
	    m_color((long)LINK->act->color.backgr);
	    break;
    }
    m_fillrect(LINK->x - 3L, LINK->y - 3L, LINK->x + 3L, LINK->y + 3L);
}

/*
 *---------------------------------------------------------------------
 * attrsame --
 *---------------------------------------------------------------------
 */

static boolean
attrsame(i, LINK)
    long i;
    struct LOC_Log_7_time *LINK;
{
    boolean Result;

    switch (timeattr[i - 1].dtype)
    {
	case 1:
	    Result = (timeattr[i - 1].r == timeattr[i - 1].r0);
	    break;

	case 2:
	    Result = (timeattr[i - 1].i == timeattr[i - 1].i0);
	    break;
    }
    return Result;
}

/*
 *---------------------------------------------------------------------
 * touchwatch --
 *---------------------------------------------------------------------
 */

static void
touchwatch(g, LINK)
    log_grec *g;
    struct LOC_Log_7_time *LINK;
{
    if (watchflag)
    {
	watchflag = false;
	return;
    }
    watchflag = true;
    watchtime = sysclock();
    if (g == NULL || g->attr[attr_watch - 1].b)
	return;
    g->attr[attr_watch - 1].b = true;
    timechanged = true;
    g->vars = (na_long)(((long)g->vars) | 1);
}

/*
 *---------------------------------------------------------------------
 * checkcolors --
 *---------------------------------------------------------------------
 */

static void
checkcolors(LINK)
    struct LOC_Log_7_time *LINK;
{
    (*LINK->act->hook.getcolor)("TIME", &timecolor, log_dyellow);
}


/*
 *---------------------------------------------------------------------
 * Log_7_time --
 *---------------------------------------------------------------------
 */

void
Log_7_time(act_)
    log_action *act_;
{
    struct LOC_Log_7_time V;
    short i, i1, i2, i3;
    boolean refr, draw;
    log_action *act;
    char STR1[256];
    char STR2[256], STR3[256];

    V.act = act_;
    act = V.act;
    switch (act->action)
    {
	case act_newkind:
	    oldoldsimstate = simst_null;
	    perftime = 0;
	    for (i = 0; i <= 2; i++)
	    {
		timeattr[i].dtype = 1;
		timeattr[i].r = 0;
		timeattr[i].r0 = 0;
	    }
	    for (i = 3; i <= 5; i++)
	    {
		timeattr[i].dtype = 2;
		timeattr[i].i = 0.0;
		timeattr[i].i0 = 0.0;
	    }
	    for (i = 0; i < timeattrs; i++)
	    {
		timeattr[i].disp = (char *)Malloc(81);
		*timeattr[i].disp = '\0';
		timeattr[i].disp0 = (char *)Malloc(81);
		*timeattr[i].disp0 = '\0';
	    }
	    watchflag = false;
	    timeexists = false;
	    timechanged = true;
	    timeinit = true;
	    checkcolors(&V);
	    break;

	case act_color:
	    checkcolors(&V);
	    break;

	case act_pass:
	    if (act->actgate == NULL)
	    {
		if (timeexists || timeinit)
		{
		    for (i = 0; i < timeattrs; i++)
		    {
			switch (timeattr[i].dtype)
			{
			    case 1:
				timeattr[i].r0 = timeattr[i].r;
				break;

			    case 2:
				timeattr[i].i0 = timeattr[i].i;
				break;
			}
			strcpy(timeattr[i].disp0, timeattr[i].disp);
		    }
		    timeattr[attr_time - 1].r = act->time;
		    timeattr[attr_tstep - 1].r = act->prevtimestep;
		    if (act->oldsimstate == simst_running)
		    {
			perftime = sysclock();
			timeattr[attr_perf - 1].r =
				(perftime - oldperftime) / 100.0;
			oldperftime = perftime;
		    }
		    timeattr[attr_fast - 1].i = act->fastspeed;
		    timeattr[attr_clock - 1].i = sysclock() / 100;
		    if (watchflag)
			timeattr[attr_watch - 1].i = sysclock() - watchtime;
		    refr = (act->refrflag || timechanged);
		    draw = (refr || act->oldsimstate != oldoldsimstate);
		    for (i = 0; i < timeattrs; i++)
		    {
			if (!attrsame((long)(i + 1), &V) || timeinit)
			{
			    switch (i + 1)
			    {
				case attr_time:
				case attr_tstep:
				case attr_perf:
				    (*V.act->hook.realunit2)(timeattr[i].r, 4,
							     "s",
							     timeattr[i].disp);
				    break;

				case attr_fast:
				    sprintf(STR1, "%ld", timeattr[i].i);
				    strcpy(timeattr[i].disp, STR1);
				    break;

				case attr_clock:
				    i1 = timeattr[i].i / 3600;
				    V.x = timeattr[i].i % 3600;
				    /* p2c: Note: Using % for possibly-negative arguments */
				    i2 = V.x / 60;
				    i3 = V.x % 60;
				    sprintf(STR3, "%02d:%02d:%02d", i1, i2, i3);
				    /* p2c: Note: Using % for possibly-negative arguments */
				    strcpy(timeattr[i].disp, STR3);
				    break;

				case attr_watch:
				    i1 = timeattr[i].i / 6000;
				    V.x = timeattr[i].i % 6000;
				    /* p2c: Note: Using % for possibly-negative arguments */
				    i2 = V.x / 100;
				    i3 = V.x % 100;
				    sprintf(STR2, "%02d:%02d.%02d", i1, i2, i3);
				    /* p2c: Note: Using % for possibly-negative arguments */
				    strcpy(timeattr[i].disp, STR2);
				    break;
			    }
			    draw = true;
			}
		    }
		    drawtime = draw;
		    refrtime = refr;
		    old3simstate = oldoldsimstate;
		    oldoldsimstate = act->oldsimstate;
		    timechanged = false;
		    timeinit = false;
		}
		else
		    drawtime = false;
	    }
	    else if (act->actflag && drawtime)
	    {
		timeinfo = (_REC_timeinfoarr *)act->actgate->info;
		for (i = 0; i < timeattrs; i++)
		    timeinfo[i].y0 = timeinfo[i].y;
		if (((long)act->actgate->vars) & 1)
		{
		    V.y = ystart;
		    for (i = 0; i < timeattrs; i++)
		    {
			if (act->actgate->attr[i].b)
			{
			    timeinfo[i].y = V.y;
			    V.y += yincr;
			}
			else
			    timeinfo[i].y = -1;
		    }
		    act->actgate->vars = (na_long)(V.y * 2);
		}
		V.x = 0;
		V.y = 0;
		(*V.act->hook.xform)(act->actgate, &V.x, &V.y);
		(*V.act->hook.hidecursorrect)(V.x - 50L, V.y - 3L, V.x + 50L,
					      V.y + (long)act->actgate->vars /
							      2L);
		m_color((long)act->color.backgr);
		for (i = 0; i < timeattrs; i++)
		{
		    if ((refrtime ||
			 strcmp(timeattr[i].disp0, timeattr[i].disp)) &&
			timeinfo[i].y0 > 0)
			m_centerstr((long)V.x, (long)(V.y + timeinfo[i].y0),
				    NULL, timeattr[i].disp0);
		}
		m_color((long)timecolor);
		for (i = 0; i < timeattrs; i++)
		{
		    if ((refrtime ||
			 strcmp(timeattr[i].disp0, timeattr[i].disp)) &&
			timeinfo[i].y > 0)
			m_centerstr((long)V.x, (long)(V.y + timeinfo[i].y),
				    NULL, timeattr[i].disp);
		}
		if (old3simstate != oldoldsimstate || refr)
		    displaystate(oldoldsimstate, &V);
		(*V.act->hook.unhidecursor)();
	    }
	    break;

	case act_erasegate:
	    timeinfo = (_REC_timeinfoarr *)act->actgate->info;
	    V.x = 0;
	    V.y = 0;
	    (*act->hook.xform)(act->actgate, &V.x, &V.y);
	    m_color((long)act->color.backgr);
	    for (i = 0; i < timeattrs; i++)
	    {
		if (timeinfo[i].y > 0)
		    m_centerstr((long)V.x, (long)(V.y + timeinfo[i].y), NULL,
				timeattr[i].disp);
	    }
	    displaystate(simst_null, &V);
	    break;

	case act_newgate:
	case act_copygate:
	    timeinfo = (_REC_timeinfoarr *)Malloc(sizeof(timeinfoarr));
	    act->actgate->info = (void *)timeinfo;
	    for (i = 0; i < timeattrs; i++)
		timeinfo[i].y = -1;
	    timeexists = true;
	    timechanged = true;
	    act->actgate->vars = (na_long)(((long)act->actgate->vars) | 1);
	    break;

	case act_readgate: /*vars was read in since newgate*/
	    act->actgate->vars = (na_long)(((long)act->actgate->vars) | 1);
	    break;

	case act_disposegate:
	    timeinfo = (_REC_timeinfoarr *)act->actgate->info;
	    Free(timeinfo);
	    break;

	case act_configchgate:
	    timechanged = true;
	    act->actgate->vars = (na_long)(((long)act->actgate->vars) | 1);
	    break;

	case act_touchgate:
	    if (act->actx == 2 && act->acty == 2)
	    {
		touchwatch(act->actgate, &V);
		act->actflag = true;
	    }
	    break;

	case act_func:
	    if (!strcmp(act->func, "STOPWATCH"))
	    {
		touchwatch(NULL, &V);
		(*act->hook.clearfunc)();
	    }
	    break;
    }
}

#undef ystart
#undef yincr


/*
 *---------------------------------------------------------------------
 * Log_2_proc --
 *---------------------------------------------------------------------
 */

void
Log_2_proc(act)
    log_action *act;
{
    log_grec *g;

    if (act->action == act_init)
    {
	act->acttool->simulator = true;
	act->acttool->ready = true;
	act->acttool->nostatus = true;
	return;
    }
    if (act->action != act_pass)
    {
	Log_7_time(act);
	return;
    }
    act->actgate = NULL;
    Log_7_time(act);
    if (act->showpage <= 0)
	return;
    g = act->gbase[act->showpage - 1];
    while (g != NULL)
    {
	if (g->kind->simtype == act->acttool)
	{
	    act->actgate = g;
	    act->actflag = true;
	    Log_7_time(act);
	}
	g = g->next;
    }
}


/*
 *---------------------------------------------------------------------
 * proc_name_7 --
 *---------------------------------------------------------------------
 */

static char *
proc_name_7(Result, proc)
    char *Result;
    uchar *proc;
{
    long i;
    char buf[256];

    *buf = '\0';
    i = 2;
    while (i <= 100 && proc[i - 1] != '\0')
    {
	if (proc[i - 1] <= ' ' || proc[i - 1] > '\177')
	{
	    *buf = '\0';
	    i = 200;
	}
	else
	{
	    sprintf(buf + strlen(buf), "%c", proc[i - 1]);
	    i++;
	}
    }
    return (strupper(Result, buf));
}


/*
 *---------------------------------------------------------------------
 * edit_7 --
 *---------------------------------------------------------------------
 */

static void
edit_7(proc, proclen, sl, mode)
    uchar *proc;
    long *proclen;
    na_strlist **sl;
    long mode;
{
    long i;
    na_strlist *l1;
    char buf[101];
    char ch;
    char STR1[118];
    char STR2[256];
    char STR3[256];
    char *TEMP;
    long FORLIM;

    if (proc[0] != '\001')
    {
	proc[0] = '\001';
	proc[1] = '\0';
    }
    proc_name_7(buf, proc);
    if ((unsigned long)mode < 32 && ((1L << mode) & 0x6) != 0)
    {
	if (mode == 1 && *buf == '\0')
	    strcpy(buf, "(none)");
	sprintf(STR1, "Procedure name: %s", buf);
	l1 = strlist_insert(sl, STR1);
	return;
    }
    if (mode == 0)
    {
	printf("\f");
	printf("Procedural gate\n\n");
	printf("Current procedure name: ");
	if (*buf == '\0')
	    printf("(no name)");
	else
	    fputs(buf, stdout);
	printf("\n\nChange this? ");
	ch = toupper(nk_getkey());
	if (ch == 'Y')
	{
	    printf("\nNew name: ");
	    fgets(buf, 101, stdin);
	    TEMP = (char *)strchr(buf, '\n');
	    if (TEMP != NULL)
		*TEMP = 0;
	}
    }
    else if (mode == 3)
    {
	if (*sl != NULL && !strncmp((*sl)->s, "Procedure name: ", 16L))
	{
	    strsub(buf, (*sl)->s, 17, 99);
	    ch = 'Y';
	}
	else
	    ch = 'N';
    }
    else
	ch = 'N';
    if (ch != 'Y')
	return;
    strcpy(STR3, strltrim(strrtrim(strcpy(STR2, buf))));
    strcpy(buf, STR3);
    proc[0] = '\001';
    FORLIM = strlen(buf);
    for (i = 1; i <= FORLIM; i++)
	proc[i] = buf[i - 1];
    proc[strlen(buf) + 1] = '\0';
}


/*
 *---------------------------------------------------------------------
 * nullproc --
 *---------------------------------------------------------------------
 */

static void
nullproc(act)
    log_action *act;
{
    if (act->action == act_pass && act->actgate != NULL)
	unfoundkind = act->actgate->kind;
}


/*
 *---------------------------------------------------------------------
 * Log_7_proc --
 *---------------------------------------------------------------------
 */

void
Log_7_proc(act)
    log_action *act;
{
    long i;
    char buf[256];
    log_grec *g;
    void (*myproc)(log_action *act);
    log_krec *unfound;
    char STR1[42];
    long FORLIM;

    switch (act->action)
    {
	case act_init:
	    act->acttool->simulator = true;
	    act->acttool->ready = true;
	    act->acttool->nostatus = true;
	    procs_7 = (void (**)(log_action *act))Malloc(sizeof(procarray));
	    procs_7[0] = nullproc;
	    procs_7[1] = nullproc;
	    numprocs_7 = 1;
	    unfoundkind = NULL;
	    unfoundshown = false;
	    break;

	case act_edit:
	    edit_7(act->actproc, &act->actx, &act->actstrlist, act->acty);
	    break;

	case act_newkind:
	    if (act->actkind->proc[0] != '\0')
	    {
		proc_name_7(buf, act->actkind->proc);
		if (*buf == '\0' ||
		    !newci_findprocedure(buf, (void (**)(void))(&myproc)))
		    myproc = nullproc;
		i = 1;
		while (i <= numprocs_7 && myproc != procs_7[i])
		    i++;
		if (i == 256)
		    i = 1;
		act->actkind->proc[0] = (char)i;
		if (i > numprocs_7)
		{
		    procs_7[i] = myproc;
		    numprocs_7 = i;
		    act->actflag = true;
		}
		else
		    act->actflag = false;
		act->actx = i;
		(*procs_7[i])(act);
	    }
	    break;

	case act_disposekind:
	    (*procs_7[act->actkind->proc[0]])(act);
	    if (act->actkind == unfoundkind)
		unfoundkind = NULL;
	    break;

	case act_clearmsg:
	    FORLIM = numprocs_7;
	    for (i = 2; i <= FORLIM; i++)
		(*procs_7[i])(act);
	    unfoundshown = false;
	    break;

	case act_cnf:
	case act_immed:
	case act_func:
	case act_color:
	case act_clear:
	case act_tstep:
	case act_general:
	    FORLIM = numprocs_7;
	    for (i = 2; i <= FORLIM; i++)
		(*procs_7[i])(act);
	    break;

	case act_pass:
	    act->actgate = NULL;
	    FORLIM = numprocs_7;
	    for (i = 2; i <= FORLIM; i++)
		(*procs_7[i])(act);
	    unfound = unfoundkind;
	    unfoundkind = NULL;
	    FORLIM = act->numpages;
	    for (i = 1; i <= FORLIM; i++)
	    {
		g = act->gbase[i - 1];
		while (g != NULL)
		{
		    if (g->kind->simtype == act->acttool)
		    {
			act->actgate = g;
			act->action = act_pass;
			act->actflag = (i == act->showpage);
			(*procs_7[g->kind->proc[0]])(act);
		    }
		    g = g->next;
		}
	    }
	    if (unfoundkind != NULL)
	    {
		if (unfoundkind != unfound || !unfoundshown)
		{
		    sprintf(STR1, "Unable to find program for gate %s",
			    unfoundkind->name);
		    (*act->hook.message)(STR1);
		    unfoundshown = true;
		}
	    }
	    else
		unfoundkind = unfound;
	    break;

	case act_erasegate:
	case act_touchgate:
	case act_newgate:
	case act_disposegate:
	case act_copygate:
	case act_writegate:
	case act_readgate:
	case act_connectgate:
	case act_disconnectgate:
	case act_configgate:
	case act_configchgate:
	case act_configrelgate:
	    (*procs_7[act->actgate->kind->proc[0]])(act);
	    break;

	case act_genkind:
	    if (act->actkind != NULL)
		(*procs_7[act->actkind->proc[0]])(act);
	    else
	    {
		FORLIM = numprocs_7;
		for (i = 2; i <= FORLIM; i++)
		    (*procs_7[i])(act);
	    }
	    break;

	case act_gengate:
	    if (act->actgate != NULL)
		(*procs_7[act->actgate->kind->proc[0]])(act);
	    else
	    {
		FORLIM = numprocs_7;
		for (i = 2; i <= FORLIM; i++)
		    (*procs_7[i])(act);
		FORLIM = act->numpages;
		for (i = 0; i < FORLIM; i++)
		{
		    g = act->gbase[i];
		    while (g != NULL)
		    {
			if (g->kind->simtype == act->acttool)
			{
			    act->actgate = g;
			    act->action = act_gengate;
			    (*procs_7[g->kind->proc[0]])(act);
			}
			g = g->next;
		    }
		}
	    }
	    break;
    }
}


/*
 *---------------------------------------------------------------------
 * Log_17_proc --
 *---------------------------------------------------------------------
 */

void
Log_17_proc(act)
    log_action *act;
{
    switch (act->action)
    {
	case act_init:
	    act->acttool->simulator = true;
	    act->acttool->ready = true;
	    act->acttool->nostatus = true;
	    break;
	    /* debugging simtype -- does nothing */
    }
}


/* End. */
