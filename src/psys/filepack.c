
#include <stdio.h>
#include <math.h>
#include <p2c/p2c.h>
#include <p2c/filepack.h>

#include <p2c/sysdevs.h>
#include <p2c/sysglobals.h>


/*
 *---------------------------------------------------------------------
 * fp_change --
 *---------------------------------------------------------------------
 */

void
fp_change(char *filename1, char *filename2)
{
    char filename3[256];
    char *cp;

    if (strchr(filename2, '/'))
    {
	strcpy(filename3, filename2);
    }
    else
    {
	strcpy(filename3, filename1);
	cp = (char *)strrchr(filename3, '/');
	if (cp)
	    cp++;
	else
	    cp = filename3;
	strcpy(cp, filename2);
    }
    if (access(filename3, 0) == 0)
	unlink(filename3);
    if (!link(filename1, filename3))
	unlink(filename1);
}


/*
 *---------------------------------------------------------------------
 * fp_remove --
 *---------------------------------------------------------------------
 */

void
fp_remove(char *filename)
{
    unlink(filename);
}
