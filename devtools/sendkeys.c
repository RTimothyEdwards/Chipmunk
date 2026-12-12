/*
 * sendkeys WINDOW STRING
 *
 * Send synthetic key presses for STRING to one X window (by id), using
 * XSendEvent, so that nothing else on the display receives them.  A
 * newline in STRING is sent as Return, and other control characters as
 * Ctrl plus a letter.  Used by smoke-test.sh.
 *
 * Build: cc -o sendkeys sendkeys.c -lX11
 */
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/XKBlib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static void send(Display *d, Window w, KeySym ks, unsigned st) {
  XKeyEvent e; memset(&e, 0, sizeof e);
  e.display = d; e.window = w; e.root = DefaultRootWindow(d); e.subwindow = None;
  e.time = CurrentTime; e.x = e.y = e.x_root = e.y_root = 1; e.same_screen = True;
  e.keycode = XKeysymToKeycode(d, ks); e.state = st;
  e.type = KeyPress;   XSendEvent(d, w, True, KeyPressMask, (XEvent *)&e);
  e.type = KeyRelease; XSendEvent(d, w, True, KeyReleaseMask, (XEvent *)&e);
  XFlush(d); usleep(80000);
}
int main(int argc, char **argv) {
  Display *d = XOpenDisplay(NULL); if (!d || argc < 3) return 1;
  Window w = strtoul(argv[1], NULL, 0);
  for (char *p = argv[2]; *p; p++) {
    if (*p == '\n') { send(d, w, XK_Return, 0); continue; }
    if (*p > 0 && *p < 27) { send(d, w, (KeySym)(*p + 'a' - 1), ControlMask); continue; }
    /* for printable ASCII, the keysym value is the character code */
    KeySym ks = (KeySym)(unsigned char)*p;
    KeyCode kc = XKeysymToKeycode(d, ks);
    unsigned st = (XkbKeycodeToKeysym(d, kc, 0, 0) != ks) ? ShiftMask : 0;
    send(d, w, ks, st);
  }
  XCloseDisplay(d); return 0;
}
