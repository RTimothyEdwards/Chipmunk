#ifndef MYLIB_H
#define MYLIB_H

#include <X11/Xlib.h>


typedef uchar m_colorarray[17];

typedef uchar m_vcolorarray[1000001L];


typedef long m_chpicarr[32];

typedef struct m_chpicrec
{
    signed int xsize : 8;
    signed int ysize : 8;
    signed int xoff : 8;
    signed int yoff : 8;
    unsigned int xdim : 8;
    unsigned int ydim : 8;
    unsigned int width : 8;
    unsigned int height : 8;
    m_chpicarr pic;
} m_chpicrec;


typedef struct m_tablet_info
{
    long x, y;
    short phx, phy, fill1;
    signed int ax : 8;
    signed int ay : 8;
    unsigned int menu : 8;
    unsigned int depressed : 1;
    unsigned int near : 1;
    unsigned int dn : 1;
    unsigned int up : 1;
    unsigned int off : 1;
    unsigned int clip : 1;
    unsigned int moving : 1;
    unsigned int inalpha : 1;
} m_tablet_info;


#define m_black 0
#define m_red 1
#define m_green 2
#define m_yellow 3
#define m_blue 4
#define m_purple 5
#define m_cyan 6
#define m_white 7
#define m_xblack 16
#define m_xred 17
#define m_xgreen 18
#define m_xyellow 19
#define m_xblue 20
#define m_xpurple 21
#define m_xcyan 22
#define m_xwhite 23
#define m_normal 0
#define m_xor 16
#define m_over 32
#define m_mask 48
#define m_add 64
#define m_sub 80
#define m_user 96

#define m_scan 0xf8f8L
#define m_erase 0xf9f9L
#define m_hitdet 0xfafaL
#define m_chg 0xfbfbL
#define m_chgtab 0xfcfcL
#define m_pat 0xfdfdL
#define m_fastu 0xfefeL
#define m_trans 0xffffL

#define m_mode 256
#define m_rule_erase 0
#define m_rule_and 1
#define m_rule_normal 3
#define m_rule_mask 4
#define m_rule_trans 5
#define m_rule_xor 6
#define m_rule_over 7
#define m_rule_not 10
#define m_rule_inv 12
#define m_rule_ones 15
#define m_pie 1
#define m_chord 2
#define m_extarc 3


extern long m_hitcount, m_across, m_down;
#define m_machine "X"
/*   extern uchar m_machine[20];  */
extern long m_maxcolor;
extern Display *m_display;
extern Window m_window;
extern int m_initialized;
extern int BlackAndWhite;
extern int screennum;

#define ColorsInSet 16
#define ColorSets 4
extern XColor m_colors[ColorSets + 1][ColorsInSet];

/* Added X display name support.  stafford 7/17/91 */
extern void m_set_display_name(char *display_name);
extern char m_display_name[];
extern boolean m_autoraise;

extern void m_init_screen(void);
extern void m_init_pen(int);
extern void m_init_graphics(void);
extern void m_clear(void);
extern void m_clip(int, int, int, int);
extern void m_noclip(void);
extern void m_unclip(void);
extern void m_upside_down(void);
extern void m_notransform(void);
extern void m_cursor(int, int);
extern void m_nocursor(void);
extern void m_choosecursor(int);
extern void m_color(int);
extern void m_colormode(int c);
extern long m_curcolor(void);
extern long m_curcolormode(void);
extern void m_setcolor(int c, int r, int g, int b);
extern void m_vsetcolors(int, int, m_vcolorarray, m_vcolorarray, m_vcolorarray);
extern void m_vseecolors(int, int, m_vcolorarray, m_vcolorarray, m_vcolorarray);
extern void m_choosecolors(int);
extern void m_linestyle(int);
extern void m_nolinestyle(void);
extern void m_setlinestyle(int, int);
extern void m_nolinewidth(void);
extern void m_move(int, int);
extern void m_move2(int, int);
extern void m_draw(int, int);
extern void m_drawrel(int, int);
extern void m_drawline(int, int, int, int);
extern void m_drawrect(int, int, int, int);
extern void m_fillrect(int, int, int, int);
extern void m_grid(int, int, int, int, int, int, int, int);
extern void m_drawpoint(int, int);
extern void m_circle(int, int, int);
extern void m_ellipse(int, int, int, int, int);
extern void m_roundrect(int, int, int, int, int, int, int);
extern void m_bezier(int, int, int, int, int, int, int, int);
extern void m_drawarrow(long x1, long y1, long x2, long y2, long a, long b);
extern void m_drawpoly(int, long[], long[]);
extern void m_fillpoly(int, long[], long[]);
extern void m_bunny(int x, int y);
extern void m_drawchar(void **cp);
extern void m_displaytext(char *str);
extern void m_drawstr(int, int, char *, char *);
extern void m_centerstr(int, int, char *, char *);
extern void m_rightstr(int, int, char *, char *);
extern long m_strwidth(char *, char *);
extern void m_setfont(m_chpicrec **f);
#define m_choosefont(x)
/*  extern void m_choosefont();  */
extern void m_seefont(m_chpicrec ***f);
extern void m_makechar(void **, long, long, long, long, long, long);
extern void m_changechar(void **, long, long, long, long, long);
extern void m_graphics_on(void);
extern void m_alpha_on(void);

#define m_graphics_off()
#define m_alpha_off()

extern void m_readpen(m_tablet_info *pen);
extern void m_trackpen(m_tablet_info *pen);
extern void m_waitpen(m_tablet_info *pen);
extern boolean m_pollkbd(void);
extern uchar m_inkey(void);
extern uchar m_inkeyn(void);
extern uchar m_testkey(void);


#endif /* MYLIB_H */

/* End. */
