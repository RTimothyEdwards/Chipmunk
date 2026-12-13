#ifndef MISC_H
#define MISC_H


#include <p2c/sysglobals.h>


#define misc_nullchar '\0'
#define misc_homechar '\001'
#define misc_bellchar '\007'
#define misc_leftchar '\b'
#define misc_cteol '\t'
#define misc_downchar '\n'
#define misc_cteos '\013'
#define misc_clearscr '\f'
#define misc_eol '\015'
#define misc_escchar '\033'
#define misc_rightchar '\034'
#define misc_upchar '\037'


extern char *tilde_expand(char *s);
extern char *user_name(void);


#endif /* MISC_H */

/* End. */
