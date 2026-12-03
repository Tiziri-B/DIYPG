#include <stdlib.h>
#include <string.h>
#include "miner.h"
#include "block.h"

int pick_miner(const RegistreCompte *reg, char miner_id[BC_MAX_ID_LONG])
{
    size_t i;
    size_t nb_users = 0;
    size_t choix;

    if (reg == NULL || miner_id == NULL)
        return -1;

    /* 1) on compte les utilisateurs (tout le monde sauf l'Institution) */
    for (i = 0; i < reg->count; i++) {
        if (!reg->liste[i].est_institution)
            nb_users++;
    }
    if (nb_users == 0)
        return -1;

    /* 2) on tire un numero au hasard parmi les utilisateurs */
    choix = rand() % nb_users;

    /* 3) on retrouve cet utilisateur dans la liste */
    for (i = 0; i < reg->count; i++) {
        if (!reg->liste[i].est_institution) {
            if (choix == 0)
                break;
            choix--;
        }
    }

    strncpy(miner_id, reg->liste[i].id, BC_MAX_ID_LONG - 1);
    miner_id[BC_MAX_ID_LONG - 1] = '\0';
    return 0;
}

/* Compte les zeros au debut d'un hash en hexa. */
static uint32_t zeros_au_debut(const char *hash)
{
    uint32_t n = 0;
    while (hash[n] == '0')
        n++;
    return n;
}

int mine_nonce(Block *b, uint32_t difficulte)
{
    if (b == NULL || difficulte > MINER_DIFF_MAX)
        return -1;

    b->nonce = 0;
    if (block_hash(b, b->hash) != 0)
        return -1;

    /* tant que le hash n'a pas assez de zeros, on change le nonce */
    while (zeros_au_debut(b->hash) < difficulte) {
        b->nonce++;
        if (block_hash(b, b->hash) != 0)
            return -1;
    }
    return 0;
}