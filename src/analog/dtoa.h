#ifndef DTOA_H
#define DTOA_H


#include "logdef.h"
#include "globals.h"


extern void Log_dtoa_initlib_32(Analog_action *act);
extern boolean Dtoa_Changed(log_grec *inst);
extern void Dtoa_Sample(log_grec *inst);


#endif /*DTOA_H*/

/* End. */
