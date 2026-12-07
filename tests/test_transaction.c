#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "transaction.h"
#include "rsa_keys.h"

static int echecs = 0 ;

static void check(const char *nom , int condition ){
    if(condition){
        printf(" ok %s\n", nom);
    }else {
        printf("echec %s\n", nom);
        echecs++;
    }
}

int main(void){
    Transaction tr, tr_lu, rew;
    char ligne[TAILLE_MAX_TR_LINE];

    /* 1 : creation d une transaction de certificat*/
    int creatTr= tr_create_certif(&tr , TR_NCK, "alice", "alice@univ.fr", "PUBKEY_ALICE_B64", "SIGNKEY_ALICE_B64", 1700000000);
    check("tr_create_certif retourne 0 " , creatTr == 0 );
    check("le montant auto est == BC_TRANSACT_COUT", tr.montant == BC_TRANSACT_COUT);
    check("hash SHA-256 fait 64 caractères" , strlen(tr.tr_hash) == 64);

    /* 2 : generation de cles */
    rsaKey_t pub, priv;
    memset(&pub, 0, sizeof(pub));
    memset(&priv, 0, sizeof(priv));
    check("generateKeysBlock retourne 0", generateKeysBlock(&pub, &priv) == 0);
    
    /* 3 : signature*/
    check("tr_signature retourne 0 " , tr_signature(&tr , &priv) == 0 );
    check("signature non vide ", strlen(tr.signature) > 0 );
    check("tr_verification avec bonne cle pub" , tr_verification(&tr , &pub) == 0);

    /* 4 : test d erreur*/
    Transaction tr_faux= tr; 
    tr_faux.montant = 999 ; 
    check("tr_verification erroné " , tr_verification(&tr_faux  , &pub) == -1);

   /* 5 :  serialisation*/
    check("tr_serialisation retourne 0", tr_serialisation(&tr, ligne, sizeof(ligne)) == 0);
    check("tr_deserialisation retourne 0", tr_deserialisation(ligne, &tr_lu) == 0);
    check("type pareil  apres deserialisation", tr_lu.type == tr.type);
    check("emet_id pareil ", strcmp(tr_lu.emet_id, tr.emet_id) == 0);
    check("montant pareil ", tr_lu.montant == tr.montant);
    check("hash pareil", strcmp(tr_lu.tr_hash, tr.tr_hash) == 0);
    check("signature pareil ", strcmp(tr_lu.signature, tr.signature) == 0);
    check("tr_verification marche apres deserialisation", tr_verification(&tr_lu, &pub) == 0);


    /* 6 : transaction reward*/
    check("tr_create_reward retourne 0 " ,tr_create_reward(&rew, "mineur1" , 50 ,1700000100 ) == 0 );
    check("reward type == TR_REWARD", rew.type == TR_REWARD);
    check("tr_verification marche sur reward sans cle ", tr_verification(&rew, NULL) == 0);

    /* pahse 4 (txt)*/
    const char *ligne_txt = "NSK|bob|PUB_BOB_B64|1700000200|SIG_BOB_B64";
    Transaction tr_txt;
    check("tr_txt_to_transaction retourne 0", tr_txt_to_transaction(ligne_txt, &tr_txt) == 0);
    check("type == TR_NSK", tr_txt.type == TR_NSK);
    check("signature recuperee", strcmp(tr_txt.signature, "SIG_BOB_B64") == 0);

    /* 7  affichage */
    printf("\n affichage de la transaction \n");
    tr_affichage(&tr);

    printf("\n le resulat est  : %d echecs \n", echecs);
    return echecs == 0 ? 0 : 1;

}