#ifndef CMD_CERT_H
#define CMD_CERT_H

/* pour la strucutre timestamp*/
#include <time.h>

#include "keyring.h"

/* c'est un fichier qui sera une boite de reception 
entre l interpreteur de commande et le BC*/
#define CERTIF_REQUEST_FILE "certif_requests.txt" 
#define CERTIF_NEW_CRYPT "NCK"
#define CERTIF_REVOKE_CRYPT "RCK"
#define CERTIF_NEW_SIGN "NSK"
#define CERTIF_REVOKE_SIGN "RSK"



/* champs d une requete avant son ecriture */

typedef struct {
    char code[4];   /* code c'est : NCK RCK NSK RSK*/
    char id_mail_emetteur[128];
    char pubkey_b64[1024];
    time_t timestamp;
    char signature[512];
}CertifRequests;

int cmd_certify(KeyRing *kr, int argc, char **argv);
int cmd_revoke(KeyRing *kr, int argc, char **argv);

#endif