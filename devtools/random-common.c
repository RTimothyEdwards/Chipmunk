/*
 * random-common.c --
 *
 *	Input and output functions for random-diglog.c and random-loged.c,
 *	which include this file after the source of the program.  Output
 *	goes to stdout.  Nothing depends on the time or on anything else
 *	outside the program, so that a session can be repeated exactly.
 */

#undef printf
#undef putchar
#undef puts
#undef fputs
#undef fprintf
#undef gets
#undef fgets
#undef putc
#undef system
#undef nk_keybufsize
#undef sysclock
#undef sysdate
#undef systime

#include <stdarg.h>
#include <time.h>
#include <p2c/sysdevs.h>

#ifdef QUIET /* for speed-diglog.c */
#define printf(...) 0
#define vprintf(...) 0
#define puts(s) 0
#define putchar(c) 0
#define TICK (++clockcalls % 5000 == 0) /* as on a fast computer */
static long clockcalls;
#else
#define TICK (1 + pick(3))
#endif

#define COUNT(array) ((long)(sizeof(array) / sizeof(array[0])))

static unsigned long seed_;


/*
 *---------------------------------------------------------------------
 * setseed --
 *---------------------------------------------------------------------
 */

static void
setseed(long n)
{
    seed_ = n * 7919 + 12345;
}


/*
 *---------------------------------------------------------------------
 * pick --
 *
 *	A random number from 0 to n - 1.
 *---------------------------------------------------------------------
 */

static long
pick(long n)
{
    seed_ ^= seed_ << 13;
    seed_ ^= seed_ >> 7;
    seed_ ^= seed_ << 17;
    return (long)(seed_ % (unsigned long)n);
}


/*
 *---------------------------------------------------------------------
 * Functions that would leave the program.
 *---------------------------------------------------------------------
 */

int
system(const char *command)
{
    printf("{system %s}\n", command);
    return 0;
}

FILE *
popen(const char *command, const char *mode)
{
    printf("{popen %s}\n", command);
    return NULL;
}

void
newci_shellescape(char *args)
{
    printf("{shell %s}\n", args);
}

void
newci_fullshellescape(char *args, char *opts)
{
    printf("{shell %s}\n", args);
}

void
newci_fulleditescape(char *name, char *opts, long line, long pos)
{
    printf("{edit}\n");
}


/*
 *---------------------------------------------------------------------
 * Time.
 *---------------------------------------------------------------------
 */

static long now;

long
timers_sysclock(void)
{
    now += TICK;
    return now;
}

long
sysclock(void)
{
    return 4320000; /* noon */
}

void
sysdate(daterec *date)
{
    memset(date, 0, sizeof(*date));
    date->month = 12;
    date->day = 12;
    date->year = 90;
}

void
systime(timerec *t)
{
    memset(t, 0, sizeof(*t));
}

time_t
time(time_t *t)
{
    if (t != NULL)
	*t = 660000000;
    return 660000000;
}

char *
strdate(char *result, char *opts)
{
    return strcpy(result, "DATE");
}

int
microsleep(long n)
{
    return 0;
}

long
ma_rand2(long lo, long hi)
{
    return lo + pick(hi - lo + 1);
}


/*
 *---------------------------------------------------------------------
 * Text output.
 *---------------------------------------------------------------------
 */

void
nc_printf(char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
}

void
nc_fprintf(FILE *f, char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    vfprintf(f, fmt, args);
    va_end(args);
}

void
nc_puts(char *s)
{
    puts(s);
}

void
nc_fputs(char *s, FILE *f)
{
    fputs(s, f);
}

void
nc_putchar(uchar c)
{
    putchar(c);
}

void
nc_putc(uchar c, FILE *f)
{
    putc(c, f);
}

void
nc_getXY(long *x, long *y)
{
    *x = 3;
    *y = 4;
}

void
nc_cursXY(int x, int y)
{
    printf("nc_cursXY(%d,%d)\n", x, y);
}

boolean
nc_alphashared(void)
{
    return false;
}

short
nc_gType(void)
{
    return 0;
}


/*
 *---------------------------------------------------------------------
 * Graphics that give a result.
 *---------------------------------------------------------------------
 */

static int drawmode;

void
m_colormode(int mode)
{
    drawmode = mode & 0xffff;
    printf("m_colormode(%d)\n", drawmode);
}

/* called by every function in stubs.c */
void
drawn(const char *name)
{
    /* drawing in this mode tells the program what is under the pen */
    if (drawmode == (m_hitdet & 0xffff) && pick(7) == 0)
	m_hitcount++;
}

long
m_strwidth(char *font, char *s)
{
    return 6 * strlen(s);
}

void
m_makechar(void **pic, long a, long b, long c, long d, long e, long f)
{
    *pic = calloc(1, 512);
}

void
m_saveclip(void)
{
    printf("m_saveclip()\n");
}

void
m_init_screen(void)
{
}

void
init_X_screen(void)
{
}

void
choose_log_cursor(int cursor)
{
}

void
recolor_log_cursors(int color, int force)
{
}

void
BEEPER(int frequency, int duration)
{
    printf("BEEPER(%d,%d)\n", frequency, duration);
}


/*
 *---------------------------------------------------------------------
 * makewindows --
 *
 *	Choose the size of the screen and the number of colors.
 *---------------------------------------------------------------------
 */

static void
makewindows(void)
{
    boolean big = (pick(2) == 0);

    m_across = big ? 1151 : 799;
    m_down = big ? 899 : 599;
    m_maxcolor = (pick(2) == 0) ? 255 : 15;
    nc_curWindow = calloc(1, sizeof(*nc_curWindow));
    nc_curWindow->width = 80;
    nc_curWindow->height = 24;
}
