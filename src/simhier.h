#ifndef SIMHIER_H
#define SIMHIER_H


#include "logdef.h"
#include "psys/misc.h"
#include "hier.h"


#include "logdig.h"
#include "simasm.h"


#include "simed.h"
#include "psys/newasm.h"
#include "psys/newci.h"
#include "psys/mylib.h"
#include "psys/mathlib.h"


extern void Log_16_inst(log_dig_action *act);
extern void Log_dig_inst(log_dig_action *act);


extern void Log_16_digh(log_dig_action *act);


#endif /*SIMHIER_H*/

/* End. */
