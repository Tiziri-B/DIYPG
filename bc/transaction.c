#include "transaction.h"
#include "hash_hexa.h"
#include "sha256.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sign.h"


/* fct static  pour la copie d une chaine dans un tableau de taille fixe sans debordement et fini par '0\' */
static void copie_chaine(char *dest , const char  *src , size_t max_longeur ){
    if(!dest || max_longeur == 0 ) return ;
    if(!src) {
        dest[0] = '\0'; 
        return ; 
    }
    snprintf(dest , max_longeur , "%s", src);
}

/*decouper une chaine selon les '|' */
static char *decoupage(char **curseur){
    if(!curseur || !*curseur){ return NULL ;}

        char *debut= *curseur;
        char *sep = strchr(debut , '|');
        if(sep){
            *sep = '\0';
            *curseur = sep +1; 
        }else {
            *curseur = NULL;
        }
        return debut;
    }


/* convertir un trtype vers du texte ( ecrire et affichage de fichier) */
const char *tr_type_to_string(TrType type){
    switch(type){
        case TR_NCK :  return "NCK";
        case TR_RCK : return "RCK";
        case TR_NSK : return "NSK";
        case TR_RSK : return "RSK";
        case TR_REWARD : return "REWARD";
        default: return "INCONNU";
    }
}

/* convertir du texte vers un trtype ( lecture sur fichier )*/
int string_to_tr_type(const char *str , TrType *out_type){
    if(!str || !out_type) return -1;
    if(strcmp(str, "NCK") == 0 ) {*out_type =TR_NCK ; return 0; }
    if(strcmp(str, "RCK") == 0 ) {*out_type =TR_RCK ; return 0; }
    if(strcmp(str, "NSK") == 0 ) {*out_type =TR_NSK ; return 0; }
    if(strcmp(str, "RSK") == 0 ) {*out_type =TR_RSK ; return 0; }
    if(strcmp(str, "REWARD") == 0) { *out_type = TR_REWARD; return 0; }
    return -1; 
}

/* creer une transaction pour enregistrer une nvl clé ou en revoquer une */
int tr_create_certif(Transaction *tr , TrType type, const char *emet_id , const char *emet_mail , const char *pub_key , const char *emet_sign_cle , time_t timestamp){
    /* verifier les cas d erreurs*/
    if(!tr || !emet_id || !emet_mail || !pub_key) return -1;
    if(type == TR_REWARD) return -1;

    /* mettre tous les octets à zero au debut*/
    memset(tr , 0 , sizeof(Transaction));

    tr->type = type; 
    copie_chaine(tr->emet_id , emet_id, BC_MAX_ID_LONG);
    copie_chaine(tr->emet_mail , emet_mail, BC_MAX_MAIL_LONG);
    copie_chaine(tr->pub_key , pub_key, BC_MAX_KEY_LONG);
    copie_chaine(tr->emet_sign_cle , emet_sign_cle, BC_MAX_KEY_LONG);

    /* si un timestamp precis est fourni on le garde snn on prend l heure*/
    tr->timestamp = (timestamp > 0 ) ? timestamp : time(NULL);

    /*fixer le montant de 10 token automatiquement */
    tr->montant = BC_TRANSACT_COUT; 

    /* calcul de l empreinte unque de la transaction */
    return tr_calcul_hash(tr);
}

/*creer une transaction pour miner un nv bloc */
int tr_create_reward(Transaction *tr , const char *miner_id , int montant , time_t timestamp){
    if(!tr || !miner_id || montant <= 0 ) return -1; 
    memset(tr , 0 , sizeof(Transaction));
    tr->type = TR_REWARD; 
    copie_chaine(tr->emet_id , miner_id, BC_MAX_ID_LONG);
    copie_chaine(tr->emet_mail , BC_INSTITUTION_ID, BC_MAX_MAIL_LONG);
    tr->timestamp = (timestamp > 0 ) ? timestamp : time(NULL);
    tr->montant = montant;  
    return tr_calcul_hash(tr);
}

/*calculer l empreinte sha-256*/
int tr_calcul_hash(Transaction *tr){
    if(!tr) return -1;
    char payload[TAILLE_MAX_TR_LINE];
    /* etape 1 : concatenaton des données de la transaction en une seule chaine car sha256 hash des chaine et non des struct */
    int donnee= snprintf (payload , sizeof(payload), "%s|%s|%s|%s|%s|%ld|%d",
                    tr_type_to_string(tr->type),tr->emet_id,tr->emet_mail,tr->pub_key, tr->emet_sign_cle,(long)tr->timestamp,tr->montant);

   /* si la longuer ne correspond pas donc il manque
   un morceau de la chaine donc erreur */
  if(donnee < 0 || (size_t) donnee >= sizeof(payload)){
    return -1;
  }

  /* etape 2 : calucl du sha-256 : init puis update puis final */
  BYTE digest[SHA256_BLOCK_SIZE]; /* tableau pour ranger le resultat final */
  SHA256_CTX ctx; /*stuct qui garde les calcul */
  sha256_init(&ctx); /*traitment */
  sha256_update(&ctx, (const BYTE*)payload , (size_t)donnee);
  sha256_final(&ctx, digest);

  /* conversion des 32octets en 64 caractères*/
  return bytes_to_hexa(digest, SHA256_BLOCK_SIZE, tr->tr_hash, BC_HASH_HEX_LONG);
}


/*signer  la transaction */
int  tr_signature(Transaction *tr , const rsaKey_t *priv_key){
    if(!tr || !priv_key) return -1;

    /* calcul du hash */
    if(tr_calcul_hash(tr) != 0){
        return -1;
    }

    /*signer les 64 caracteres avec la cle prive */
    char *sig_b64 = NULL;

    /* faire un malloc pour ranger l adresse de la chaine b64 dans sig_b64*/
    if(signer_octets((const uint8_t *) tr->tr_hash, strlen(tr->tr_hash),priv_key , &sig_b64) != 0 || !sig_b64){
        return -1;
    }
   
    /*verifier la taille du resultat signé puis le copier dans la stucture + liberer la memo */
    if(strlen(sig_b64) >= BC_MAX_SIG_LONG){
        free(sig_b64);
        return -1;
    }

    copie_chaine(tr->signature, sig_b64, BC_MAX_SIG_LONG);
    free(sig_b64);
    return 0 ; 
}

/*verifier l authentification de la transaction  = verifer que le hash est correct && la cle pub correspond */
int tr_verification(const Transaction * tr, const rsaKey_t *pub_key){
    if(!tr) return -1;

    /* 1 : verifier le hash */

    Transaction copie = *tr; /* faire une copie locale et refaire le hash dessus*/
    if(tr_calcul_hash(&copie) != 0 ){
        return -1;
    }
    if(strcmp(tr->tr_hash, copie.tr_hash) != 0){
        return -1; 
    }

    /* 2 : si c une reward --> pas de signature */
    if(tr->type == TR_REWARD){
        return 0 ;
     }

     /*  pour nck rck nsk rsk il faut une clé pub non nulle et une signature non vide */
     if(!pub_key || tr->signature[0] == '\0'){
        return -1;
     }
     
     /* verifier la signature rsa*/
     if(verifier_octets((const uint8_t *) tr->tr_hash , strlen(tr->tr_hash), tr->signature, pub_key) != 0 ){
        return -1;
     }
     return 0 ; 
}

/*  ecrire les champs de la transaction sur une ligne */
int tr_serialisation(const Transaction * tr , char *out_buf , size_t out_size){
    if( !tr || !out_buf || out_size == 0 ) return -1;
    int n = snprintf(out_buf,out_size, "%s|%s|%s|%s|%s|%ld|%d|%s|%s",
            tr_type_to_string(tr->type),tr->emet_id,tr->emet_mail,tr->pub_key,
            tr->emet_sign_cle,(long)tr->timestamp,tr->montant, tr->signature, tr->tr_hash);
   if( n < 0 || (size_t)n >= out_size ){
    return -1;
   }
   return 0; 
}

/*relire une ligne pour remplir la struct d une transaction */
int tr_deserialisation(const char *line , Transaction *tr){
    if(!line || !tr) return -1;

    char buf[TAILLE_MAX_TR_LINE];
    /* copier line dans un buffer et remplacer | par '\0'*/
    if(strlen(line) >= sizeof(buf)) return -1; 

    strcpy(buf , line);
    buf[strcspn(buf , "\r\n")] = '\0';
    char *curseur = buf;
    char *f_type =decoupage(&curseur);
    char *f_id = decoupage(&curseur);
    char *f_mail = decoupage(&curseur);
    char *f_pub= decoupage(&curseur);
    char *f_sign_c = decoupage(&curseur);
    char *f_ts = decoupage(&curseur);
    char *f_mont = decoupage(&curseur);
    char *f_sig = decoupage(&curseur);
    char *f_hash= decoupage(&curseur);
   
    if(!f_type || !f_id || !f_mail || !f_pub || !f_sign_c ||
        !f_ts || !f_mont || !f_sig || !f_hash || curseur != NULL){
            return -1;
        }
    TrType analys_type;
    if(string_to_tr_type(f_type, &analys_type) != 0 ) return -1;

    /* mettre tous les octets à zero au debut*/
    memset(tr , 0 , sizeof(Transaction));
    tr->type = analys_type; 

    /* conversion le type texte en TrType */
    copie_chaine(tr->emet_id ,f_id, BC_MAX_ID_LONG);
    copie_chaine(tr->emet_mail , f_mail, BC_MAX_MAIL_LONG);
    copie_chaine(tr->pub_key , f_pub, BC_MAX_KEY_LONG);
    copie_chaine(tr->emet_sign_cle ,f_sign_c, BC_MAX_KEY_LONG);

    /* conversion les chaines num en intg base 10 */
    tr->timestamp = (time_t)strtol(f_ts, NULL , 10);
    tr->montant   = (int)strtol(f_mont, NULL, 10);
    copie_chaine(tr->signature, f_sig, BC_MAX_SIG_LONG);
    copie_chaine(tr->tr_hash, f_hash, BC_HASH_HEX_LONG);

    return 0; 
}

/*lecture d une ligne du fichier txt et la rendre en transaction */
int tr_txt_to_transaction(const char *line , Transaction *tr){
    
    if(!line || !tr) return -1;
    char buf[TAILLE_MAX_TR_LINE];
    if(strlen(line) >= sizeof(buf)) return -1;
    strcpy(buf , line);
    buf[strcspn(buf , "\r\n")] = '\0';
    
    /* lecture des champs ecrit sur le fichier txt par cmd_certif.c */
    char *curseur = buf;
    char *f_code = decoupage(&curseur);
    char *f_id = decoupage(&curseur);
    char *f_pub = decoupage(&curseur);
    char *f_ts = decoupage(&curseur);
    char *f_sig = decoupage(&curseur);

    if (!f_code || !f_id || !f_pub || !f_ts || !f_sig || curseur != NULL) {
        return -1;
    }

    TrType type;
    if(string_to_tr_type(f_code , &type) != 0  || type == TR_REWARD) {
        return -1;
    }

    time_t ts = (time_t)strtol(f_ts, NULL,10 );
    /* construction d une transaction avec montant =10 et calcul du tr_hash */
    if(tr_create_certif(tr , type, f_id, f_id , f_pub , "", ts) != 0 ){
        return -1; 
    }
    /* mettre la signature du fichier */
    copie_chaine(tr->signature , f_sig, BC_MAX_SIG_LONG);
    return 0 ; 
}

/* affichage sur le terminal */
void tr_affichage(const Transaction *tr){
    if(!tr) return; 
    printf("transaction [%s]\n", tr_type_to_string(tr->type));
    printf("emetteur  : %s (%s)\n", tr->emet_id, tr->emet_mail);
    printf("  montant   : %d tokens\n", tr->montant);
    printf("  cle  pub   : %s\n", tr->pub_key[0] ? tr->pub_key : "(aucune)");
    printf("  cle sign  : %s\n", tr->emet_sign_cle[0] ? tr->emet_sign_cle : "(aucune)");
    printf("  timestamp : %ld\n", (long)tr->timestamp);
    printf("  signature : %.32s%s\n", tr->signature, strlen(tr->signature) > 32 ? "..." : "");
    printf("  hash      : %s\n", tr->tr_hash);
}