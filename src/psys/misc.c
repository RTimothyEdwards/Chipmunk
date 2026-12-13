
#include <stdio.h>
#include <p2c/p2c.h>
#include <p2c/misc.h>

/* Global variables declared in misc.h */

#include <pwd.h>


/*
 *---------------------------------------------------------------------
 * misc_getioerrmsg --
 *---------------------------------------------------------------------
 */

void
misc_getioerrmsg(char *s, long i)
{
    sprintf(s, "misc_getioerrmsg Error number %ld", i);
}

/*
 *---------------------------------------------------------------------
 * misc_printerror --
 *---------------------------------------------------------------------
 */

void
misc_printerror(long esc, long ior)
{
}


/* tilde-expansion for platforms with passwd mechanisms.
 * this replaces a leading ~/ with the user's home directory,
 * or, ~foo with foo's home directory, if foo is a recognised user.
 */

/*
 *---------------------------------------------------------------------
 * tilde_expand --
 *---------------------------------------------------------------------
 */

char *
tilde_expand(char *s)
{
    char *name;
    char *ret = NULL;
    int len = 0;
    struct passwd *pw;

    if (*s == '~')
    {
	if (strlen(s) > 1)
	    len = strcspn(s + 1, "/");
	if (len > 0)
	{
	    name = (char *)Malloc(len + 1);
	    strncpy(name, s + 1, len);
	    name[len] = '\0';
	    pw = getpwnam(name);
	    Free(name);
	}
	else
	{
	    pw = getpwuid(geteuid());
	}
	if (pw != NULL)
	{
	    ret = (char *)Malloc(strlen(pw->pw_dir) + strlen(s) - len);
	    strcpy(ret, pw->pw_dir);
	    if (strlen(s) > len + 1)
		strcat(ret, s + len + 1);
	}
    }
    if (ret == NULL)
	ret = strdup(s);
    return ret;
}


/*
 *---------------------------------------------------------------------
 * user_name --
 *
 *	Return the login name of the user, or "" if there is none.
 *---------------------------------------------------------------------
 */

char *
user_name(void)
{
    static char name[31];
    struct passwd *pw = getpwuid(geteuid());

    sprintf(name, "%.30s", pw ? pw->pw_name : "");
    return name;
}
