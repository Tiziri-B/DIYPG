#ifndef SIGN_H
#define SIGN_H

#include <stddef.h>
#include <stdint.h>
#include "rsa_common_header.h"   
#include "digest.h"              
#include "io_utils.h"  
#define SIGN_NB_BLOCS 8                  /* 32 octets / 4 octets par bloc */
#define SIGN_SIZE     (SIGN_NB_BLOCS * 8) 
#define SIGN_INVALIDE (-20)              /* signature fausse (pas une erreur technique) */

/* Signe une empreinte de 32 octets avec la clef PRIVEE -> 64 octets. */
int sign_digest(const uint8_t digest[DIGEST_SIZE], const rsaKey_t *priv, uint8_t sig[SIGN_SIZE]);

/* Verifie 64 octets de signature avec la clef PUBLIQUE. 0 si valide, SIGN_INVALIDE sinon. */
int verify_digest(const uint8_t digest[DIGEST_SIZE], const uint8_t sig[SIGN_SIZE], const rsaKey_t *pub);

/* Signe n octets ou un fichier : resultat en Base64 (*b64 a liberer avec free). */
int signer_octets(const uint8_t *data, size_t n, const rsaKey_t *priv, char **b64);
int signer_fichier(const char *chemin, const rsaKey_t *priv, char **b64);

/* Verifie une signature Base64. 0 si valide, SIGN_INVALIDE si fausse, autre code si erreur. */
int verifier_octets(const uint8_t *data, size_t n, const char *b64, const rsaKey_t *pub);
int verifier_fichier(const char *chemin, const char *b64, const rsaKey_t *pub);

#endif