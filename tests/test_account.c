#include <stdio.h>
#include <assert.h>
#include "account.h"
#include "transaction.h"

int main(void){
    RegistreCompte registre ; 
    account_init(&registre);

    /*test 1 : verif de l instit */
    Compte *inst = account_find(&registre , BC_INSTITUTION_ID);
    assert(inst != NULL && inst->balance == BC_TOKEN_INITIAL_INSTIT);

    /*test 2 : creation d un user alice = 100 token*/
    Compte *alice = account_get_ou_creat(&registre ,"alice" , "alice@univ.fr");
    assert(alice != NULL && alice->balance == BC_TOKEN_INITIAL_DU_USER);
    assert(account_peut_payer(&registre , "alice" ,  BC_TRANSACT_COUT) == 1);

    /* test 3:alice paie 10 tokens à l institu*/
    Transaction tr_cert;
    tr_create_certif(&tr_cert , TR_NCK , "alice", "alcie@univ.fr" ,"PUB" , "SIG" , 100);
    assert(account_application_tr(&registre , &tr_cert) == 0 );
    assert(alice->balance == 90);
    assert(inst->balance == 1010);

    /* test 4 : l institu verse 5 token au mineur bob (recompense)*/
    Transaction tr_rew;
    tr_create_reward(&tr_rew, "bob",BC_MINER_N,  101);
    assert(account_application_tr(&registre, &tr_rew) == 0);

    Compte *bob = account_find(&registre, "bob");
    assert(bob != NULL && bob->balance == 105); /* 100 du debut  + 5 recompense */
    assert(inst->balance == 1005);


    /* test 5 : si le solde est insufisant -> refus */
    alice->balance = 5;
    assert(account_peut_payer(&registre , "alcie" ,  BC_TRANSACT_COUT) == 0);
    assert(account_application_tr(&registre , &tr_cert) == -1 );

    account_affichage(&registre);
    printf(" ok tous les tests de account.c passent \n");
    return 0;
}