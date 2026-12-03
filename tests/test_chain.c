#include <stdio.h>
#include <string.h>
#include "chain.h"
#include "block.h"

static int echecs = 0;

static void check(const char *nom, int condition) {
    printf("%s  %s\n", condition ? "OK   " : "ECHEC", nom);
    if (!condition) echecs++;
}

int main(void) {
    Blockchain c;
    static Block b;     // static : un bloc est gros

    check("chain_init : succes", chain_init(&c) == 0);
    check("la chaine contient le genesis seul", c.lenght == 1);
    check("la difficulte vient de BC_DIFFICULTE", c.difficulte == BC_DIFFICULTE);
    check("chain_get(0) : le genesis", chain_get(&c, 0) != NULL && chain_get(&c, 0)->index == 0);
    check("chain_get(1) : n'existe pas", chain_get(&c, 1) == NULL);

    // on ajoute un bloc qui suit le genesis
    memset(&b, 0, sizeof b);
    b.index = 1;
    strcpy(b.prev_hash, chain_get(&c, 0)->hash);
    check("chain_add : succes", chain_add(&c, &b) == 0);
    check("la chaine a 2 blocs", c.lenght == 2);
    check("chain_get(1) : le bloc ajoute", chain_get(&c, 1) != NULL && chain_get(&c, 1)->index == 1);

    // la chaine garde une copie : changer b ensuite ne change pas la chaine
    b.index = 99;
    check("la chaine contient une copie du bloc", chain_get(&c, 1)->index == 1);

    // chaine pleine
    int ok = 1;
    while (c.lenght < BC_MAX_BLOC)
        if (chain_add(&c, &b) != 0) ok = 0;
    check("on peut remplir la chaine (256 blocs)", ok && c.lenght == BC_MAX_BLOC);
    check("chaine pleine : chain_add refuse (-3)", chain_add(&c, &b) == -3);

    // erreurs
    check("chain_init(NULL)", chain_init(NULL) == -1);
    check("chain_add : bloc NULL", chain_add(&c, NULL) == -1);
    check("chain_get : chaine NULL", chain_get(NULL, 0) == NULL);

    chain_free(&c);
    check("chain_free : blocs remis a NULL", c.blocs == NULL && c.lenght == 0);
    chain_free(NULL);   // ne doit pas planter
    check("chain_free(NULL) ne plante pas", 1);

    if (echecs == 0) printf("tous les tests passent\n");
    else printf("%d echec(s)\n", echecs);
    return echecs != 0;
}