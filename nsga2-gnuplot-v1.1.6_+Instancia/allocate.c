/* Memory allocation and deallocation routines */

# include <stdio.h>
# include <stdlib.h>
# include <math.h>

# include "global.h"
# include "rand.h"

void allocate_memory_pop (population *pop, int size)
{
    int i;
    pop->ind = (individual *)malloc(size*sizeof(individual));
    for (i=0; i<size; i++)
    {
        allocate_memory_ind(&(pop->ind[i]));
    }
    return;
}

void allocate_memory_ind (individual *ind)
{
    ind->obj = (double *)malloc(nobj*sizeof(double));
    ind->sol = (int *)malloc(array_size*sizeof(int));
    ind->sol_size = 0;
    return;
}

void deallocate_memory_pop (population *pop, int size)
{
    int i;
    for (i=0; i<size; i++)
    {
        deallocate_memory_ind(&(pop->ind[i]));
    }
    free(pop->ind);
    return;
}

void deallocate_memory_ind (individual *ind)
{
    free(ind->obj);
    free(ind->sol);
    return;
}
