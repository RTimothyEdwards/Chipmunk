#ifndef REGEX_H
#define REGEX_H


#include <p2c/newasm.h>


#define re_defchars "\\[]^-*?+$.|~(){}:=<>"
#define re_shellchars "\\[]^-    ?       *  "


extern void re_compile(char *ex, char *rex, char *chars);
extern void re_cicompile(char *ex, char *rex, char *chars);
extern void re_search(char *s, char *rex, long *pos, long *last, long dir);
extern boolean re_compare(char *s, char *rex);
extern void re_replace(char *s, char *rex, char *rpl, long *pos, long *last);


#endif /* REGEX_H */

/* End. */
