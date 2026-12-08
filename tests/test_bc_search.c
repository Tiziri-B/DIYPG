#include <stdio.h>
#include <string.h>
#include "check.h"
#include "bc_search.h"
#include "bc_print.h"
#include "chain.h"
#include "transaction.h"

static void ajouter_tx(Block *b, TrType type, const char *qui, const char *cle, time_t date)
{
    tr_create_certif(&b->transaction[b->nb_tr], type, qui, "mail@test.fr", cle, "SIGNKEY", date);
    b->nb_tr++;
}

int main(void)
{
    static Block b1, b2, b3;
    Blockchain c;
    char owner[BC_MAX_ID_LONG];

    chain_init(&c);

    /* bloc 1 : alice declare une clef de chiffrement et une clef de signature */
    memset(&b1, 0, sizeof b1);
    b1.index = 1;
    ajouter_tx(&b1, TR_NCK, "alice", "CLE_ALICE_CHIFFR", 2000);
    ajouter_tx(&b1, TR_NSK, "alice", "CLE_ALICE_SIGN", 2100);
    chain_add(&c, &b1);

    /* bloc 2 : bob declare une clef, alice revoque sa clef de chiffrement */
    memset(&b2, 0, sizeof b2);
    b2.index = 2;
    ajouter_tx(&b2, TR_NCK, "bob", "CLE_BOB", 3000);
    ajouter_tx(&b2, TR_RCK, "alice", "CLE_ALICE_CHIFFR", 3100);
    chain_add(&c, &b2);

    /* bloc 3 : l'espion hcl recopie la clef de bob et essaie de revoquer la clef de signature d'alice */
    memset(&b3, 0, sizeof b3);
    b3.index = 3;
    ajouter_tx(&b3, TR_NCK, "hcl", "CLE_BOB", 4000);
    ajouter_tx(&b3, TR_RSK, "hcl", "CLE_ALICE_SIGN", 4100);
    chain_add(&c, &b3);

    /* --- bc_find_owner --- */
    verifier("proprietaire de CLE_ALICE_CHIFFR = alice",
             bc_find_owner(&c, "CLE_ALICE_CHIFFR", owner, sizeof owner) == 1 && strcmp(owner, "alice") == 0);
    verifier("proprietaire de CLE_BOB = bob (la PREMIERE declaration gagne, pas hcl)",
             bc_find_owner(&c, "CLE_BOB", owner, sizeof owner) == 1 && strcmp(owner, "bob") == 0);
    verifier("clef inconnue : pas de proprietaire", bc_find_owner(&c, "CLE_INCONNUE", owner, sizeof owner) == 0);
    verifier("find_owner(NULL) = 0", bc_find_owner(NULL, "x", owner, sizeof owner) == 0);
    
    char petit[4];
    verifier("petit buffer : nom coupe sans debordement",
             bc_find_owner(&c, "CLE_ALICE_SIGN", petit, sizeof petit) == 1 && strcmp(petit, "ali") == 0);
    

    /* --- bc_is_revoked --- */
    verifier("CLE_ALICE_CHIFFR est revoquee (par alice)", bc_is_revoked(&c, "CLE_ALICE_CHIFFR") == 1);
    verifier("CLE_ALICE_SIGN n'est PAS revoquee (hcl n'a pas le droit)", bc_is_revoked(&c, "CLE_ALICE_SIGN") == 0);
    verifier("CLE_BOB n'est pas revoquee", bc_is_revoked(&c, "CLE_BOB") == 0);
    verifier("clef inconnue : pas revoquee", bc_is_revoked(&c, "CLE_INCONNUE") == 0);

    /* --- bc_key_date --- */
    verifier("date de CLE_ALICE_CHIFFR = 2000", bc_key_date(&c, "CLE_ALICE_CHIFFR") == 2000);
    verifier("date de CLE_BOB = 3000 (premiere declaration)", bc_key_date(&c, "CLE_BOB") == 3000);
    verifier("date d'une clef inconnue = 0", bc_key_date(&c, "CLE_INCONNUE") == 0);

    /* --- bc_list_keys_of --- */
    printf("-- clefs d'alice :\n");
    verifier("alice a 2 clefs", bc_list_keys_of(&c, "alice") == 2);
    printf("-- clefs de bob :\n");
    verifier("bob a 1 clef", bc_list_keys_of(&c, "bob") == 1);
    verifier("hcl n'a aucune clef (ses declarations sont des copies)", bc_list_keys_of(&c, "hcl") == 0);
    verifier("tiziri n'a aucune clef", bc_list_keys_of(&c, "tiziri") == 0);
    verifier("list_keys_of(NULL) = 0", bc_list_keys_of(NULL, "alice") == 0);

    /* --- affichage --- */
    printf("-- bloc 2 :\n");
    verifier("print_block_number(2) = 0", bc_print_block_number(&c, 2) == 0);
    verifier("print_block_number(99) = -1", bc_print_block_number(&c, 99) == -1);
    bc_print_chain(&c);
    bc_print_chain(NULL);
    verifier("affichage de la chaine sans plantage", 1);

    chain_free(&c);
    printf("%d echec(s)\n", nbEchecs);
    return nbEchecs != 0;
}
