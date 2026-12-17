/*
 * proctable.c --
 *
 *	The procedures of diglog that are called by name.
 *
 *	The names are in the gate files (a gate with the statement
 *	"CALL LOGSIM_LOG_16_CLOCK", for instance) and in the configuration
 *	files ("tool logspc ...").  findprocedure() looks them up here.
 *
 *	A new gate with a procedure of its own needs a line in this table.
 *	loged has a shorter table, in loged.c.
 */

#include "psys/p2c.h"

#include "xsupport.h"

#include "atod.h"
#include "builtin.h"
#include "diggates.h"
#include "hier.h"
#include "lplot.h"
#include "sim.h"
#include "simhier.h"
#include "spice.h"
#include "analog/capfloat.h"
#include "analog/devtechn.h"
#include "analog/devtechp.h"
#include "analog/diode1.h"
#include "analog/dtoa.h"
#include "analog/ganglion.h"
#include "analog/hres.h"
#include "analog/idiff.h"
#include "analog/indfloat.h"
#include "analog/inter.h"
#include "analog/iscope.h"
#include "analog/iswitch1.h"
#include "analog/iswitch2.h"
#include "analog/mmeter.h"
#include "analog/moscap.h"
#include "analog/nfet4.h"
#include "analog/nfet5.h"
#include "analog/nfet7f.h"
#include "analog/nfet7t.h"
#include "analog/npn1.h"
#include "analog/npn2.h"
#include "analog/nspc1.h"
#include "analog/numbers.h"
#include "analog/pfet4.h"
#include "analog/pfet5.h"
#include "analog/pfet6.h"
#include "analog/pfet7f.h"
#include "analog/pfet7t.h"
#include "analog/physical.h"
#include "analog/pnp1.h"
#include "analog/pnp2.h"
#include "analog/pspc1.h"
#include "analog/pwl.h"
#include "analog/resfloat.h"
#include "analog/rtd.h"
#include "analog/runspec.h"
#include "analog/stairs.h"
#include "analog/tc.h"
#include "analog/thermal.h"
#include "analog/vdiff.h"
#include "analog/vswitch.h"

const struct ext_proc ext_proc_table[] = {
    /* Simulators and other tools; the name is made from "LOG_%s_PROC" */
    PROCEDURE(Log_0_proc),
    PROCEDURE(Log_16_proc),
    PROCEDURE(Log_17_proc),
    PROCEDURE(Log_1_proc),
    PROCEDURE(Log_2_proc),
    PROCEDURE(Log_32_proc),
    PROCEDURE(Log_33_proc),
    PROCEDURE(Log_7_proc),
    PROCEDURE(Log_logspc_proc),
    PROCEDURE(Log_lplot_proc),

    /* Digital gates */
    PROCEDURE(Log_16_7seg),
    PROCEDURE(Log_16_atod),
    PROCEDURE(Log_16_break),
    PROCEDURE(Log_16_clock),
    PROCEDURE(Log_16_digh),
    PROCEDURE(Log_16_inst),
    PROCEDURE(Log_16_keypad),
    PROCEDURE(Log_16_ledgate),
    PROCEDURE(Log_16_ledgate2),
    PROCEDURE(Log_16_pulse),
    PROCEDURE(Log_16_scope),
    PROCEDURE(Log_16_switch),
    PROCEDURE(Log_dig_inst),
    PROCEDURE(Log_mygates_ascdisp),
    PROCEDURE(Log_mygates_asckbd),
    PROCEDURE(Log_mygates_sram8k),

    /* Other gates */
    PROCEDURE(Log_7_ginst),
    PROCEDURE(Log_7_time),

    /* Analog gates and the gates that set their parameters */
    PROCEDURE(Log_capfloat_initlib_32),
    PROCEDURE(Log_DEVTECHN_initlib_32),
    PROCEDURE(Log_DEVTECHP_initlib_32),
    PROCEDURE(Log_dtoa_initlib_32),
    PROCEDURE(Log_Diode1_INITLIB_32),
    PROCEDURE(Log_fwr_initlib_32),
    PROCEDURE(Log_ganglion_initlib_32),
    PROCEDURE(Log_hres_initlib_32),
    PROCEDURE(Log_hwr_initlib_32),
    PROCEDURE(Log_idiff_initlib_32),
    PROCEDURE(Log_indfloat_initlib_32),
    PROCEDURE(Log_iscope_initlib_32),
    PROCEDURE(Log_iswitch1_initlib_32),
    PROCEDURE(Log_iswitch2_initlib_32),
    PROCEDURE(Log_mmeter_initlib_32),
    PROCEDURE(Log_moscap_initlib_32),
    PROCEDURE(Log_nfet4_initlib_32),
    PROCEDURE(Log_NFET5_INITLIB_32),
    PROCEDURE(Log_NFET7F_INITLIB_32),
    PROCEDURE(Log_NFET7T_INITLIB_32),
    PROCEDURE(Log_NPN1_INITLIB_32),
    PROCEDURE(Log_NPN2_INITLIB_32),
    PROCEDURE(Log_NSPC1_INITLIB_32),
    PROCEDURE(Log_numbers_initlib_32),
    PROCEDURE(Log_opamp_initlib_32),
    PROCEDURE(Log_pfet4_initlib_32),
    PROCEDURE(Log_PFET5_INITLIB_32),
    PROCEDURE(Log_PFET6_INITLIB_32),
    PROCEDURE(Log_PFET7F_INITLIB_32),
    PROCEDURE(Log_PFET7T_INITLIB_32),
    PROCEDURE(Log_PHYSICAL_initlib_32),
    PROCEDURE(Log_PNP1_INITLIB_32),
    PROCEDURE(Log_PNP2_INITLIB_32),
    PROCEDURE(Log_PSPC1_INITLIB_32),
    PROCEDURE(Log_PWL_INITLIB_32),
    PROCEDURE(Log_resfloat_initlib_32),
    PROCEDURE(Log_rtd_initlib_32),
    PROCEDURE(Log_RUNSPEC_initlib_32),
    PROCEDURE(Log_stairs_initlib_32),
    PROCEDURE(Log_THERMAL_initlib_32),
    PROCEDURE(Log_vdiff_initlib_32),
    PROCEDURE(Log_vswitch_initlib_32),
    PROCEDURE(Log_wramp_initlib_32),

    { NULL, NULL }
};
