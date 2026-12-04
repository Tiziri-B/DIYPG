#include <string.h>
#include "chain_check.h"
#include "block.h"
#include "merkle.h"

/* Compte les zeros au debut d'un hash en hexa. */
static uint32_t zeros_au_debut(const char *hash)
{
    uint32_t n = 0;
    while (hash[n] == '0')
        n++;
    return n;
}

/* Un bloc 0 correct : index 0, pas de bloc avant (64 zeros), pas de transaction. */
static int genesis_ok(const Block *b)
{
    char zeros[BC_HASH_HEX_LONG];

    merkle_root(NULL, 0, zeros);   /* sert juste a fabriquer 64 zeros */
    return b->index == 0 && b->nb_tr == 0
        && strcmp(b->prev_hash, zeros) == 0;
}

int chain_check(const Blockchain *c, size_t *bloc)
{
    size_t i;
    int code = CHAIN_OK;
    char hash[BC_HASH_HEX_LONG];
    char racine[BC_HASH_HEX_LONG];
    const Block *b;

    if (c == NULL || c->blocs == NULL || c->lenght == 0)
        return CHAIN_ERR_GENESIS;

    for (i = 0; i < c->lenght && code == CHAIN_OK; i++) {
        b = &c->blocs[i];

        if (i == 0 && !genesis_ok(b))
            code = CHAIN_ERR_GENESIS;
        else if (block_hash(b, hash) != 0 || strcmp(hash, b->hash) != 0)
            code = CHAIN_ERR_HASH;
        else if (i > 0 && strcmp(b->prev_hash, c->blocs[i - 1].hash) != 0)
            code = CHAIN_ERR_LIEN;
        else if (merkle_root(b->transaction, b->nb_tr, racine) != 0
                 || strcmp(racine, b->merkle_root) != 0)
            code = CHAIN_ERR_MERKLE;
        else if (i > 0 && zeros_au_debut(b->hash) < c->difficulte)
            code = CHAIN_ERR_DIFF;

        if (code != CHAIN_OK && bloc != NULL)
            *bloc = i;
    }
    return code;
}

const char *chain_check_msg(int code)
{
    switch (code) {
    case CHAIN_OK:           return "chaine valide";
    case CHAIN_ERR_GENESIS:  return "le genesis est absent ou incorrect";
    case CHAIN_ERR_HASH:     return "le hash d'un bloc ne correspond pas a son contenu";
    case CHAIN_ERR_LIEN:     return "un bloc n'est pas relie au bloc precedent";
    case CHAIN_ERR_MERKLE:   return "la racine de Merkle d'un bloc est fausse";
    case CHAIN_ERR_DIFF:     return "un bloc n'a pas assez de zeros (preuve de travail)";
    default:                 return "erreur inconnue";
    }
}