#ifndef LOGHIER_H
#define LOGHIER_H


#include "logdef.h"
#include "psys/newasm.h"
#include "psys/mylib.h"


extern void hier_init(log_action *act);
extern boolean commandlabel(log_lrec *lp, char *cmd, char *args);
extern log_brec *labelbox(log_lrec *lp, short pg);
extern boolean pointinbox(log_brec *bp, short x, short y);
extern boolean gateinbox(log_brec *bp, log_grec *g);
extern boolean labelinbox(log_brec *bp, log_lrec *l);
extern boolean boxtouchbox(log_brec *bp, log_brec *bp2);
extern boolean isinstgate(log_grec *g);
extern boolean isgenericinstgate(log_grec *g);
extern char *gateinstof(char *Result, log_grec *g);
extern char *gateinstname(char *Result, log_grec *g);
extern na_strlist *defndirectory(short pg);
extern void examinetemplate(log_grec *g, log_nrec **pp, long ppsize,
			    boolean isgeneric, short **pnum, long *lastnorth,
			    long *lasteast, long *lastsouth, long *lastwest);


extern void Log_7_ginst(log_action *act);


#endif /* LOGHIER_H */

/* End. */
