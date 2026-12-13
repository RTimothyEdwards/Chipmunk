#ifndef NUMEX_H
#define NUMEX_H


#include <p2c/newasm.h>
#include <p2c/math.h>


#define ne_maxargs 255

#define ne_badvalue 1.2345678e277 /*not likely to occur in nature*/

#define ne_badescape (-50)


typedef enum
{
    ne_notype,
    ne_integer,
    ne_real,
    ne_string,
    ne_boolean
} ne_datatype;

typedef enum
{
    ne_error,
    ne_ic,
    ne_rc,
    ne_sc,
    ne_ip,
    ne_rp,
    ne_sp,
    ne_if,
    ne_rf,
    ne_sf,
    ne_iarg,
    ne_rarg,
    ne_sarg,
    ne_iadd,
    ne_isub,
    ne_imul,
    ne_idiv,
    ne_ineg,
    ne_radd,
    ne_rsub,
    ne_rmul,
    ne_rdiv,
    ne_rneg,
    ne_rpow,
    ne_sadd,
    ne_itor,
    ne_imod,
    ne_rbool,
    ne_sbool,
    ne_ieq,
    ne_ine,
    ne_ilt,
    ne_ile,
    ne_igt,
    ne_ige,
    ne_req,
    ne_rne,
    ne_rlt,
    ne_rle,
    ne_rgt,
    ne_rge,
    ne_seq,
    ne_sne,
    ne_slt,
    ne_sle,
    ne_sgt,
    ne_sge,
    ne_not,
    ne_and,
    ne_or,
    ne_xor,
    ne_lsh,
    ne_rsh,
    ne_lnot,
    ne_ior,
    ne_ror,
    ne_sor,
    ne_iand,
    ne_rand,
    ne_sand,
    ne_icond,
    ne_rcond,
    ne_scond,
    ne_round,
    ne_trunc,
    ne_ln,
    ne_exp,
    ne_iabs,
    ne_rabs,
    ne_sqrt,
    ne_sin,
    ne_cos,
    ne_tan,
    ne_arctan,
    ne_rxp,
    ne_rxor
} ne_opkind;


typedef enum
{
    ne_noerror,
    ne_syntax,
    ne_overflow,
    ne_underflow,
    ne_divzero,
    ne_strlong,
    ne_badtypes,
    ne_undef,
    ne_badval
} ne_errorkind;


typedef struct ne_functionrec
{
    uchar nargs, minargs, maxargs;
    unsigned int is_static : 1;
    unsigned int subnex : 1;
    union
    {
	na_quadword qw;
	struct ne_nexrec **nexp;
	struct
	{
	    _PROCEDURE ipr;
	    unsigned int arg1 : 3;
	    unsigned int arg2 : 3;
	    unsigned int arg3 : 3;
	    unsigned int arg4 : 3;
	};
	_PROCEDURE rpr;
	_PROCEDURE spr;
	struct
	{
	    na_quadword qw2;
	    ne_datatype ptypes[ne_maxargs];
	};
    };
} ne_functionrec;

typedef struct ne_nexrec *ne_nexptrarray[ne_maxargs];


typedef struct ne_nexrec
{
    uchar nargs;
    unsigned int op : 7;
    union
    {
	na_quadword qw;
	unsigned int err : 4;
	long i;
	double r;
	char *s;
	struct
	{
	    long *ip;
	    na_strlist *ips;
	    struct ne_nexrec *p1, *p2, *p3, *p4;
	};
	struct
	{
	    double *rp;
	    na_strlist *rps;
	};
	struct
	{
	    char **sp;
	    na_strlist *sps;
	};
	struct
	{
	    ne_functionrec *fp;
	    na_strlist *fps;
	};
	struct
	{
	    struct ne_nexrec **ep;
	    /* ! */
	    na_strlist *eps;
	};
	struct
	{
	    na_quadword qw2;
	    ne_nexptrarray pvals;
	};
    };
} ne_nexrec;


typedef struct ne_desc
{
    na_strlist *symtab;
    unsigned int casesens : 1;
    unsigned int builtin : 1;
    unsigned int scaled : 1;
    unsigned int doubleeq : 1;
    unsigned int isfunc : 1;
    unsigned int error : 4;
    char units[6];
    long startident[9], ident[9]; /*must not contain #0*/
    _PROCEDURE symproc;
    na_long dummy1, dummy2;
} ne_desc;


#define ne_kind_intconst 'A' /* for symbol table entries */
#define ne_kind_intvalue 'B'
#define ne_kind_intptr 'C'
#define ne_kind_intfunc 'D'
#define ne_kind_realconst 'E'
#define ne_kind_srealconst 'F'
#define ne_kind_realptr 'G'
#define ne_kind_realfunc 'H'
#define ne_kind_strconst 'I'
#define ne_kind_strvalue 'J'
#define ne_kind_strptr 'K'
#define ne_kind_strfunc 'L'
#define ne_kind_intarg 'M'
#define ne_kind_realarg 'N'
#define ne_kind_strarg 'O'
#define ne_kind_realxptr 'P'
#define ne_kind_nex 'Z'


extern na_quadword *ne_argarray;


extern void ne_init(ne_desc *desc);
extern void ne_compile(char *ex, ne_nexrec **nex, ne_desc *desc);
/*
   procedure ne_intcompile(anyvar ex : na_chararray; var endp : integer;
                           var nex : ne_nexptr; var desc : ne_desc);
*/
extern void ne_intcompile(char *ex, long *endp, ne_nexrec **nex, ne_desc *desc);
extern void ne_uncompile(ne_nexrec *nex, char *ex, ne_desc *desc);
extern void ne_copy(ne_nexrec *nex, ne_nexrec **newnex);
extern void ne_dispose(ne_nexrec **nex);
extern void ne_constantlist(ne_nexrec **nex, ne_desc *desc, na_strlist *which);
extern ne_nexrec *ne_makeerror(ne_errorkind err);
extern ne_nexrec *ne_typecast(ne_nexrec *nex, ne_datatype typ);
extern double ne_revaluate(ne_nexrec *nex, ne_desc *desc);
extern double ne_revalexpr(char *ex, ne_desc *desc);

extern void ne_makerealvar(na_strlist *sym, double *r);
extern void ne_disposesym(na_strlist *sym);

extern void ne_disposesymtab(na_strlist **symtab);
extern boolean ne_condeval(ne_nexrec *nex);
extern long ne_ieval(ne_nexrec *nex);
extern double ne_reval(ne_nexrec *nex);

extern char *ne_seval(char *Result, ne_nexrec *nex);


#endif /* NUMEX_H */

/* End. */
