/*
 * speed-diglog.c --
 *
 *	Simulate a circuit as fast as possible, without input and output,
 *	and print the CPU time and the result.  This is built and run by
 *	speed-test.sh.
 *
 *	Usage:  speed-diglog PASSES diglog|analog FILE.lgf
 */

#define main diglog_main
#include PROGRAM /* diglog.c */
#undef main

#include "analog/globals.h"
#define QUIET
#include "random-common.c"
#undef printf

static long passes, maxpasses;
static clock_t started;


/*
 *---------------------------------------------------------------------
 * finish --
 *
 *	Print the CPU time, the simulated time and a checksum of all nodes.
 *---------------------------------------------------------------------
 */

static void
finish(void)
{
    log_nrec *n;
    unsigned long sum;
    double seconds;
    uchar *p;
    size_t i;

    seconds = (double)(clock() - started) / CLOCKS_PER_SEC;
    sum = 5381;
    for (n = gg.nbase; n != NULL; n = n->next)
    {
	if (n->simtype->simtype == 32)
	{
	    p = (uchar *)&((AnaExt_rec *)n->info)->last;
	    for (i = 0; i < sizeof(double); i++)
		sum = sum * 33 + p[i];
	}
	else if (n->simtype->simtype == 16 && n->info != NULL)
	    sum = sum * 33 + *(uchar *)n->info;
    }
    printf("%8.3f s   time %-14.8g  checksum %016lx\n", seconds, gg.time, sum);
    fflush(stdout);
    _exit(0);
}


/*
 *---------------------------------------------------------------------
 * The keyboard and the pen, which do nothing.
 *---------------------------------------------------------------------
 */

boolean
m_pollkbd(void)
{
    return false;
}

uchar
m_testkey(void)
{
    return ' ';
}

uchar
m_inkey(void)
{
    return ' ';
}

uchar
m_inkeyn(void)
{
    return ' ';
}

char *
nc_gets(char *s)
{
    return strcpy(s, "");
}

char *
nc_fgets(char *s, int n, FILE *f)
{
    return fgets(s, n, f);
}

void
m_readpen(m_tablet_info *pen)
{
    if (passes == 0)
	started = clock();
    if (gg.initdone && passes++ >= maxpasses)
	finish();
    memset(pen, 0, sizeof(*pen));
    pen->x = 300;
    pen->y = 300;
    pen->near = true;
}

void
m_waitpen(m_tablet_info *pen)
{
    m_readpen(pen);
}


/*
 *---------------------------------------------------------------------
 * main --
 *---------------------------------------------------------------------
 */

int
main(int argc, char *argv[])
{
    if (argc != 4)
    {
	fprintf(stderr, "Usage: %s PASSES diglog|analog FILE.lgf\n", argv[0]);
	return 2;
    }
    maxpasses = atol(argv[1]);
    makewindows();
    return diglog_main(argc - 2, argv + 2);
}
