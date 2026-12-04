#ifndef BC_H
#define BC_H
#include <stddef.h>
#include <stdint.h>
#include<time.h>

/* 1 - les constantes de configuration*/

/* 1.1 : parametres de crypto et tailles de buffers */

#define BC_HASH_BYTES     32 /* taille d un digest sha-256 en octest*/
#define BC_HASH_HEX_LONG  65 /* 64 caractères hexa + '\0'*/
#define BC_MAX_ID_LONG    64 /* id de l utilisateur/ conatact */
#define BC_MAX_MAIL_LONG 128 /* mail de l emetteur */
#define BC_MAX_KEY_LONG  256 /* cle pub en b64*/
#define BC_MAX_SIG_LONG  512 /*signature en b64*/


/* 1.2 : parametres de la BC et du minage*/
#define BC_DIFFICULTE     3 /* difficulte =nbr de 0 en tete du hash */
#define BC_MAX_TRANSACT_PAR_BLOC 10 /* nbr max de transaction / bloc */
#define BC_MAX_BLOC    256 /* capacité max de la chaine */
#define BC_MAX_COMPTES  64 /* nbr max de compte */

/*1.3 : TOKEN */
#define BC_INSTITUTION_ID "INSTITUTION"
#define BC_TOKEN_INITIAL_DU_USER  100
#define BC_TOKEN_INITIAL_INSTIT 1000 /*solde initial de l institution  */
#define BC_TRANSACT_COUT 10 /*couts facture à l utilisateur */
#define BC_MINER_N 5 /* n < N */

/*1.4 : fichier boite de reception avec la phase 4*/
#define CERTIF_REQUEST_FILE "certif_requests.txt" 

/* 2- Types et structures de donnes */

/*2.1 : code evenement */
typedef enum {
    TR_NCK = 0,
    TR_RCK = 1,
    TR_NSK = 2,
    TR_RSK = 3,
    TR_REWARD = 4,
}TrType;

/*2.2 : strucutre d une transaction */
typedef struct {
    TrType type;
    char emet_id[BC_MAX_ID_LONG];
    char emet_mail[BC_MAX_MAIL_LONG];
    char pub_key[BC_MAX_KEY_LONG];
    char emet_sign_cle[BC_MAX_KEY_LONG];
    time_t timestamp; 
    int montant ; /* montant en token N pour user et n pour rewards*/
    char signature[BC_MAX_SIG_LONG];
    char tr_hash[BC_HASH_HEX_LONG];
}Transaction;

/*2.3 : FIFO des transactions en attente de minage */
typedef struct TrNode{
    Transaction tr;
    struct TransactNode *next;
}TrNode;

typedef struct {
    TrNode *head;
    TrNode *tail;
    size_t size;
}TrQueue;

/*2.4 : gestion des comptes*/
typedef struct {
    char id[BC_MAX_ID_LONG];
    char mail[BC_MAX_MAIL_LONG];
    int balance ;/*solde en token*/
    int est_institution; /* 1 : oui / 0 : non  */
}Compte;

typedef struct {
    Compte liste[BC_MAX_COMPTES];
    size_t count;
}RegistreCompte;

/*2.5 : structure d'un bloc */
typedef struct{
    uint32_t index ; /* num du bloc et 0 pour Genesis*/
    time_t timestamp ; /*hordotage */
    char prev_hash[BC_HASH_HEX_LONG];  /* hash sha-256 du bloc precedent */
    char merkle_root[BC_HASH_HEX_LONG]; 
    uint64_t nonce ; /*preuve de travail */
    char hash[BC_HASH_HEX_LONG]; /* hash sha-256 du bloc courrant*/
    char miner_id[BC_MAX_ID_LONG]; /*id du mineur*/
    Transaction transaction[BC_MAX_TRANSACT_PAR_BLOC];
    size_t nb_tr;
}Block;

/*2.6 : structure d un bc */
typedef struct {
    Block *blocs;    
    //Block blocks[BC_MAX_BLOC];
    size_t lenght;
    uint32_t difficulte;
}Blockchain;

#endif 