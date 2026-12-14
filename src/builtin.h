#ifndef BUILTIN_H
#define BUILTIN_H


#include "logdef.h"
#include "psys/mylib.h"
#include "psys/newasm.h"
#include "psys/newkbd.h"
#include "psys/newci.h"
#include "psys/sysdevs.h"


extern void Log_0_proc(log_action *act);
extern void Log_1_proc(log_action *act);
/* the OLDTIME gate; TIME gates use Log_7_time() */
extern void Log_2_proc(log_action *act);
extern void Log_7_proc(log_action *act);

extern void Log_17_proc(log_action *act);


extern void Log_7_time(log_action *act);


#endif /* BUILTIN_H */

/* End. */
