#ifndef BC_HELPERS_H
#define BC_HELPERS_H

#include <stdlib.h>
#include <string.h>
#include "account.h"
#include "queue.h"
#include "block.h"
#include "miner.h"
#include "chain.h"
#include "transaction.h"
#include "rsa_keys.h"

// Cree un compte (100 tokens) et une paire de clefs pour signer
static int creer_utilisateur(RegistreCompte *reg, const char *id, keyPair_t *cles)
{
    if (account_create(reg, id, "x@x.fr", 0) == NULL)
        return -1;
    return generateKeysBlock(&cles->pubKey, &cles->privKey);
}

// Une personne envoie une demande : on la cree, on la signe, on la met en file, elle paie
static int envoyer_demande(RegistreCompte *reg, TrQueue *file, const char *id, const keyPair_t *cles, TrType type, const char *clef)
{
    Transaction tr;

    if (!account_peut_payer(reg, id, BC_TRANSACT_COUT))
        return -1;
    if (tr_create_certif(&tr, type, id, "x@x.fr", clef, "SIGNKEY", 0) != 0)
        return -1;
    if (tr_signature(&tr, &cles->privKey) != 0)
        return -1;
    if (tr_queue_push(file, &tr) != 0)
        return -1;
    return account_application_tr(reg, &tr);    
}

// On mine un bloc avec les demandes de la file.
static int miner_un_bloc(Blockchain *c, RegistreCompte *reg, TrQueue *file, char *mineur)
{
    static Block b;              
    Transaction recompense;

    if (pick_miner(reg, mineur) != 0)       
        return -1;                         
    if (block_from_queue(&b, chain_get(c, c->lenght - 1), file) != 0)  
        return -1;
    if (mine_block(&b, mineur, c->difficulte) != 0)                    
        return -1;
    if (chain_add(c, &b) != 0)                                         
        return -1;
    if (tr_create_reward(&recompense, mineur, BC_MINER_N, 0) != 0)     
        return -1;
    return account_application_tr(reg, &recompense);
}

#endif
