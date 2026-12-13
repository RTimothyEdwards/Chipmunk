#ifndef INTER_H
#define INTER_H


#include "logdef.h"
#include <p2c/newkbd.h>
#include <p2c/sysglobals.h>
#include <p2c/newasm.h>
#include <p2c/mylib.h>


#include "main.h"
#include "globals.h"
#include "nsolver.h"
#include <p2c/newci.h>


/*$If Float$
$float_hdw on$
$End$*/
/*$If Debugflag$
$Debug$
$End$*/


extern void Log_32_proc(log_action *act);


extern void Log_33_proc(log_action *act);


#endif /*INTER_H*/

/* End. */
