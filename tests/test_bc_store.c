#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "check.h"
#include "bc_helpers.h"
#include "bc_store.h"
#include "chain_check.h"

#define FICHIER "build/bc_test.dat"

// Remplace la premiere occurrence de 'avant' par 'apres' (meme longueur) dans un fichier texte
static int modifier_fichier(const char *path, const char *avant, const char *apres)
{
    FILE *f = fopen(path, "r+");
    char *buf, *p;
    long taille;

    if (f == NULL)
        return -1;
    fseek(f, 0, SEEK_END);
    taille = ftell(f);
    rewind(f);
    buf = calloc((size_t)taille + 1, 1);
    if (fread(buf, 1, (size_t)taille, f) != (size_t)taille || (p = strstr(buf, avant)) == NULL) {
        free(buf);
        fclose(f);
        return -1;
    }
    memcpy(p, apres, strlen(apres));
    rewind(f);
    fwrite(buf, 1, (size_t)taille, f);
    fclose(f);
    free(buf);
    return 0;
}

int main(void)
{
    Blockchain c, c2;
    RegistreCompte reg;
    TrQueue file;
    keyPair_t k_alice, k_bob;
    char mineur[BC_MAX_ID_LONG], avant[9];
    size_t bloc = 0, i;
    int pareil = 1;

    srand(7);
    chain_init(&c);
    c.difficulte = 2;
    account_init(&reg);
    tr_queue_init(&file);
    creer_utilisateur(&reg, "alice", &k_alice);
    creer_utilisateur(&reg, "bob", &k_bob);
    envoyer_demande(&reg, &file, "alice", &k_alice, TR_NCK, "CLE_ALICE");
    envoyer_demande(&reg, &file, "bob", &k_bob, TR_NCK, "CLE_BOB");
    verifier("minage du bloc 1", miner_un_bloc(&c, &reg, &file, mineur) == 0);
    envoyer_demande(&reg, &file, "alice", &k_alice, TR_RCK, "CLE_ALICE");
    verifier("minage du bloc 2", miner_un_bloc(&c, &reg, &file, mineur) == 0);

    // sauvegarde puis rechargement 
    verifier("sauvegarde", bc_save(FICHIER, &c) == STORE_OK);
    verifier("chargement", bc_load(FICHIER, &c2) == STORE_OK);
    verifier("meme nombre de blocs", c2.lenght == c.lenght);
    verifier("meme difficulte", c2.difficulte == c.difficulte);
    for (i = 0; i < c2.lenght; i++) {
        if (strcmp(c2.blocs[i].hash, c.blocs[i].hash) != 0
            || c2.blocs[i].nb_tr != c.blocs[i].nb_tr
            || c2.blocs[i].nonce != c.blocs[i].nonce
            || strcmp(c2.blocs[i].miner_id, c.blocs[i].miner_id) != 0)
            pareil = 0;
    }
    verifier("les blocs recharges sont identiques (hash, nonce, mineur, nb de transactions)", pareil);
    verifier("la chaine rechargee est valide", chain_check(&c2, &bloc) == CHAIN_OK);
    chain_free(&c2);

    // fichiers incorrects 
    verifier("fichier inexistant = STORE_ERR_FILE", bc_load("build/nexiste_pas.dat", &c2) == STORE_ERR_FILE);
    verifier("argument NULL = STORE_ERR_ARG", bc_load(NULL, &c2) == STORE_ERR_ARG);

    
    FILE *f = fopen(FICHIER, "w");
    fprintf(f, "n'importe quoi\n");
    fclose(f);
    
    verifier("mauvais en-tete = STORE_ERR_FORM", bc_load(FICHIER, &c2) == STORE_ERR_FORM);

    bc_save(FICHIER, &c);
    
    // on coupe le fichier 
    f = fopen(FICHIER, "r");
    char l1[4096], l2[4096];
    fgets(l1, sizeof l1, f);
    fgets(l2, sizeof l2, f);
    fclose(f);
    f = fopen(FICHIER, "w");
    fputs(l1, f);
    fputs(l2, f);
    fclose(f);
    
    verifier("fichier tronque = STORE_ERR_FORM", bc_load(FICHIER, &c2) == STORE_ERR_FORM);

    // fichier falsifie : on change le debut du hash d'une transaction 
    bc_save(FICHIER, &c);
    strncpy(avant, c.blocs[1].transaction[0].tr_hash, 8);
    avant[8] = '\0';
    verifier("modification du fichier", modifier_fichier(FICHIER, avant, strcmp(avant, "ffffffff") ? "ffffffff" : "eeeeeeee") == 0);
    verifier("le fichier falsifie se charge...", bc_load(FICHIER, &c2) == STORE_OK);
    verifier("...mais chain_check le refuse", chain_check(&c2, &bloc) != CHAIN_OK);
    chain_free(&c2);

    remove(FICHIER);
    chain_free(&c);
    tr_queue_clear(&file);
    printf("%d echec(s)\n", nbEchecs);
    return nbEchecs != 0;
}
