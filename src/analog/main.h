#ifndef MAIN_H
#define MAIN_H


#include "nsolver.h"
#include <p2c/newci.h>
#include <p2c/newcrt.h>
#include "globals.h"
#include "logdef.h"
#include <p2c/newasm.h>
#include <p2c/mylib.h>


/*$If Float$
$float_hdw on$
$End$*/
/*$If Debugflag$
$Debug$
$End$*/


extern void Analog_Cleanup(void);
extern void Analog_GlobalCommand(boolean *Found, boolean *Accepted);
extern void Analog_InitVar(void);
extern void Analog_Newkind(log_krec *newkindptr);
extern void Analog_Probemode(void);
extern void Analog_Refresh(void);
extern void Analog_Reset(void);
extern void Analog_Setup(void);
extern void Analog_Simulate(void);
extern void Analog_Status(void);
extern void Analog_Systeminit(void);
extern void Analog_TechnologyCnf(void);

extern void Analog_Tstep(void);


#endif /*MAIN_H*/

/* End. */
