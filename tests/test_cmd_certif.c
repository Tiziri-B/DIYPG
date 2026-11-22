#include <stdio.h>
#include "assert.h"
#include <string.h>
#include "keyring.h"
#include "cmd_keys.h"
#include "cmd_certif.h"

int main(void){
    KeyRing kr;
    assert(keyring_init(&kr) == KR_OK);

    remove(CERTIF_REQUEST_FILE);

    /*creation de deux cle ( crypt et sing)*/
    assert(keyring_new(&kr , "sara@mail.com" , KEY_TYPE_CRYPT) == KR_OK);
    assert(keyring_new(&kr , "celia@mail.com" , KEY_TYPE_SIGN)== KR_OK);

    /*1 : test erreurs d arguments */
    char *bad_args[] = { " certify"};
    assert(cmd_certify(&kr, 1 , bad_args) == CMD_ERR_USAGE);

    /*2 : test cle inexistante*/
    char *unknow_args[] = { "certify" , " xxxxx@mail.com"};
    assert(cmd_certify(&kr , 2 , unknow_args) == KR_ERR_NOTFOUND);

    /* 3 : test NCK RCK NSK RSK*/
    char *args_sara_cert[] = { "certify" , "sara@mail.com"};
    char *args_sara_rev[] = { "revoke" , "sara@mail.com"};
    char *args_celia_cert[] = { "certify" , "celia@mail.com"};
    char *args_celia_rev[] = { "certify" , "celia@mail.com"};
    

    assert(cmd_certify(&kr ,2, args_sara_cert) == CMD_OK);
    assert(cmd_revoke(&kr ,2, args_sara_rev) == CMD_OK);
    assert(cmd_certify(&kr ,2, args_celia_cert) == CMD_OK);
    assert(cmd_revoke(&kr ,2, args_celia_rev) == CMD_OK);

    /* 4 : test du contenu ecrit dans le fichiet txt*/
    FILE *fp = fopen(CERTIF_REQUEST_FILE , "r");
    assert(fp != NULL);

    char ligne[2048];
    assert(fgets(ligne , sizeof(ligne) , fp) != NULL);
    assert(strncmp(ligne,"NCK|sara@mail.com|" , 18)== 0 );

    assert(fgets(ligne , sizeof(ligne) , fp) != NULL);
    assert(strncmp(ligne,"RCK|sara@mail.com|" , 18)== 0 );

    assert(fgets(ligne , sizeof(ligne) , fp) != NULL);
    assert(strncmp(ligne,"NSK|celia@mail.com|" , 19)== 0 );

    assert(fgets(ligne , sizeof(ligne) , fp) != NULL);
    assert(strncmp(ligne,"RSK|celia@mail.com|" , 19)== 0 );

    assert(fgets(ligne , sizeof(ligne) , fp) == NULL);
    fclose(fp);

    /*nettoyage */
    remove(CERTIF_REQUEST_FILE);
    keyring_free(&kr);

    printf(" les test de cmd_certif marchent tous \n");
    return 0 ; 
}
