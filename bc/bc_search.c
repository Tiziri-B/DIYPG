#include <stdio.h>
#include <string.h>
#include "bc_search.h"
#include "transaction.h"

// 1 si la transaction DECLARE une cle (NCK ou NSK) 
static int est_declaration(const Transaction *tr)
{
    return tr->type == TR_NCK || tr->type == TR_NSK;
}

// 1 si la transaction REVOQUE une cle (RCK ou RSK)
static int est_revocation(const Transaction *tr)
{
    return tr->type == TR_RCK || tr->type == TR_RSK;
}

// Cherche la premiere declaration de cette cle. NULL si on ne la trouve pas
static const Transaction *premiere_declaration(const Blockchain *c, const char *pubkey)
{
    size_t i, j;

    if (c == NULL || c->blocs == NULL || pubkey == NULL)
        return NULL;

    for (i = 0; i < c->lenght; i++) {
        for (j = 0; j < c->blocs[i].nb_tr; j++) {
            const Transaction *tr = &c->blocs[i].transaction[j];
            if (est_declaration(tr) && strcmp(tr->pub_key, pubkey) == 0)
                return tr;
        }
    }
    return NULL;
}

int bc_find_owner(const Blockchain *c, const char *pubkey, char *owner, size_t size)
{
    const Transaction *tr;

    if (owner == NULL || size == 0)
        return 0;
    tr = premiere_declaration(c, pubkey);
    if (tr == NULL)
        return 0;
    snprintf(owner, size, "%s", tr->emet_id);
    return 1;
}

time_t bc_key_date(const Blockchain *c, const char *pubkey)
{
    const Transaction *tr = premiere_declaration(c, pubkey);
    return tr ? tr->timestamp : 0;
}

int bc_is_revoked(const Blockchain *c, const char *pubkey)
{
    const Transaction *decl = premiere_declaration(c, pubkey);
    size_t i, j;

    if (decl == NULL)
        return 0;     

    for (i = 0; i < c->lenght; i++) {
        for (j = 0; j < c->blocs[i].nb_tr; j++) {
            const Transaction *tr = &c->blocs[i].transaction[j];
            
            if (est_revocation(tr)
                && strcmp(tr->pub_key, pubkey) == 0
                && strcmp(tr->emet_id, decl->emet_id) == 0)
                return 1;
        }
    }
    return 0;
}

int bc_list_keys_of(const Blockchain *c, const char *user)
{
    size_t i, j;
    int nb = 0;

    if (c == NULL || c->blocs == NULL || user == NULL)
        return 0;

    for (i = 0; i < c->lenght; i++) {
        for (j = 0; j < c->blocs[i].nb_tr; j++) {
            const Transaction *tr = &c->blocs[i].transaction[j];
            char date[32];
            struct tm *info;

            if (!est_declaration(tr) || strcmp(tr->emet_id, user) != 0)
                continue;
            
            if (premiere_declaration(c, tr->pub_key) != tr)
                continue;

            info = localtime(&tr->timestamp);
            if (info != NULL)
                strftime(date, sizeof date, "%d/%m/%Y %H:%M", info);
            else
                snprintf(date, sizeof date, "?");

            printf("  bloc %zu | %s | %s | %s | %s\n",
                   i, tr_type_to_string(tr->type), tr->pub_key, date,
                   bc_is_revoked(c, tr->pub_key) ? "REVOQUEE" : "valide");
            nb++;
        }
    }
    return nb;
}
