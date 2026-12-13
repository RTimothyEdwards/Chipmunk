#ifndef HPIB_2_H
#define HPIB_2_H


/* by      Tim Mikkelsen */
/*           date    07/17/81 */
/*           update  03/09/83 */
/*            */
/*           purpose This module contains the LEVEL  */
/*                   2 HPIB GROUP procedures.    */
/*                  */
/*         */


extern void abort_hpib(int select_code);
extern void P_clear(long device);
extern void P_listen(int select_code, int address);
extern void P_local(long device);
extern void local_lockout(int select_code);
extern void pass_control(long device);
extern void ppoll_configure(long device, long mask);
extern void ppoll_unconfigure(long device);
extern void P_remote(long device);
extern void P_secondary(int select_code, int address);
extern void P_talk(int select_code, int address);
extern void P_trigger(long device);
extern void P_unlisten(int select_code);
extern void P_untalk(int select_code);


#endif /* HPIB_2_H */

/* End. */
