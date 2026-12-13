#ifndef TC_H
#define TC_H


#include "logdef.h"
#include "nsolver.h"
#include "globals.h"
#include <p2c/mylib.h>
#include <p2c/newasm.h>
#include <p2c/sysglobals.h>
#include <p2c/newci.h>


/*$If Float$
  $float_hdw on$
  $End$*/
/*$If Debugflag$
  $Debug$
  $End$*/


extern void Log_opamp_initlib_32(Analog_32_action *act);
extern void Log_wramp_initlib_32(Analog_32_action *act);
extern void Log_hwr_initlib_32(Analog_32_action *act);

extern void Log_fwr_initlib_32(Analog_32_action *act);


#endif /*TC_H*/

/* End. */
