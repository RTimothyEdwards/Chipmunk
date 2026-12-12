

#include <time.h>
#include <sys/time.h>
#include <sys/types.h>

#include <p2c/p2c.h>

#ifndef SYSGLOBALS_H
#include <p2c/sysglobals.h>
#endif

#ifndef SYSDEVS_H
#include <p2c/sysdevs.h>

/* Global variables declared in sysdevs.h */
psysenviron *SYSCOM;
boolean ALPHASTATE, GRAPHICSTATE;
_PROCEDURE CRTIOHOOK;
_PROCEDURE TOGGLEALPHAHOOK;
_PROCEDURE TOGGLEGRAPHICSHOOK;
_PROCEDURE DUMPALPHAHOOK;
_PROCEDURE DUMPGRAPHICSHOOK;
_PROCEDURE UPDATECURSORHOOK;
_PROCEDURE CRTINITHOOK;
_PROCEDURE CRTLLHOOK;
_PROCEDURE DBCRTHOOK;
short XPOS, YPOS;
crtkinds CURRENTCRT;
long BITMAPADDR, FRAMEADDR;
short REPLREGCOPY, WINDOWREGCOPY, WRITEREGCOPY;
_PROCEDURE KBDREQHOOK;
_PROCEDURE KBDIOHOOK;
_PROCEDURE KBDISRHOOK;
_PROCEDURE KBDPOLLHOOK;
KEYBOARDTYPE KBDTYPE;
uchar KBDCONFIG;
LANGTYPE KBDLANG;
char *SYSMENU, *SYSMENUSHIFT;
MENUTYPE MENUSTATE;
_PROCEDURE MASKOPSHOOK, BEEPERHOOK;
uchar BFREQUENCY, BDURATION;
_PROCEDURE RPGREQHOOK;
_PROCEDURE RPGISRHOOK;
boolean BATTERYPRESENT;
_PROCEDURE BATCMDHOOK;
_PROCEDURE BATREADHOOK;
_PROCEDURE CLOCKREQHOOK;
_PROCEDURE CLOCKIOHOOK;
_PROCEDURE TIMERIOHOOK;
_PROCEDURE TIMERISRHOOK;
KBUFREC *KEYBUFFER;
_PROCEDURE KBDWAITHOOK;
_PROCEDURE KBDRELEASEHOOK;
char STATUSLINE[8];
LANGCOMREC LANGCOM;
LANGRECORD *LANGTABLE[2];
char LANGINDEX;
_PROCEDURE KBDTRANSHOOK;
KEYTRANSTYPE TRANSMODE;
boolean KBDSYSMODE, KBDALTLOCK, KBDCAPSLOCK;
loopdriverrec *loopdriverlist;
LOOPCONTROLREC *LOOPCONTROL;
_PROCEDURE HPHILCMDHOOK;
HPHIL_COMM_REC_TYPE *HPHIL_DATA_LINK;
#endif


/*
 *---------------------------------------------------------------------
 * sysclock --
 *
 * Local time of day in 1/100 second since midnight.  To measure intervals,
 * use timers_sysclock() instead.
 *---------------------------------------------------------------------
 */

long
sysclock(void)
{
    struct timeval now;
    struct tm *tm;

    gettimeofday(&now, NULL);
    tm = localtime(&now.tv_sec);
    return (tm->tm_hour * 3600L + tm->tm_min * 60 + tm->tm_sec) * 100 +
	   now.tv_usec / 10000;
}

/*
 *---------------------------------------------------------------------
 * sysdate --
 *---------------------------------------------------------------------
 */

void
sysdate(daterec *thedate)
{
    struct tm *t;
    time_t temp;

    temp = time(NULL);
    t = localtime(&temp);
    thedate->year = (char)t->tm_year % 100;
    thedate->day = t->tm_mday;
    thedate->month = t->tm_mon + 1;
}


/*
 *---------------------------------------------------------------------
 * systime --
 *---------------------------------------------------------------------
 */

void
systime(timerec *thetime)
{
    struct timeval time;
    struct timezone tz;
    struct tm *t;
    time_t temp; /* G. Liu + */

    gettimeofday(&time, &tz);
    temp = time.tv_sec;
    t = localtime(&temp);
    thetime->hour = t->tm_hour;
    thetime->minute = t->tm_min;
    thetime->centisecond = t->tm_sec * 100 + time.tv_usec / 10000;
}


/*
 *---------------------------------------------------------------------
 * SETRUNLIGHT --
 *---------------------------------------------------------------------
 */

void
SETRUNLIGHT(char c)
{
}

/*
 *---------------------------------------------------------------------
 * BEEP --
 *---------------------------------------------------------------------
 */

void
BEEP(void)
{
}
