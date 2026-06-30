/* Routine for merging two populations */

# include <stdio.h>
# include <stdlib.h>
# include <math.h>

# include "global.h"
# include "rand.h"

void merge(population *pop1, population *pop2, population *pop3)
{
    int i, k;
    for (i=0; i<popsize; i++)
        copy_ind(&(pop1->ind[i]), &(pop3->ind[i]));
    for (i=0, k=popsize; i<popsize; i++, k++)
        copy_ind(&(pop2->ind[i]), &(pop3->ind[k]));
    return;
}

void copy_ind (individual *ind1, individual *ind2)
{
    int i;
    ind2->rank            = ind1->rank;
    ind2->constr_violation = ind1->constr_violation;
    ind2->crowd_dist      = ind1->crowd_dist;
    ind2->sol_size        = ind1->sol_size;
    for (i=0; i<ind1->sol_size; i++)
        ind2->sol[i] = ind1->sol[i];
    for (i=0; i<nobj; i++)
        ind2->obj[i] = ind1->obj[i];
    return;
}
