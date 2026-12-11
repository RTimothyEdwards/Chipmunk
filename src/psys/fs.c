#define FS_G


#include <p2c/p2c.h>
#include <p2c/fs.h>


/*
 *---------------------------------------------------------------------
 * fs_zapspaces --
 *---------------------------------------------------------------------
 */

void
fs_zapspaces(char *s)
{
    char *cp1 = s;
    char *cp2 = s;

    while (*cp1)
    {
	if (*cp1 > ' ')
	    *cp2++ = *cp1;
	cp1++;
    }
    *cp2 = '\0';
}


/*
 *---------------------------------------------------------------------
 * fs_fstripname --
 *---------------------------------------------------------------------
 */

void
fs_fstripname(char *s, char *pvname, char *ppath, char *pfname)
{
    char *cp;

    *pvname = '\0';
    strcpy(ppath, s);
    cp = (char *)strrchr(ppath, '/');
    *cp = '\0';
    strcpy(pfname, cp + 1);
}
