#include <stdio.h>
#include <string.h>
#include "block.h"
#include "digest.h"

static int echecs = 0;

static void check(const char *nom, int condition) {
    printf("%s  %s\n", condition ? "OK   " : "ECHEC", nom);
    if (!condition) echecs++;
}

int main(void) {
    static Block b;            // static : le bloc est gros (13 Ko), on evite la pile
    char hash[BC_HASH_HEX_LONG], autre[BC_HASH_HEX_LONG];
    const char *zeros = "0000000000000000000000000000000000000000000000000000000000000000";

    // --- le genesis ---
    check("block_genesis : succes", block_genesis(&b) == 0);
    check("genesis : index 0", b.index == 0);
    check("genesis : aucune transaction", b.nb_tr == 0);
    check("genesis : prev_hash = 64 zeros", strcmp(b.prev_hash, zeros) == 0);
    check("genesis : merkle_root = 64 zeros", strcmp(b.merkle_root, zeros) == 0);
    check("genesis : non mine (nonce 0)", b.nonce == 0);
    check("genesis : son hash est rempli (64 caracteres)", strlen(b.hash) == 64);

    // --- le hash du header ---
    b.timestamp = 1700000000;
    check("block_hash du genesis a l'heure 1700000000", block_hash(&b, hash) == 0
          && strncmp(hash, "53fe0d4a81c8", 12) == 0);

    // un bloc 1 : valeurs de reference calculees a part
    Block b1;
    memset(&b1, 0, sizeof b1);
    b1.index = 1;
    b1.timestamp = 1700000100;
    digest_texte_hex("x", b1.prev_hash);
    digest_texte_hex("A", b1.merkle_root);
    b1.nonce = 42;
    check("bloc 1, nonce 42", block_hash(&b1, hash) == 0 && strncmp(hash, "c1801853b466", 12) == 0);
    b1.nonce = 43;
    check("bloc 1, nonce 43", block_hash(&b1, autre) == 0 && strncmp(autre, "995ff1d42ea3", 12) == 0);
    check("un autre nonce change le hash", strcmp(hash, autre) != 0);

    // --- erreurs ---
    check("block_hash : bloc NULL", block_hash(NULL, hash) == -1);
    check("block_hash : sortie NULL", block_hash(&b, NULL) == -1);
    check("block_genesis : NULL", block_genesis(NULL) == -1);

    if (echecs == 0) printf("tous les tests passent\n");
    else printf("%d echec(s)\n", echecs);
    return echecs != 0;
}