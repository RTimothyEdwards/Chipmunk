#ifndef GENERAL_2_H
#define GENERAL_2_H


extern void P_readnumber(long device, double *num);
extern void P_writenumber(long device, double value);
extern void P_readstring(long device, char *str);
extern void readstring_until(int term, long device, char *str);
extern void P_writestring(long device, char *str);
extern void P_readnumberln(long device, double *num);
extern void P_writenumberln(long device, double value);
extern void P_readuntil(int term, long device);
extern void P_skipfor(long count, long device);


#endif /* GENERAL_2_H */

/* End. */
