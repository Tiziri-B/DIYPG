#include "account.h"
#include <stdio.h>
#include <string.h>

/* balance = solde de token d un compte */


/* initialisation du 1er compte  institution avec 1000 tokens */
void account_init(RegistreCompte *registre){
    if( !registre) return ; 
    memset(registre , 0  ,sizeof(RegistreCompte));
    account_create(registre , BC_INSTITUTION_ID , "institution@diypg.local", 1);
}


/*trouver un compte par son id */
Compte *account_find(const RegistreCompte * registre , const char *id){

    /*parcours la liste des regsitre */
    if(!registre || !id) return NULL;
    for(size_t i = 0 ; i <registre->count ; i++){
        if(strcmp(registre->liste[i].id , id) == 0 ){
            return (Compte*)&registre->liste[i];
        }
    }
    return NULL;
}

/*creer un nv compte user avec 100 token / institution  */
Compte *account_create(RegistreCompte *registre, const char *id, const char *mail, int est_institution){
    if( !registre || !id|| registre->count >= BC_MAX_COMPTES){
        return NULL;
    }

    /* pas faire de doublons*/
    Compte *doublon = account_find(registre , id);
    if(doublon){ 
        return doublon ;
    }
    /* ajout a la liste */
    Compte *c = &registre->liste[registre->count];
    memset(c , 0 , sizeof(Compte));
    /* ajout un id et un mail */
    snprintf(c->id , BC_MAX_ID_LONG , "%s", id);
    if(mail){
        snprintf(c->mail, BC_MAX_MAIL_LONG , "%s", mail);
    }
    c->est_institution = est_institution ? 1 : 0 ; 
    c->balance = est_institution ? BC_TOKEN_INITIAL_INSTIT : BC_TOKEN_INITIAL_DU_USER;
    registre ->count++;
   return c;
}


/* recupere le compte s il exoste ou creer un compte user */
Compte *account_get_ou_creat(RegistreCompte *registre , const char *id , const char *mail){
    if(!registre || !id) return NULL;

    /* chercher le compte s il existe ou pas */
    Compte *c = account_find(registre , id);
    if(c){
        return c ;
    }
 
    /* snn en creer un */
    int est_inst= (strcmp(id , BC_INSTITUTION_ID ) == 0 ) ? 1 : 0 ;
    return account_create(registre , id , mail, est_inst);
}


/* rechercher du compte pour payer = si le compte a au moins a montant */
int account_peut_payer(const RegistreCompte *registre , const char *id , int montant){
    if(!registre || !id || montant < 0) return 0;
    Compte *c = account_find(registre , id);
    if(!c) return 0;
    return (c->balance >= montant) ? 1 :0 ;
}


/*appliquer une transaction */
int account_application_tr(RegistreCompte *registre , const Transaction *tr){
    if(!registre || !tr ) return -1;

     /* si c une institution on recup son id et le mineur */
    Compte *inst = account_find(registre , BC_INSTITUTION_ID);
    if(!inst) return -1;

   
    if(tr->type == TR_REWARD){
      /* l institution verse la recompense au mineur*/
      Compte *mineur = account_get_ou_creat(registre , tr->emet_id , tr->emet_mail);
      if(!mineur) return -1;
      /* on verifie si  institu a assez de token */
      if(inst->balance < tr->montant){
        return -1;
      }

      inst->balance -= tr->montant;
      mineur->balance += tr->montant;
      return 0;
    }

    /*l emmeteur paie l instituton */
    Compte *emetteur = account_get_ou_creat(registre , tr->emet_id, tr->emet_mail);
    if(!emetteur) return -1;

    int cout = (tr->montant > 0) ? tr->montant : BC_TRANSACT_COUT;
    if (emetteur->balance < cout) {
        return -1;
    }

    emetteur->balance -= cout;
    inst->balance += cout;
    return 0;

}

/*appliquer sur un bloc miner */
int account_application_bloc(RegistreCompte *registre , const  Block *b){
    if( !registre || !b) return -1;

    for(size_t i = 0 ; i < b->nb_tr ; i++){
        /* valider tt les mouvement financiers du bloc miné */
        if(account_application_tr(registre , &b->transaction[i]) != 0 ){
            return -1;
        }
    }
    return 0;
}

/*affichage de chaque id et mail et balance  */
void  account_affichage(const RegistreCompte * registre){
    if(!registre) return ;
    printf(" registre des comptes (%zu) \n" , registre->count);
    for(size_t i = 0 ; i < registre->count ; i++){
        const Compte *c = &registre->liste[i];
        printf(" %-15s | %-25s   | solde  : %4d tokens %s\n " , c->id , c->mail[0] ? c->mail : "-" , c->balance , c->est_institution ? "[INSTITUTION]" : "");
    }
}