#ifndef MERKLE_H
#define MERKLE_H
#include "bc.h"

/* Racine de Merkle des n transactions (on utilise leur champ tr_hash).
   0 transaction : 64 zeros. 1 transaction : son propre hash.
   Nombre impair a un niveau : le dernier hash est duplique.
   Retourne 0 si OK, -1 si argument invalide. */
int merkle_root(const Transaction *tr, size_t n, char root[BC_HASH_HEX_LONG]);

#endif