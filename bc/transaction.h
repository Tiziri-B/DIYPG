#ifndef TRANSACTION_H
#define TRANSACTION_H
#include "bc.h"
#include "rsa_common_header.h"
#define TAILLE_MAX_TR_LINE 2048 

/* convertir un trtype vers du texte ( ecrire et affichage de fichier )
expl : TR_NCK ----> "NCK"*/

const char *tr_type_to_string(TrType type);

/* convertir du texte vers un trtype ( lecture sur fichier )*/

int string_to_tr_type(const char *str , TrType *out_type);

/* creer une transaction pour enregistrer une nvl clé ou en revoquer une */
int tr_create_certif(Transaction *tr , TrType type, const char *emet_id , const char *emet_mail , const char *pub_key , const char *emet_sign_cle , time_t timestamp);

/*creer une transaction pour miner un nv bloc */
int tr_create_reward(Transaction *tr , const char *miner_id , int montant , time_t timestamp);

/*calculer l empreinte sha-256*/
int tr_calcul_hash(Transaction *tr);

/*signer  la transaction */
int tr_signature(Transaction *tr , const rsaKey_t * Priv_key);

/*verifier l authentification de la transaction  = verifer que le hash est correct && la cle pub correspond */
int tr_verification(const Transaction * tr, const rsaKey_t *pub_key);

/*  ecrire les champs de la transaction sur une ligne */
int tr_serialisation(const Transaction * tr , char *out_buf , size_t out_size);

/*relire une ligne pour remplir la struct d une transaction */
int tr_deserialisation(const char *line , Transaction *tr);

/*lecture d une ligne du fichier txt et la rendre en transaction */
int tr_txt_to_transaction(const char *line , Transaction *tr);

/* affichage sur le terminal */
void tr_affichage(const Transaction *tr);

#endif



