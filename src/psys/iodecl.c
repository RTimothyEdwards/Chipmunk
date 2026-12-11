
#include <stdio.h>
#include <p2c/p2c.h>
#include <p2c/iodecl.h>

/* Global variables declared in iodecl.h */
io_funny_proc dma_ch_0;
uchar dma_isc_0;
io_funny_proc dma_ch_1;
uchar dma_isc_1;
isrib dma_isrib0, dma_isrib1;
boolean dma_here;
char io_work_char;
long ioe_result, ioe_isc;
isc_table_type isc_table[P_iomaxisc - P_iominisc + 1];
char io_revid[97];
_PROCEDURE io_error_link;
