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


/*  This module does solutions of simultaneous equations of a finite order


    Procedure Solve;

    To solve the equations: (A ->constant,  X->variable)

        A1,1*x1  + A1,2*x2 .... A1,n*xn  =  A1,n+1
        A2,1*x1  + A2,2*x2 .... A2,n*xn  =  A2,n+1
                         .
                         .
                         .
        An,1*x1  + An,2*x2 .... An,n*xn  =  An,n+1


    Give this routine the N*(N+1) Array

        A1,1   A1,2  ....  A1,n  A1,n+1
        A2,1   A2,2  ....  A2,n  A2,n+1

                         .
                         .
                         .

        An,1   An,2 ....   An,n  An,n+1


     The routine will return : Error=True      If unsolvable equation

            If Not(Error), It will return in the matrix:

                              Col N+1

                               X1
                               X2
                               .
                               .
                               .
                               Xn    */


#include "psys/p2c.h"


#include "nsolver.h"


/* A diagonal element is used as the pivot unless another element of its
   column is larger by this factor */
#define PIVOT_FACTOR 10

/* Columns with nonzero elements, in the row that is being used */
static short nzcol[AnaColbound + 1];
static long nzcount;


/*
 *---------------------------------------------------------------------
 * Findpivot --
 *
 *	Put a row with a large element in column Col at row Col, by exchange
 *	with one of the rows below it.  The diagonal element is used if it is
 *	not much smaller than the others, as this keeps more zeros.  Returns
 *	false if all elements are zero, so that there is no solution.
 *---------------------------------------------------------------------
 */

static boolean
Findpivot(AnaMatRec *mat, long Col)
{
    long I, K, Best;
    double Greatest, Temp;
    boolean BTemp;

    Best = Col;
    Greatest = 0.0;
    for (I = Col; I <= AnaSysRow; I++)
    {
	if (mat->MatNZ[I][Col] && fabs(mat->Mat[I][Col]) > Greatest)
	{
	    Greatest = fabs(mat->Mat[I][Col]);
	    Best = I;
	}
    }
    if (!(Greatest >= AnaEqn_Epsilon))
	return false;
    if (Best == Col || (mat->MatNZ[Col][Col] &&
			fabs(mat->Mat[Col][Col]) * PIVOT_FACTOR >= Greatest))
	return true;
    for (K = Col; K <= AnaSysCol; K++)
    {
	Temp = mat->Mat[Col][K];
	mat->Mat[Col][K] = mat->Mat[Best][K];
	mat->Mat[Best][K] = Temp;
	BTemp = mat->MatNZ[Col][K];
	mat->MatNZ[Col][K] = mat->MatNZ[Best][K];
	mat->MatNZ[Best][K] = BTemp;
    }
    return true;
}


/*
 *---------------------------------------------------------------------
 * Eliminate --
 *
 *	Make the elements of column Col zero in all rows below row Col, by
 *	subtracting row Col from them as many times as needed.  Because the
 *	element in row Col is a large one, this is never many times, and the
 *	numbers do not grow.  (Scaling the rows so that all these elements
 *	are 1, as was done before, makes very large numbers out of very small
 *	ones, after which nothing is left of the solution.)
 *---------------------------------------------------------------------
 */

static void
Eliminate(AnaMatRec *mat, long Col)
{
    long I, J, K;
    double Factor;

    nzcount = 0;
    for (K = Col + 1; K <= AnaSysCol; K++)
    {
	if (mat->MatNZ[Col][K])
	    nzcol[nzcount++] = K;
    }
    for (I = Col + 1; I <= AnaSysRow; I++)
    {
	if (mat->MatNZ[I][Col])
	{
	    Factor = mat->Mat[I][Col] / mat->Mat[Col][Col];
	    for (J = 0; J < nzcount; J++)
	    {
		K = nzcol[J]; /* elements that are not "NZ" contain zero */
		mat->Mat[I][K] -= Factor * mat->Mat[Col][K];
		mat->MatNZ[I][K] = true;
	    }
	    mat->Mat[I][Col] = 0.0;
	    mat->MatNZ[I][Col] = false;
	}
    }
}


/*
 *---------------------------------------------------------------------
 * Substitute --
 *
 *	Calculate the solution from the last one to the first, when all
 *	elements below the diagonal are zero, and put it in the last column.
 *---------------------------------------------------------------------
 */

static void
Substitute(AnaMatRec *mat)
{
    long I, K;
    double Sum;

    for (I = AnaSysRow; I >= 1; I--)
    {
	Sum = mat->Mat[I][AnaSysCol];
	for (K = I + 1; K <= AnaSysRow; K++)
	{
	    if (mat->MatNZ[I][K])
		Sum -= mat->Mat[I][K] * mat->Mat[K][AnaSysCol];
	}
	mat->Mat[I][AnaSysCol] = Sum / mat->Mat[I][I];
	mat->MatNZ[I][AnaSysCol] = true;
    }
}


/*
 *---------------------------------------------------------------------
 * Finite --
 *
 * Check that all coefficients of the system of equations are finite.  A
 * device model evaluated far from a solution can overflow and produce an
 * infinity or a NaN.  Treated as an ordinary number, a NaN passes every
 * "out of range" test, and the simulation never recovers from it; Pascal
 * raised an error instead.
 *---------------------------------------------------------------------
 */

static boolean
Finite(AnaMatRec *mat)
{
    long I, J;

    for (I = 1; I <= AnaSysRow; I++)
    {
	for (J = 1; J <= AnaSysCol; J++)
	{
	    if (mat->MatNZ[I][J] && !isfinite(mat->Mat[I][J]))
		return false;
	}
    }
    return true;
}

/*
 *---------------------------------------------------------------------
 * Solve --
 *
 *	Solve the system of equations by Gaussian elimination.  When the time
 *	for this call is over it returns, and goes on at the next call.
 *---------------------------------------------------------------------
 */

void
Solve(void)
{
    AnaMatRec *mat;

    mat = AnaSystem;
    if (AnaEpoch != AnaE_Solve || AnaQuit())
	return;
    if (AnaS_Section == AnaS_Start)
    {
	AnaError = !Finite(mat);
	AnaLastJ = 1;
	AnaS_Section = AnaS_Eliminate;
    }
    while (AnaS_Section == AnaS_Eliminate)
    {
	if (AnaError || AnaLastJ > AnaSysRow)
	    AnaS_Section = AnaS_Finish;
	else if (AnaQuit())
	    return;
	else if (Findpivot(mat, AnaLastJ))
	    Eliminate(mat, AnaLastJ++);
	else
	    AnaError = true;
    }
    if (AnaError)
	AnaEpoch = AnaE_Adapt;
    else
    {
	Substitute(mat);
	AnaEpoch = AnaE_Calculate;
    }
}


/* End. */
