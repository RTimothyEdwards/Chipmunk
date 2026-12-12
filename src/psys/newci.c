
#include <stdio.h>
#include <ctype.h>

#include <sys/time.h>

#include <sys/wait.h>
#include <time.h>
#include <p2c/p2c.h>
#include <p2c/newci.h>

/* Global variables declared in newci.h */
_PROCEDURE newci_progentryhook;
_PROCEDURE newci_progexithook;
char *newci_programname;
char *newci_programargs;
boolean newci_rediroutput, newci_redirinput;
char newci_inputhighlight;
boolean newci_markuserflag, newci_ucfilenames, newci_verbose;
short newci_errorcode;
char *newci_shellname;
boolean newci_shellflag, respond_flag, respond_enable;
long newci_exitcode;
_PROCEDURE newci_checkrespondhook;
short timers_phase, timers_permphase;
long timers_clocks[16];
FILE **newci_stdterm;
#include <p2c/newcrt.h>


/*
 *---------------------------------------------------------------------
 * newci_findprocedure --
 *---------------------------------------------------------------------
 */

boolean
newci_findprocedure(char *name, _PROCEDURE *start)
{
    return (0);
}


/*
 *---------------------------------------------------------------------
 * newci_findprogram --
 *---------------------------------------------------------------------
 */

boolean
newci_findprogram(char *name)
{
    return (0);
}


/*
 *---------------------------------------------------------------------
 * newci_loadprogram --
 *---------------------------------------------------------------------
 */

void
newci_loadprogram(char *name)
{
    return;
}


/*
 *---------------------------------------------------------------------
 * newci_markprogram --
 *---------------------------------------------------------------------
 */

void
newci_markprogram(long *id)
{
    *id = 0;
    return;
}


/*
 *---------------------------------------------------------------------
 * newci_releaseprogram --
 *---------------------------------------------------------------------
 */

void
newci_releaseprogram(long *id)
{
    *id = 0;
    return;
}


/*
   procedure inputstring(var s : string; mode : newci_imode;
                         possterm : newci_argstr; var term : char;
                         echoterm : boolean; var pos : integer);
*/
extern void newci_inputstring(char *s, int mode, char *possterm, char *term,
			      int echoterm, long *pos);


/*
 *---------------------------------------------------------------------
 * newci_inputstring --
 *---------------------------------------------------------------------
 */

/*  Reads a line; Return is the only terminator, reported in *term.  */
void
newci_inputstring(char *s, int mode, char *possterm, char *term, int echoterm,
		  long *pos)
{
    char buf[1024];
    char *cp;

    fgets(buf, 1024, stdin);
    if (cp = (char *)strchr(buf, '\n'))
	*cp = '\0';
    if (*buf)
	strcpy(s, buf);
    *term = '\015';
}


/*
 *---------------------------------------------------------------------
 * goodfixname --
 *---------------------------------------------------------------------
 */

static void
goodfixname(char *name, char *ext, char *home, boolean force)
{
    long i;
    boolean hassuffix;
    char text[256];
    long len;

    /* fs_zapspaces(name); */
    if (strlen(name) > 2 && name[0] == '*' && name[1] == '*')
    {
	strcpy(name, name + 2);
	sprintf(name, "%s%s", home, strcpy(text, name));
    }
    if (force)
    {
	i = strlen(name);
	while (i > 0 && name[i - 1] != '.' && name[i - 1] != '/' &&
	       name[i - 1] != ':')
	    i--;
	if (i > 0 && name[i - 1] == '.')
	    name[i - 1] = '\0';
    }
    if (*name == '\0')
	return;
    if (name[strlen(name) - 1] == '.')
    {
	name[strlen(name) - 1] = '\0';
	return;
    }
    if (name[strlen(name) - 1] == ':')
	return;
    hassuffix = false;
    len = strlen(name);
    for (i = 0; i < len; i++)
    {
	switch (name[i])
	{
	    case '/':
	    case ':':
		hassuffix = false;
		break;

	    case '.':
		hassuffix = true;
		break;
	}
    }
    if (!hassuffix && *ext != '\0')
	sprintf(name + strlen(name), ".%s", ext);
}


/*
 *---------------------------------------------------------------------
 * newci_fixfname --
 *---------------------------------------------------------------------
 */

void
newci_fixfname(char *s, char *ext, char *home)
{
    goodfixname(s, ext, home, 0);
}

/*
 *---------------------------------------------------------------------
 * newci_forcefname --
 *---------------------------------------------------------------------
 */

void
newci_forcefname(char *s, char *ext, char *home)
{
    goodfixname(s, ext, home, 1);
}


/*
 *---------------------------------------------------------------------
 * newci_fullshellescape --
 *---------------------------------------------------------------------
 */

void
newci_fullshellescape(char *args, char *opts)
{
    while (isspace(*args) || *args == '!')
	args++;
    if (fork())
	wait(NULL);
    else if (*args)
	execlp("/bin/csh", "xterm", "-e", args, 0);
    else
	execlp("/bin/csh", "xterm", 0);
}

/*
 *---------------------------------------------------------------------
 * newci_shellescape --
 *---------------------------------------------------------------------
 */

void
newci_shellescape(char *args)
{
    newci_fullshellescape(args, "");
}

/*
 *---------------------------------------------------------------------
 * newci_fulleditescape --
 *---------------------------------------------------------------------
 */

void
newci_fulleditescape(char *fn, char *opts, long ln, long pos)
{
    if (fork())
	wait(NULL);
    else
	execlp("emacs", "emacs", fn, 0);
}


/*
 *---------------------------------------------------------------------
 * newci_eatargument --
 *---------------------------------------------------------------------
 */

void
newci_eatargument(void)
{
    int i;

    for (i = 2; i < P_argc; P_argv[i - 1] = P_argv[i++])
	;
    P_argc--;
}

/*
 *---------------------------------------------------------------------
 * newci_parseswitch --
 *---------------------------------------------------------------------
 */

void
newci_parseswitch(newci_parsetab tab, long size, char *bad)
{
    int i, j, found, pos = 1;

    for (i = 0; i < size; tab[i++].used = 0)
	;
    *bad = '\000';

    while ((P_argc > 1) && (P_argv[1][0] == '-'))
    {
	found = 0;
	for (i = 0; (i < size) && (!found); i++)
	{
	    for (j = 0; (tab[i].switch_[j] != '\0') && (!found); j++)
		if (tab[i].switch_[j] == P_argv[1][1])
		    found = 1;
	    if (found)
		break;
	}
	if (!found)
	{
	    bad[strlen(bad) + 1] = '\0';
	    bad[strlen(bad)] = P_argv[1][1];
	}
	else
	{
	    tab[i].used = pos++;
	    switch (toupper(tab[i].kind))
	    {
		case 'B':
		    break;
		case 'I':
		    tab[i].i = atol(P_argv[1] + 2);
		    break;
		case 'R':
		    sscanf(P_argv[1] + 2, "%lf", &tab[i].r);
		    break;
		case 'S':
		    tab[i].s = P_argv[1] + 2;
		    break;
		case 'M':
		    if (P_argc > 2 && !P_argv[1][2])
		    {
			tab[i].s = P_argv[2];
			newci_eatargument();
		    }
		    else
		    {
			tab[i].s = P_argv[1] + 2;
		    }
		    break;
	    }
	}
	newci_eatargument();
    }
}


/*
 *---------------------------------------------------------------------
 * timers_sysclock --
 *
 * Time in 1/100 second, for measuring intervals.  Starts at the time of day
 * (UTC) when first called, but never jumps: it does not return to zero at
 * midnight and is not affected by setting the computer's clock.
 *---------------------------------------------------------------------
 */

long
timers_sysclock(void)
{
    static boolean started = false;
    static long offset;
    struct timespec now;
    long ticks;

    clock_gettime(CLOCK_MONOTONIC, &now);
    ticks = now.tv_sec * 100 + now.tv_nsec / 10000000;
    if (!started)
    {
	offset = time(NULL) % 86400 * 100 - ticks;
	started = true;
    }
    return ticks + offset;
}

/*
 *---------------------------------------------------------------------
 * newci_fullseconds --
 *---------------------------------------------------------------------
 */

long
newci_fullseconds(void)
{
    return (time(NULL));
}


/*
 *---------------------------------------------------------------------
 * newci_nullrecover --
 *---------------------------------------------------------------------
 */

void
newci_nullrecover(void)
{
    _Escape(P_escapecode);
}
