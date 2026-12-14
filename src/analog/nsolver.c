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


/* Most elements of the matrix are zero, as most nodes are connected to only
   a few others.  The solver keeps a list of the nonzero elements in each row
   and column, and never looks at the others. */

/* A diagonal element is used as the pivot unless another element of its
   column is larger by this factor */
#define PIVOT_FACTOR 10

typedef struct Intlist
{
    int *item;
    int count, size;
} Intlist;

static Intlist *Rowlist; /* Columns of the nonzero elements in each row */
static Intlist *Collist; /* Rows of the nonzero elements in each column */
static int *Pivotrow;    /* Row that was used to eliminate each column */
static boolean *Rowused; /* Row is in Pivotrow */
static double *Result;   /* The solution */
static long Matsize;     /* AnaSysRow for which there is memory */
static boolean Listed;   /* Rowlist and Collist match the matrix */
static boolean Ordered;  /* Ordernodes() was done for this circuit */


/*
 *---------------------------------------------------------------------
 * Additem --
 *---------------------------------------------------------------------
 */

static void
Additem(Intlist *List, int Item)
{
    if (List->count == List->size)
    {
	List->size = (List->size == 0) ? 8 : 2 * List->size;
	List->item = (int *)realloc(List->item, List->size * sizeof(int));
	if (List->item == NULL)
	    outofmemory();
    }
    List->item[List->count++] = Item;
}


/*
 *---------------------------------------------------------------------
 * Newarray --
 *
 *	Memory for Count elements, all zero.
 *---------------------------------------------------------------------
 */

static void *
Newarray(size_t Count, size_t Size)
{
    void *Array;

    Array = calloc(Count, Size);
    if (Array == NULL)
	outofmemory();
    return Array;
}


/*
 *---------------------------------------------------------------------
 * Newmatrix --
 *
 *	Prepare the solver for a circuit with the given number of nodes.
 *	The memory for a large matrix is not really used until something
 *	is written to it, and most of it never is.
 *---------------------------------------------------------------------
 */

void
Newmatrix(long Nodes)
{
    AnaMatRec *mat;
    long I, Rows, Cols;

    mat = AnaSystem;
    if (mat->Mat != NULL)
    {
	for (I = 0; I <= Matsize; I++)
	{
	    free(Rowlist[I].item);
	    free(Collist[I].item);
	}
	free(Rowlist);
	free(Collist);
	free(Pivotrow);
	free(Rowused);
	free(Result);
	free(mat->Mat[0]);
	free(mat->MatNZ[0]);
	free(mat->Mat);
	free(mat->MatNZ);
    }
    AnaSysRow = Nodes;
    AnaSysCol = Nodes + 1;
    Matsize = Nodes;
    Rows = AnaSysRow + 1;
    Cols = AnaSysCol + 1;
    Rowlist = (Intlist *)Newarray(Rows, sizeof(Intlist));
    Collist = (Intlist *)Newarray(Rows, sizeof(Intlist));
    Pivotrow = (int *)Newarray(Rows, sizeof(int));
    Rowused = (boolean *)Newarray(Rows, sizeof(boolean));
    Result = (double *)Newarray(Rows, sizeof(double));
    mat->Mat = (double **)Newarray(Rows, sizeof(double *));
    mat->MatNZ = (boolean **)Newarray(Rows, sizeof(boolean *));
    mat->Mat[0] = (double *)Newarray(Rows * Cols, sizeof(double));
    mat->MatNZ[0] = (boolean *)Newarray(Rows * Cols, sizeof(boolean));
    for (I = 1; I < Rows; I++)
    {
	mat->Mat[I] = mat->Mat[0] + I * Cols;
	mat->MatNZ[I] = mat->MatNZ[0] + I * Cols;
    }
    Listed = true; /* all lists are empty, and so is the matrix */
    Ordered = false;
}


/*
 *---------------------------------------------------------------------
 * Clearmatrix --
 *
 *	Make all elements zero.
 *---------------------------------------------------------------------
 */

void
Clearmatrix(void)
{
    AnaMatRec *mat;
    long I, J, K;

    mat = AnaSystem;
    for (I = 0; I <= AnaSysRow; I++)
    {
	if (Listed && I > 0)
	{
	    for (J = 0; J < Rowlist[I].count; J++)
	    {
		K = Rowlist[I].item[J];
		mat->Mat[I][K] = 0.0;
		mat->MatNZ[I][K] = false;
	    }
	    /* column 0 is written for pins at Vdd and Gnd, but never used */
	    mat->Mat[I][0] = mat->Mat[I][AnaSysCol] = 0.0;
	    mat->MatNZ[I][0] = mat->MatNZ[I][AnaSysCol] = false;
	}
	else
	{
	    memset(mat->Mat[I], 0, (AnaSysCol + 1) * sizeof(double));
	    memset(mat->MatNZ[I], 0, (AnaSysCol + 1) * sizeof(boolean));
	}
	Rowlist[I].count = 0;
	Collist[I].count = 0;
    }
    Listed = false; /* the matrix will now be written */
}


/*
 *---------------------------------------------------------------------
 * Listelements --
 *
 *	Make the lists of nonzero elements.  Returns false if a coefficient
 *	is not finite.  A device model evaluated far from a solution can
 *	overflow and produce an infinity or a NaN.  Treated as an ordinary
 *	number, a NaN passes every "out of range" test, and the simulation
 *	never recovers from it; Pascal raised an error instead.
 *---------------------------------------------------------------------
 */

static boolean
Listelements(AnaMatRec *mat)
{
    long I, K;
    boolean *Row, *Found;
    boolean Finite;

    Finite = true;
    for (I = 1; I <= AnaSysRow; I++)
    {
	Row = mat->MatNZ[I];
	Found = Row;
	while ((Found = (boolean *)memchr(Found + 1, true,
					  AnaSysRow - (Found - Row))) != NULL)
	{
	    K = Found - Row;
	    Additem(&Rowlist[I], K);
	    Additem(&Collist[K], I);
	    if (!isfinite(mat->Mat[I][K]))
		Finite = false;
	}
	if (!isfinite(mat->Mat[I][AnaSysCol]))
	    Finite = false;
	Rowused[I] = false;
    }
    Listed = true;
    return Finite;
}


/*
 *---------------------------------------------------------------------
 * Ordernodes --
 *
 *	Number the nodes again, so that as many elements as possible stay
 *	zero when the equations are solved.  Elimination of a node connects
 *	all nodes that it is connected to with each other, so the node with
 *	the fewest connections comes first each time.  MatNZ is used to keep
 *	track of the connections, and the matrix is lost.
 *---------------------------------------------------------------------
 */

static void
Ordernodes(AnaMatRec *mat)
{
    long I, J, K, N, Best;
    int *Number, *Degree, *Near;
    long Nearcount;
    log_nrec *Ext_Count;
    AnaInt_rec *Int_Count;
    AnaExt_rec *A_Node;
    boolean **Connected;

    Number = (int *)Newarray(AnaSysRow + 1, sizeof(int)); /* 0: not yet */
    Degree = (int *)Newarray(AnaSysRow + 1, sizeof(int));
    Near = (int *)Newarray(AnaSysRow + 1, sizeof(int));
    Connected = mat->MatNZ;
    for (I = 1; I <= AnaSysRow; I++)
    {
	for (J = 0; J < Rowlist[I].count; J++)
	{
	    K = Rowlist[I].item[J];
	    Connected[K][I] = true;
	}
    }
    for (I = 1; I <= AnaSysRow; I++)
    {
	for (K = 1; K <= AnaSysRow; K++)
	{
	    if (Connected[I][K])
		Degree[I]++;
	}
    }
    for (N = 1; N <= AnaSysRow; N++)
    {
	Best = 0;
	for (I = 1; I <= AnaSysRow; I++)
	{
	    if (Number[I] == 0 && (Best == 0 || Degree[I] < Degree[Best]))
		Best = I;
	}
	Number[Best] = N;
	Nearcount = 0;
	for (K = 1; K <= AnaSysRow; K++)
	{
	    if (Connected[Best][K] && Number[K] == 0)
		Near[Nearcount++] = K;
	}
	for (I = 0; I < Nearcount; I++)
	{
	    Degree[Near[I]]--;
	    for (J = 0; J < Nearcount; J++)
	    {
		if (!Connected[Near[I]][Near[J]])
		{
		    Connected[Near[I]][Near[J]] = true;
		    Degree[Near[I]]++;
		}
	    }
	}
    }
    for (Ext_Count = AnaLogglobals->nbase; Ext_Count != NULL;
	 Ext_Count = Ext_Count->next)
    {
	if (Ext_Count->simtype->simtype == 32)
	{
	    A_Node = (AnaExt_rec *)Ext_Count->info;
	    A_Node->nodenum = Number[A_Node->nodenum]; /* 0 stays 0 */
	}
    }
    for (Int_Count = AnaInt_nodelist; Int_Count != NULL;
	 Int_Count = Int_Count->next)
	Int_Count->nodenum = Number[Int_Count->nodenum];
    free(Number);
    free(Degree);
    free(Near);
    Newmatrix(AnaSysRow); /* empty again */
    Ordered = true;
}


/*
 *---------------------------------------------------------------------
 * Findpivot --
 *
 *	Choose the row that is used to eliminate column Col: one with a large
 *	element in that column.  The diagonal element is used if it is not
 *	much smaller than the others, as this keeps more zeros.  Returns
 *	false if all elements are zero, so that there is no solution.
 *---------------------------------------------------------------------
 */

static boolean
Findpivot(AnaMatRec *mat, long Col)
{
    long I, J, Best;
    double Greatest, Temp;

    Best = 0;
    Greatest = 0.0;
    for (J = 0; J < Collist[Col].count; J++)
    {
	I = Collist[Col].item[J];
	Temp = fabs(mat->Mat[I][Col]);
	if (!Rowused[I] && Temp > Greatest)
	{
	    Greatest = Temp;
	    Best = I;
	}
    }
    if (!(Greatest >= AnaEqn_Epsilon))
	return false;
    if (!Rowused[Col] && fabs(mat->Mat[Col][Col]) * PIVOT_FACTOR >= Greatest)
	Best = Col;
    Pivotrow[Col] = Best;
    Rowused[Best] = true;
    return true;
}


/*
 *---------------------------------------------------------------------
 * Eliminate --
 *
 *	Make the elements of column Col zero in all rows that are not used
 *	yet, by subtracting the pivot row as many times as needed.  Because
 *	the element in that row is a large one, this is never many times, and
 *	the numbers do not grow.  (Scaling the rows so that all these elements
 *	are 1, as was done before, makes very large numbers out of very small
 *	ones, after which nothing is left of the solution.)
 *---------------------------------------------------------------------
 */

static void
Eliminate(AnaMatRec *mat, long Col)
{
    long I, J, K, L, Rows;
    double Factor;
    double *Row, *Pivot;
    Intlist *Columns;

    Pivot = mat->Mat[Pivotrow[Col]];
    Columns = &Rowlist[Pivotrow[Col]];
    Rows = Collist[Col].count;
    for (J = 0; J < Rows; J++)
    {
	I = Collist[Col].item[J];
	if (Rowused[I])
	    continue;
	Row = mat->Mat[I];
	Factor = Row[Col] / Pivot[Col];
	for (L = 0; L < Columns->count; L++)
	{
	    K = Columns->item[L];
	    if (K > Col)
	    {
		Row[K] -= Factor * Pivot[K];
		if (!mat->MatNZ[I][K])
		{
		    mat->MatNZ[I][K] = true;
		    Additem(&Rowlist[I], K);
		    Additem(&Collist[K], I);
		}
	    }
	}
	Row[AnaSysCol] -= Factor * Pivot[AnaSysCol];
	Row[Col] = 0.0;
    }
}


/*
 *---------------------------------------------------------------------
 * Substitute --
 *
 *	Calculate the solution from the last one to the first, and put it in
 *	the last column.
 *---------------------------------------------------------------------
 */

static void
Substitute(AnaMatRec *mat)
{
    long I, K, L, Row;
    double Sum;

    for (I = AnaSysRow; I >= 1; I--)
    {
	Row = Pivotrow[I];
	Sum = mat->Mat[Row][AnaSysCol];
	for (L = 0; L < Rowlist[Row].count; L++)
	{
	    K = Rowlist[Row].item[L];
	    if (K > I)
		Sum -= mat->Mat[Row][K] * Result[K];
	}
	Result[I] = Sum / mat->Mat[Row][I];
    }
    for (I = 1; I <= AnaSysRow; I++)
    {
	mat->Mat[I][AnaSysCol] = Result[I];
	mat->MatNZ[I][AnaSysCol] = true;
    }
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
	AnaError = !Listelements(mat);
	if (!Ordered)
	{
	    AnaError = false;
	    Ordernodes(mat);
	    AnaEpoch = AnaE_Evaluate; /* again, with the new numbers */
	    AnaLastgate = NULL;
	    AnaLastpage = 0;
	    return;
	}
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
