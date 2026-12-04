#include <stdlib.h>
#include <string.h>
#include "miner.h"
#include "block.h"
#include <stdio.h>
#include "merkle.h"
#include "digest.h"

int pick_miner(const RegistreCompte *reg, char miner_id[BC_MAX_ID_LONG])
{
    size_t i;
    size_t nb_users = 0;
    size_t choix;

    if (reg == NULL || miner_id == NULL)
        return -1;

    /* on compte le nombre de comptes qui peuvent miner, donc on ne prend pas l'Institution */
    for (i = 0; i < reg->count; i++) {
        if (!reg->liste[i].est_institution)
            nb_users++;
    }

    /* si aucun utilisateur n'est present, on ne peut pas choisir de mineur */
    if (nb_users == 0)
        return -1;

    /* on choisit un numero au hasard parmi les utilisateurs comptes */
    choix = rand() % nb_users;

    /* on reparcourt la liste pour retrouver le compte qui correspond au numero tire */
    for (i = 0; i < reg->count; i++) {
        if (!reg->liste[i].est_institution) {
            if (choix == 0)
                break;
            choix--;
        }
    }

    /* on copie l'id du compte choisi dans miner_id */
    strncpy(miner_id, reg->liste[i].id, BC_MAX_ID_LONG - 1);
    miner_id[BC_MAX_ID_LONG - 1] = '\0';

    return 0;
}

/* cette fonction compte le nombre de zeros au debut du hash */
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

    /* on commence avec un nonce a 0 et on calcule le hash du bloc */
    b->nonce = 0;
    if (block_hash(b, b->hash) != 0)
        return -1;

    /* si le hash n'a pas assez de zeros au debut, on augmente le nonce et on recalcule le hash */
    while (zeros_au_debut(b->hash) < difficulte) {
        b->nonce++;
        if (block_hash(b, b->hash) != 0)
            return -1;
    }

    /* on arrive ici quand le hash respecte la difficulte demandee */
    return 0;
}

int mine_block(Block *b, const char *miner_id, uint32_t difficulte)
{
    Transaction *r;
    char texte[256];

    if (b == NULL || miner_id == NULL)
        return -1;

    /* il faut garder une place dans le bloc pour ajouter la recompense du mineur */
    if (b->nb_tr >= BC_MAX_TRANSACT_PAR_BLOC)
        return -1;

    /* on enregistre l'id du mineur dans le bloc */
    strncpy(b->miner_id, miner_id, BC_MAX_ID_LONG - 1);
    b->miner_id[BC_MAX_ID_LONG - 1] = '\0';

    /* on prepare la transaction qui permet de donner sa recompense au mineur */
    r = &b->transaction[b->nb_tr];
    memset(r, 0, sizeof *r);
    r->type = TR_REWARD;
    strcpy(r->emet_id, BC_INSTITUTION_ID);
    r->timestamp = b->timestamp;
    r->montant = BC_MINER_N;

    /* on rassemble les informations de la transaction pour pouvoir calculer son hash */
    snprintf(texte, sizeof texte, "%d|%s|%s|%ld|%d",
             (int)r->type, r->emet_id, b->miner_id,
             (long)r->timestamp, r->montant);

    if (digest_texte_hex(texte, r->tr_hash) != 0)
        return -1;

    /* la transaction de recompense est ajoutee au nombre total de transactions */
    b->nb_tr++;

    /* on calcule la racine de Merkle avec toutes les transactions du bloc */
    if (merkle_root(b->transaction, b->nb_tr, b->merkle_root) != 0)
        return -1;

    /* une fois le bloc prepare, on cherche un nonce qui respecte la difficulte */
    return mine_nonce(b, difficulte);
}