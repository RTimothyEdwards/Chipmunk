#ifndef SYSDEVS_H
#define SYSDEVS_H


#include "sysglobals.h"


extern short XPOS, YPOS;


extern void BEEPER(int FREQUENCY, int DURATION);


extern long sysclock(void);

extern void sysdate(daterec *thedate);
extern void systime(timerec *thetime);


#endif /* SYSDEVS_H */

/* End. */
