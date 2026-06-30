/* Routine for evaluating population members */

# include <stdio.h>
# include <stdlib.h>
# include <math.h>

# include "global.h"
# include "rand.h"

void evaluate_pop (population *pop, problem_instance *pi)
{
    int i;
    for (i=0; i<popsize; i++)
    {
        evaluate_ind(&(pop->ind[i]), pi);
    }
    return;
}

void evaluate_ind (individual *ind, problem_instance *pi)
{
    int i;
    int token;
    int lastNode;
    int tiempoCamion;
    int tiempoTotal;
    int demandaVuelta;
    int camionesActivos;
    int camionActivo;
    int enVuelta;
    double violacion;
    int idxCamionActual;

    camionesActivos = 0;
    tiempoTotal     = 0;
    violacion       = 0.0;
    tiempoCamion    = 0;
    demandaVuelta   = 0;
    lastNode        = -1;
    camionActivo    = 0;
    enVuelta        = 0;
    idxCamionActual = 0;

    for (i=0; i<ind->sol_size; i++)
    {
        token = ind->sol[i];

        if (token > 0)
        {
            /* cliente */
            if (lastNode != -1)
            {
                int dist = pi->distances[getNodeId(lastNode,*pi)][getNodeId(token,*pi)];
                tiempoCamion += dist;
            }
            demandaVuelta += pi->clients[getNodeIndex(token,*pi)].demand;
            lastNode = token;
            camionActivo = 1;
        }
        else if (token <= -100)
        {
            /* depósito */
            int depName = -token;

            if (lastNode != -1)
            {
                int dist = pi->distances[getNodeId(lastNode,*pi)][getNodeId(depName,*pi)];
                tiempoCamion += dist;
            }

            if (enVuelta)
            {
                /* cerrar vuelta: verificar capacidad */
                if (demandaVuelta > pi->trucks[idxCamionActual].capacity)
                {
                    violacion -= (demandaVuelta - pi->trucks[idxCamionActual].capacity);
                }
                demandaVuelta = 0;
            }

            lastNode = depName;
            enVuelta = 1;
        }
        else
        {
            /* vehículo: cerrar camión anterior */
            if (camionActivo)
            {
                camionesActivos++;
                tiempoTotal += tiempoCamion;
                if (tiempoCamion > pi->tmax)
                {
                    violacion -= (tiempoCamion - pi->tmax);
                }
            }
            idxCamionActual = (-token) - 1;
            tiempoCamion  = 0;
            demandaVuelta = 0;
            lastNode      = -1;
            enVuelta      = 0;
            camionActivo  = 0;
        }
    }

    /* cerrar último camión */
    if (camionActivo)
    {
        camionesActivos++;
        tiempoTotal += tiempoCamion;
        if (tiempoCamion > pi->tmax)
        {
            violacion -= (tiempoCamion - pi->tmax);
        }
    }

    ind->obj[0]           = (double)camionesActivos;
    ind->obj[1]           = (double)tiempoTotal;
    ind->constr_violation = violacion;
}
