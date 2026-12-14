#ifndef TC_H
#define TC_H


#include "logdef.h"
#include "nsolver.h"
#include "globals.h"
#include "psys/mylib.h"
#include "psys/newasm.h"
#include "psys/sysglobals.h"
#include "psys/newci.h"


extern void Log_opamp_initlib_32(Analog_action *act);
extern void Log_wramp_initlib_32(Analog_action *act);
extern void Log_hwr_initlib_32(Analog_action *act);

extern void Log_fwr_initlib_32(Analog_action *act);


#endif /*TC_H*/

/* End. */
