
/* "p2c"  Copyright 1989  Dave Gillespie */


/* Library for use with p2c, the Pascal to C translator */
/* CIT-local portion */


#include <p2c/p2c.h>
#include <pwd.h>
#include <unistd.h>

#include <p2c/citinfomod.h>


P_citinforec *P_citinfo;
long P_citSystem;
static P_citinforec citinfo;


/*
 *---------------------------------------------------------------------
 * _local_p2c_init --
 *---------------------------------------------------------------------
 */

void
_local_p2c_init(void)
{
    P_citinfo = &citinfo;
    {
	/* cuserid() is obsolete and no longer declared by glibc */
	struct passwd *pw = getpwuid(geteuid());
	strncpy(P_citinfo->username, pw ? pw->pw_name : "",
		sizeof(P_citinfo->username) - 1);
	P_citinfo->username[sizeof(P_citinfo->username) - 1] = '\0';
    }

    strcpy(P_citinfo->homepath, getenv("HOME"));

    /* should initialize loginat somehow */
    P_citinfo->node = 0;
    P_citinfo->userid = getuid();
    P_citinfo->groupid = getgid();
    *P_citinfo->machine = 0;
    P_citinfo->novice = 0;
}


/* End. */
