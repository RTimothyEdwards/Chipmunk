#ifndef NEWCRT_H
#define NEWCRT_H
#include <X11/Xlib.h>


/* Caged_date="r      nc_revision='V1.01: $X';" */
#define nc_revision "V1.01: Dec 17, 1988 11:00 pm"


/* Window stuff */
/* Maybe use this info?? */
/* Graphics window */
/* Clip region */
/* Offsets to add for gLine */
/* Saved values of xpos, ypos */
/* Number of bytes needed to save window */
/* NIL or pointer to save area */

typedef struct nc_windowRec
{
    short top, height, left, width;
    long area;
    short font, gcolor, gtop, gheight, gleft, gwidth, gminx, gmaxx, gminy,
	    gmaxy, goffx, goffy, savex, savey, saveHigh;
    long saveSize;
    void **saveArea;
} nc_windowRec;


/* newCrt-4  */
/* newCrt-8  */
/* newCrt-12 */
/* newCrt-16 */
/* newCrt-20 */
/* Character re-mapping stuff */


/* newCrt-22  NOT USED ANY MORE */
/* newCrt-26  NOT USED ANY MORE */
/* newCrt-28 */
/* newCrt-30 */
/* Font information */
#define nc_maxFonts 4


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
#define nc_half 2048

/* Exciting displays */
#define nc_g26 0
#define nc_g36 2
#define nc_g36c 4
#define nc_g300 6

/* #define nc_fontwidth 8 */
#define nc_fontwidth 8
#define nc_fontheight 13


/* Command translation */


/* Things to deal with graphics junk left on screen */
/* Information about graphics VS alpha screen stuff */
/* left edge of main window */
/* top of main window */
/* pixels/character in X */
/* pixels/character in Y */
/* real width of hardware */
/* real height of hardware */
/* number of graphics colors */
/* number of available graphics colors */

typedef union nc_crtword
{
    struct
    {
	char h, c;
    };
    short i;
} nc_crtword;


/* call nc_refreshXY, etc after changing! */
/* New, improved Colors to eliminate Mylib conflicts. */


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
extern nc_crtword *nc_screen;


/* Simulation routines.  Should GO AWAY. */
extern void nc_scrollDown(void);
extern void nc_scrollUp(void);
extern void nc_setWindow(int s, int l);
extern void nc_revCheck(char *rev);
extern void nc_setbeep(int b);
extern short nc_getNumPlanes(void);
extern short nc_getAlphaPlanes(void);
extern void nc_setAlphaPlanes(int num);
extern short nc_getGraphicsPlanes(void);
extern void nc_setGraphicsPlanes(int num);
extern boolean nc_alphashared(void);
extern void nc_sharealpha(int b);
extern void nc_setAlpha(int on);
extern short nc_getPlanes(void);
extern void nc_setPlanes(int mask);
extern void nc_putChar(int x, int y, uchar c);
extern void nc_putChars(int x, int y, int len, char *c);
extern void nc_putStr(int x, int y, char *s);
extern void nc_writeStr(int x, int y, char *s);
extern char nc_getChar(int x, int y);
extern void nc_getChars(int x, int y, int len, char *c);
extern void nc_getStr(int x, int y, char *s);
extern short nc_getHighlight(int x, int y);
extern void nc_setHighlight(int high);
extern void nc_writeHighlight(int x, int y, int len, int newhigh);
extern void nc_orHighlight(int x, int y, int len, int newhigh);
extern void nc_andnotHighlight(int x, int y, int len, int newhigh);
extern void nc_putWord(int x, int y, int w);
extern void nc_putWords(int x, int y, int len, short *w);
extern short nc_getWord(int x, int y);
extern void nc_getWords(int x, int y, int len, short *w);
extern void nc_saveWindow(void);
extern void nc_restoreWindow(void);
extern void nc_exchangeWindow(void);
extern void nc_refreshON(void);
extern void nc_refreshOFF(void);
extern void nc_refreshXY(int x, int y, int dx, int dy);
extern void nc_refreshWindow(void);
extern void nc_refreshScreenXY(int x, int y, int dx, int dy);
extern void nc_refreshScreen(void);
extern short nc_gType(void);
extern void nc_aCMap(int col, int r, int g, int b);
extern void nc_defaCMap(void);
extern void nc_gCMap(int col, int r, int g, int b);
extern void nc_defgCMap(void);
extern void nc_gColor(int col);
extern void nc_gLine(int x1, int y1, int x2, int y2);
extern void nc_gFillRect(int x1, int y1, int x2, int y2);
extern void nc_gBlit(int repl_rule, int dox, int doy, int sox, int soy,
		     int width, int height);
extern void nc_gClear(void);
extern void nc_gClipToWindow(int x1, int y1, int x2, int y2);
extern void nc_gClipToHardware(int x1, int y1, int x2, int y2);
extern void nc_clearXY(int x, int y, int dx, int dy);
extern void nc_clear(void);
extern void nc_scrollLeft(void);
extern void nc_scrollRight(void);
extern void nc_scrollXY(int dx, int dy);
extern void nc_insChar(int x, int y, int numChars);
extern void nc_insLine(int y, int numLines);
extern void nc_getXY(long *x, long *y);
extern void nc_setXY(int x, int y);
extern void nc_gotoXY(int x, int y);
extern void nc_cursXY(int x, int y);
extern void nc_cursorOn(void);
extern void nc_cursorOff(void);
extern void nc_nothing(void);
extern void nc_unInit(void);
extern void nc_init(void);
extern void nc_setDevice(long newDevice);

extern void nc_cursor_on(void);
extern void nc_cursor_off(void);
extern void nc_fprintf(FILE *outfile, char *fmt, ...);
extern void nc_printf(char *fmt, ...);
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
