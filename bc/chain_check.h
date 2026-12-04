#ifndef CHAIN_CHECK_H
#define CHAIN_CHECK_H

#include <stddef.h>
#include "bc.h"

#define CHAIN_OK            0
#define CHAIN_ERR_GENESIS  -1   /* le bloc 0 n'est pas un vrai genesis */
#define CHAIN_ERR_HASH     -2   /* le hash enregistre n'est pas le bon */
#define CHAIN_ERR_LIEN     -3   /* prev_hash different du hash du bloc d'avant */
#define CHAIN_ERR_MERKLE   -4   /* la racine de Merkle n'est pas la bonne */
#define CHAIN_ERR_DIFF     -5   /* pas assez de zeros au debut du hash */

/* Verifie toute la chaine. Renvoie CHAIN_OK ou un code d'erreur.
   Si erreur, *bloc recoit le numero du bloc fautif (bloc peut etre NULL). */
int chain_check(const Blockchain *c, size_t *bloc);

/* Phrase qui explique un code. */
const char *chain_check_msg(int code);

#endif