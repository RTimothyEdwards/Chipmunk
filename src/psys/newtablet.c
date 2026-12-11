
#include <stdio.h>
#include <p2c/p2c.h>
#include <p2c/newtablet.h>

/* Global variables declared in newtablet.h */
long nt_dial[9];
long nt_knobX, nt_knobY;
boolean nt_IsCursor[(long)nt_maxDev - (long)nt_minDev + 1];
nt_mkeytype nt_MButtonKey;
nt_dev nt_PreferredTablet;

#ifndef MYLIB_H
#include <p2c/mylib.h>
#endif

/*
 *---------------------------------------------------------------------
 * nt_init --
 *---------------------------------------------------------------------
 */

boolean
nt_init(long device)
{
    return (1);
}

/*
 *---------------------------------------------------------------------
 * nt_info --
 *---------------------------------------------------------------------
 */

void
nt_info(char *s, long *xl, long *yl, long *xh, long *yh)
{
    if (!m_initialized)
	m_init_graphics();

    strcpy(s, "mouse");
    *xl = 0;
    *yl = 0;
    *xh = m_across;
    *yh = m_down;
}

/*
 *---------------------------------------------------------------------
 * nt_read --
 *---------------------------------------------------------------------
 */

boolean
nt_read(long *x, long *y, long *status)
{
    m_tablet_info pen;

    m_readpen(&pen);
    *x = pen.x;
    *y = pen.y;
    *status = pen.depressed * nt_down + pen.near_ * nt_near;

    return (1);
}
