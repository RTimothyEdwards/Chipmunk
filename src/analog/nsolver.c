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

/* Output from p2c, the Pascal-to-C translator */
/* From input file "nsolver.text" */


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


#include <p2c/p2c.h>


#include "nsolver.h"


/* Given A matrix M, with row and column indices Sysrow and Syscol,
  the routine finds the row (>=col) which has the largest absolute value
  in the col column.  It then exchanges this row with this current col
  row.

If no row >= col has a non-zero col value, then the system is
  insolvable and Abort:=True.*/

/*
 *---------------------------------------------------------------------
 * BestRow --
 *---------------------------------------------------------------------
 */

static void
BestRow(long Col)
{
    long I, Gr_index;
    double Greatest, Temp;
    boolean BTemp;
    AnaMatRec *mat;

    mat = AnaSystem;
    Gr_index = Col;
    if (mat->MatNZ[Col][Col])
	Greatest = fabs(mat->Mat[Col][Col]);
    else
	Greatest = 0.0;
    for (I = Col + 1; I <= AnaSysRow; I++)
    { /*Make Gr_Index Point to Pivot*/
	if (mat->MatNZ[I][Col])
	{
	    Temp = fabs(mat->Mat[I][Col]);
	    if (Temp > Greatest)
	    {
		Greatest = Temp;
		Gr_index = I;
	    }
	}
    }
    if (Greatest < AnaEqn_Epsilon)
    { /*If a bad matrix given*/
	AnaError = true;
	return;
    }
    if (Gr_index == Col)
	return;
    for (I = Col; I <= AnaSysCol; I++)
    {
	Temp = mat->Mat[Col][I];
	BTemp = mat->MatNZ[Col][I];
	mat->Mat[Col][I] = mat->Mat[Gr_index][I];
	mat->MatNZ[Col][I] = mat->MatNZ[Gr_index][I];
	mat->Mat[Gr_index][I] = Temp;
	mat->MatNZ[Gr_index][I] = BTemp;
    }
}


/********************************************************************************/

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
 *---------------------------------------------------------------------
 */

void
Solve(void)
{
    /********************************************************************************/
    long I, J, K;
    double Temp;
    AnaMatRec *mat;

    mat = AnaSystem;
    if (AnaEpoch != AnaE_Solve || AnaQuit())
	return;
    if (AnaS_Section == AnaS_Start)
    {
	AnaError = !Finite(mat);
	if (AnaError || AnaSysCol == 2)
	    AnaS_Section = AnaS_Finish;
	else
	{
	    AnaS_Section = AnaS_Bestrow;
	    AnaLastJ = 1;
	}
    }
    if ((AnaS_Section == AnaS_Bestrow || AnaS_Section == AnaS_Divide ||
	 AnaS_Section == AnaS_Subtract) &&
	!AnaQuit())
    {
	J = AnaLastJ;
	while (J <= AnaSysCol - 2 && !AnaError && !AnaQuit())
	{
	    if (AnaS_Section == AnaS_Bestrow && !AnaQuit())
	    {
		BestRow(J);
		if (AnaError)
		    AnaS_Section = AnaS_Finish;
		else
		    AnaS_Section = AnaS_Divide;
	    }
	    if (AnaS_Section == AnaS_Divide && !AnaQuit())
	    {
		for (I = J; I <= AnaSysRow; I++)
		{                         /*Divide Throught to get one's*/
		    if (mat->MatNZ[I][J]) /*Worst case J=1 : sysrow^2 Mult*/
		    {                     /*Best case j=Sysrow: 1 Mult*/
			Temp = mat->Mat[I][J];
			if (fabs(Temp) > AnaEqn_Epsilon)
			{
			    Temp = 1 / Temp;
			    for (K = J + 1; K <= AnaSysCol; K++)
			    {
				if (mat->MatNZ[I][K])
				    mat->Mat[I][K] *= Temp;
			    }
			}
		    }
		}
		AnaS_Section = AnaS_Subtract;
	    }
	    if (AnaS_Section != AnaS_Subtract || AnaQuit())
		continue;
	    for (I = J + 1; I <= AnaSysRow; I++)
	    {
		if (mat->MatNZ[I][J] && fabs(mat->Mat[I][J]) > AnaEqn_Epsilon)
		{
		    for (K = J + 1; K <= AnaSysCol; K++)
		    {
			if (mat->MatNZ[J][K])     /*Subtract*/
			{                         /*Bestcase j=Sysrow:1*/
			    if (mat->MatNZ[I][K]) /*Worstcase J=1:sysrow^2*/
				mat->Mat[I][K] -= mat->Mat[J][K];
			    else
			    {
				mat->Mat[I][K] = -mat->Mat[J][K];
				mat->MatNZ[I][K] = true;
			    }
			}
		    }
		}
	    }
	    if (AnaDebugset)
	    {
		mat->Mat[J][J] = 1.0;
		mat->MatNZ[J][J] = true;
		for (I = J + 1; I <= AnaSysRow; I++)
		{
		    mat->Mat[I][J] = 0.0;
		    mat->MatNZ[I][J] = false;
		}
	    }
	    J++;
	    AnaLastJ = J;
	    if (J <= AnaSysCol - 2)
		AnaS_Section = AnaS_Bestrow;
	    else
		AnaS_Section = AnaS_Finish;
	}
    }
    if (AnaS_Section != AnaS_Finish || AnaQuit())
	return;
    if (!AnaError)
    {
	Temp = mat->Mat[AnaSysRow][AnaSysRow];
	if (fabs(Temp) < AnaEqn_Epsilon)
	    AnaError = true;
	else
	{
	    if (mat->MatNZ[AnaSysRow][AnaSysCol])
		mat->Mat[AnaSysRow][AnaSysCol] /= Temp;
	    if (AnaDebugset)
	    {
		mat->Mat[AnaSysRow][AnaSysRow] = 1.0;
		mat->MatNZ[AnaSysRow][AnaSysRow] = true;
	    }
	}
    }
    if (!AnaError)
    {
	for (I = AnaSysRow - 1; I >= 1; I--)
	{ /*Total of N^2/2 Multiplies*/
	    for (J = I + 1; J <= AnaSysRow; J++)
	    {
		if (mat->MatNZ[J][AnaSysCol] && mat->MatNZ[I][J])
		{
		    if (mat->MatNZ[I][AnaSysCol])
			mat->Mat[I][AnaSysCol] -=
				mat->Mat[J][AnaSysCol] * mat->Mat[I][J];
		    else
		    {
			mat->Mat[I][AnaSysCol] =
				-mat->Mat[J][AnaSysCol] * mat->Mat[I][J];
			mat->MatNZ[I][AnaSysCol] = true;
		    }
		}
	    }
	}
    }
    if (AnaError)
	AnaEpoch = AnaE_Adapt;
    else
	AnaEpoch = AnaE_Calculate;
}


/* End. */
