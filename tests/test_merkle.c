#include <stdio.h>
#include <string.h>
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

/* Remplit les transactions : le tr_hash de la i-eme est le SHA-256 de la i-eme lettre. */
static void preparer(Transaction *tr, const char *lettres)
{
    size_t i;
    char texte[2];

    for (i = 0; lettres[i] != '\0'; i++) {
        texte[0] = lettres[i];
        texte[1] = '\0';
        memset(&tr[i], 0, sizeof tr[i]);
        digest_texte_hex(texte, tr[i].tr_hash);
    }
}

/* Vrai si la racine de ces lettres commence par 'debut'. */
static int racine_commence_par(const char *lettres, const char *debut)
{
    Transaction tr[BC_MAX_TRANSACT_PAR_BLOC];
    char root[BC_HASH_HEX_LONG];

    preparer(tr, lettres);
    if (merkle_root(tr, strlen(lettres), root) != 0)
        return 0;
    return strncmp(root, debut, strlen(debut)) == 0;
}

int main(void)
{
    Transaction tr[BC_MAX_TRANSACT_PAR_BLOC];
    char root[BC_HASH_HEX_LONG];
    char autre[BC_HASH_HEX_LONG];

    /* ---- cas normaux (valeurs de reference calculees a part) ---- */
    merkle_root(NULL, 0, root);
    check("0 transaction : 64 zeros",
          strcmp(root, "0000000000000000000000000000000000000000000000000000000000000000") == 0);
    check("1 transaction (A)", racine_commence_par("A", "559aead0"));
    check("2 transactions (A B)", racine_commence_par("AB", "b30ab174"));
    check("3 transactions : C est duplique", racine_commence_par("ABC", "bd144551"));
    check("4 transactions", racine_commence_par("ABCD", "50a50483"));
    check("5 transactions : impair a deux niveaux", racine_commence_par("ABCDE", "2db17902"));
    check("10 transactions (le maximum)", racine_commence_par("ABCDEFGHIJ", "c668a044"));

    /* ---- une transaction modifiee change la racine ---- */
    preparer(tr, "ABC");
    merkle_root(tr, 3, root);
    preparer(tr, "ABD");
    merkle_root(tr, 3, autre);
    check("ABC et ABD : racines differentes", strcmp(root, autre) != 0);
    check("ABD : valeur attendue", strncmp(autre, "efbe76d7", 8) == 0);

    /* ---- erreurs ---- */
    check("11 transactions : refuse", merkle_root(tr, 11, root) == -1);

    memset(&tr[0], 0, sizeof tr[0]);   /* tr_hash vide */
    check("tr_hash vide : refuse", merkle_root(tr, 1, root) == -1);

    check("racine NULL : refuse", merkle_root(tr, 1, NULL) == -1);

    if (echecs == 0)
        printf("tous les tests passent\n");
    else
        printf("%d echec(s)\n", echecs);
    return echecs != 0;
}