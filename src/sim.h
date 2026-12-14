#ifndef LOGSIM_H
#define LOGSIM_H


#include "logdef.h"


#include "logdig.h"
#include "simasm.h"


#include "simed.h"
#include "psys/rnd.h"
#include "psys/newkbd.h"
#include "psys/newasm.h"
#include "psys/newci.h"
#include "psys/newcrt.h"
#include "psys/mylib.h"


extern void Log_16_proc(log_action *lact);
extern void Log_16_7seg(log_dig_action *act);
extern void Log_16_break(log_dig_action *act);
extern void Log_16_clock(log_dig_action *act);
extern void Log_16_keypad(log_dig_action *act);
extern void Log_16_ledgate(log_dig_action *act);
extern void Log_16_ledgate2(log_dig_action *act);
extern void Log_16_pulse(log_dig_action *act);
extern void Log_16_scope(log_dig_action *act);

extern void Log_16_switch(log_dig_action *act);


extern void log_dig_noprog(log_dig_action *act);


#endif /* LOGSIM_H */

/* End. */
