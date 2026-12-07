#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "bc.h"
#include "transaction.h"
#include "queue.h"
#include "account.h"
#include "block.h"
#include "miner.h"
#include "chain.h"
#include "chain_check.h"

/* le main de la phse 5 a un menu qui assemble toute la chaine de certification*/

/* fct static pour la lecture depuis stdin ligne par ligne*/ 
static void lecture_ligne(const char *invite , char *buf, size_t taille){
 printf("%s" , invite);
 fflush(stdout);
 if(fgets(buf , (int)taille, stdin) == NULL){
    buf[0] = '\0';
    return ; 
 }
 buf[strcspn(buf , "\r\n")] = '\0';
}


/*fct static pour afficher un blc et ses transactions*/

static void affichage_bloc(const Block *b){
    if(!b) return ; 
    printf("\n--- BLOC #%u ---\n" , b->index);
    printf(" timestamp : %ld\n", (long)b->timestamp);
    printf(" prev hash  : %.16s....\n", b->prev_hash);
    printf(" merkle root : %.16s...\n", b->merkle_root);
    printf(" Nonce : %llu\n ",(unsigned long long) b->nonce);
    printf(" hash : %s\n", b->hash);
    printf(" transaction (%zu) : \n", b->nb_tr);
    for(size_t i = 0 ; i < b->nb_tr ; i++){
        const Transaction *t = &b->transaction[i];
        printf(" [%zu] %-6s |emet =%-12s |montant =%2d | cle=%.20s\n" , i , tr_type_to_string(t->type) , t->emet_id , t->montant , t->pub_key[0] ? t->pub_key : "-");   
    }
}


/* 1 : creer une nvl transaction et la mettre  en file*/

static void menu_creer_transaction(TrQueue *queue , RegistreCompte *registre){
    char code_str[16], id[BC_MAX_ID_LONG] , mail[BC_MAX_MAIL_LONG],cle[BC_MAX_KEY_LONG];
    TrType type;
    lecture_ligne(" type d 'evenmt ( NCK/RCK/NSK/RSK) : " , code_str, sizeof(code_str));
    if(string_to_tr_type(code_str , &type) != 0 || type ==TR_REWARD){
        printf(" ERREUR : Type invalide \n");
        return ; 
    }
    lecture_ligne("id user : " , id , sizeof(id));
    lecture_ligne("email  user : " , mail, sizeof(mail));
    lecture_ligne("cle publique ( base64) : " , cle , sizeof(cle));

    if(id[0] == '\0' || cle[0] == '\0'){
        printf(" ERREUR: id et cle obbligatoires \n");
        return ;
    }

    /* creer un compte user a 100 tokens s il  exite âs deja*/
    Compte *c = account_get_ou_creat(registre , id , mail);
    if(!c){
        printf("ERREUR : registe plein \n");
        return ;
    }
    if(!account_peut_payer(registre , id ,BC_TRANSACT_COUT)){
        printf("ERREUR : solde insuffisant pour '%s' ( %d token < %d). \n" , id , c->balance , BC_TRANSACT_COUT);
        return ;
    }
     
    Transaction tr;
    if(tr_create_certif(&tr , type, id , mail ,cle , "" , time(NULL)) != 0){
        printf("ERREUR : impossible de creer une transaction \n");
        return ;
    }

    if(tr_queue_push(queue  ,&tr) != 0){
        printf("ERREUR :  File d attente pleine \n");
        return ;
    }

    printf("OK : transaction %s pour '%s'  ajoutee a la file en attente de minage \n" , code_str , id);
}


/*  2 : charger les requettes par l interprete (phase 4 )*/
static void menu_charger_fichier(TrQueue *queue , RegistreCompte *registre){
    char chemin[256];
    lecture_ligne("fichier de requettes ( certif_requets.txt) : " , chemin, sizeof(chemin));
    if(chemin[0] == '\0'){
        strcpy(chemin , CERTIF_REQUEST_FILE);
    }

    TrQueue tmp; 
    tr_queue_init(&tmp);
    int n = tr_queue_load_from_file(&tmp, chemin);
    if(n < 0 ){
        printf("ERREUR : impossible d ouvrir le fichier txt '%s'\n "  ,chemin);
        return ; 
    }

    int acceptees = 0 ; 
    Transaction tr;
    while(tr_queue_pop(&tmp, &tr) == 0 ){
        account_get_ou_creat(registre , tr.emet_id , tr.emet_mail);
        if(account_peut_payer(registre , tr.emet_id , BC_TRANSACT_COUT)){
            if(tr_queue_push(queue , &tr) == 0 ){
                acceptees++;
            } 
        }else {
            printf(" ERREUR : solde insuffisant pour '%s' \n" ,tr.emet_id);
        }
    }
    printf(" OK : %d%d transactions(s) chargees dans la file \n"  ,acceptees , n);
}


/* 3  : miner tous les blocs de la file*/
static void menu_miner(Blockchain *chain , TrQueue *queue ,  RegistreCompte *registre){
    if(tr_queue_is_empty(queue)){
        printf(" la file d attente est vide et y a rien a miner \n");
        return ; 
    }
    while(!tr_queue_is_empty(queue)){
        const Block *prev = chain_get(chain , chain->lenght -1);
        char miner_id[BC_MAX_ID_LONG];

        if(pick_miner(registre  ,miner_id) != 0){
            printf(" ERREUR : aucun user disponible pour miner \n");
            return ; 
        }

        Block bloc;

        if(block_from_queue(&bloc , prev , queue) != 0 ){
            printf(" ERREUR : impossible de construire le bloc \n");
            return ;
        }

        if(mine_block(&bloc, miner_id , chain->difficulte) != 0){
            printf(" ERREUR : impossible de miner\n");
            return ;
        }

        if(account_application_bloc(registre , &bloc) != 0 ){
            printf(" ERREUR : solde insuffisant lors de la validations des transactions\n");
            return ;
        }

        if(chain_add(chain, &bloc) != 0 ){
            printf(" ERREUR : Blockchain pleine\n");
            return ;
        }

        printf(" OK : bloc #%u mine par '%s' (nonce=%llu, hash=%.16s...)\n", bloc.index, miner_id, (unsigned long long)bloc.nonce, bloc.hash);
    }
}

/* 3 : recherche d une cle /id /  et status */
static void menu_chercher_cle(const Blockchain *chain) {
    char cible[BC_MAX_KEY_LONG];
    lecture_ligne("taper une cle publique  OU un id  utilisateur : ", cible, sizeof(cible));
    if (cible[0] == '\0') return;

    int trouve = 0;
    int revoquee = 0;

    for(size_t i = 1 ; i < chain->lenght ; i++){
        const Block *b  = chain_get(chain , i);
        for(size_t j =  0 ; j < b->nb_tr ; j++){
            const Transaction *t = &b->transaction[j];
            if(t->type == TR_REWARD) continue ;
            
            if (strcmp(t->pub_key, cible) == 0 || strcmp(t->emet_id, cible) == 0) {
                trouve = 1;
                printf("  Bloc #%u | %-4s | propritaire : %s (%s) | cle: %s | date: %ld\n",b->index, tr_type_to_string(t->type),t->emet_id, t->emet_mail, t->pub_key, (long)t->timestamp);
                if (strcmp(t->pub_key, cible) == 0) {
                    revoquee = (t->type == TR_RCK || t->type == TR_RSK) ? 1 : 0;
                }
            } 
       }
    }
    if(!trouve){
        printf(" aucun enregistrement trouve pour '%s' \n" , cible);
    }else {
        printf("status final : %s\n" , revoquee ? "REVOQUEE" : "ACTIVE");
    }
}

int main(void){
    srand((unsigned int)time(NULL));
    Blockchain chain; 
    if (chain_init(&chain) != 0) {
        fprintf(stderr, "ERREUR : initialisation blockchain.\n");
        return 1;
    }

    RegistreCompte registre ;
    account_init(&registre);

    TrQueue queue;
    tr_queue_init(&queue);

    char choix[16];
    int quitter = 0;

    while (!quitter) {
        printf("\n========= BLOCKCHAIN DIYPG =========\n");
        printf("blocs: %zu | transactions en file: %zu | comptes: %zu\n",chain.lenght, tr_queue_size(&queue), registre.count);
        printf("  1. creer une transaction : NCK / RCK / NSK / RSK\n");
        printf("  2. charger les requetes depuis un fichier txt  ph4 \n");
        printf("  3. miner les transactions en file\n");
        printf("  4. afficher toute la blockchain\n");
        printf("  5. afficher un bloc par son num\n");
        printf("  6. afficher les soldes des comptes\n");
        printf("  7. chercher une cle / un user /  une revocation\n");
        printf("  8. verifier l'integrite de la blockchain\n");
        printf("  0. quitter\n");
        lecture_ligne("votre choix : ", choix, sizeof(choix));

        switch (atoi(choix)) {
            case 1:
                menu_creer_transaction(&queue, &registre);
                break;
            case 2:
                menu_charger_fichier(&queue, &registre);
                break;
            case 3:
                menu_miner(&chain, &queue, &registre);
                break;
            case 4:
                for (size_t i = 0; i < chain.lenght; i++) {
                    affichage_bloc(chain_get(&chain, i));
                }
                break;
            case 5: {
                char num_str[16];
                lecture_ligne("num  du bloc : ", num_str, sizeof(num_str));
                size_t idx = (size_t)strtoul(num_str, NULL, 10);
                const Block *b = chain_get(&chain, idx);
                if (!b) printf("ERREUR  bloc #%zu inexistant.\n", idx);
                else affichage_bloc(b);
                break;
            }
            case 6:
                account_affichage(&registre);
                break;
            case 7:
                menu_chercher_cle(&chain);
                break;
            case 8: {
                size_t bloc_err = 0;
                int res = chain_check(&chain, &bloc_err);
                if (res == CHAIN_OK) {
                    printf("OK blockchain valide (%zu blocs).\n", chain.lenght);
                } else {
                    printf(" ERREUR :  au bloc #%zu : %s\n",bloc_err, chain_check_msg(res));
                }
                break;
            }
            case 0:
                quitter = 1;
                break;
            default:
                printf("invalide.\n");
                break;
        }
    }

    tr_queue_clear(&queue);
    chain_free(&chain);
    return 0;
}