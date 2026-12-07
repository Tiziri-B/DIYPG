#ifndef ACCOUNT_H
#define ACCOUNT_H
#include "bc.h"


/* initialisation du 1er compte  institution avec 1000 tokens */
void account_init(RegistreCompte *registre);

/*trouver un compte par son id */
Compte *account_find(const RegistreCompte * registre , const char *id);

/*creer un nv compte user avec 100 token / institution  */
Compte *account_create(RegistreCompte *reg, const char *id, const char *mail, int est_institution);

/* recupere le compte s il exoste ou creer un compte user */
Compte *account_get_ou_creat(RegistreCompte *registre , const char *id , const char *mail);

/* rechercher du compte pour payer = si le compte a au moins a montant */
int account_peut_payer(const RegistreCompte *registre , const char *id , int montant);

/*appliquer une transaction */
int account_application_tr(RegistreCompte *registre , const Transaction *tr);

/*appliquer sur un bloc miner */
int account_application_bloc(RegistreCompte *registre , const  Block *b);

/*affichage */
void  account_affichage(const RegistreCompte * registre);

#endif