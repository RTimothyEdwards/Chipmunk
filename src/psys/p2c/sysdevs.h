#ifndef SYSDEVS_H
#define SYSDEVS_H


#include <p2c/sysglobals.h>


/** DUMMY DECLARATIONS ***********************************/
/** CRT **************************************************/
/****** THIS SECTION HAS HARD OFFSET REFERENCES **********/
/*      IN MODULES CRTB (ASSY FILE GASSM)                */


/* 3/25/85 */
/* 3/25/85 */
/* built in crt */
/* CRT CONTROL CHARS */
/* CRT INFO & INPUT CHARS */


typedef enum
{
    CLLPUT,
    CLLSHIFTL,
    CLLSHIFTR,
    CLLCLEAR,
    CLLDISPLAY,
    PUTSTATUS
} CRTLLOPS;

typedef enum
{
    DBINFO,
    DBEXCG,
    DBGOTOXY,
    DBPUT,
    DBINIT,
    DBCLEAR,
    DBCLINE,
    DBSCROLLUP,
    DBSCROLLDN,
    DBSCROLLL,
    DBSCROLLR,
    DBHIGHL
} DBCRTOPS;


typedef enum
{
    NOCRT,
    ALPHATYPE,
    BITMAPTYPE,
    SPECIALCRT1,
    SPECIALCRT2
} crtkinds;


/* CURSOR X POSITION */
/* CURSOR Y POSITION */
/* ACTIVE ALPHA DRIVER TYPE */
/* ADDRESS OF BITMAP CONTROL SPACE */
/* ADDRESS OF BITMAP FRAME BUFFER */
/* REGISTER COPIES FOR BITMAP DISPLAY */
/* MUST BE IN GLOBALS BECAUSE REGISTERS */
/* ARE NOT READABLE -- MAY BE UNDEFINED */
/** KEYBOARD ********************************************/
#define KBD_ENABLE 0
#define KBD_DISABLE 1
#define SET_AUTO_DELAY 2
#define SET_AUTO_REPEAT 3
#define GET_AUTO_DELAY 4
#define GET_AUTO_REPEAT 5
#define SET_KBDTYPE 6
#define SET_KBDLANG 7


/* ADDED FOR 3.1--SFB-5/22/85 */

typedef enum
{
    NOKBD,
    LARGEKBD,
    SMALLKBD,
    ITFKBD,
    SPECIALKBD1,
    SPECIALKBD2
} KEYBOARDTYPE;

typedef enum
{
    NO_KBD,
    FINISH_KBD,
    BELGIAN_KBD,
    CDN_ENG_KBD,
    CDN_FR_KBD,
    NORWEGIAN_KBD,
    DANISH_KBD,
    DUTCH_KBD,
    SWISS_GR_KBD,
    SWISS_FR_KBD,
    SPANISH_EUR_KBD,
    SPANISH_LATIN_KBD,
    UK_KBD,
    ITALIAN_KBD,
    FRENCH_KBD,
    GERMAN_KBD,
    SWEDISH_KBD,
    SPANISH_KBD,
    KATAKANA_KBD,
    US_KBD,
    ROMAN8_KBD,
    NS1_KBD,
    NS2_KBD,
    NS3_KBD,
    SWISS_GR_B_KBD,
    SWISS_FR_B_KBD
} LANGTYPE;

typedef enum
{
    M_NONE,
    M_SYSNORM,
    M_SYSSHIFT,
    M_U1,
    M_U2,
    M_U3,
    M_U4
} MENUTYPE;


/* KEYBOARD CONFIGURATION JUMPER */
/** ENABLE / DISABLE *************************************/
#define KBDMASK 1
#define RESETMASK 2
#define TIMERMASK 4
#define PSIMASK 8
#define FHIMASK 16


/* ENABLE, DISABLE */
/** BEEPER ***********************************************/
/** RPG **************************************************/
#define RPG_ENABLE 0
#define RPG_DISABLE 1
#define SET_RPG_RATE 2
#define GET_RPG_RATE 3


/** BATTERY **********************************************/


/** CLOCK ************************************************/
/* CUPDATE ADDED FOR BOBCAT 4/11/85 SFB */


typedef enum
{
    CGETDATE,
    CGETTIME,
    CSETDATE,
    CSETTIME
} CLOCKFUNC;

typedef enum
{
    CGET,
    CSET,
    CUPDATE
} CLOCKOP;


/* CLOCK MODULE INTERFACE */
/* CARD DRIVER INTERFACE */
/** TIMER ************************************************/

typedef enum
{
    CYCLICT,
    PERIODICT,
    DELAYT,
    DELAY7T,
    MATCHT
} TIMERTYPES;

typedef enum
{
    SETT,
    READT,
    GETTINFO
} TIMEROPTYPE;


/** KEYBUFFER ********************************************/
#define KMAXBUFSIZE 255


typedef enum
{
    KGETCHAR,
    KAPPEND,
    KNONADVANCE,
    KCLEAR,
    KDISPLAY,
    KGETLAST,
    KPUTFIRST
} KOPTYPE;


/* 0  s or f = STEP/FLASH IN PROGRESS (WAITING FOR TRAP #0) */
/* 1..5  last executed/current line number */
/* 6  S=SYSTEM  U=USER  DEFINITION FOR ITF SOFT KEYS */
/*   BLANK FOR NON ITF KEYBOARDS */
/* 7  RUNLIGHT */
/** KEY TRANSLATION SERVICES *********************************/
/* ADDED NONA_ALPHA_KEY 5/9/84 RQ/SFB */

typedef enum
{
    KPASSTHRU,
    KSHIFT_EXTC,
    KPASS_EXTC
} KEYTRANSTYPE;

typedef enum
{
    ALPHA_KEY,
    NONADV_KEY,
    SPECIAL_KEY,
    IGNORED_KEY,
    NONA_ALPHA_KEY
} KEYTYPE;


/** HPHIL ************************************************/
/* MOVED INTO SYSDEVS 4/6/84 SFB */
#define le_configured 0x80
#define le_error 0x81
#define le_timeout 0x82
#define le_loopdown 0x84
#define lmaxdevices 7


/* UNINIT ADDED 4/8/85 SFB */
/* HPHILOP DEFINED AS NEW TYPE 4/6/84 SFB */
/* 5 PROCEDURES HOOKED AS TYPE HPHILCMDPROC 4/6/84 SFB */
/* DEVICE DESCRIBE RECORD */
/* reserved : 0..3;        {DELETED 3/25/85 SFB */
/* 3/27/85 SFB */
/* 3/26/85 SFB */
/* ADDED 3/15/85 SFB */
/* ADDED 3/15/85 SFB */
/* REDEFINED AS RECORD - 4/6/84 SFB */
/* last loop command sent */
/* data bye in / out */
/* error occured on last operation */
/* now doing reconfigure */
/* last sent command is done */
/* loop is configured */
/* reading poll data */
/* 3.0 BUG #39 3/17/84 */

typedef enum
{
    datastarting,
    dataended,
    resetdevice,
    uninitdevice
} loopdvrop;

typedef enum
{
    RAWSHIFTOP,
    NORMSHIFTOP,
    CHECKLOOPOP,
    CONFIGUREOP,
    LCOMMANDOP
} HPHILOP;


/* NEW TO END OF HPHIL_COMM_REC TYPE 3/26/85 SFB */
/* DRIVER TYPES */
#define NODRIVER 0
#define ABSLOCATOR 1

/* range 1..15 reserved for DGL */
/* CODETYPES FROM POLLBLOCK (OR OTHER HPHIL OPCODE) */
#define NOCODES 0
#define ASCIICODES 1
#define SET1CODES 2
#define SET2CODES 3


/* 3/25/85 SFB */
/* 3/25/85 SFB */
/* stop updating data after button press/event */
/* capture data in ISR */
/* dvr_comm_rec busy, delay update from ISR */
/* bit/loopaddress that driver should service */
/*                                    put 0 where driver should NOT service device */
/*                                    with this dvr_comm_rec !*/
/* call update to flush delayed poll data update */
/* next comm record */
/* for extensibility use as pointer/datarec */
/* HPHIL intrinsic data types from poll/command */
/* describes content of codes */
/* extensible for variant */


extern short XPOS, YPOS;


/* 4/6/84 SFB */
/* 4/6/84 SFB */
/* 3/13/85 SFB */
/*-----------------------------------------------------------------------------*/
extern void SYSDEV_INIT(void);

/** BEEPER ***********************************************/
extern void BEEPER(int FREQUENCY, int DURATION);

/** RPG **************************************************/
extern void SETRPGRATE(int RATE);

/** KEYBOARD *********************************************/
extern void KBDSETUP(int CMD, int VALUE);
extern void KBDIO(fib *FP, int REQUEST, char *BUFFER, long BUFSIZE,
		  long POSITION);
extern void lockedaction(_PROCEDURE a);

/** CRT **************************************************/
extern void CRTIO(fib *FP, int REQUEST, char *BUFFER, long BUFSIZE,
		  long POSITION);
extern void DUMMYCRTLL(int OP, long *POSITION, int C);

/** BATTERY **********************************************/
extern void BATCOMMAND(int CMD, long NUMDATA, int B1, int B2, int B3, int B4,
		       int B5);
extern uchar BATBYTERECEIVED(void);

/** CLOCK ************************************************/
extern long sysclock(void);

/*centiseconds from midnight*/
extern void sysdate(daterec *thedate);
extern void systime(timerec *thetime);
extern void setsysdate(daterec thedate);
extern void setsystime(timerec thetime);

/** KEYBUFFER ********************************************/
extern void KEYBUFOPS(int OP, char *C);

/** STATUSLINE *******************************************/
extern void SETSTATUS(long N, int C);
extern char RUNLIGHT(void);
extern void SETRUNLIGHT(char c);


#endif /* SYSDEVS_H */

/* End. */
