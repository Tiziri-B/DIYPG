#ifndef CHAIN_H
#define CHAIN_H
#include "bc.h"

int chain_init(Blockchain *c);                 /* alloue les blocs et cree le genesis */
void chain_free(Blockchain *c);
int chain_add(Blockchain *c, const Block *b);  /* -3 si la chaine est pleine */
const Block *chain_get(const Blockchain *c, size_t index);   /* NULL si hors limites */

#endif