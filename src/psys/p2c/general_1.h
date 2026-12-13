#ifndef GENERAL_1_H
#define GENERAL_1_H


extern void P_ioinitialize(void);
extern void P_iouninitialize(void);
extern void P_ioreset(int select_code);
extern void P_readchar(int select_code, char *value);
extern void P_writechar(int select_code, int value);
extern void P_readword(int select_code, long *num);
extern void P_writeword(int select_code, long value);
extern void set_timeout(int select_code, double time);


#endif /* GENERAL_1_H */

/* End. */
