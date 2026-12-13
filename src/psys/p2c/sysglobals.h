#ifndef SYSGLOBALS_H
#define SYSGLOBALS_H


#define fsidc "Rev.  3.1  18-Jul-85"

/* 20 CHARS: VERSION,DATE,TIME OF FILE SYS */
#define mminint (-32768L)

/* MINIMUM SHORT INTEGER VALUE */
#define mmaxint 32767

/* MAXIMUM SHORT INTEGER VALUE */
#define maxunit 50

/* MAXIMUM PHYSICAL UNIT NUMBER */
#define passleng 16

/* NUMBER OF CHARS IN A PASSWORD */
#define vidleng 16

/* NUMBER OF CHARS IN A VOLUME NAME */
#define tidleng 16

/* NUMBER OF CHARS IN A FILE TITLE */
#define fidleng 120

/* NUMBER OF CHARS IN FILE NAME */
#define fblksize 512

/* STANDARD FILE BUFFER LENGTH */
#define maxsc 63

/* LARGEST SELECT CODE */
#define minlevel 1

/* LOWEST INTERRUPT LEVEL */
#define maxlevel 6


/* LARGEST MASKABLE INTERRUPT LEVEL*/
/* directory entry*/
/* bad blocks*/
/* executable or linkable*/
/* UCSD format text with editor environment*/
/* L.I.F. ASCII format text strings*/
/* file of  <data type, e.g. char, integer,etc.>*/
/* system (BOOT) file*/
/* reserved for future expansion*/
/* FILE INFORMATION*/
/* BUFFER VARIABLE...F^ */
/* LIST OF OPEN FILES */
/* declaration and type information*/
/* SIZE OF ONE LOGICAL RECORD */
/* EXTERNAL FILE TYPE */
/* FILE KIND */
/* FILE IS LINE FORMATTED */
/* HAS 512 BYTE BLOCK BUFFER */
/* FILE HAS NO NAME */
/* WAS CREATED THIS ASSOCIATION */
/* FILE ACCESS RIGHTS */
/* state information*/
/* F^ AND LOOKAHEAD STATES */
/* F^ IS AN END OF LINE */
/* TRIED TO READ PAST END OF FILE */
/* FILE HAS CHANGED SIZE */
/* BUFFER NEEDS TO BE WRITTEN */
/* file size and position*/
/* FILE POINTER, CURRENT FILE POSITION */
/* LOGICAL END OF FILE, CURRENT FILE SIZE */
/* PHYSICAL END OF FILE, MAXIMUM FILE SIZE */
/* buffering and low level formatting information*/
/* FILE POSITION OF BUFFER */
/* SPACE COMPRESSION COUNT */
/* BUFFER METHOD MODULE */
/* file association info*/
/* EXECUTION ADDRESS IN BOOT FILE */
/* VOLUME NAME */
/* FILE PASSWORD */
/* FILE NAME */
/* ADDITIONAL SYSTEM DEPENDENT INFORMATION */
/* TEMP FILE IDENTIFIER */
/* OPTIONAL STRING PARAM */
/* byte block transfer information*/
/* START BYTE OF FILE, OR OTHER IDENTIFICATION */
/* FOR FUTURE EXPANSION */
/* TRUE IF NO SRM TEMP FILE CREATED */
/* TRUE IF SRM SHOULD WAIT FOR LOCK */
/* TRUE IF OLD SRM LINK IS TO BE PURGED */
/* TRUE IF OPENED WITH OVERWRITE */
/* TRUE IF PATHID NOT UNIQUE TO FILEID */
/* TRUE IF FILE OPENED AS LOCKABLE */
/* TRUE IF FILE IS LOCKED */
/* TRUE IF DRIVER IS ACTIVE */
/* PHYSICAL UNIT NUMBER */
/* CALLED WHEN TRANSFER COMPLETES */
/* X POSITION FOR  GOTOXY */
/* Y POSITION FOR  GOTOXY */
/* FILEID FOR OLD SRM FILE ON REWRITE */
/* for future expansion */
/* large miscellaneous fields sometimes present */
/* minimal FIB ends here */
/* FILE NAME, EXCEPT VOLUME AND SIZE */
/* FIB */
/* unitable entry definition */
/* directory access method */
/* byte block transfer method */
/* select code */
/* bus address */
/* disc unit */
/* disc volume */
/* physical starting byte of volume */
/* identifier (Amigo identify sequence) */
/* volume id */
/* temp for driver use only; init to 0! */
/* temp for driver use only; init to 0! */
/* device specifier letter */
/* unit absent or down flag */
/* user can edit input */
/* medium not changed since last access */
/* volume name must be uppercased */
/* fixed/removeable media flag */
/* driver mode: report/ignore media change */
/*   (bit not used yet)  */
/* blocked volume flag */
/* volume size in bytes */
/* unitentry */
/* 0 NOT USED */
/* *note* the ioresult enumerations have been partitioned into two */
/*               mutually-exclusive groups: those beginning with 'z' are reserved */
/*               for the low-level drivers , and those beginning */
/*               with 'i' are reserved for the higher-level routines. */
/* end marker */
/* isr information block */
/* interrupt register address */
/* interrupt register mask */
/* interrupt register target value after masking */
/* chaining flag */
/* isr */
/* pointer to next isrib in linked list */
/* 100 IS TEMP DISK FLAG */
/* DAY OF MONTH */
/* 0 ==> DATE NOT MEANINGFUL */

typedef enum
{
    untypedfile,
    badfile,
    codefile,
    textfile,
    asciifile,
    datafile,
    sysfile,
    fkind7,
    fkind8,
    fkind9,
    fkind10,
    fkind11,
    fkind12,
    fkind13,
    fkind14,
    lastfkind
} filekind;

typedef char window[];

typedef enum
{
    readbytes,
    writebytes,
    flush,
    writeeol,
    readtoeol,
    clearunit,
    setcursor,
    getcursor,
    startread,
    startwrite,
    unitstatus,
    seekeof
} amrequesttype;

typedef struct fib
{
    char *fwindow;
    struct fib *flistptr;
    long frecsize;
    short feft;
    unsigned int fkind : 4;
    unsigned int fistextvar : 1;
    unsigned int fbuffered : 1;
    unsigned int fanonymous : 1;
    unsigned int fisnew : 1;
    unsigned int freadable : 1;
    unsigned int fwriteable : 1;
    unsigned int freadmode : 1;
    unsigned int fbufvalid : 1;
    unsigned int feoln : 1;
    unsigned int feof_ : 1;
    unsigned int fmodified : 1;
    unsigned int fbufchanged : 1;
    long fpos, fleof, fpeof, flastpos;
    short freptcnt;
    _PROCEDURE am;
    long fstartaddress;
    char fvid[vidleng + 1];
    char ffpw[passleng + 1];
    char ftid[tidleng + 1];
    long pathid;
    short fanonctr;
    char *foptstring;
    long fileid;
    unsigned int fb0 : 1;
    unsigned int fb1 : 1;
    unsigned int fnosrmtemp : 1;
    unsigned int fwaitonlock : 1;
    unsigned int fpurgeoldlink : 1;
    unsigned int foverwritten : 1;
    unsigned int fsavepathid : 1;
    unsigned int flockable : 1;
    unsigned int flocked : 1;
    unsigned int fbusy : 1;
    unsigned int funit : 6;
    _PROCEDURE feot;
    long fxpos, fypos, foldfileid;
    long fextra[3];
    short fextra2;
    union
    {
	char ftitle[fidleng + 1];
	char fbuffer[fblksize];
    };
} fib;

typedef enum
{
    getvolumename,
    setvolumename,
    getvolumedate,
    setvolumedate,
    changename,
    purgename,
    openfile,
    createfile,
    overwritefile,
    closefile,
    purgefile,
    stretchit,
    makedirectory,
    crunch,
    opendirectory,
    closedirectory,
    catalog,
    stripname,
    setunitprefix,
    openvolume,
    duplicatelink,
    openparentdir,
    catpasswords,
    setpasswords,
    lockfile,
    unlockfile,
    openunit
} damrequesttype;

typedef struct unitentry
{
    _PROCEDURE dam;
    _PROCEDURE tm;
    uchar sc, ba, du, dv;
    long byteoffset, devid;
    char uvid[vidleng + 1];
    long dvrtemp;
    short dvrtemp2;
    char letter;
    unsigned int offline : 1;
    unsigned int uisinteractive : 1;
    unsigned int umediavalid : 1;
    unsigned int uuppercase : 1;
    unsigned int uisfixed : 1;
    unsigned int ureportchange : 1;
    unsigned int pad : 1;
    unsigned int uisblkd : 1;
    union
    {
	long umaxbytes;
    };
} unitentry;


typedef enum
{
    inoerror,
    zbadblock,
    ibadunit,
    zbadmode,
    ztimeout,
    ilostunit,
    ilostfile,
    ibadtitle,
    inoroom,
    inounit,
    inofile,
    idupfile,
    inotclosed,
    inotopen,
    ibadformat,
    znosuchblk,
    znodevice,
    zinitfail,
    zprotected,
    zstrangei,
    zbadhardware,
    zcatchall,
    zbaddma,
    inotvalidsize,
    inotreadable,
    inotwriteable,
    inotdirect,
    idirfull,
    istrovfl,
    ibadclose,
    ieof,
    zuninitialized,
    znoblock,
    znotready,
    znomedium,
    inodirectory,
    ibadfiletype,
    ibadvalue,
    icantstretch,
    ibadrequest,
    inotlockable,
    ifilelocked,
    ifileunlocked,
    idirnotempty,
    itoomanyopen,
    inoaccess,
    ibadpass,
    ifilenotdir,
    inotondir,
    ineedtempdir,
    isrmcatchall,
    zmediumchanged,
    endioerrs
} iorsltwd;

typedef struct isrib
{
    char *intregaddr;
    uchar intregmask, intregvalue;
    unsigned int chainflag : 1;
    _PROCEDURE proc;
    struct isrib *link;
} isrib;

typedef isrib *inttabletype[7];

typedef struct daterec
{
    char year;
    unsigned int day : 5;
    unsigned int month : 4;
} daterec;

typedef struct timerec
{
    unsigned int hour : 5;
    unsigned int minute : 6;
    unsigned int centisecond : 13;
} timerec;

typedef struct datetimerec
{
    daterec date;
    timerec time;
} datetimerec;


extern short sysescapecode;
extern void **openfileptr, **recoverblock, **heapmax, **heapbase;
extern long sysioresult, hardwarestatus, locklevel;
extern unitentry *unitable;
extern inttabletype interrupttable;
extern long endisrhook, actionspending;
extern FILE **gfiles[6];
extern _PROCEDURE *amtable;
extern char (*suffixtable)[6];
extern short *efttable;
extern long sysunit;
extern char syvid[vidleng + 1], dkvid[vidleng + 1];
extern char syslibrary[fidleng + 1];
extern _PROCEDURE debugger;
extern _PROCEDURE cleariohook;
extern inttabletype perminttable;
extern _PROCEDURE deferredaction[10];
extern _PROCEDURE serialtextamhook;
extern char sysname[10];
extern struct sysflag_rec
{
    unsigned int reserved1 : 1;
    unsigned int reserved2 : 1;
    unsigned int nointhpib : 1;
    unsigned int crtconfigreg : 1;
    unsigned int nokeyboard : 1;
    unsigned int highlightsxorbiggraphics : 1;
    unsigned int biggraphics : 1;
    unsigned int alpha50 : 1;
} sysflag;
extern struct sysflag2_rec
{
    char pad7to1;
    unsigned int prompresent : 1;
} sysflag2;
extern short endsysvars;


#endif /* SYSGLOBALS_H */

/* End. */
