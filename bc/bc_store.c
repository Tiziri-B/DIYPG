#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bc_store.h"
#include "chain.h"
#include "transaction.h"

#define LIGNE_MAX 4096

int bc_save(const char *path, const Blockchain *c)
{
    FILE *f;
    size_t i, j;
    char ligne[TAILLE_MAX_TR_LINE];

    if (path == NULL || c == NULL || c->blocs == NULL)
        return STORE_ERR_ARG;
    f = fopen(path, "w");
    if (f == NULL)
        return STORE_ERR_FILE;

    fprintf(f, "DIYPGBC|%u|%zu\n", (unsigned)c->difficulte, c->lenght);
    for (i = 0; i < c->lenght; i++) {
        const Block *b = &c->blocs[i];
        fprintf(f, "BLOCK|%u|%ld|%s|%s|%llu|%s|%s|%zu\n",
                (unsigned)b->index, (long)b->timestamp, b->prev_hash, b->merkle_root,
                (unsigned long long)b->nonce, b->hash, b->miner_id, b->nb_tr);
        for (j = 0; j < b->nb_tr; j++) {
            if (tr_serialisation(&b->transaction[j], ligne, sizeof ligne) != 0) {
                fclose(f);
                return STORE_ERR_FILE;
            }
            fprintf(f, "TX|%s\n", ligne);
        }
    }
    if (fclose(f) != 0)
        return STORE_ERR_FILE;
    return STORE_OK;
}

/* Coupe une ligne a chaque '|' et range le debut de chaque morceau dans champs[].
   Renvoie le nombre de morceaux. */
static int decouper(char *ligne, char *champs[], int max)
{
    int n = 0;
    char *p = ligne;

    ligne[strcspn(ligne, "\r\n")] = '\0';
    while (n < max) {
        champs[n++] = p;
        p = strchr(p, '|');
        if (p == NULL)
            break;
        *p = '\0';
        p++;
    }
    return n;
}

/* Copie un texte dans un tableau, seulement s'il tient. 0 si ok, -1 sinon. */
static int copier(char *dest, size_t taille, const char *src)
{
    if (strlen(src) >= taille)
        return -1;
    strcpy(dest, src);
    return 0;
}

static int lire_bloc(FILE *f, char *champs[], int nb_champs, Block *b)
{
    char ligne[LIGNE_MAX];
    size_t i, nb_tr;

    if (nb_champs != 9)
        return -1;

    memset(b, 0, sizeof *b);
    b->index = (uint32_t)strtoul(champs[1], NULL, 10);
    b->timestamp = (time_t)strtol(champs[2], NULL, 10);
    b->nonce = strtoull(champs[5], NULL, 10);
    if (copier(b->prev_hash, sizeof b->prev_hash, champs[3]) != 0
        || copier(b->merkle_root, sizeof b->merkle_root, champs[4]) != 0
        || copier(b->hash, sizeof b->hash, champs[6]) != 0
        || copier(b->miner_id, sizeof b->miner_id, champs[7]) != 0)
        return -1;

    nb_tr = (size_t)strtoul(champs[8], NULL, 10);
    if (nb_tr > BC_MAX_TRANSACT_PAR_BLOC)
        return -1;
    for (i = 0; i < nb_tr; i++) {
        if (fgets(ligne, sizeof ligne, f) == NULL || strncmp(ligne, "TX|", 3) != 0)
            return -1;
        if (tr_deserialisation(ligne + 3, &b->transaction[i]) != 0)
            return -1;
    }
    b->nb_tr = nb_tr;
    return 0;
}

int bc_load(const char *path, Blockchain *c)
{
    FILE *f;
    char ligne[LIGNE_MAX];
    char *champs[16];
    int n, code = STORE_OK;
    size_t nb_blocs, i;
    Block *b;

    if (path == NULL || c == NULL)
        return STORE_ERR_ARG;
    f = fopen(path, "r");
    if (f == NULL)
        return STORE_ERR_FILE;

    //  la premiere ligne 
    if (fgets(ligne, sizeof ligne, f) == NULL) {
        fclose(f);
        return STORE_ERR_FORM;
    }
    n = decouper(ligne, champs, 16);
    nb_blocs = (n == 3) ? (size_t)strtoul(champs[2], NULL, 10) : 0;
    if (n != 3 || strcmp(champs[0], "DIYPGBC") != 0 || nb_blocs == 0 || nb_blocs > BC_MAX_BLOC) {
        fclose(f);
        return STORE_ERR_FORM;
    }

    // une chaine vide 
    if (chain_init(c) != 0) {
        fclose(f);
        return STORE_ERR_FILE;
    }
    c->difficulte = (uint32_t)strtoul(champs[1], NULL, 10);
    c->lenght = 0;

    b = calloc(1, sizeof *b);
    if (b == NULL) {
        chain_free(c);
        fclose(f);
        return STORE_ERR_FILE;
    }

    // on lit les blocs un par un 
    for (i = 0; i < nb_blocs && code == STORE_OK; i++) {
        if (fgets(ligne, sizeof ligne, f) == NULL) {
            code = STORE_ERR_FORM;
            break;
        }
        n = decouper(ligne, champs, 16);
        if (strcmp(champs[0], "BLOCK") != 0 || lire_bloc(f, champs, n, b) != 0)
            code = STORE_ERR_FORM;
        else if (chain_add(c, b) != 0)
            code = STORE_ERR_FORM;
    }
    free(b);
    fclose(f);

    if (code != STORE_OK)
        chain_free(c);
    return code;
}

