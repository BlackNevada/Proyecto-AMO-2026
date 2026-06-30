/* Routines for reading the problem instance file */

# include <stdio.h>
# include <stdlib.h>
# include <math.h>
# include <string.h>
# include "global.h"
# include "rand.h"

/* Avanza el archivo hasta encontrar el token exacto 'def' */
void findDef(FILE *f, char *def) {
    char word[1024];
    while (fscanf(f, " %1023s", word) == 1) {
        if (strcmp(word,def) == 0) break;
    }
}

void removeSemicolon(char *line){
    strtok(line, ";");
}

int countWords(char *line){
    int words;
    char linet[1024], *token;
    strcpy(linet, line);

    words = 0;
    token = strtok(linet, " ");
    while (token != NULL) {
        words++;
        token = strtok(NULL, " ");
    }
    return words;
}

/* Lee tokens uno a uno hasta encontrar ';' (puede venir pegado a un numero o solo) */
/* Retorna la cantidad de numeros leidos, los guarda en buf (tamaño max) */
int readTokensUntilSemicolon(FILE *f, long int *buf, int max) {
    char word[1024];
    int n = 0;
    while (fscanf(f, " %1023s", word) == 1) {
        if (strchr(word, ';') != NULL) {
            /* puede venir un numero pegado antes del ';', ej "123;" */
            char *semi = strchr(word, ';');
            if (semi != word) {
                *semi = '\0';
                if (n < max) buf[n++] = atol(word);
            }
            break;
        }
        if (n < max) buf[n++] = atol(word);
    }
    return n;
}

void readDepots(FILE *f, problem_instance *pi) {
    long int buf[1024];
    int n = readTokensUntilSemicolon(f, buf, 1024);
    int i;

    pi->nDepots = n;
    pi->depots = malloc(pi->nDepots * sizeof(depot));
    for (i=0; i<n; i++) {
        pi->depots[i].id = i;
        pi->depots[i].names[0] = buf[i];
    }
}

void readAlternativeNames(FILE *f, problem_instance *pi, int index) {
    long int buf[1024];
    int n = readTokensUntilSemicolon(f, buf, 1024);
    int i;

    for (i=0; i<n && i<pi->nDepots; i++) {
        pi->depots[i].names[index] = buf[i];
    }
}

void readClients(FILE *f, problem_instance *pi) {
    long int buf[4096];
    int n = readTokensUntilSemicolon(f, buf, 4096);
    int i;

    pi->nClients = n;
    pi->clients = malloc(pi->nClients * sizeof(client));
    for (i=0; i<n; i++) {
        pi->clients[i].id = i;
        pi->clients[i].name = (int)buf[i];
        pi->clients[i].demand = 0;
    }
}

void readTrucks(FILE *f, problem_instance *pi) {
    long int buf[1024];
    int n = readTokensUntilSemicolon(f, buf, 1024);
    int id, i;

    pi->nTrucks = n;
    pi->trucks = malloc(pi->nTrucks * sizeof(truck));

    for (id=0; id<pi->nTrucks; id++) {
        pi->trucks[id].id = id;
        pi->trucks[id].ndStart = 0;
        pi->trucks[id].ndIn = 0;
        pi->trucks[id].ndEnd = 0;
        pi->trucks[id].dStart = malloc(pi->nDepots * sizeof(int));
        pi->trucks[id].dIn = malloc(pi->nDepots * sizeof(int));
        pi->trucks[id].dEnd = malloc(pi->nDepots * sizeof(int));
        for (i=0; i<pi->nDepots; i++) {
            pi->trucks[id].dStart[i] = -1;
            pi->trucks[id].dIn[i] = -1;
            pi->trucks[id].dEnd[i] = -1;
        }
    }
}

void readVueltas(FILE *f, problem_instance *pi) {
    long int buf[1024];
    int n = readTokensUntilSemicolon(f, buf, 1024);
    pi->nVueltas = n;
}

void readTmax(FILE *f, problem_instance *pi) {
    long int buf[8];
    int n = readTokensUntilSemicolon(f, buf, 8);
    pi->tmax = (n > 0) ? (int)buf[0] : 0;
}

void readCTrucks(FILE *f, problem_instance *pi) {
    long int buf[8];
    int n = readTokensUntilSemicolon(f, buf, 8);
    int capacity = (n > 0) ? (int)buf[0] : 0;
    int id;
    for (id=0; id<pi->nTrucks; id++)
        pi->trucks[id].capacity = capacity;
}

/* Lee la matriz de distancias (tripletas from to distance) hasta ';' */
void readDistances(FILE *f, problem_instance *pi) {
    int totalNodes = pi->nDepots + pi->nClients;
    int i;
    char word[1024];

    pi->distances = (int **)malloc(totalNodes * sizeof(int*));
    for (i=0; i<totalNodes; i++)
        pi->distances[i] = (int *)calloc(totalNodes, sizeof(int));

    while (1) {
        if (fscanf(f, " %1023s", word) != 1) break;
        if (strchr(word, ';') != NULL) break;

        int from = atoi(word);

        if (fscanf(f, " %1023s", word) != 1) break;
        int to = atoi(word);

        if (fscanf(f, " %1023s", word) != 1) break;
        int dist = atoi(word);

        int idFrom = getNodeId(from, *pi);
        int idTo = getNodeId(to, *pi);

        /* ignorar nodos no declarados (p.ej. clientes comentados en set C) */
        if (idFrom < 0 || idTo < 0 || idFrom >= totalNodes || idTo >= totalNodes)
            continue;

        pi->distances[idFrom][idTo] = dist;
    }
}

/* Lee demandas (tripletas o pares id demand) hasta ';' */
void readDemands(FILE *f, problem_instance *pi) {
    char word[1024];

    while (1) {
        if (fscanf(f, " %1023s", word) != 1) break;
        if (strchr(word, ';') != NULL) break;

        int id = atoi(word);

        if (fscanf(f, " %1023s", word) != 1) break;
        int demand = atoi(word);

        if (!isADepot(id, *pi)) {
            int idNode = getNodeIndex(id, *pi);
            if (idNode < 0) continue;
            pi->clients[idNode].demand = demand;
        }
    }
}

/* Lee tripletas (depot truck flag) hasta ';', sin importar cuantas por linea */
void readTrucksDepots(FILE *f, problem_instance *pi, char *type) {
    char word[1024];

    while (1) {
        if (fscanf(f, " %1023s", word) != 1) break;
        if (strchr(word, ';') != NULL) break;

        int depotName = atoi(word);

        if (fscanf(f, " %1023s", word) != 1) break;
        int truckNum = atoi(word);

        if (fscanf(f, " %1023s", word) != 1) break;
        int flag = atoi(word);

        int idTruck = truckNum - 1;

        if (flag == 1) {
            int idDepot = getNodeId(depotName, *pi);
            if (idDepot < 0 || idTruck < 0 || idTruck >= pi->nTrucks) continue;

            if (strcmp(type, "start") == 0) {
                pi->trucks[idTruck].dStart[pi->trucks[idTruck].ndStart] = idDepot;
                pi->trucks[idTruck].ndStart++;
            }
            if (strcmp(type, "in") == 0) {
                pi->trucks[idTruck].dIn[pi->trucks[idTruck].ndIn] = idDepot;
                pi->trucks[idTruck].ndIn++;
            }
            if (strcmp(type, "end") == 0) {
                pi->trucks[idTruck].dEnd[pi->trucks[idTruck].ndEnd] = idDepot;
                pi->trucks[idTruck].ndEnd++;
            }
        }
    }
}

int readInputFile(char* filePath, problem_instance *pi) {
    int debug = 0;
    FILE* fh = fopen(filePath, "r");

    if (fh == NULL) {
        printf("File does not exist: %s\n", filePath);
        return 0;
    }

    /* El orden real de las secciones en el archivo es:
       D_start, C, D_in, D_end, K, V, tmax, cap, ava_start, ava_end, com, time_, dem */

    findDef(fh, "D_start:=");
    readDepots(fh, pi);
    if (debug) printf("End readDepots! nDepots=%d\n", pi->nDepots);

    findDef(fh, "C:=");
    readClients(fh, pi);
    if (debug) printf("End readClients! nClients=%d\n", pi->nClients);

    findDef(fh, "D_in:=");
    readAlternativeNames(fh, pi, 1);
    if (debug) printf("End readAlternativeNames D_in\n");

    findDef(fh, "D_end:=");
    readAlternativeNames(fh, pi, 2);
    if (debug) printf("End readAlternativeNames D_end\n");

    findDef(fh, "K");
    findDef(fh, ":=");
    readTrucks(fh, pi);
    if (debug) printf("End readTrucks! nTrucks=%d\n", pi->nTrucks);

    findDef(fh, "V:=");
    readVueltas(fh, pi);
    if (debug) printf("End readVueltas! nVueltas=%d\n", pi->nVueltas);

    findDef(fh, "tmax:=");
    readTmax(fh, pi);
    if (debug) printf("End readTmax! tmax=%d\n", pi->tmax);

    findDef(fh, "cap:=");
    readCTrucks(fh, pi);
    if (debug) printf("End readCTrucks!\n");

    findDef(fh, "ava_start");
    findDef(fh, ":=");
    readTrucksDepots(fh, pi, "start");
    if (debug) printf("End ava_start\n");

    findDef(fh, "ava_end");
    findDef(fh, ":=");
    readTrucksDepots(fh, pi, "end");
    if (debug) printf("End ava_end\n");

    findDef(fh, "com");
    findDef(fh, ":=");
    readTrucksDepots(fh, pi, "in");
    if (debug) printf("End com\n");

    findDef(fh, "time_:=");
    readDistances(fh, pi);
    if (debug) printf("End readDistances!\n");

    findDef(fh, "dem:=");
    readDemands(fh, pi);
    if (debug) printf("End readDemands!\n");

    fclose(fh);

    if (debug) printProblemInstance(pi);

    return 0;
}
