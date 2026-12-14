/* "LOG", the circuit editing and simulation system,
   "DigLOG", the digital simulator for LOG.
   Copyright (C) 1985, 1990 David Gillespie.
   Author's address: daveg@csvax.caltech.edu; 256-80 Caltech/Pasadena CA 91125.

   "AnaLOG", the analog simulator for LOG.
   Copyright (C) 1985, 1990 John Lazzaro.
   Author's address: lazzaro@csvax.caltech.edu; 256-80 Caltech.

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation (any version).

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; see the file COPYING.  If not, write to
the Free Software Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA. */


/*

      LOG 4.1   Digital logic simulation routines (external interface)

      David Gillespie  7/13/85

      The following module is subject to change at any time.
*/


#include "psys/p2c.h"


#include "logdig.h"


const log_dig_viarr log_dig_vi = { 0, 1, 3 };

const log_dig_ivarr log_dig_iv = { log_none, log_zero, log_one, log_one };

const log_dig_vbarr log_dig_vb = { false, false, true };

const log_dig_bvarr log_dig_bv = { log_zero, log_one };


/* All the real stuff is in LOGSIM and LOGSIMA */


/* End. */
