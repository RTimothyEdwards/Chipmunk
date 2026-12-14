#ifndef SIMASM_H
#define SIMASM_H


#include "logdef.h"


#include "logdig.h"
#include "psys/newasm.h"


typedef struct nodeinfo
{
    log_dig_value v, v0, v00, defv, truev;
} nodeinfo;

typedef struct kindinfo
{
    na_long info;
    boolean hasproc, instance;
    short numppins, numpvars;
    void (*kindproc)(log_dig_action *act);
    log_krec *knext;
} kindinfo;

typedef struct gateinfo
{
    log_nrec **ppins;
    char *pvars;
} gateinfo;


extern log_tool *logsima_tool_dig;
extern log_dig_action logsima_action;


extern void logsima_init(void);
extern void executegates(boolean *active, log_grec *g);
extern void executeprog(uchar *pr, log_nrec **pins, gateinfo *ginfo,
			unsigned long *vars);
extern void clearnodes(log_nrec *n);
extern void copynodes(log_nrec *n, boolean *stable);
extern void callgate(log_dig_actionkinds action);


#endif /* SIMASM_H */

/* End. */
