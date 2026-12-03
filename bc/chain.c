#include <stdlib.h>
#include "chain.h"
#include "block.h"

/* Cree une chaine qui contient seulement le genesis. */
int chain_init(Blockchain *c)
{
    if (c == NULL)
        return -1;
    c->blocs = calloc(BC_MAX_BLOC, sizeof(Block));
    if (c->blocs == NULL)
        return -2;
    c->difficulte = BC_DIFFICULTE;
    if (block_genesis(&c->blocs[0]) != 0) {
        free(c->blocs);
        c->blocs = NULL;
        return -1;
    }
    c->lenght = 1;
    return 0;
}

void chain_free(Blockchain *c)
{
    if (c == NULL)
        return;
    free(c->blocs);
    c->blocs = NULL;
    c->lenght = 0;
}

/* Ajoute une copie du bloc a la fin de la chaine. */
int chain_add(Blockchain *c, const Block *b)
{
    if (c == NULL || b == NULL || c->blocs == NULL)
        return -1;
    if (c->lenght >= BC_MAX_BLOC)
        return -3;
    c->blocs[c->lenght] = *b;
    c->lenght++;
    return 0;
}

/* Le bloc numero 'index', ou NULL s'il n'existe pas. */
const Block *chain_get(const Blockchain *c, size_t index)
{
    if (c == NULL || c->blocs == NULL || index >= c->lenght)
        return NULL;
    return &c->blocs[index];
}