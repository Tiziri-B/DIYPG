#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "b64_file.h"
#include "cmd_certif.h"
#include  "cmd_keys.h"
#include "sign.h"
#include "cmd_crypto.h"


/* recherche une cle de type sign */
static KeyEntry *trouver_cle_signature(KeyRing *kr, KeyEntry *target) {
    if (strcmp(target->type, KEY_TYPE_SIGN) == 0) {
        return target;
    }
    for (int i = 0; i < kr->count; i++) {
        if (strcmp(kr->entries[i].type, KEY_TYPE_SIGN) == 0) {
            return &kr->entries[i];
        }
    }
    return NULL;
}

static int envoie_certif_request( KeyRing *kr , const char *key_id , int is_revoke){
    if (!kr || !key_id){ 
        return KR_ERR_PTR;
    }

    /* 1 rechrche de l id */
    KeyEntry *entry = keyring_find(kr, key_id);
    if (!entry) {
        fprintf(stderr, "erreur : id '%s' pas trouve.\n", key_id);
        return KR_ERR_NOTFOUND;
    }

    KeyEntry *sign_entry  =trouver_cle_signature(kr , entry);
    if (!sign_entry){
        fprintf (stderr ,"erreur :  pas trouve de cle de type sign .\n");
        return KR_ERR_TYPAGE;
    }

    CertifRequests req;
    memset(&req , 0 , sizeof(CertifRequests));

   /* 2 : code d evenement nck rc kou nsk rsk */
   if(strcmp(entry->type , KEY_TYPE_CRYPT) == 0){
    strcpy(req.code , is_revoke ? CERTIF_REVOKE_CRYPT : CERTIF_NEW_CRYPT);

   }else if (strcmp(entry->type , KEY_TYPE_SIGN) == 0 ){
    strcpy(req.code , is_revoke ? CERTIF_REVOKE_SIGN : CERTIF_NEW_SIGN);

   }else {
      fprintf(stderr , "erreur : type de clef pas trouve('%s').\n" , entry->type);
      return KR_ERR_TYPAGE;
   } 

   /* 3: id et mail de l emetteur */
   strncpy (req.id_mail_emetteur ,entry->id , sizeof(req.id_mail_emetteur) -1);


   /* 4 : cle pulique en base64*/
   char *b64_str = NULL;
   if(b64_encode((const uint8_t *)&entry->keys.pubKey ,sizeof(entry->keys.pubKey), &b64_str) != 0 || !b64_str){
    fprintf(stderr , "erreur echec du codage de la cle pub en base64. \n");
    return KR_ERR_MEMO;
   }
   strncpy(req.pubkey_b64 , b64_str , sizeof(req.pubkey_b64) -1);
   free(b64_str);

   /* 5 : timestamp */
    req.timestamp = time(NULL);

   /* 6 : signature de la reuette */ 
  char charge[2048];
  int charge_len = snprintf(charge, sizeof(charge), "%s|%s|%s|%ld",req.code, req.id_mail_emetteur, req.pubkey_b64, (long)req.timestamp);
  if (charge_len < 0 || (size_t)charge_len >= sizeof(charge)) {
    fprintf(stderr, "erreur ; requette trop longue.\n");
    return -1;
  }

 char *sig_b64 = NULL;
 if (signer_octets((const uint8_t *)charge, (size_t)charge_len, &sign_entry->keys.privKey, &sig_b64) != 0 || !sig_b64) {
    fprintf(stderr, "echec de la signature \n");
    return -1;
 }
 strncpy(req.signature, sig_b64, sizeof(req.signature) - 1);
 free(sig_b64);


    /* 7 : ajout  */
    FILE *fp = fopen(CERTIF_REQUEST_FILE, "a");
    if (!fp) {
        perror("fopen CERTIF_REQUEST_FILE");
        return -1;
    }

    fprintf(fp, "%s|%s|%s|%ld|%s\n",req.code,req.id_mail_emetteur, req.pubkey_b64,(long)req.timestamp,req.signature);

    fclose(fp);
    printf("la requette  %s enregistree  dans %s pour '%s'.\n",req.code, CERTIF_REQUEST_FILE, entry->id);
    return CMD_OK;
}

// cmd_certify
    int cmd_certify(KeyRing *kr, int argc, char **argv){
      if(argc !=2)
        { 
        fprintf(stderr, "usage : certify <id> \n "); 
        return CMD_ERR_USAGE;
        }
        return envoie_certif_request(kr, argv[1] ,0);
    }

    // cmd_revoke 
    int cmd_revoke(KeyRing *kr, int argc, char **argv){
        if(argc !=2)
        { 
        fprintf(stderr, "usage : revoke  <id> \n "); 
        return CMD_ERR_USAGE;
        }
        return envoie_certif_request(kr, argv[1] ,1);
    }

