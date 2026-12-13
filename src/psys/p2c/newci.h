#ifndef NEWCI_H
#define NEWCI_H


typedef struct newci_parserec
{
    char letters[4];
    uchar used;
    char kind;
    union
    {
	long i;
	double r;
	char *s;
	_PROCEDURE p;
	_PROCEDURE p1;
    };
} newci_parserec;


typedef enum
{
    im_normal,
    im_keep,
    im_default,
    im_key,
    im_grab
} newci_imode;


extern int P_argc;
extern char **P_argv;


extern void newci_parseswitch(newci_parserec *tab, long size, char *bad);
extern void newci_eatargument(void);
extern void newci_fixfname(char *s, char *ext, char *home);
extern void newci_forcefname(char *s, char *ext, char *home);
extern void newci_shellescape(char *args);
extern void newci_fullshellescape(char *args, char *opts);
extern void newci_fulleditescape(char *fn, char *opts, long ln, long pos);

/* case sensitive */
extern boolean newci_findprocedure2(char *name, _PROCEDURE *start);


/* also enumerated types, with ord() */
extern void newci_inputmap(void);
extern void newci_inputunmap(void);
extern void newci_inputstring(char *s, int mode, char *possterm, char *term,
			      int echoterm, long *pos);
extern long timers_sysclock(void);


#endif /* NEWCI_H */

/* End. */
