
#include <p2c/p2c.h>

#include <p2c/newcrt.h>
#include <p2c/newkbd.h>

/* Global variables declared in newkbd.h */
boolean nk_capslock;

#include <p2c/mylib.h>
#include <X11/Xlib.h>
#include <X11/XKBlib.h>
#include <X11/keysym.h>


extern void
nk_ungetkey(uchar c)
{
    XEvent event;
    KeySym key;
    unsigned int state = 0;

    if (c == '\015' || c == '\n')
	key = XK_Return;
    else if (c == '\b')
	key = XK_BackSpace;
    else if (c >= ' ' && c < '\177') /* keysym of ASCII is the character */
	key = c;
    else
	return;

    memset(&event, 0, sizeof(event));
    event.type = KeyPress;
    event.xkey.display = m_display;
    event.xkey.window = m_window;
    event.xkey.keycode = XKeysymToKeycode(m_display, key);
    if (XkbKeycodeToKeysym(m_display, event.xkey.keycode, 0, 0) != key)
	state = ShiftMask;
    event.xkey.state = state;
    XPutBackEvent(m_display, &event);
}

/*
 *---------------------------------------------------------------------
 * nk_keybufclear --
 *---------------------------------------------------------------------
 */

extern void
nk_keybufclear(void)
{
    XEvent event;

    while (XCheckTypedEvent(m_display, KeyPress, &event))
	;
}


/*
 *---------------------------------------------------------------------
 * nk_settransarray --
 *---------------------------------------------------------------------
 */

void
nk_settransarray(int mode, nk_keytransinfo **mat)
{
    static nk_keytransinfo standard; /* not implemented: all zero */

    if (mode == nk_ktsupplied)
    {
	/* ignore it for now! */
    }
    else
    {
	*mat = &standard;
    }
}
