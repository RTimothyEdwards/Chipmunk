#ifndef LOGSIM_H
#define LOGSIM_H


#include "logdef.h"


#include "logdig.h"
#include "simasm.h"


#include "simed.h"
#include <p2c/rnd.h>
#include <p2c/newkbd.h>
#include <p2c/newasm.h>
#include <p2c/newci.h>
#include <p2c/newcrt.h>
#include <p2c/mylib.h>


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
