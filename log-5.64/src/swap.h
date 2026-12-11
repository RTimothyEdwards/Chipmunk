#ifndef SWAP_H
#define SWAP_H

/* Byte-order helpers for reading/writing gate (.gate) files, which store
   16- and 32-bit big-endian integers. */

extern short shortsw(short sh);
extern short getshortsw(char *c);
extern long  getintsw(char *c);
extern long  intsw(long ii);
extern short reverse(short s);

#endif /* SWAP_H */
