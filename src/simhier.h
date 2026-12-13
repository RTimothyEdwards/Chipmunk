#ifndef SIMHIER_H
#define SIMHIER_H


#include "logdef.h"
#include <p2c/misc.h>
#include "hier.h"


#include "logdig.h"
#include "simasm.h"


#include "simed.h"
#include <p2c/newasm.h>
#include <p2c/newci.h>
#include <p2c/mylib.h>
#include <p2c/math.h>


extern void Log_16_inst(log_dig_action *act);
extern void Log_dig_inst(log_dig_action *act);


extern void Log_16_digh(log_dig_action *act);


#endif /*SIMHIER_H*/

/* End. */
