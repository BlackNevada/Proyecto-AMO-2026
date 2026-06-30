#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "global.h"
#include "rand.h"

#define H_TODOS     0
#define H_REPARTIDO 1
#define H_ALEATORIO 2

typedef struct {
    int *clientes;
    int n;
} asignacion_camion;

/* Genera una permutación aleatoria de los índices de clientes */
void shuffle(int *arr, int n)
{
    int i, j, temp;
    for (i=n-1; i>0; i--)
    {
        j = rnd(0, i);
        temp = arr[j];
        arr[j] = arr[i];
        arr[i] = temp;
    }
}

void asignar_todos(asignacion_camion *asig, problem_instance *pi)
{
    int i, c;
    int maxPorCamion;

    /* orden aleatorio de clientes */
    int *orden = (int *)malloc(pi->nClients * sizeof(int));
    for (i=0; i<pi->nClients; i++) orden[i] = i;
    shuffle(orden, pi->nClients);

    c = 0; /* índice en orden */
    for (i=0; i<pi->nTrucks; i++)
    {
        asig[i].n = 0;
        asig[i].clientes = (int *)malloc(pi->nClients * sizeof(int));
        maxPorCamion = pi->trucks[i].capacity * pi->nVueltas;
        while (asig[i].n < maxPorCamion && c < pi->nClients)
        {
            asig[i].clientes[asig[i].n++] = orden[c++];
        }
    }
    free(orden);
}

void asignar_repartido(asignacion_camion *asig, problem_instance *pi)
{
    int i, c;
    int base, resto;

    /* orden aleatorio de clientes */
    int *orden = (int *)malloc(pi->nClients * sizeof(int));
    for (i=0; i<pi->nClients; i++) orden[i] = i;
    shuffle(orden, pi->nClients);

    base = pi->nClients / pi->nTrucks;
    resto = pi->nClients % pi->nTrucks;

    c = 0;
    for (i=0; i<pi->nTrucks; i++)
    {
        asig[i].n = 0;
        asig[i].clientes = (int *)malloc(pi->nClients * sizeof(int));
        int cuota = base + (i < resto ? 1 : 0);
        while (asig[i].n < cuota)
        {
            asig[i].clientes[asig[i].n++] = orden[c++];
        }
    }
    free(orden);
}

void asignar_aleatorio(asignacion_camion *asig, problem_instance *pi)
{
    int i, k;
    int maxPorCamion;

    /* orden aleatorio de clientes */
    int *orden = (int *)malloc(pi->nClients * sizeof(int));
    for (i=0; i<pi->nClients; i++) orden[i] = i;
    shuffle(orden, pi->nClients);

    for (i=0; i<pi->nTrucks; i++)
    {
        asig[i].n = 0;
        asig[i].clientes = (int *)malloc(pi->nClients * sizeof(int));
    }

    for (k=0; k<pi->nClients; k++)
    {
        /* elegir camión aleatorio con espacio disponible */
        int intentos = 0;
        int camion;
        do {
            camion = rnd(0, pi->nTrucks - 1);
            maxPorCamion = pi->trucks[camion].capacity * pi->nVueltas;
            intentos++;
        } while (asig[camion].n >= maxPorCamion && intentos < pi->nTrucks * 10);

        /* si no encontró aleatorio, buscar el primero disponible */
        if (asig[camion].n >= maxPorCamion)
        {
            for (i=0; i<pi->nTrucks; i++)
            {
                maxPorCamion = pi->trucks[i].capacity * pi->nVueltas;
                if (asig[i].n < maxPorCamion)
                {
                    camion = i;
                    break;
                }
            }
        }
        asig[camion].clientes[asig[camion].n++] = orden[k];
    }
    free(orden);
}

void construir_sol(individual *ind, asignacion_camion *asig, problem_instance *pi)
{
    int i, j, k;
    int pos = 0;
    int lastNode;
    int bestClient, bestDep;
    int bestDist, currDist;
    int depIdx, depName, clientName;

    for (i=0; i<pi->nTrucks; i++)
    {
        /* visited local por camión */
        int *usado = (int *)calloc(asig[i].n, sizeof(int));
        int clientesLeft = asig[i].n;

        /* ID del vehículo */
        ind->sol[pos++] = -(pi->trucks[i].id + 1);

        /* dStart aleatorio */
        int idxStart = rnd(0, pi->trucks[i].ndStart - 1);
        depIdx = pi->trucks[i].dStart[idxStart];
        depName = pi->depots[depIdx].names[0];
        ind->sol[pos++] = -depName;
        lastNode = depName;

        if (clientesLeft == 0)
        {
            /* camión vacío: dEnd más cercano al dStart */
            bestDep = pi->trucks[i].dEnd[0];
            bestDist = INT_MAX;
            for (k=0; k<pi->trucks[i].ndEnd; k++)
            {
                depIdx = pi->trucks[i].dEnd[k];
                depName = pi->depots[depIdx].names[2];
                currDist = pi->distances[getNodeId(lastNode,*pi)][getNodeId(depName,*pi)];
                if (currDist < bestDist)
                {
                    bestDist = currDist;
                    bestDep = depIdx;
                }
            }
            ind->sol[pos++] = -(pi->depots[bestDep].names[2]);
            free(usado);
            continue;
        }

        /* vueltas */
        for (j=0; j<pi->nVueltas && clientesLeft>0; j++)
        {
            /* dIn aleatorio */
            int idxIn = rnd(0, pi->trucks[i].ndIn - 1);
            depIdx = pi->trucks[i].dIn[idxIn];
            depName = pi->depots[depIdx].names[1];
            ind->sol[pos++] = -depName;
            lastNode = depName;

            /* vecino más cercano hasta capacity */
            int cap = 0;
            while (cap < pi->trucks[i].capacity && clientesLeft > 0)
            {
                bestClient = -1;
                bestDist = INT_MAX;
                for (k=0; k<asig[i].n; k++)
                {
                    if (!usado[k])
                    {
                        clientName = pi->clients[asig[i].clientes[k]].name;
                        currDist = pi->distances[getNodeId(lastNode,*pi)][getNodeId(clientName,*pi)];
                        if (currDist < bestDist)
                        {
                            bestDist = currDist;
                            bestClient = k;
                        }
                    }
                }
                usado[bestClient] = 1;
                clientName = pi->clients[asig[i].clientes[bestClient]].name;
                ind->sol[pos++] = clientName;
                lastNode = clientName;
                cap++;
                clientesLeft--;
            }
        }

        /* dEnd más cercano al último cliente */
        bestDep = pi->trucks[i].dEnd[0];
        bestDist = INT_MAX;
        for (k=0; k<pi->trucks[i].ndEnd; k++)
        {
            depIdx = pi->trucks[i].dEnd[k];
            depName = pi->depots[depIdx].names[2];
            currDist = pi->distances[getNodeId(lastNode,*pi)][getNodeId(depName,*pi)];
            if (currDist < bestDist)
            {
                bestDist = currDist;
                bestDep = depIdx;
            }
        }
        ind->sol[pos++] = -(pi->depots[bestDep].names[2]);
        free(usado);
    }

    ind->sol_size = pos;
}

void initialize_ind (individual *ind, problem_instance *pi, int heuristica)
{
    int i;
    asignacion_camion *asig = (asignacion_camion *)malloc(pi->nTrucks * sizeof(asignacion_camion));

    if (heuristica == H_TODOS)
        asignar_todos(asig, pi);
    else if (heuristica == H_REPARTIDO)
        asignar_repartido(asig, pi);
    else
        asignar_aleatorio(asig, pi);

    construir_sol(ind, asig, pi);

    for (i=0; i<pi->nTrucks; i++)
        free(asig[i].clientes);
    free(asig);
}

void initialize_pop (population *pop, problem_instance *pi)
{
    int i;
    int tercio = popsize / 3;

    for (i=0; i<tercio; i++)
        initialize_ind(&pop->ind[i], pi, H_TODOS);
    for (i=tercio; i<2*tercio; i++)
        initialize_ind(&pop->ind[i], pi, H_REPARTIDO);
    for (i=2*tercio; i<popsize; i++)
        initialize_ind(&pop->ind[i], pi, H_ALEATORIO);
}