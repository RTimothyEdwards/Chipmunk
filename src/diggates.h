#ifndef DIGGATES_H
#define DIGGATES_H


#include "logdef.h"


#include "logdig.h"
#include <p2c/newasm.h>
#include <p2c/newci.h>
#include <p2c/mylib.h>


extern void Log_mygates_sram8k(log_dig_action *act);
extern void Log_mygates_ascdisp(log_dig_action *act);


extern void Log_mygates_asckbd(log_dig_action *act);


#endif /*DIGGATES_H*/

/* End. */
