/*
 * sendmouse WINDOW X1 Y1 X2 Y2 [BUTTON]
 *
 * Send a synthetic press at (X1,Y1), a drag to (X2,Y2) and a release to
 * one X window (by id), using XSendEvent, so that nothing else on the
 * display receives them.  If both points are the same it is a click.
 *
 * Build: cc -o sendmouse sendmouse.c -lX11
 */
#include <X11/Xlib.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static Display *d;
static Window w;

static void
send(int type, int x, int y, int button, unsigned state)
{
    XEvent e;
    long mask;

    memset(&e, 0, sizeof e);
    e.type = type;
    e.xbutton.display = d;
    e.xbutton.window = w;
    e.xbutton.root = DefaultRootWindow(d);
    e.xbutton.same_screen = True;
    e.xbutton.x = e.xbutton.x_root = x;
    e.xbutton.y = e.xbutton.y_root = y;
    e.xbutton.state = state;
    if (type == MotionNotify)
	mask = PointerMotionMask;
    else
    {
	mask = (type == ButtonPress) ? ButtonPressMask : ButtonReleaseMask;
	e.xbutton.button = button;
    }
    XSendEvent(d, w, True, mask, &e);
    XFlush(d);
    usleep(150000);
}

int
main(int argc, char **argv)
{
    int x1, y1, x2, y2, b, i;
    unsigned held;

    if (argc < 6 || (d = XOpenDisplay(NULL)) == NULL)
	return 1;
    w = strtoul(argv[1], NULL, 0);
    x1 = atoi(argv[2]);
    y1 = atoi(argv[3]);
    x2 = atoi(argv[4]);
    y2 = atoi(argv[5]);
    b = (argc > 6) ? atoi(argv[6]) : 1;
    held = Button1Mask << (b - 1);
    send(MotionNotify, x1, y1, 0, 0);
    send(ButtonPress, x1, y1, b, 0);
    if (x1 != x2 || y1 != y2)
	for (i = 1; i <= 5; i++)
	    send(MotionNotify, x1 + (x2 - x1) * i / 5, y1 + (y2 - y1) * i / 5,
		 0, held);
    send(ButtonRelease, x2, y2, b, held);
    XCloseDisplay(d);
    return 0;
}
