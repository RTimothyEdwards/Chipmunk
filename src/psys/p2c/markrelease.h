#ifndef MARKRELEASE_H
#define MARKRELEASE_H


struct record;

extern void mark(struct record **state);
extern void release(struct record **state);
extern char *fakemalloc(long size);

#define malloc(x) fakemalloc(x)


#endif
