#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "miner.h"
#include "block.h"
#include "chain.h"
#include "chain_check.h"
#include "merkle.h"
#include "digest.h"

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

/* Met une transaction a la fin de la file. Son tr_hash est le SHA-256 de la lettre. */
static void empiler(TrQueue *q, char lettre)
{
    TrNode *n = calloc(1, sizeof(TrNode));
    char texte[2] = { lettre, '\0' };

    digest_texte_hex(texte, n->tr.tr_hash);
    if (q->tail == NULL)
        q->head = n;
    else
        q->tail->next = n;
    q->tail = n;
    q->size++;
}

int main(void)
{
    static Block b, plein;
    Blockchain c;
    TrQueue q;
    char racine[BC_HASH_HEX_LONG];
    size_t bloc = 99;

    memset(&q, 0, sizeof q);
    empiler(&q, 'A');
    empiler(&q, 'B');
    empiler(&q, 'C');

    chain_init(&c);
    block_from_queue(&b, chain_get(&c, 0), &q);

    /* ---- erreur ---- */
    check("bloc NULL => -1", mine_block(NULL, "alice", c.difficulte) == -1);

    /* ---- on mine le bloc ---- */
    check("mine_block : succes", mine_block(&b, "alice", c.difficulte) == 0);
    check("3 transactions + la recompense = 4", b.nb_tr == 4);
    check("la derniere est la recompense", b.transaction[3].type == TR_REWARD);
    check("recompense : montant BC_MINER_N", b.transaction[3].montant == BC_MINER_N);
    check("recompense : vient de l'Institution",
          strcmp(b.transaction[3].emet_id, BC_INSTITUTION_ID) == 0);
    check("recompense : tr_hash rempli (64 caracteres)", strlen(b.transaction[3].tr_hash) == 64);
    check("le mineur est alice", strcmp(b.miner_id, "alice") == 0);
    check("le hash commence par 000", strncmp(b.hash, "000", 3) == 0);

    merkle_root(b.transaction, b.nb_tr, racine);
    check("la racine de Merkle est celle des 4 transactions", strcmp(racine, b.merkle_root) == 0);

    /* ---- on l'ajoute a la chaine et on verifie ---- */
    chain_add(&c, &b);
    check("chaine genesis + bloc mine : chain_check OK", chain_check(&c, &bloc) == CHAIN_OK);

    /* ---- bloc deja plein : plus de place pour la recompense ---- */
    memset(&plein, 0, sizeof plein);
    plein.nb_tr = BC_MAX_TRANSACT_PAR_BLOC;
    check("bloc plein (10) => -1", mine_block(&plein, "alice", c.difficulte) == -1);

    /* ---- on triche : on change le hash d'une transaction deja dans la chaine ---- */
    c.blocs[1].transaction[0].tr_hash[0] =
        (c.blocs[1].transaction[0].tr_hash[0] == '0') ? '1' : '0';
    check("transaction modifiee : CHAIN_ERR_MERKLE au bloc 1",
          chain_check(&c, &bloc) == CHAIN_ERR_MERKLE && bloc == 1);

    chain_free(&c);

    if (echecs == 0)
        printf("tous les tests passent\n");
    else
        printf("%d echec(s)\n", echecs);
    return echecs != 0;
}