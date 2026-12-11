#define ASM_G

#include <stdio.h>
#include <p2c/p2c.h>
#include <p2c/asm.h>

/*
 *---------------------------------------------------------------------
 * asm_newbytes --
 *---------------------------------------------------------------------
 */

void
asm_newbytes(p, n)
    void **p;
    long n;
{
    *p = malloc(n);
}
