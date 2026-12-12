

#include <time.h>
#include <sys/time.h>
#include <sys/types.h>

#include <p2c/p2c.h>

#include <p2c/sysglobals.h>
#include <p2c/sysdevs.h>

/* Global variables declared in sysdevs.h */
short XPOS, YPOS;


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
