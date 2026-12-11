

#include <time.h>

#include <p2c/p2c.h>
#include <p2c/lunix_pas.h>

/* Global variables declared in lunix_pas.h */
const datetimerec lunix_null_dt;
#include <p2c/sysglobals.h>


/*
 *---------------------------------------------------------------------
 * lunix_intToDate --
 *---------------------------------------------------------------------
 */

void
lunix_intToDate(long idate, daterec *date, timerec *time)
{
    struct tm *temp_tm;

    temp_tm = localtime(&idate);
    date->year = temp_tm->tm_year;
    date->day = temp_tm->tm_mday;
    date->month = temp_tm->tm_mon + 1;
    time->hour = temp_tm->tm_hour;
    time->minute = temp_tm->tm_min;
    time->centisecond = temp_tm->tm_sec * 100;
}
