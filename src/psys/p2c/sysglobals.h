#ifndef SYSGLOBALS_H
#define SYSGLOBALS_H


#define fidleng 120


typedef enum
{
    untypedfile,
    badfile,
    codefile,
    textfile,
    asciifile,
    datafile,
    sysfile,
    fkind7,
    fkind8,
    fkind9,
    fkind10,
    fkind11,
    fkind12,
    fkind13,
    fkind14,
    lastfkind
} filekind;

typedef char window[];


typedef struct daterec
{
    char year;
    unsigned int day : 5;
    unsigned int month : 4;
} daterec;

typedef struct timerec
{
    unsigned int hour : 5;
    unsigned int minute : 6;
    unsigned int centisecond : 13;
} timerec;


extern char (*suffixtable)[6];
extern struct sysflag_rec
{
    unsigned int reserved1 : 1;
    unsigned int reserved2 : 1;
    unsigned int nointhpib : 1;
    unsigned int crtconfigreg : 1;
    unsigned int nokeyboard : 1;
    unsigned int highlightsxorbiggraphics : 1;
    unsigned int biggraphics : 1;
    unsigned int alpha50 : 1;
} sysflag;
extern struct sysflag2_rec
{
    char pad7to1;
    unsigned int prompresent : 1;
} sysflag2;


#endif /* SYSGLOBALS_H */

/* End. */
