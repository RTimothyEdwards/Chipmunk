#ifndef NEWKBD_H
#define NEWKBD_H


#include <p2c/sysglobals.h>
#include <p2c/sysdevs.h>
#include <p2c/misc.h>


#define nk_newkbddatestamp "Version of Jan 15, 1985 6:12 pm"

/* What nk_getkey(), m_inkey() etc. give for some keys */
#define KEY_SELECT '\003' /* Select, or Ctrl-C */
#define KEY_LEFT '\b'     /* also Backspace */
#define KEY_DOWN '\n'
#define KEY_RETURN '\015'
#define KEY_RIGHT '\034'
#define KEY_UP '\037'


/* caged stuff has been removed */


#define nk_keylow (-2)
#define nk_keyhigh 125
#define nk_keyshift 1
#define nk_keyctrl 2
#define nk_keyext1 4
#define nk_keymodlow 0
#define nk_keymodhigh (nk_keyshift + nk_keyctrl)
#define nk_kknone 0
#define nk_kknormal 1
#define nk_kkesc 2
#define nk_kkprog 3
#define nk_kkcmd 4
#define nk_kkproc 5
#define nk_ktcurrent 0
#define nk_ktstandard 1
#define nk_ktcaged 2
#define nk_ktsupplied (-1)


typedef struct nk_keyinforec
{
    uchar k, c;
} nk_keyinforec;

typedef nk_keyinforec nk_keyinfovector[nk_keymodhigh - nk_keymodlow + 1];

typedef nk_keyinfovector nk_keymatrix[nk_keyhigh - nk_keylow + 1];

typedef uchar nk_keycapsvector[(nk_keyhigh - nk_keylow + 8) / 8];

typedef struct nk_keytransinfo
{
    nk_keymatrix matrix;
    nk_keycapsvector caps;
    short rpgbufsize;
} nk_keytransinfo;


typedef struct nk_remap_info
{
    short rnum, rmod;
    nk_keyinforec rinfo;
} nk_remap_info;


#define nk_screenhigh nc_highlight
#define nk_screenwidth (80)
/*  extern short nk_screenwidth, nk_screenhigh;  */
extern boolean nk_capslock;


extern void nk_lockkeyboard(void);
extern void nk_unlockkeyboard(void);
#define nk_keybufsize m_pollkbd
/*  extern long nk_keybufsize (void);  */
extern long nk_keybuffree(void);
extern long nk_keybufmax(void);
extern void nk_keybufclear(void);
extern void nk_keylastclear(void);
#define nk_getkey m_inkey
/*  extern Char nk_getkey (void);  */
extern void nk_ungetkey(uchar c);
extern void nk_addkey(int c);
#define nk_testkey(x) m_testkey()
/*  extern Char nk_testkey (int whichkey);  */
extern void nk_getstr(char *s);
extern void nk_getstruntil(int c, char *s);
extern void nk_addstr(char *s);
#define nk_gotoxy(x, y) nc_gotoXY(x, y)
#define nk_getxy(x, y) nc_getXY(x, y)
/*  extern Void nk_gotoxy (int x, int y);  */
/*  extern Void nk_getxy (long *x, long *y);  */
extern void nk_crtreadstr(int x, int y, char *s);
extern void nk_getcomperr(long errnum, char *errstr);
#define nk_setrpgbufsize(x) 0
/*  extern short nk_setrpgbufsize (int newsize);  */
extern boolean nk_setcapslock(int newcaps);
extern void nk_settransarray(int opcode, nk_keytransinfo **table);
extern void nk_set_trans_array(int opcode, int rpgbuf, nk_keytransinfo **table);
extern void nk_restoreuserkeys(void);
extern void nk_remap(int numkeys, nk_remap_info *newdefs);
extern void nk_unmap(int numkeys, nk_remap_info *newdefs);
extern void nk_newkbdinstall(void);
extern void nk_newkbdremove(void);


#endif /* NEWKBD_H */

/* End. */
