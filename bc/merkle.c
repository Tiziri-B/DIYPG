#include <stdio.h>
#include <string.h>
#include "merkle.h"
#include "digest.h"

#define HASH_LEN 64   /* un hash SHA-256 fait 64 caracteres en hexa */

int merkle_root(const Transaction *tr, size_t n, char root[BC_HASH_HEX_LONG])
{
    /* le niveau courant de l'arbre : 10 hash au plus, +1 pour la duplication */
    char hashes[BC_MAX_TRANSACT_PAR_BLOC + 1][BC_HASH_HEX_LONG];
    char colle[2 * BC_HASH_HEX_LONG];   /* deux hash colles : 128 caracteres */
    size_t nb, i;

    if (root == NULL || n > BC_MAX_TRANSACT_PAR_BLOC)
        return -1;
    if (tr == NULL && n > 0)
        return -1;

    /* aucune transaction (genesis) : 64 zeros */
    if (n == 0) {
        for (i = 0; i < HASH_LEN; i++)
            root[i] = '0';
        root[HASH_LEN] = '\0';
        return 0;
    }

    /* niveau 0 : les hash des transactions */
    for (i = 0; i < n; i++) {
        if (strlen(tr[i].tr_hash) != HASH_LEN)
            return -1;
        strcpy(hashes[i], tr[i].tr_hash);
    }
    nb = n;

    /* on remonte jusqu'a n'avoir plus qu'un seul hash */
    while (nb > 1) {
        if (nb % 2 == 1) {                    /* impair : on double le dernier */
            strcpy(hashes[nb], hashes[nb - 1]);
            nb++;
        }
        for (i = 0; i < nb; i = i + 2) {      /* on regroupe les hash deux par deux */
            snprintf(colle, sizeof colle, "%s%s", hashes[i], hashes[i + 1]);
            if (digest_texte_hex(colle, hashes[i / 2]) != 0)
                return -1;
        }
        nb = nb / 2;
    }

    strcpy(root, hashes[0]);
    return 0;
}