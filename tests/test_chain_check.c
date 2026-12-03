#include <stdio.h>
#include <string.h>
#include "chain_check.h"
#include "chain.h"
#include "block.h"
#include "miner.h"
#include "merkle.h"
static int echecs = 0;

static void check(const char *nom, int condition)
{
    if (condition)
        printf("OK     %s\n", nom);
    else {
        printf("ECHEC  %s\n", nom);
        echecs++;
    }
}

/* Ajoute un bloc vide (sans transaction) mine, qui suit le dernier bloc. */
static void ajouter_bloc(Blockchain *c)
{
    static Block b;
    const Block *dernier = chain_get(c, c->lenght - 1);

    memset(&b, 0, sizeof b);
    b.index = (uint32_t)c->lenght;
    b.timestamp = dernier->timestamp + 10;
    strcpy(b.prev_hash, dernier->hash);
    merkle_root(NULL, 0, b.merkle_root);
    strcpy(b.miner_id, "alice");
    mine_nonce(&b, c->difficulte);
    chain_add(c, &b);
}

/* Une chaine saine : genesis + 2 blocs, difficulte 1. */
static void chaine_saine(Blockchain *c)
{
    chain_init(c);
    c->difficulte = 1;
    ajouter_bloc(c);
    ajouter_bloc(c);
}

int main(void)
{
    Blockchain c;
    size_t bloc = 99;
    char zeros[BC_HASH_HEX_LONG];

    /* ---- chaine saine ---- */
    chaine_saine(&c);
    check("chaine saine : CHAIN_OK", chain_check(&c, &bloc) == CHAIN_OK);
    check("chaine saine : bloc NULL accepte", chain_check(&c, NULL) == CHAIN_OK);
    chain_free(&c);

    /* ---- genesis seul ---- */
    chain_init(&c);
    check("genesis seul : OK", chain_check(&c, &bloc) == CHAIN_OK);
    chain_free(&c);

    /* ---- chaque test casse la chaine d'une facon ---- */
    chaine_saine(&c);
    c.blocs[0].index = 5;
    check("genesis avec index 5", chain_check(&c, &bloc) == CHAIN_ERR_GENESIS && bloc == 0);
    chain_free(&c);

    chaine_saine(&c);
    c.blocs[1].timestamp++;     /* on change le contenu sans refaire le hash */
    check("timestamp change : hash faux au bloc 1",
          chain_check(&c, &bloc) == CHAIN_ERR_HASH && bloc == 1);
    chain_free(&c);

    chaine_saine(&c);
    memset(zeros, '0', 64);
    zeros[64] = '\0';
    strcpy(c.blocs[2].prev_hash, zeros);
    mine_nonce(&c.blocs[2], c.difficulte);   /* hash refait : seul le lien est faux */
    check("prev_hash faux au bloc 2",
          chain_check(&c, &bloc) == CHAIN_ERR_LIEN && bloc == 2);
    chain_free(&c);

    chaine_saine(&c);
    strcpy(c.blocs[1].merkle_root, "abcd");
    mine_nonce(&c.blocs[1], c.difficulte);   /* hash refait : seule la racine est fausse */
    check("racine de Merkle fausse au bloc 1",
          chain_check(&c, &bloc) == CHAIN_ERR_MERKLE && bloc == 1);
    chain_free(&c);

    chaine_saine(&c);
    c.difficulte = 3;           /* les blocs ont ete mines avec 1 seul zero */
    check("pas assez de zeros (difficulte 3)",
          chain_check(&c, &bloc) == CHAIN_ERR_DIFF);
    chain_free(&c);

    /* ---- erreurs d'appel ---- */
    check("chaine NULL", chain_check(NULL, &bloc) == CHAIN_ERR_GENESIS);

    /* ---- messages ---- */
    check("message OK", strcmp(chain_check_msg(CHAIN_OK), "chaine valide") == 0);
    check("message d'un code inconnu", strcmp(chain_check_msg(-99), "erreur inconnue") == 0);

    if (echecs == 0)
        printf("tous les tests passent\n");
    else
        printf("%d echec(s)\n", echecs);
    return echecs != 0;
}