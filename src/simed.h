#ifndef LOGSIMED_H
#define LOGSIMED_H


#include "logdef.h"


#include "logdig.h"
#include <p2c/newkbd.h>
#include <p2c/newasm.h>
#include <p2c/newci.h>
#include <p2c/newcrt.h>


/* Instructions of a compiled gate definition; the full list is in simed.c */
#define OP_STOP 0                          /* end of the program */
#define OP_END 2                           /* END */
#define OP_ELSE 15                         /* ELSE */
#define isif(op) ((op) >= 3 && (op) <= 14) /* IF, IFNONE, IFZERO, ... */

extern void edit_dig(uchar **proc, long *proclen, char *name);
extern void dump_dig(uchar **proc, na_strlist **sl, boolean indenting);

extern void read_dig(uchar **proc, long *proclen, na_strlist *sl);
extern char *dasm_dig(uchar *proc, long *pc);
extern long indent_dig(uchar *proc, long pc);
extern long length_dig(uchar *proc, long pc);


extern long assem_dig(char *buf, uchar *proc, long *pc);


#endif /* LOGSIMED_H */

/* End. */
