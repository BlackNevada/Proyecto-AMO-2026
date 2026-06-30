/* Mutation routines */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "global.h"
#include "rand.h"

#define P_SPLIT 0.3

/* Cuenta depósitos intermedios en sol */
int contarDIn(individual *ind)
{
    int i, count = 0;
    for (i=0; i<ind->sol_size; i++)
    {
        if (ind->sol[i] <= -100 && ind->sol[i] > -10000)
            count++;
    }
    return count;
}

/* Elimina el elemento en posición pos */
void eliminarEn(individual *ind, int pos)
{
    int i;
    for (i=pos; i<ind->sol_size-1; i++)
        ind->sol[i] = ind->sol[i+1];
    ind->sol_size--;
}

/* Inserta valor en posición pos */
void insertarEn(individual *ind, int pos, int valor)
{
    int i;
    for (i=ind->sol_size; i>pos; i--)
        ind->sol[i] = ind->sol[i-1];
    ind->sol[pos] = valor;
    ind->sol_size++;
}

/* Retorna 1 si el token es un dIn */
int esDIn(int token)
{
    return (token <= -100 && token > -10000);
}

/* Retorna 1 si el token es un cliente */
int esCliente(int token)
{
    return token > 0;
}

/* Retorna 1 si el token es un vehículo */
int esVehiculo(int token)
{
    return (token < 0 && token > -100);
}

/* Retorna 1 si el token es un dEnd */
int esDEnd(int token)
{
    return token <= -10000;
}

void grabput(individual *ind, problem_instance *pi)
{
    int i, j;
    int posCliente, cliente;
    int dinAntes, dinDespues;
    int candidatos[2], nCandidatos;
    int posInsercion;
    int clientesEnVuelta;
    int posDepSplit;

    /* elegir cliente aleatorio */
    int intentos = 0;
    do {
        posCliente = rnd(0, ind->sol_size - 1);
        intentos++;
    } while (!esCliente(ind->sol[posCliente]) && intentos < ind->sol_size);

    if (!esCliente(ind->sol[posCliente]))
        return;

    cliente = ind->sol[posCliente];

    /* buscar dIn antes y después del cliente */
    dinAntes = -1;
    dinDespues = -1;
    for (i=posCliente-1; i>=0; i--)
    {
        if (esDIn(ind->sol[i]) || esVehiculo(ind->sol[i]))
        {
            dinAntes = i;
            break;
        }
    }
    for (i=posCliente+1; i<ind->sol_size; i++)
    {
        if (esDIn(ind->sol[i]) || esDEnd(ind->sol[i]) || esVehiculo(ind->sol[i]))
        {
            dinDespues = i;
            break;
        }
    }

    /* eliminar cliente de su posición */
    eliminarEn(ind, posCliente);
    /* ajustar índices tras eliminación */
    if (dinDespues > posCliente) dinDespues--;

    /* verificar si la vuelta quedó vacía */
    if (dinAntes != -1 && dinDespues != -1)
    {
        /* contar clientes entre dinAntes y dinDespues */
        clientesEnVuelta = 0;
        for (i=dinAntes+1; i<dinDespues-1; i++)
        {
            if (esCliente(ind->sol[i]))
                clientesEnVuelta++;
        }

        if (clientesEnVuelta == 0 && esDIn(ind->sol[dinAntes]) && esDIn(ind->sol[dinDespues]))
        {
            /* vuelta vacía con 2 dIn candidatos: eliminar uno al azar */
            nCandidatos = 0;
            if (esDIn(ind->sol[dinAntes]))
                candidatos[nCandidatos++] = dinAntes;
            if (esDIn(ind->sol[dinDespues]))
                candidatos[nCandidatos++] = dinDespues;

            if (nCandidatos > 0)
            {
                int eliminar = candidatos[rnd(0, nCandidatos-1)];
                eliminarEn(ind, eliminar);
            }
        }
    }

    /* elegir posición de inserción: entre cualquier par de depósitos */
    /* recolectar posiciones válidas de inserción */
    int *posValidas = (int *)malloc(ind->sol_size * sizeof(int));
    int nValidas = 0;

    for (i=1; i<ind->sol_size; i++)
    {
        /* posición válida: después de un dIn o dStart, antes de cualquier cosa menos vehículo */
        if (!esVehiculo(ind->sol[i]))
        {
            if (esDIn(ind->sol[i-1]) || (ind->sol[i-1] > 0))
            {
                posValidas[nValidas++] = i;
            }
        }
    }

    if (nValidas == 0)
    {
        free(posValidas);
        return;
    }

    posInsercion = posValidas[rnd(0, nValidas-1)];
    free(posValidas);

    /* insertar cliente */
    insertarEn(ind, posInsercion, cliente);

    /* contar clientes en la nueva vuelta */
    int dinNuevoAntes = -1, dinNuevoDespues = -1;
    for (i=posInsercion-1; i>=0; i--)
    {
        if (esDIn(ind->sol[i]) || esVehiculo(ind->sol[i]))
        {
            dinNuevoAntes = i;
            break;
        }
    }
    for (i=posInsercion+1; i<ind->sol_size; i++)
    {
        if (esDIn(ind->sol[i]) || esDEnd(ind->sol[i]) || esVehiculo(ind->sol[i]))
        {
            dinNuevoDespues = i;
            break;
        }
    }

    if (dinNuevoAntes != -1 && dinNuevoDespues != -1)
    {
        clientesEnVuelta = 0;
        for (i=dinNuevoAntes+1; i<dinNuevoDespues; i++)
        {
            if (esCliente(ind->sol[i]))
                clientesEnVuelta++;
        }

        if (clientesEnVuelta >= 2 && randomperc() < P_SPLIT)
        {
            /* elegir posición aleatoria entre clientes para insertar dIn */
            int *posClientes = (int *)malloc(clientesEnVuelta * sizeof(int));
            int nClientes = 0;
            for (i=dinNuevoAntes+1; i<dinNuevoDespues; i++)
            {
                if (esCliente(ind->sol[i]))
                    posClientes[nClientes++] = i;
            }
            /* insertar dIn entre dos clientes aleatorios */
            int splitIdx = rnd(1, nClientes-1);
            posDepSplit = posClientes[splitIdx];

            /* elegir dIn válido para ese camión */
            /* buscar qué camión es */
            int idxCamion = 0;
            for (i=posInsercion; i>=0; i--)
            {
                if (esVehiculo(ind->sol[i]))
                {
                    idxCamion = (-ind->sol[i]) - 1;
                    break;
                }
            }
            int idxDin = rnd(0, pi->trucks[idxCamion].ndIn - 1);
            int depIdx = pi->trucks[idxCamion].dIn[idxDin];
            int nuevoDin = -(pi->depots[depIdx].names[1]);

            insertarEn(ind, posDepSplit, nuevoDin);
            free(posClientes);
        }
    }
}

void cambiarDeposito(individual *ind, problem_instance *pi)
{
    int i, j;
    int idxCamion = 0;
    int depIdx, nuevoNombre;

    /* elegir depósito aleatorio en sol */
    int *posDepositos = (int *)malloc(ind->sol_size * sizeof(int));
    int nDepositos = 0;

    for (i=0; i<ind->sol_size; i++)
    {
        if (ind->sol[i] <= -100)
            posDepositos[nDepositos++] = i;
    }

    if (nDepositos == 0)
    {
        free(posDepositos);
        return;
    }

    int posElegida = posDepositos[rnd(0, nDepositos-1)];
    free(posDepositos);

    /* encontrar camión al que pertenece */
    for (i=posElegida; i>=0; i--)
    {
        if (esVehiculo(ind->sol[i]))
        {
            idxCamion = (-ind->sol[i]) - 1;
            break;
        }
    }

    /* determinar tipo y reemplazar */
    int token = ind->sol[posElegida];

    if (esDEnd(token))
    {
        /* es dEnd */
        int idx = rnd(0, pi->trucks[idxCamion].ndEnd - 1);
        depIdx = pi->trucks[idxCamion].dEnd[idx];
        nuevoNombre = -(pi->depots[depIdx].names[2]);
    }
    else if (esDIn(token))
    {
        /* verificar si es dStart (primer depósito tras el vehículo) */
        int esPrimero = 0;
        for (i=posElegida-1; i>=0; i--)
        {
            if (esVehiculo(ind->sol[i])) { esPrimero = 1; break; }
            if (ind->sol[i] <= -100) { break; }
        }
        if (esPrimero)
        {
            int idx = rnd(0, pi->trucks[idxCamion].ndStart - 1);
            depIdx = pi->trucks[idxCamion].dStart[idx];
            nuevoNombre = -(pi->depots[depIdx].names[0]);
        }
        else
        {
            int idx = rnd(0, pi->trucks[idxCamion].ndIn - 1);
            depIdx = pi->trucks[idxCamion].dIn[idx];
            nuevoNombre = -(pi->depots[depIdx].names[1]);
        }
    }
    else
    {
        return;
    }

    ind->sol[posElegida] = nuevoNombre;
}

void mutation_ind (individual *ind, problem_instance *pi)
{
    int i;
    int nGrabPut = (int)(pmut_bin * pi->nClients);
    int nCambios = (int)(pmut_bin * contarDIn(ind));

    if (nGrabPut < 1) nGrabPut = 1;
    if (nCambios < 1) nCambios = 1;

    for (i=0; i<nGrabPut; i++)
        grabput(ind, pi);

    for (i=0; i<nCambios; i++)
        cambiarDeposito(ind, pi);
}

void mutation_pop (population *pop, problem_instance *pi)
{
    int i;
    for (i=0; i<popsize; i++)
        mutation_ind(&(pop->ind[i]), pi);
}