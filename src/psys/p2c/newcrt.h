#ifndef NEWCRT_H
#define NEWCRT_H
#include <X11/Xlib.h>


typedef struct nc_windowRec
{
    short top, height, left, width;
    long area;
    short font, gcolor, gtop, gheight, gleft, gwidth, gminx, gmaxx, gminy,
	    gmaxy, goffx, goffy, savex, savey, saveHigh;
    long saveSize;
    void **saveArea;
} nc_windowRec;


/* nc_windows : array[0..nc_maxWindows] of nc_windowRec; */
/* Exciting colors */
#define nc_green 0
#define nc_yellow 4096
#define nc_black 8192
#define nc_red 12288
#define nc_cyan 16384
#define nc_white 20480
#define nc_blue 24576
#define nc_purple 28672

/* Exciting attributes */
#define nc_inv 256
#define nc_blink 512
#define nc_under 1024

/* Exciting displays */
#define nc_g300 6

/* #define nc_fontwidth 8 */
#define nc_fontwidth 8
#define nc_fontheight 13


extern nc_windowRec *nc_curWindow;
extern int nc_text_in_window;
extern Window nc_window;
extern int nc_initialized;
extern GC nc_gc;
extern short nc_highlight;
extern struct nc_g_rec
{
    short left, top, xincr, yincr, width, height, colors, gColors;
} nc_g;
/* what is in the window: attributes and color, and the character in the low
   byte */
extern short *nc_screen;


/* Simulation routines.  Should GO AWAY. */
extern void nc_scrollUp(void);
extern boolean nc_alphashared(void);
extern void nc_putChar(int x, int y, uchar c);
extern void nc_putChars(int x, int y, int len, char *c);
extern void nc_putStr(int x, int y, char *s);
extern void nc_writeStr(int x, int y, char *s);
extern void nc_setHighlight(int high);
extern void nc_refreshScreen(void);
extern short nc_gType(void);
extern void nc_clearXY(int x, int y, int dx, int dy);
extern void nc_scrollXY(int dx, int dy);
extern void nc_insLine(int y, int numLines);
extern void nc_getXY(long *x, long *y);
extern void nc_gotoXY(int x, int y);
extern void nc_cursXY(int x, int y);

extern void nc_cursor_on(void);
extern void nc_cursor_off(void);
extern void nc_fprintf(FILE *outfile, char *fmt, ...)
	__attribute__((format(printf, 2, 3)));
extern void nc_printf(char *fmt, ...) __attribute__((format(printf, 1, 2)));
extern void nc_puts(char *s);
extern void nc_fputs(char *s, FILE *outfile);
extern void nc_putchar(uchar c);
extern void nc_putc(uchar c, FILE *outfile);
char *nc_fgets(char *s, int n, FILE *stream);
char *nc_gets(char *s);

#define printf nc_printf
#define fprintf nc_fprintf
#define puts nc_puts
#undef putchar
#define putchar nc_putchar
#undef putc
#define putc nc_putc
#define fputs nc_fputs
#define gets nc_gets
#define fgets nc_fgets


#endif /* NEWCRT_H */

/* End. */
