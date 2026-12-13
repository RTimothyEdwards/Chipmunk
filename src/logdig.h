#ifndef LOGDIG_H
#define LOGDIG_H


#include "logdef.h"
#include <p2c/sysglobals.h>


/*
 * Every gate has the number of the simulator that it belongs to: 16 is the
 * digital simulator ("dig" in the names of functions and types) and 32 is
 * the analog simulator ("ana").  Functions which are found by name, from a
 * gate file or from the number, still contain the number: Log_16_switch(),
 * Log_32_proc(), Log_vdiff_initlib_32().
 */
#define log_dig_simtype 16


typedef enum
{
    log_none,
    log_zero,
    log_one
} log_dig_value;
typedef short log_dig_viarr[(long)log_one - (long)log_none + 1];
typedef log_dig_value log_dig_ivarr[4];
typedef boolean log_dig_vbarr[(long)log_one - (long)log_none + 1];
typedef log_dig_value log_dig_bvarr[2 - false];

typedef struct log_dig_kindinfo
{
    na_long info;
    char internally_defined_stuff;
} log_dig_kindinfo;

typedef enum
{
    act_dig_new,
    act_dig_dispose,
    act_dig_copy,
    act_dig_read,
    act_dig_write,
    act_dig_sim,
    act_dig_draw,
    act_dig_erase,
    act_dig_touch,
    act_dig_configgate,
    act_dig_configchgate,
    act_dig_configrelgate,
    act_dig_connect,
    act_dig_disconnect,
    act_dig_reset,
    act_dig_refnodes,
    act_dig_gengate,
    act_dig_newkind,
    act_dig_disposekind,
    act_dig_genkind,
    act_dig_cnf,
    act_dig_immed,
    act_dig_func
} log_dig_actionkinds;

typedef struct log_dig_action
{
    log_dig_actionkinds action;
    log_action *lact;
    void (*hook_input)(log_action *lact, log_nrec *n, log_dig_value *v);
    void (*hook_output)(log_action *lact, log_nrec *n, log_dig_value v);
    void (*hook_ocoutput)(log_action *lact, log_nrec *n, log_dig_value v);
    void (*hook_led)(log_action *lact, short x, short y, log_dig_value v);
    void (*hook_eraled)(log_action *lact, short x, short y);
    void (*hook_plotled)(log_action *lact, short x, short y, log_dig_value v);
} log_dig_action;

extern const log_dig_viarr log_dig_vi;
extern const log_dig_ivarr log_dig_iv;
extern const log_dig_vbarr log_dig_vb;
extern const log_dig_bvarr log_dig_bv;


#endif /* LOGDIG_H */

/* End. */
