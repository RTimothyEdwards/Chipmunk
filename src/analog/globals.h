#ifndef GLOBALS_H
#define GLOBALS_H


#include "logdef.h"
#include "psys/newci.h"
#include "psys/mylib.h"
#include "psys/newasm.h"


/*Things nobody would ever change*/


#define AnaLarge 1000000L
/*Dummy size of dynamically allocatable arrays*/
#define AnaNotyet (-1000000L)


/*Limits on simulation variables*/

#define AnaParamnum 16

#define AnaN_Vdd 0
#define AnaVddmax 20
#define AnaVddmin 0.1

#define AnaN_Vstep 1
#define AnaVstepmax AnaVddmax
#define AnaVstepmin 0

#define AnaN_Highest 2
#define AnaHighestmax 50

#define AnaN_Lowest 3
#define AnaLowestmin (-50)

#define AnaN_Dtmax 4

#define AnaDtmaxmax 1e20
#define AnaDtmaxmin 1e-300

#define AnaN_Timerelax 5

#define AnaTimerelaxmax 1e20
#define AnaTimerelaxmin 1e-300

#define AnaN_Timemin 6

#define AnaTimeminmin 1e-300
#define AnaTimeminmax 1e-10

#define AnaN_Tol 7
#define AnaTolmax 10

#define AnaTolmin 1e-30

#define AnaN_Eqn_Epsilon 8

#define AnaEqn_epsilonmax 1e-8
#define AnaEqn_epsilonmin 1e-300

#define AnaN_Vardone_Epsilon 9

#define AnaVardone_epsilonmax 1e-8
#define AnaVardone_epsilonmin 1e-300

#define AnaN_Timefactor 10
#define AnaTimefactormax 1000
#define AnaTimefactormin 2

#define AnaN_Timeincrease 11
#define AnaTimeincreasemax 10
#define AnaTimeincreasemin 1

#define AnaN_Iterfirstmax 12

#define AnaIterfirstmaxmax 100000L

#define AnaIterfirstmaxmin 2

#define AnaN_Srange 13

#define AnaSrangemax 1e8

#define AnaSrangemin 1

#define AnaN_Small 14

#define AnaSmallmax 0.5
#define AnaSmallmin (-0.5)

#define AnaN_Nodecap 15

#define AnaNodecapmin 1e-100
#define AnaNodecapmax 1e-10


/*constants for history mode attributes*/

#define AnaH_Color 0
#define AnaH_PhosVis 1
#define AnaH_Sigdig 2
#define AnaH_Method 3
#define AnaH_Scale 4
#define AnaH_LinOffset 5
#define AnaH_Vzero 6
#define AnaH_LogOffset 7
#define AnaH_Present 8

/*constants for log plotting*/

#define AnaLn10 2.302585093
#define AnaInvLn10 0.4342944819

#define AnaLinear 0
#define AnaLog 1

/*final stops for quantities*/

#define AnaCapTooSmall 1e-60
#define AnaCapTooBig 1e3
#define AnaResTooSmall 1e-15
#define AnaResTooBig 1e15
#define AnaITooBig 1e15
#define AnaITooSmall 1e-60
#define AnaVTooBig 1e3
#define AnaVTooSmall 1e-60
#define AnaPhaseTooBig 1e3
#define AnaFreqTooBig 1e10
#define AnaTimeTooBig 1e60
#define AnaTimeTooSmall 1e-60

/*Constants for probe mode*/

#define AnaMessFlags 0
#define AnaMessScoreboard 1
#define AnaMessNode 2
#define AnaMessGate1 3
#define AnaMessGate2 4
#define AnaMessGate3 5
#define AnaMessGate4 6
#define AnaMessGate5 7


/*============================================================================*/
/* This first block represents simulation and extraction information for
   each of the cells in the cell library.  The information is help in an
   array of all cells, indexed by identification number, which is initialized
   by program at runtime                                                      */
/*============================================================================*/


/* What the procedure of an analog gate is asked to do */
typedef enum
{
    Analog_act_newkind,    /* Initialize a new kind */
    Analog_act_ex,         /* Contribute to matrix */
    Analog_act_preupdate,  /* Calculations before updating */
    Analog_act_update,     /* Update memory elements */
    Analog_act_display,    /* Update display */
    Analog_act_Iin,        /* Relate current of a pin */
    Analog_act_pass1,      /* First pass of guess */
    Analog_act_pass2,      /* Second pass of guess */
    Analog_act_attrchange, /* Checks attribute changes */
    Analog_act_reset,      /* Resets memory elements */
    Analog_act_set,        /* Sets state at reset */
    Analog_act_clear,      /* Clears state at reset */
    Analog_act_refresh,    /* Refresh display */
    Analog_act_erase,      /* Erase display */
    Analog_act_touch,      /* Touch a gate */
    Analog_act_disconnect, /* A wire is disconnected from the gate */
    Analog_act_newgate,    /* Make a new instance */
    Analog_act_copygate,   /* Copy an instance */
    Analog_act_openconfig, /* Load in config values */
    Analog_act_readgate,   /* Read in a gate description */
    Analog_act_writegate,  /* Write out a gate description */
    Analog_act_message,    /* Display a message */
    Analog_act_probe,      /* Contribute to probe display */
    Analog_act_disposegate /* Dispose an old instance */
} Analog_actionkinds;


typedef struct Analog_action
{
    Analog_actionkinds action; /*Desired Action*/
    log_krec *kind;            /*Kind of interest*/
    log_grec *inst;            /*Gate of interest*/
    long pin;                  /*Pin of interest: index in pin[]*/
    long page;                 /*Page of interest*/
    double Iin;                /*Current of pin of interest*/
    boolean ok;                /*An error flag*/
    boolean accepted;          /*Another error flag*/
    char message[256];         /*A scoreboard message*/
    long messagenum;           /*purpose of message*/
    long attrnum;              /*Attribute that changed: index in attr[]*/
} Analog_action;


/******************************************************************************/
/* Each pin of a standard cell will have pin-specific information which will
   involve initital guessing, syntax checking, and simulation. The plist_cell
   structure is an array, dynamically configured to be (# of pins) at
   initialization, which will hold these values.

        Fields:
               standalone: Says if a pin is allowed to be unconnected without
                           underconstraining the system. For example, an
                           inverter would have standalone=true, while a
                           source grounded NMOS transistor's current input
                           would have a value standalone=false. Used for
                           syntax checking

               active:    Says  the pin counts as a connection for syntax
                          checking of other gates.


 {*****************************************************************************/

typedef struct Anapinrec
{
    boolean standalone, active;
} Anapinrec;


/******************************************************************************/
/* After a successful simulation, all cells that store energy must be allowed
   to update its state. Thus each cell has an procedure pointer for update,
   which may be set to NULL for memoryless procedures. This is how cells like
   scopes will communicate its information back to LOG in the final version
   The parameters are the same as for ex_proc. Update phase takes into account
   the ordering of updates; first-phase updates are non-destructive, i.e current
   meters, while second-phase updates are destructive, like system memory.   */
/******************************************************************************/

typedef enum
{
    Anasimple,
    Anacomplex
} Anaupdate_phase;

/*******************************************************************************/
/* A current meter arrow may be pointed at any pin of any gate. To enable
   the operation of this feature, each gate type must have a procedure that
   can return the current into any node a pin is connected to,
   given the nodemap aand attr fields.
 {******************************************************************************/

/******************************************************************************/
/*                    The complete cell descriptor                            */
/******************************************************************************/


typedef struct AnaCell_rec
{
    boolean simulatable; /*Can this gate be simulated?*/
    void (*proc_cell)(Analog_action *act);
    /*Procedure for cell execution*/
    long intr_cell;        /*Number of internal variables in cell*/
    Anaupdate_phase phase; /*Phase of update*/
    Anapinrec *plist_cell; /*Pin description array of length:pins_cell*/
    void *Ainfo;
} AnaCell_rec;

/******************************************************************************/
/*                    Procedure Type for initialization procedure             */
/******************************************************************************/


/*******************************************************************************/
/*In addition to the list of cell definitions, a list of cell instances
  is also required.                                                            */
/*******************************************************************************/


/*=============================================================================*/
/*  Log keeps a node structure which has an analog node anyptr. In addition,
    gates have an anyptr for analog simulation, a subptr of which will have
    internal node storage. The following ptrs fit in those pages               */
/*=============================================================================*/


typedef struct AnaInt_rec
{
    /*Internal Nodes*/
    double ltimestep;        /*Value of last simulation*/
    double last;             /*last value of a simulation*/
    double now;              /*present value of a simulation*/
    long nodenum;            /*Node number for array indexing*/
    struct AnaInt_rec *next; /*Next internal node*/
} AnaInt_rec;


typedef struct AnaExt_rec
{
    /*External Nodes*/
    long refcnt;         /*Marker for syntax checking*/
    boolean Ok_Alone;    /*Marker for syntax checking*/
    double ltimestep;    /*Value of last simulation*/
    double last;         /*last value of a simulation*/
    double now;          /*present value of a simulation*/
    long nodenum;        /*Node number for array indexing*/
    long col_now;        /*color for glow mode*/
    long col_ltimestep;  /*color for glow mode*/
    boolean changed_now; /*changed flag for glowmode*/
} AnaExt_rec;

/* Each gate also has analog-specific information. */

/*Internal nodelist for each gate*/


typedef struct AnaGate_intnoderec
{
    AnaInt_rec *Int_Node;
    struct AnaGate_intnoderec *Next;
} AnaGate_intnoderec;


/* Pin specific information is held in a variable length array.*/


typedef struct AnaInstpinrec
{
    double Cap;    /*The capacitance of a pin*/
    double Tau;    /*The last tau of the pin*/
    double Vmem;   /*The voltage memory of a pin*/
    double Vreset; /*The new voltage for a reset*/
} AnaInstpinrec;


/*Pointer to list of cells instances*/

typedef struct Anainstlist
{
    AnaGate_intnoderec *Gate_nodelist;
    void *InstVar;
    AnaInstpinrec *Pininfo;
    boolean NotReady;
} Anainstlist;

/* **************************************************************************/
/*   To insure swift pen movement regardless of circuit size, I am breaking
     the execution up into units. The following variable deals with this  */
/* **************************************************************************/

typedef enum
{
    AnaE_Evaluate,
    AnaE_Solve,
    AnaE_Calculate,
    AnaE_Refresh,
    AnaE_Adapt,
    AnaE_Memory1,
    AnaE_Memory2,
    AnaE_Update
} Anaepochs_type;


/*handles the handshaking for system clock*/


typedef enum
{
    Anasettime,
    Anawait,
    Anacontinue
} Anatimetype;


/*The color map*/

typedef struct AnaAnalog_Colors
{
    short C_Vmeter, C_Imeter, C_Switchon, C_Switchoff, C_Limiton, C_Probe,
	    C_Glow1, C_Glow2, C_Glow3, C_Glow4, C_Glow5, C_Glow6;
} AnaAnalog_Colors;


/*Levels for glow mode*/

typedef struct AnaAnalog_Levels
{
    long Level_a, Level_b, Level_c, Level_d, Level_e, Level_sum;
} AnaAnalog_Levels;

/*Structure for checking limits of simulation variables*/

typedef union AnaLimcheck
{
    long i;
    double r;
} AnaLimcheck;

typedef enum
{
    AnaMin,
    AnaMax
} AnaBounds;

typedef AnaLimcheck AnaCheckarray[AnaParamnum][2];

/*structures for handling commands - Clist is head of list*/


typedef struct AnaCommand_rec
{
    char Command[17];
    char Arguments[256];
    struct AnaCommand_rec *Next;
} AnaCommand_rec;

/*Types for equation solvers*/
/*Array position 0 is a 'bit-bucket' for vdd & gnd only*/

/*Rows 1 to AnaSysRow and columns 1 to AnaSysCol are used; the last column
  is the right-hand side.  Each element that is written must be marked in
  MatNZ as well.*/

typedef struct AnaMatRec
{
    double **Mat;
    boolean **MatNZ; /*Element is not zero*/
} AnaMatRec;

typedef enum
{
    AnaS_Start,
    AnaS_Eliminate,
    AnaS_Finish
} AnaSolve_Type;

/*Types for log.cnf interface*/


typedef struct AnaKlistnode
{
    log_krec *NodeKind;
    struct AnaKlistnode *Nextnode;
} AnaKlistnode;


/*******************************************************************************/
/*System data structures*/

extern log_action *AnaLogglobals;    /*Log's global variables*/
extern log_action *AnaLogIglobals;   /*Log's global variables*/
extern AnaInt_rec *AnaInt_nodelist;  /*List of current internal pointers*/
extern AnaAnalog_Colors AnaColormap; /*The color map*/
extern AnaAnalog_Levels AnaLevelmap; /*The glow mode level map*/
extern AnaCheckarray AnaLimits;      /*Array for checking system parameters*/
extern AnaCommand_rec *AnaClist;     /*Structure for holding cnf commands*/
extern AnaKlistnode *AnaKlist;       /*Structure for tracking analog gates*/
extern log_sigrec *AnaVddsig, *Anagndsig;
/*Signal pointers for Vdd and Gnd*/
extern log_nrec *AnaVddnode, *Anagndnode;
/*Signal pointers for Vdd and Gnd*/
/*******************************************************************************/


/*******************************************************************************/
/*******************************************************************************/


/*******************************************************************************/
/*Variables that show the state of my simulation and state machine*/

/*Holds state of entire pass procedure*/

extern boolean AnaReady;   /*Says That a circuit is ready to simulate*/
extern boolean AnaChanged; /*Says That a change has been made*/

/*Holds state of simulation proper*/

extern boolean AnaStart; /*Indicates whether this is initial timestep*/
extern boolean AnaError; /*Simulation flag*/
extern boolean AnaDone, AnaOverflow; /*Simulation flags*/
extern boolean AnaToobig;            /*Simulation flag*/
extern boolean AnaToosmall;          /*Simulation flag*/
/* Set by gates during an iteration: the time step is too big, or should
   not grow, for what they calculate (e.g. the current of an inductor) */
extern boolean AnaGateToobig;
extern boolean AnaGateNotsmall;
extern boolean AnaSuccess; /*Simulation flag*/
extern long AnaItercount, AnaItermax;
/*Variables for adaptive iteration watchdog*/
extern double AnaAccum;         /*Total accumulated timed*/
extern double AnaDt, AnaDtlast; /*Present and last timestep of system*/
extern boolean AnaChangedDt;    /*A new dt has happened*/
extern boolean AnaChangedP;     /*A transistor parameter has changed*/
extern boolean AnaInuse;        /*At least one analog gate exists*/
extern long AnaDtcount;         /*Counting variable to prevent roundoff*/
extern long AnaRelaxcount;
/*Comparison variable for Dtcount for relaxation*/
extern boolean AnaExact;      /*Flag for doing accuracy checking*/
extern boolean AnaDifficult;  /*Flag for a difficult simulation*/
extern boolean AnaToomany;    /*Flag for too many iterations*/
extern boolean AnaErase;      /*State of reset memory*/
extern boolean AnaOldmodel;   /*Model selection when loading in gates*/
extern boolean AnaDebugset;   /*Flag used in debugging mode*/
extern long AnaDebugsize;     /*Number of significant digits for debug mode*/
extern boolean AnaTimermode;  /*Mode selection for benchmarking*/
extern boolean AnaTimerstate; /*State bit for timer state machine*/
extern long AnaTimerval;      /*Benchmark memory location*/
extern double AnaVshift;      /*Smallest voltage not requiring a gearshift*/
extern boolean AnaDimgate;    /*Switch for dimming unconnected gates*/

extern boolean AnaProbeOn;        /*State of probe mode*/
extern char AnaLastnodeStr[256];  /*last node voltage displayed*/
extern char AnaLastGate1Str[256]; /*last gate1 message displayed*/
extern char AnaLastGate2Str[256]; /*last gate2 message displayed*/
extern char AnaLastGate3Str[256]; /*last gate3 message displayed*/
extern char AnaLastGate4Str[256]; /*last gate3 message displayed*/
extern char AnaLastGate5Str[256]; /*last gate3 message displayed*/

extern long AnaGateHystercount; /*Hysteresis counter for probemode*/
extern long AnaNodeHystercount; /*Hysteresis counter for probemode*/


/*holds state of state machine*/

extern Anaepochs_type AnaEpoch;  /*Holds present epoch of simulator*/
extern long AnaLastpage;         /*Lastpage evaluated;  0->Clear array*/
extern log_grec *AnaLastgate;    /*Lastgate evaluated*/
extern Anatimetype AnaTimestate; /*Present time state of system*/

/*******************************************************************************/


/*******************************************************************************/
extern long AnaStoptime; /*Variable for 'slow' watchdog*/
/*******************************************************************************/


/*******************************************************************************/
/*simulation variables open to the public*/


extern double AnaVdd;   /*System Power*/
extern double AnaDtmax; /*largest allowable timestep*/
extern double AnaVstep; /*Maximum voltage step allowed in simulation*/

extern double AnaHighest; /*Highest voltage allowed in simulation*/
extern double AnaLowest;  /*Lowest voltage allowed in simulation*/
extern double AnaSmall;   /*Guess on a capacitor when Vc=0*/

extern double AnaTol;         /*Maximum percentage difference for convergance*/
extern double AnaEqn_Epsilon; /*epsilon for equation solver*/
extern double AnaVardone_Epsilon; /*epsilon for eqn zero test*/

extern double AnaTimefactor; /*How much to scale timestep */
extern double AnaTimemin;    /*lowest allowable timestep */
extern long AnaIterfirstmax; /*Number of iterations for first try*/
extern long AnaTimeincrease; /*Factor to increase maximum interation by*/
extern double AnaSrange;     /*Range of optimal voltage steps in simulation*/

extern double AnaTimerelax; /*Minimum time to relax accuracy checking*/
extern double AnaNodecap;   /*Capacitance on a node*/

extern long AnaProbeprec;  /*Precision of probe mode displays*/
extern long AnaHysteresis; /*Amount of Hysteresis in probe mode*/

/*******************************************************************************/

/*******************************************************************************/
/*Variables for equation solver*/

extern long AnaSysRow, AnaSysCol;
extern AnaMatRec *AnaSystem;
extern AnaSolve_Type AnaS_Section;
/* Gates connect the analog simulator with another one */
extern boolean AnaMixed;
extern long AnaLastJ;


/*******************************************************************************/


extern void AnaAddcommand(char *Keyword, char *Arg);
extern void AnaAnalog_ChangeReset(boolean Erase);
extern void AnaCapattrinsert(long base, long attrnum, log_grec *inst,
			     boolean *Ok);
extern void AnaCapattrload(long base, log_grec *inst, boolean first);
extern void AnaCapattrread(log_grec *inst);
extern void AnaCapattrwrite(log_grec *inst);
extern void AnaCapCopy(log_grec *inst);
extern void AnaCapDispose(log_grec *inst);
extern void AnaCapex(log_grec *inst);
extern void AnaCapIin(Analog_action *act);
extern boolean AnaPinIsAnalog(log_krec *kind, long pin);
extern long AnaAnalogPins(log_krec *kind);
extern void AnaCapInit(log_grec *inst);
extern void AnaCappass1(log_grec *inst);
extern void AnaCappass2(log_grec *inst);
extern void AnaCapReset(log_grec *inst);
extern void AnaCapUpdate(log_grec *inst);
extern void AnaDiffdump(void);
extern void AnaDummyGate(Analog_action *act);
extern void AnaDummyInit(log_krec *dummykindptr);
extern void AnaGetcommand(char *Keyword, char *Arg, boolean *Found);
extern double AnaCnfReal(char *Keyword, char *Arg, double Default);
extern long AnaCnfLong(char *Keyword, char *Arg, long Default);
extern Anapinrec *AnaNewpinlist(long numpins);
extern boolean AnaReadstate(double *Value);
extern void AnaCheckstate(void);
extern void AnaMatdump(void);
extern void AnaTimeinit(void);
extern void AnaTimeReset(void);
extern void AnaParamUpdate(void);

extern void AnaScoreboard(char *Newmessage, long purpose);
extern boolean AnaCrange(log_grec *Inst, long Attrnum, boolean OkZero);
extern boolean AnaDisplayrange(log_grec *Inst, long Attrnum);
extern double AnaExpo(double V);
extern void AnaJunction(double V, double Is, double lam, double Vcrow,
			double *I, double *dIdV);
extern double AnaSqrt(double V);
extern boolean AnaGate_On_Display(log_grec *Inst);
extern long AnaGlowVal(long Intensity);
extern boolean AnaQuit(void);
extern char *AnaProbeAmpStr(char *AnaResult, double Val);
extern char *AnaProbeVoltStr(char *AnaResult, double Val);
extern double AnaTanch(double V);


/*=========================================================================*/
/* These structures, and variables, hold physical and fab constants for    */
/* NFET7/PFET7 series of gates, and related circuits.                      */
/*=========================================================================*/

/* Physical constants, independent of fabrication process */
typedef struct AnaPhysicalConstants
{
    double T;    /* Temperature (degree K)                  */
    double k;    /* Boltzmann's Constant  (Joules/degree K) */
    double q;    /* Charge on an electron (Coulombs)        */
    double e_v;  /* Permittivity of vacumn (F/m)            */
    double e_s;  /* Permittivity of Si     (F/m)            */
    double e_ox; /* Permittivity of SiO2   (F/m)            */

    double Ut; /* k*T/q                                   */
} AnaPhysicalConstants;

/* Fabrication parameters, independent of device type         */
typedef struct AnaFabParameters
{
    double phi_ms; /* silicon-oxide interface charge          */

    double Eg;         /* Bandgap voltage, temperature-dependent  */
    double ni;         /* ni, temperature-dependent               */
    double lambda;     /* lithography scaling factor              */
    char fabrun[256];  /* name of fabrication run                 */
    char process[256]; /* name of fabrication process             */

} AnaFabParameters;

/* Fabrication parameters, different for N/P channel devices  */
typedef struct AnaChannelParameters
{
    short nsign; /* 1 for nchannel, -1 for pchannel        */

    double Tox;     /* oxide thickness -- meters              */
    double psi;     /* potential at depletion edge -- V       */
    double Na;      /* bulk doping concentration -- 1/cm^3    */
    double mu0;     /* carrier mobility -- cm^2/(V*s)         */
    double deltaW;  /* W drawn-->effective correction -- um   */
    double deltaL;  /* L drawn-->effective correction -- um   */
    double del_NaS; /* slope for Na offset dependence         */
    double Early_s; /* slope term for Early Effect            */
    double L_0;     /* intercept term for Early Effect        */

    double Qss;     /* fixed oxide charge -- C                */
    double del_Na0; /* intercept for Na offset dependence     */
    double del_mu;  /* offset for mobility (unitless)         */

    double aCactive; /* Capacitance/um^2, active               */
    double aCwell;   /* Capacitance/um^2, well                 */
    double linCgs;   /* Capacitance/um, gate-source/drain      */
    double aCgw;     /* Capacitance/um^2, equiv linear gate C  */

    double Cox; /* e_ox/Tox F/m^2                         */
    double mu;  /* temperature-dependent mobility         */
} AnaChannelParameters;


extern AnaPhysicalConstants AnaPhysical;
extern AnaPhysicalConstants AnaMaxPhysical;
extern AnaPhysicalConstants AnaMinPhysical;
extern AnaFabParameters AnaGenFab;
extern AnaFabParameters AnaMaxGenFab;
extern AnaFabParameters AnaMinGenFab;
extern AnaChannelParameters AnaNFab;
extern AnaChannelParameters AnaMaxNFab;
extern AnaChannelParameters AnaMinNFab;
extern AnaChannelParameters AnaPFab;
extern AnaChannelParameters AnaMaxPFab;
extern AnaChannelParameters AnaMinPFab;


#endif /*GLOBALS_H*/

/* End. */
