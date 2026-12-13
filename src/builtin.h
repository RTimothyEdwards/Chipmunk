#ifndef BUILTIN_H
#define BUILTIN_H


#include "logdef.h"
#include <p2c/mylib.h>
#include <p2c/newasm.h>
#include <p2c/newkbd.h>
#include <p2c/newci.h>
#include <p2c/sysdevs.h>


extern void Log_0_proc(log_action *act);
extern void Log_1_proc(log_action *act);
/* the OLDTIME gate; TIME gates use Log_7_time() */
extern void Log_2_proc(log_action *act);
extern void Log_7_proc(log_action *act);

extern void Log_17_proc(log_action *act);


extern void Log_7_time(log_action *act);


#endif /* BUILTIN_H */

/* End. */
