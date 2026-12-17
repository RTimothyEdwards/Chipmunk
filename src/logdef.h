#ifndef LOGDEF_H
#define LOGDEF_H


#include "psys/mylib.h"
#include "psys/newasm.h"


#define log_maxpages 9  /* Maximum page number */
#define log_maxpins 255 /* Maximum number of pins on a gate */
#define log_lablen 255  /* Maximum length of labels */

#define log_scale0 5       /* Unzoomed size of grid */
#define log_kindoffset 256 /* Offset of rotation factor */

#define log_maxshint 32767 /* Largest short-integer */

#define log_million 1000000L /* Very large array size */

#define Debugging false /* Compile with DEBUG option */
#define Checking true   /* Compile with range checking, etc. */

#define log_gray 0 /* Background */
#define log_red 1
#define log_green 2
#define log_yellow 3 /* RGB colors */
#define log_mred 4
#define log_orange 5
#define log_cyan 6
#define log_white 7
#define log_black 8
#define log_pink 9
#define log_dyellow 10 /* Dim yellow */
#define log_xgreen 11  /* Green for XOR-wires */
#define log_dcyan 12   /* Dim cyan */
#define log_dred 13    /* Dim red */
#define log_lgray 14
#define log_cred 15  /* Conflict */
#define log_black8 5 /* Black for 8-color screens */
#define log_cred8 4  /* Conflict for 8-color screens */

#define log_page_cat (-1) /* Values for showpage */
#define log_page_history (-2)

#define log_nullsimtype 0   /* Simtype of inert gates */
#define log_commonsimtype 1 /* Simtype of TO/FROM gates */
#define log_timesimtype 2   /* Simtype of TIME gate */

#define log_wcol_normal 0
#define log_wcol_green 1
#define log_wcol_yellow 2
#define log_wcol_red 3
#define log_wcol_blue 4


typedef short log_zoomtab[5];
typedef short log_rottab[8];

extern const log_rottab log_rotxx;
extern const log_rottab log_rotxy;
extern const log_rottab log_rotyx;
extern const log_rottab log_rotyy;
extern const log_rottab log_irotxx;
extern const log_rottab log_irotxy;
extern const log_rottab log_irotyx;
extern const log_rottab log_irotyy;
extern const log_zoomtab zoomscales;


/*
 *---------------------------------------------------------------------
 * setflag --
 *
 *	Set or clear one or more bits of *flags.
 *---------------------------------------------------------------------
 */

static inline void
setflag(unsigned long *flags, unsigned long flag, boolean on)
{
    if (on)
	*flags |= flag;
    else
	*flags &= ~flag;
}

/* The registers that a digital gate's definition can use, kept in log_grec.vars */
#define REG_A 0x8000
#define REG_B 0x4000
#define REG_C 0x2000
#define REG_D 0x1000
#define REG_E 0x0800
#define REG_F 0x0400
#define REG_G 0x0200
#define REG_H 0x0100
#define REG_I 0x0080
#define REG_J 0x0040
#define REG_K 0x0020
#define REG_L 0x0010
#define REG_M 0x0008
#define REG_N 0x0004
#define REG_O 0x0002
#define REG_P 0x0001

/*
 * Properties of a kind of gate, for log_krec.flags.  These are the words
 * on the "flags" line of a .text file; bit n is names[n] in loged.c.
 */
#define NOFLIP 0x0001   /* gate can't be flipped/rotated */
#define TOGGLE 0x0002   /* gate is a toggle switch */
#define VISIBLE 0x0004  /* visible even in invisible mode */
#define NAMED 0x0008    /* has a to/from signal name */
#define NRIGHT 0x0010   /* to/from name is right-justified */
#define NOSOLDER 0x0020 /* don't add solder in LPLOT */
#define EXPANDED 0x2000 /* expanded format in .gate file */
#define USER1 0x4000    /* simtype-defined */
#define USER2 0x8000    /* simtype-defined */

typedef struct log_vectorrec
{
    char vkind;
    schar numcoords, x1, y1;
    union
    {
	struct
	{
	    schar x2, y2, x3, y3, x4, y4;
	};
	struct
	{
	    uchar ux2, uy2, num;
	};
	struct
	{
	    uchar tsize, torg;
	    char *sp;
	};
    };
} log_vectorrec;


typedef struct log_pinrec
{
    schar x, y, s;
    uchar c;
} log_pinrec;


typedef struct log_pnumrec
{
    schar x, y;
    short num;
} log_pnumrec;


typedef struct log_kattrrec
{
    /*default is blank, value is optional*/
    unsigned int blnk : 1;
    unsigned int opt : 1;
    uchar prec;    /*display precision (# digits)*/
    uchar vr, vra; /*variant number, variant attribute*/
    uchar x, y;    /*alpha coords*/
    uchar dtype;
    union
    {
	struct
	{
	    double r;
	    char u[4];
	};
	struct
	{
	    long i1, i2;
	};
	char *c;
	char *sp;
	unsigned int b : 1;
	struct
	{
	    na_strlistrec *v;
	    short nv, dv;
	};
    };
} log_kattrrec;


typedef struct log_gattrrec
{
    uchar x2;
    unsigned int blnk : 1;
    unsigned int supr : 1;
    /*, touched*/
    unsigned int changed : 1;
    union
    {
	double r;
	struct
	{
	    long i1, i2;
	};
	char *c;
	char *sp;
	unsigned int b : 1;
	short nv;
    };
} log_gattrrec; /* Gate attribute entry */


typedef struct log_krec
{
    na_long info;
    uchar *proc;
    log_kattrrec *attr;
    struct log_tool *simtype;
    char name[9];
    uchar group;
    short dummy1, dummy2, numvects, numpins, numpnums, numattrs;
    unsigned short flags; /* NOFLIP etc. */
    schar x1, y1, x2, y2;
    long code;
    na_strlistrec *lbl;
    log_vectorrec *vector;
    log_pinrec *pin;
    log_pnumrec *pnum;
    struct log_krec *next;
    schar bbx1, bby1, bbx2, bby2; /*7/14/88*/
    short bbmax;                  /*7/14/88*/
    long bigprocsize, biglblsize, bigvectsize;
    na_strlistrec **pinnames;
} log_krec;

typedef struct log_pinposrec
{
    short x, y;
} log_pinposrec;


typedef struct log_nrec *log_pinarray[log_maxpins];

typedef struct log_nrec
{
    struct log_nrec *next;
    na_long info;
    struct log_tool *simtype;
    struct log_nrec *confnext;
    short ref;
    log_gattrrec *attr;
    na_long temp;
    unsigned int changed : 1;
    unsigned int conflict : 1;
    unsigned int oconflict : 1;
    unsigned int flag : 1;
    unsigned int keep : 1;
    unsigned int conflict1 : 1;
    unsigned int conflict2 : 1;
} log_nrec; /* Node */

typedef struct log_sigrec
{
    char *name;
    unsigned int inuse : 1; /* temporary mark: some gate or trace uses it */
    unsigned int keep : 1;  /* never discard this name */
    na_long temp;
    log_nrec *np; /* Node value */
} log_sigrec;     /* Signal name */


typedef struct log_htrec
{
    struct log_htrec *next;
    double time;
    void *val[log_million]; /*NEWFP shortreals*/
} log_htrec;                /* History timestep */

typedef struct log_hnrec
{
    short y, sig, num;
    log_gattrrec *attr;
    struct log_hnrec *next;
} log_hnrec; /* History name */

typedef struct log_hwrec
{
    short x1, x2, y;        /* Position of wire */
    log_nrec *node;         /* Node of wire */
    struct log_hwrec *next; /* Next wire in list */
    na_long temp;
    uchar wcolr; /* Color of wire */
} log_hwrec;     /* Horizontal wire */

typedef struct log_vwrec
{
    short x, y1, y2;        /* Position of wire */
    log_nrec *node;         /* Node of wire */
    struct log_vwrec *next; /* Next wire in list */
    na_long temp;
    uchar wcolr; /* Color of wire */
} log_vwrec;     /* Vertical wire */

typedef struct log_srec
{
    short x, y;                /* Position of solder point */
    log_hwrec *hwire, *hwire2; /* Horizontal wire(s) being soldered */
    log_vwrec *vwire, *vwire2; /* Vertical wire(s) being soldered */
    struct log_srec *next;     /* Next solder point in list */
    na_long temp;
} log_srec; /* Solder point */

typedef struct log_grec
{
    struct log_grec *next, *confnext;
    na_long info;
    log_nrec **pin;
    log_pinposrec *pinpos;
    log_gattrrec *attr;
    unsigned long vars; /* state; for digital gates, registers A to P */
    log_krec *kind;
    short g, x, y, gc, sig;
    na_long temp;
    uchar rot;
    unsigned int conflict : 1;
    unsigned int oconflict : 1;
    unsigned int dimcolor : 1;
    unsigned int conflict1 : 1;
    unsigned int conflict2 : 1;
} log_grec; /* Gate */

typedef struct log_lrec
{
    short x, y, w;
    char name[log_lablen + 1];
    struct log_lrec *next;
    na_long temp;
} log_lrec; /* Label */

typedef struct log_brec
{
    short x1, y1, x2, y2;
    struct log_brec *next;
    na_long temp;
} log_brec; /* Dashed box */

typedef struct log_regrec
{
    short pagenum, x1, y1, x2, y2;
    long regstamp;
    na_long info;
    struct log_regrec *next;
} log_regrec; /* Sensitive region */


typedef enum
{
    simst_null,
    simst_off,
    simst_notactive,
    simst_notready,
    simst_running
} log_simstatekinds;

typedef enum
{
    act_init,
    act_endinit,
    act_exit,
    act_clearmsg,
    act_status,
    act_cnf,
    act_immed,
    act_func,
    act_color,
    act_select,
    act_clear,
    act_edit,
    act_pass,
    act_tstep,
    act_erasegate,
    act_touchgate,
    act_history,
    act_histval,
    act_histstr,
    act_trigger,
    act_glowcol,
    act_newgate,
    act_disposegate,
    act_copygate,
    act_writegate,
    act_readgate,
    act_connectgate,
    act_disconnectgate,
    act_configgate,
    act_configchgate,
    act_configrelgate,
    act_confignode,
    act_configchnode,
    act_configrelnode,
    act_confighist,
    act_configchhist,
    act_configrelhist,
    act_newkind,
    act_disposekind,
    act_newnode,
    act_disposenode,
    act_copynode,
    act_combinenodes,
    act_combineintonode,
    act_writenode,
    act_readnode,
    act_refnodes,
    act_nodeval,
    act_general,
    act_gennode,
    act_genkind,
    act_gengate
} log_actionkinds;

typedef struct log_hooks
{
    void (*hidecursor)(void);
    void (*hidecursorrect)(long x1, long y1, long x2, long y2);
    void (*unhidecursor)(void);
    void (*nodeconflict)(log_nrec *n);
    void (*gateconflict)(log_grec *g);
    void (*clearconflicts)(struct log_tool *tool);
    void (*setdimgate)(log_grec *g, boolean dim);
    void (*xform)(log_grec *g, short *x, short *y);
    void (*getsig)(char *name, log_sigrec **sig);
    void (*report)(short num, char *s);
    void (*alert)(void);
    void (*warning)(void);
    void (*message)(char *msg);
    void (*vmessage)(char *msg);
    void (*vmessageflag)(char *msg, boolean b);
    void (*trace)(char *msg);
    void (*dump)(char *msg);
    void (*setdump)(char *name);
    void (*closefiles)(void);
    void (*clearalpha)(void);
    void (*drawstr)(short x, short y, char *s);
    void (*rightstr)(short x, short y, char *s);
    void (*centerstr)(short x, short y, char *s);
    void (*clip)(void);
    void (*remcursor)(void);
    void (*clearscreen)(void);
    void (*setmode)(const char *s);
    void (*getword)(char *buf, char *wrd);
    void (*getint)(char *buf, long *i, long def);
    void (*getreal)(char *buf, double *r, double def);
    void (*getbool)(char *buf, boolean *b);
    void (*pen)(void);
    void (*pass)(void);
    void (*trykbd)(void);
    void (*scroll)(void);
    void (*trykbdscroll)(void);
    void (*inkey)(char *ch);
    void (*udrawgate)(short x, short y, short g, short c);
    void (*gdrawgate)(short x, short y, short g, short c);
    void (*drawgate)(log_grec *g);
    void (*erasegate)(log_grec *g);
    void (*drawnode)(log_nrec *n, short c);
    void (*refresh)(void); /*quietly refresh drawing area*/
    void (*refreshsoon)(void);
    void (*beginbottom)(void);
    void (*endbottom)(void);
    void (*beginerror)(void);
    void (*enderror)(void);
    void (*redraw)(void);       /*redraw drawing area*/
    void (*redrawscreen)(void); /*redraw entire screen*/
    void (*change)(short pg);
    void (*newgate)(log_grec **g, short gt);
    void (*copygate)(log_grec *old, log_grec **g);
    void (*disposegate)(log_grec **g);
    void (*newnode)(log_nrec **n, uchar st);
    void (*copynode)(log_nrec *old, log_nrec **n);
    void (*disposenode)(log_nrec **n);
    void (*switchnode)(log_nrec **n, log_nrec *n2);
    void (*dumpnodes)(void);
    void (*readlnpass)(char *s, short mode);
    void (*clearfunc)(void);
    void (*refrfunc)(void);
    void (*assertfunc)(char *name);
    void (*findobject)(short x, short y);
    void (*findwire)(short x, short y);
    void (*deletehw)(log_hwrec *hw);
    void (*deletevw)(log_vwrec *vw);
    void (*disconnectgate)(log_grec *g);
    void (*deletegate)(log_grec *g);
    void (*addhw)(short x1, short x2, short y);
    void (*addvw)(short x, short y1, short y2);
    void (*connectgate)(log_grec *g, boolean *success);
    boolean (*waitnear)(void);
    void (*addgate)(short x, short y, short gtype);
    void (*uaddgate)(short x, short y, short gtype);
    void (*getgate)(char *name, short *gtype);
    void (*realunit)(double r, short p, char *u, char *s);
    void (*realunit2)(double r, short p, char *u, char *s);
    void (*addlabel)(log_lrec **l, char *s);
    void (*getcolor)(char *name_, short *val, short def);
    void (*setcmap)(short n, short r, short g, short b);
    void (*parselabel)(na_strlistrec **lbl, short *numattrs,
		       log_kattrrec **attr);
    /*
     * Edit attributes in a window.  Each of the three procedures may be NULL.
     * proc:    called regularly, to update the values that are shown
     * chproc:  called after a value is changed; clears actflag to reject it
     * relproc: called to step to the next (actflag2 set) or previous value;
     *          sets actflag if it has done that
     */
    void (*editattrs)(log_gattrrec *gattr, short numattrs, log_kattrrec *kattr,
		      na_strlist *lbl, char *name, void (*proc)(void),
		      void (*chproc)(void), void (*relproc)(void));
    void (*newattrs)(log_gattrrec **gattr, short numattrs, log_kattrrec *kattr);
    void (*disposeattrs)(log_gattrrec **gattr, short numattrs,
			 log_kattrrec *kattr);
    void (*copyattrs)(log_gattrrec **gattr, log_gattrrec *oldattr,
		      short numattrs, log_kattrrec *kattr);
    void (*initscreen)(void);
    void (*clearshowalpha)(void);
    void (*setupregion)(log_regrec **r, short pagenum);
    void (*stamp)(long *i);
    void (*noclip)(void);
} log_hooks;

typedef struct log_hook2
{
    void (*getnodeval)(log_nrec *n, double *val, char *opts);
    void (*solderat)(short x, short y);
    void (*unsolderwires)(log_hwrec *hw, log_vwrec *vw);
    void (*settofrom)(log_grec **g, char *name);
    void (*findattrnum)(log_krec *k, char *name, char *kinds, short *num);
    void (*findattrname)(log_krec *k, short num, char *name);
    void (*findpinnum)(log_krec *k, char *name, short *num);
    void (*findpinname)(log_krec *k, short num, char *name);
    void (*setgattr)(log_grec *g, short num, char *value_);
    void (*setnattr)(log_nrec *n, short num, char *value_);
    void (*findpointmarker)(log_krec *k, short num, short *x, short *y);
    void (*findboxmarker)(log_krec *k, short num, short *x1, short *y1,
			  short *x2, short *y2);
    void (*send_general)(struct log_tool *sim, char *act);
    void (*send_gennode)(log_nrec *n, char *act);
    void (*send_genkind)(log_krec *k, char *act);
    void (*send_gengate)(log_grec *g, char *act);
    void (*send_all)(char *act);
    void (*send_allnodes)(char *act);
    void (*send_allkinds)(char *act);
    void (*send_allgates)(char *act);
    void (*addlabelat)(short x, short y, char *s);
    void (*addboxat)(short x1, short y1, short x2, short y2);
    void (*plainxform)(log_grec *g, short *x, short *y);
    void (*findattrnum2)(short numattrs, log_kattrrec *kattr, na_strlist *lbl,
			 char *name, char *kinds, short *num);
    void (*findattrname2)(short numattrs, log_kattrrec *kattr, na_strlist *lbl,
			  short num, char *name);
    void (*showpinname)(log_grec *g, short i, short c, char *name);
} log_hook2;

typedef struct log_colorrec
{
    short backgr, cursor, gate, dimgate, kindgate, catgate, gatepin, pinnum;
    short wire[log_wcol_blue - log_wcol_normal + 1];
    short xwire, solder, conflict, menuword, selword, message, baseline,
	    curbaseline, page1, page2, page3, page4, select, signal, scroll,
	    labeltext, dashbox, marker, chart, division, popupbox, popupword,
	    popupsel, redword, blueword, vlsicut;
} log_colorrec;

typedef struct log_action
{
    log_actionkinds action;
    log_krec *actkind;
    log_grec *actgate, *actgate2;
    log_nrec *actnode, *actnode2;
    long actx, acty;
    boolean actflag, actflag2;
    FILE **actfile;
    struct log_tool *acttool;
    char *actstr;
    double actval, actval2, actval3;
    log_gattrrec *actgattr;
    log_kattrrec *actkattr;
    uchar *actproc;

    boolean pagechanged[log_maxpages];
    log_grec *gbase[log_maxpages];
    log_srec *sbase[log_maxpages];
    log_hwrec *hwbase[log_maxpages];
    log_vwrec *vwbase[log_maxpages];
    log_lrec *lbase[log_maxpages];
    log_brec *bbase[log_maxpages];
    log_nrec *nbase;

    log_sigrec *signaltab;
    short maxsignal, lastsignal;

    long numpages; /* number of pages */
    long curpage;  /* current page number */
    long showpage; /* currently displayed page number */

    short scale, hscale;
    long xoff, yoff; /* screen_x := grid_x * scale - xoff */

    char func[17];
    char *funcarg;

    log_grec *neargate;
    log_lrec *nearlabel;
    log_brec *nearbox;
    log_hwrec *nearhw, *movinghw;
    log_vwrec *nearvw, *movingvw;

    log_nrec *probenode;
    log_grec *probegate;
    short probepin;
    struct log_tool *probesimtype;
    short baselinecolor;

    log_hnrec *hnbase;
    log_htrec *htbase, *htlast;

    long fastspeed, fastmin, fastmax, fastrate;

    long singlestepcount;

    double time, prevtimestep;

    log_simstatekinds simstate, oldsimstate;
    struct log_tool *simstatetool, *oldsimstatetool;

    boolean histactive;    /* Scope mode is triggered */
    boolean dumpopen;      /* Dump output file is open */
    boolean traceopen;     /* Trace output file is open */
    boolean verbose;       /* Commands acknowledge with messages */
    boolean traceflag;     /* Debugging/trace mode on */
    boolean quiet;         /* Suppress sound signals */
    boolean glowmode;      /* Glowing-wires mode */
    boolean probemode;     /* Probe-cursor mode */
    boolean markers;       /* printing markers are defined */
    boolean invisible;     /* gates and wires are invisible */
    boolean textinvisible; /* labels and boxes are invisible */
    boolean pnuminvisible; /* pin numbers are invisible */
    boolean dotsvisible;   /* are "red dots" on or off normally? */
    boolean showconflicts; /* show only conflicts */
    boolean resetflag;     /* "Reset" command has been given */
    boolean pwrflag;       /* simulator is turned on */
    boolean initdone;      /* done with program initialization */
    boolean refrflag;      /* refreshing all displays */

    boolean busyflag; /* flag for idling simulations */

    short markerx1, markery1, markerx2, markery2;

    m_tablet_info t, t0;
    boolean startpoint, stillnear, incircuit;
    short gridx, gridy, posx, posy, oldx, oldy, cx_min, cy_min, cx_max, cy_max;
    /* area covered by cursor */

    FILE **dumpfile, **tracefile;

    long rndseed; /* Seed for RAND function */

    char *homedirname;

    enum
    {
	log_host_log,
	log_host_loged,
	log_host_3,
	log_host_4
    } host;
    struct log_tool *toolbase;
    log_hooks hook;
    log_colorrec color;

    long curstamp, labelstamp; /* Changes to labels */
    long boxstamp;             /* Changes to boxes */
    long msgstamp;             /* Clearing messages from screen */
    long refrstamp;            /* Clearing graphics screen */
    long nattrstamp;           /* Changes to node attributes */
    long gattrstamp;           /* Changes to gate attributes */
    long sigstamp;             /* Changes to signal table */
    long loadstamp;            /* A page was loaded */
    long pagestamp[log_maxpages];
    long colorstamp; /* Color assignments have changed */
    long resetstamp; /* Simulation has been reset */
    log_regrec *pageregions[log_maxpages];
    long markerstamp; /* Page markers moved */

    log_krec *probekind;
    na_strlistrec *actstrlist;
    log_hook2 *hook2;
    log_hwrec *probehwire;
    log_vwrec *probevwire;
    long actx2, acty2;
    na_quadword actq1, actq2;
    char genfunc[17];
    long runstamp;
} log_action;

typedef struct log_tool
{
    char name[17];
    void (*proc)(log_action *act);
    char *fname, *comment;
    char *shortname;
    unsigned int ready : 1;
    unsigned int simulator : 1;
    unsigned int keep : 1;
    unsigned int nostatus : 1;
    unsigned int tstepflag : 1;
    unsigned int hold : 1; /* computing a time step: do not advance the time */
    uchar simtype;
    double nexttstep;
    na_strlistrec *nlbl, *hlbl;
    short nnumattrs, hnumattrs;
    log_kattrrec *nattr, *hattr;
    na_long info;
    struct log_tool *next;
    long netstamp; /* Changes to circuit network */
    double deltatime;
} log_tool;


#endif /* LOGDEF_H */

/* End. */
