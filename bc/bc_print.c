#include <stdio.h>
#include <string.h>
#include "bc_print.h"
#include "chain.h"
#include "transaction.h"

// Afficher les 12 premiers char de hash(64 char)
static void print_hash_court(const char *label, const char *hash)
{
    printf("  %-16s %.12s...\n", label, hash);
}

static void date_en_texte(time_t t, char *out, size_t size)
{
    struct tm *info = localtime(&t);
    if (info == NULL)
        snprintf(out, size, "?");
    else
        strftime(out, size, "%d/%m/%Y %H:%M:%S", info);
}

void bc_print_transaction(const Transaction *tr, const char *miner_id)
{
    char date[32];

    if (tr == NULL)
        return;
    date_en_texte(tr->timestamp, date, sizeof date);

    if (tr->type == TR_REWARD) {
        printf("    [REWARD] %s -> %s | %d token | %s\n",
               tr->emet_id, miner_id ? miner_id : "?", tr->montant, date);
        return;
    }

    printf("    [%s] %s -> %s | %d token | cle : %s | %s\n",
           tr_type_to_string(tr->type), tr->emet_id, BC_INSTITUTION_ID,
           tr->montant, tr->pub_key, date);
}

void bc_print_block(const Block *b)
{
    size_t i;
    char date[32];

    if (b == NULL)
        return;
    date_en_texte(b->timestamp, date, sizeof date);

    printf("=== Bloc %u (%s) ===\n", (unsigned)b->index, date);
    print_hash_court("hash :", b->hash);
    print_hash_court("hash precedent :", b->prev_hash);
    print_hash_court("racine Merkle :", b->merkle_root);
    printf("  mineur : %s | nonce : %llu | %zu transaction(s)\n",
           b->miner_id, (unsigned long long)b->nonce, b->nb_tr);
    for (i = 0; i < b->nb_tr; i++)
        bc_print_transaction(&b->transaction[i], b->miner_id);
}

int bc_print_block_number(const Blockchain *c, size_t index)
{
    const Block *b = chain_get(c, index);

    if (b == NULL) {
        printf("Le bloc %zu n'existe pas.\n", index);
        return -1;
    }
    bc_print_block(b);
    return 0;
}

void bc_print_chain(const Blockchain *c)
{
    size_t i;

    if (c == NULL || c->blocs == NULL)
        return;
    printf("***** Blockchain : %zu bloc(s), difficulte %u *****\n", c->lenght, (unsigned)c->difficulte);
    for (i = 0; i < c->lenght; i++)
        bc_print_block(&c->blocs[i]);
}

void bc_print_accounts(const RegistreCompte *reg)
{
    size_t i;

    if (reg == NULL)
        return;
    printf("Comptes :\n");
    for (i = 0; i < reg->count; i++)
        printf("  %-14s %5d token(s)%s\n", reg->liste[i].id, reg->liste[i].balance,
               reg->liste[i].est_institution ? "  (Institution)" : "");
}
