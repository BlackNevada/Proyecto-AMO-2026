/* Routine for evaluating population members  */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "global.h"
#include "rand.h"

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
    int lastNode;         /* último nodo visitado (nombre real) */
    int enVuelta;         /* 1 si estamos dentro de una vuelta */
    int tiempoCamion;     /* tiempo acumulado del camión actual */
    int tiempoVuelta;     /* tiempo acumulado de la vuelta actual */
    int demandaVuelta;    /* demanda acumulada de la vuelta actual */
    int camionesActivos;  /* cantidad de camiones con al menos un cliente */
    int tiempoTotal;      /* suma de tiempos de todos los camiones */
    double violacion;     /* acumulador de violaciones */
    int camionActivo;     /* 1 si el camión actual tiene al menos un cliente */

    camionesActivos = 0;
    tiempoTotal = 0;
    violacion = 0.0;

    /* estado inicial */
    enVuelta = 0;
    tiempoCamion = 0;
    tiempoVuelta = 0;
    demandaVuelta = 0;
    lastNode = -1;
    camionActivo = 0;

    for (i=0; i<ind->sol_size; i++)
    {
        token = ind->sol[i];

        if (token > 0)
        {
            /* es un cliente */
            if (lastNode != -1)
            {
                int dist = pi->distances[getNodeId(lastNode, *pi)][getNodeId(token, *pi)];
                tiempoVuelta += dist;
                tiempoCamion += dist;
            }
            demandaVuelta += pi->clients[getNodeIndex(token, *pi)].demand;
            lastNode = token;
            camionActivo = 1;
        }
        else if (token <= -100)
        {
            /* es un depósito */
            int depName = -token;

            if (lastNode != -1)
            {
                int dist = pi->distances[getNodeId(lastNode, *pi)][getNodeId(depName, *pi)];
                tiempoVuelta += dist;
                tiempoCamion += dist;
            }

            if (enVuelta)
            {
                /* cerrar vuelta: verificar capacidad */
                if (demandaVuelta > pi->trucks[0].capacity)
                {
                    violacion -= (demandaVuelta - pi->trucks[0].capacity);
                }
                tiempoVuelta = 0;
                demandaVuelta = 0;
            }

            lastNode = depName;
            enVuelta = 1;
        }
        else
        {
            /* es un vehículo: cerrar camión anterior */
            if (camionActivo)
            {
                camionesActivos++;
                /* verificar tiempo total del camión */
                if (tiempoCamion > pi->tmax)
                {
                    violacion -= (tiempoCamion - pi->tmax);
                }
            }
            tiempoCamion = 0;
            tiempoVuelta = 0;
            demandaVuelta = 0;
            lastNode = -1;
            enVuelta = 0;
            camionActivo = 0;
            tiempoTotal += tiempoCamion;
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

    ind->obj[0] = (double)camionesActivos;
    ind->obj[1] = (double)tiempoTotal;
    ind->constr_violation = violacion;
}