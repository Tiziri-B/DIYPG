#include <stdio.h>
#include <string.h>
#include "miner.h"
#include "block.h"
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

/* Un bloc toujours identique : les nonces attendus (41, 169, 1367)
   viennent d'un calcul fait a part, ils sont donc toujours les memes. */
static void preparer(Block *b)
{
    memset(b, 0, sizeof *b);
    b->index = 1;
    b->timestamp = 1700000100;
    digest_texte_hex("x", b->prev_hash);
    digest_texte_hex("A", b->merkle_root);
}

int main(void)
{
    static Block b;
    char hash[BC_HASH_HEX_LONG];
    char mineur[BC_MAX_ID_LONG];
    RegistreCompte reg;
    int i;

    /* ---- preuve de travail ---- */
    preparer(&b);
    check("difficulte 1 : nonce 41", mine_nonce(&b, 1) == 0 && b.nonce == 41);

    preparer(&b);
    check("difficulte 2 : nonce 169", mine_nonce(&b, 2) == 0 && b.nonce == 169);

    preparer(&b);
    check("difficulte 3 : nonce 1367", mine_nonce(&b, 3) == 0 && b.nonce == 1367);
    check("le hash commence par 000", strncmp(b.hash, "000", 3) == 0);

    block_hash(&b, hash);
    check("le hash du bloc est celui qu'on recalcule", strcmp(hash, b.hash) == 0);

    b.nonce++;
    block_hash(&b, hash);
    check("autre nonce => autre hash", strcmp(hash, b.hash) != 0);

    preparer(&b);
    check("difficulte 0 : nonce 0", mine_nonce(&b, 0) == 0 && b.nonce == 0);

    check("bloc NULL => -1", mine_nonce(NULL, 3) == -1);
    check("difficulte trop grande => -1", mine_nonce(&b, 40) == -1);

    /* ---- pick_miner : l'Institution + 3 utilisateurs ---- */
    memset(&reg, 0, sizeof reg);
    strcpy(reg.liste[0].id, BC_INSTITUTION_ID);
    reg.liste[0].est_institution = 1;
    strcpy(reg.liste[1].id, "alice");
    strcpy(reg.liste[2].id, "bob");
    strcpy(reg.liste[3].id, "carl");
    reg.count = 4;

    int bon = 1;                 /* toujours un utilisateur ? */
    int vu_alice = 0, vu_bob = 0, vu_carl = 0;
    for (i = 0; i < 200; i++) {
        if (pick_miner(&reg, mineur) != 0) { bon = 0; break; }
        if (strcmp(mineur, "alice") == 0) vu_alice = 1;
        else if (strcmp(mineur, "bob") == 0) vu_bob = 1;
        else if (strcmp(mineur, "carl") == 0) vu_carl = 1;
        else bon = 0;            /* l'Institution ou un inconnu */
    }
    check("pick_miner : jamais l'Institution (200 tirages)", bon);
    check("pick_miner : alice, bob et carl sortent", vu_alice && vu_bob && vu_carl);

    reg.count = 1;               /* il ne reste que l'Institution */
    check("pick_miner : aucun utilisateur => -1", pick_miner(&reg, mineur) == -1);
    check("pick_miner : registre NULL => -1", pick_miner(NULL, mineur) == -1);

    if (echecs == 0)
        printf("tous les tests passent\n");
    else
        printf("%d echec(s)\n", echecs);
    return echecs != 0;
}