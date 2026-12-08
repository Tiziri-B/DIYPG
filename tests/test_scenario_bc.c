#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "check.h"
#include "bc_helpers.h"
#include "bc_search.h"
#include "bc_print.h"
#include "chain_check.h"

static int solde(RegistreCompte *reg, const char *id) {
    return account_find(reg, id)->balance;
}

int main(void) {
    Blockchain c;
    RegistreCompte reg;
    TrQueue file;
    keyPair_t k_alice, k_bob, k_hcl;
    char mineur[BC_MAX_ID_LONG], proprio[BC_MAX_ID_LONG];
    size_t bloc = 0;

    srand(42);

    /* 1. depart : genesis seul, comptes */
    chain_init(&c);
    c.difficulte = 2;
    account_init(&reg);
    tr_queue_init(&file);
    verifier("1. la chaine ne contient que le genesis", c.lenght == 1);
    verifier("   l'Institution a 1000 tokens", solde(&reg, BC_INSTITUTION_ID) == 1000);
    verifier("   creation d'alice", creer_utilisateur(&reg, "alice", &k_alice) == 0);
    verifier("   creation de bob", creer_utilisateur(&reg, "bob", &k_bob) == 0);
    verifier("   alice a 100 tokens", solde(&reg, "alice") == 100);

    /* 2. alice declare deux clefs */
    verifier("2. alice declare une clef de chiffrement (NCK)",
             envoyer_demande(&reg, &file, "alice", &k_alice, TR_NCK, "CLE_ALICE_CHIFFR") == 0);
    verifier("   alice declare une clef de signature (NSK)",
             envoyer_demande(&reg, &file, "alice", &k_alice, TR_NSK, "CLE_ALICE_SIGN") == 0);
    verifier("   le solde d'alice baisse de 2 x N", solde(&reg, "alice") == 100 - 2 * BC_TRANSACT_COUT);

    /* 3. bob declare une clef */
    verifier("3. bob declare une clef (NCK)", envoyer_demande(&reg, &file, "bob", &k_bob, TR_NCK, "CLE_BOB") == 0);
    verifier("   3 demandes dans la file", tr_queue_size(&file) == 3);

    /* 4. minage */
    verifier("4. minage d'un bloc", miner_un_bloc(&c, &reg, &file, mineur) == 0);
    verifier("   la chaine a 2 blocs", c.lenght == 2);
    verifier("   le bloc 1 a 3 demandes + la recompense", c.blocs[1].nb_tr == 4);
    verifier("   la file est vide", tr_queue_is_empty(&file));
    verifier("   le mineur a gagne n tokens",
             solde(&reg, mineur) == (strcmp(mineur, "alice") == 0 ? 80 : 90) + BC_MINER_N);

    /* 5. affichage */
    printf("-- affichage --\n");
    bc_print_chain(&c);
    account_affichage(&reg);

    /* 6. et 7. recherches */
    verifier("6. proprietaire de CLE_BOB = bob",
             bc_find_owner(&c, "CLE_BOB", proprio, sizeof proprio) && strcmp(proprio, "bob") == 0);
    printf("-- clefs d'alice --\n");
    verifier("7. alice a 2 clefs", bc_list_keys_of(&c, "alice") == 2);
    verifier("   aucune n'est revoquee",
             !bc_is_revoked(&c, "CLE_ALICE_CHIFFR") && !bc_is_revoked(&c, "CLE_ALICE_SIGN"));

    /* 8. bob essaie de revoquer la clef d'alice : la demande est minee, mais elle ne compte pas */
    verifier("8. bob envoie une revocation de la clef d'alice",
             envoyer_demande(&reg, &file, "bob", &k_bob, TR_RCK, "CLE_ALICE_CHIFFR") == 0);
    verifier("   bloc mine (la demande de bob est bien ecrite dans la blockchain)",
             miner_un_bloc(&c, &reg, &file, mineur) == 0 && c.lenght == 3);
    verifier("   mais la clef d'alice reste VALIDE (bob n'est pas son proprietaire)",
             bc_is_revoked(&c, "CLE_ALICE_CHIFFR") == 0);

    /* 9. alice revoque sa propre clef : cette fois ca compte */
    verifier("9. alice revoque sa clef de chiffrement (RCK)",
             envoyer_demande(&reg, &file, "alice", &k_alice, TR_RCK, "CLE_ALICE_CHIFFR") == 0);
    verifier("   bloc mine", miner_un_bloc(&c, &reg, &file, mineur) == 0 && c.lenght == 4);
    printf("-- clefs d'alice apres sa revocation --\n");
    verifier("   alice a toujours 2 clefs", bc_list_keys_of(&c, "alice") == 2);
    verifier("   la clef de chiffrement est REVOQUEE", bc_is_revoked(&c, "CLE_ALICE_CHIFFR") == 1);
    verifier("   la clef de signature reste valide", bc_is_revoked(&c, "CLE_ALICE_SIGN") == 0);

    /* 10. attaque : un espion declare la clef de bob */
    verifier("10. l'espion hcl a un compte", creer_utilisateur(&reg, "hcl", &k_hcl) == 0);
    verifier("    hcl declare la clef de bob", envoyer_demande(&reg, &file, "hcl", &k_hcl, TR_NCK, "CLE_BOB") == 0);
    verifier("    nouveau bloc mine", miner_un_bloc(&c, &reg, &file, mineur) == 0);
    verifier("    la clef de bob reste a bob",
             bc_find_owner(&c, "CLE_BOB", proprio, sizeof proprio) && strcmp(proprio, "bob") == 0);

    /* 11. verification de la chaine */
    verifier("11. chaine valide", chain_check(&c, &bloc) == CHAIN_OK);
    c.blocs[2].transaction[0].tr_hash[0] = (c.blocs[2].transaction[0].tr_hash[0] == 'a') ? 'b' : 'a';
    {
        int code = chain_check(&c, &bloc);
        verifier("    un hash de transaction modifie est detecte (bloc 2)", code != CHAIN_OK && bloc == 2);
        printf("    -> %s\n", chain_check_msg(code));
    }

    chain_free(&c);
    tr_queue_clear(&file);
    printf("%d echec(s)\n", nbEchecs);
    return nbEchecs != 0;
}
