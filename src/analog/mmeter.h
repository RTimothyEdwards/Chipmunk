#ifndef MMETER_H
#define MMETER_H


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


extern void Log_mmeter_initlib_32(Analog_32_action *act);


#endif /*MMETER_H*/

/* End. */
