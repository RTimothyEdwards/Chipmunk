
#include <p2c/p2c.h>

#ifndef NEWCRT_H
#include <p2c/newcrt.h>
#endif

#ifndef NEWKBD_H
#include <p2c/newkbd.h>

/* Global variables declared in newkbd.h */
char nk_error_fid[fidleng + 1];
CRTWORD *nk_screen;
char (*nk_k0k9)[72];
boolean nk_capslock;
#endif

#ifndef MYLIB_H
#include <p2c/mylib.h>
#endif

#include <X11/Xlib.h>
#include <X11/XKBlib.h>
#include <X11/keysym.h>

static char *KeyNames[] = {
    "0",           "1",          "2",           "3",         "4",
    "5",           "6",          "7",           "BackSpace", "Tab",
    "Linefeed",    "Clear",      "12",          "Return",    "13",
    "14",          "15",         "16",          "17",        "18",
    "Pause",       "20",         "21",          "22",        "23",
    "24",          "25",         "26",          "Escape",    "28",
    "29",          "30",         "31",          "space",     "exclam",
    "quotedbl",    "numbersign", "dollar",      "percent",   "ampersand",
    "quoteright",  "parenleft",  "parenright",  "asterisk",  "plus",
    "comma",       "minus",      "period",      "slash",     "0",
    "1",           "2",          "3",           "4",         "5",
    "6",           "7",          "8",           "9",         "colon",
    "semicolon",   "less",       "equal",       "greater",   "question",
    "at",          "A",          "B",           "C",         "D",
    "E",           "F",          "G",           "H",         "I",
    "J",           "K",          "L",           "M",         "N",
    "O",           "P",          "Q",           "R",         "S",
    "T",           "U",          "V",           "W",         "X",
    "Y",           "Z",          "bracketleft", "backslash", "bracketright",
    "asciicircum", "underscore", "quoteleft",   "a",         "b",
    "c",           "d",          "e",           "f",         "g",
    "h",           "i",          "j",           "k",         "l",
    "m",           "n",          "o",           "p",         "q",
    "r",           "s",          "t",           "u",         "v",
    "w",           "x",          "y",           "z",         "braceleft",
    "bar",         "braceright", "asciitilde",
};

extern void
nk_crtwritestr(short x, short y, char *str, short field)
{
    int len, field2;
    short savehighlight = nc_highlight;

    nc_setHighlight(nk_screenhigh);
    if (x == -1)
    {
	if (field)
	    nc_clearXY(0, y, nc_curWindow->width, 1);
	nc_putStr((nc_curWindow->width - strlen(str)) / 2, y, str);
    }
    else
    {
	if ((field2 = abs(field)) > (len = ((str == NULL) ? 0 : strlen(str))))
	    if (field < 0)
	    {
		nc_putStr(x, y, str);
		nc_clearXY(x + len, y, field2 - len, 1);
	    }
	    else
	    {
		nc_clearXY(x, y, field2 - len, 1);
		nc_putStr(x + field2 - len, y, str);
	    }
	else
	    nc_putStr(x, y, str);
    }
    nc_setHighlight(savehighlight);
}

extern void
nk_ungetstr(char *str)
{
    fprintf(stderr, "NEWKBD kluge:  nk_ungetstr() not supported on UNIX\n");
}


extern void
nk_deluserkey(nk_userkeyrec *ukr)
{
    fprintf(stderr, "NEWKBD kluge:  nk_deluserkey() not supported on UNIX\n");
}


extern void
nk_adduserkey(int perm, int keynum, int keymod, _PROCEDURE proc,
	      nk_userkeyrec *ukr)
{
    fprintf(stderr, "NEWKBD kluge:  nk_adduserkey() not supported on UNIX\n");
}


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
