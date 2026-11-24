
#include <stdlib.h>
#include <string.h>
#include "sign.h"
#include "int2char.h"
#include "rsa_block.h"
#include "rsa_bytes.h"
#include "b64_file.h"
#include "io_utils.h"

/* On prend l'empreinte de 32 octets et on la découpe en 8 blocs.
   Chaque bloc est ensuite chiffré avec la clé privée.
   A la fin, on obtient la signature. */
int sign_digest(const uint8_t digest[DIGEST_SIZE], const rsaKey_t *priv,
                uint8_t sig[SIGN_SIZE])
{
    int i;

    if (digest == NULL || priv == NULL || sig == NULL)
        return RSA_ERR_ARG;
    if (priv->N <= 0xFFFFFFFFULL)
        return RSA_ERR_SMALL_N;

    for (i = 0; i < SIGN_NB_BLOCS; i++) {
        uint32_t m;
        uint64_t c;
        int r;

        m = convert_4byte2int(digest + 4 * i);
        r = chiffrer_bloc(m, priv, &c);
        if (r != RSA_OK)
            return r;
        put_u64_le(sig + 8 * i, c);
    }
    return RSA_OK;
}

/* On reprend les blocs de la signature avec la clé publique.
   On compare ensuite le résultat avec l'empreinte du fichier.
   Si les blocs sont différents, la signature n'est pas valide. */
int verify_digest(const uint8_t digest[DIGEST_SIZE], const uint8_t sig[SIGN_SIZE],
                  const rsaKey_t *pub)
{
    int i;

    if (digest == NULL || sig == NULL || pub == NULL)
        return RSA_ERR_ARG;
    if (pub->N <= 0xFFFFFFFFULL)
        return RSA_ERR_SMALL_N;

    for (i = 0; i < SIGN_NB_BLOCS; i++) {
        uint64_t c;
        uint32_t m;
        uint32_t attendu;

        c = get_u64_le(sig + 8 * i);
        if (dechiffrer_bloc(c, pub, &m) != RSA_OK)
            return SIGN_INVALIDE;

        attendu = convert_4byte2int(digest + 4 * i);
        if (m != attendu)
            return SIGN_INVALIDE;
    }
    return RSA_OK;
}

/* Cette fonction enlève les espaces et les retours à la ligne
   pour garder seulement le contenu de la signature. */
static char *sans_blancs(const char *texte)
{
    char *copie;
    size_t i, j = 0;

    copie = malloc(strlen(texte) + 1);
    if (copie == NULL)
        return NULL;
    for (i = 0; texte[i] != '\0'; i++) {
        if ((unsigned char)texte[i] > ' ')
            copie[j++] = texte[i];
    }
    copie[j] = '\0';
    return copie;
}

/* On transforme l'empreinte en signature puis en base64. */
static int digest_vers_b64(const uint8_t digest[DIGEST_SIZE], const rsaKey_t *priv,
                           char **b64)
{
    uint8_t sig[SIGN_SIZE];
    int r;

    r = sign_digest(digest, priv, sig);
    if (r != RSA_OK)
        return r;
    if (b64_encode(sig, SIGN_SIZE, b64) != 0)
        return RSA_ERR_MEM;
    return RSA_OK;
}

/* On décode la signature en base64 pour pouvoir la vérifier. */
static int verifier_digest_b64(const uint8_t digest[DIGEST_SIZE], const char *b64,
                               const rsaKey_t *pub)
{
    char *propre;
    uint8_t *sig = NULL;
    size_t taille = 0;
    int r;

    if (b64 == NULL)
        return RSA_ERR_ARG;

    propre = sans_blancs(b64);
    if (propre == NULL)
        return RSA_ERR_MEM;

    if (b64_decode(propre, &sig, &taille) != 0) {
        free(propre);
        return SIGN_INVALIDE;
    }
    free(propre);

    if (taille != SIGN_SIZE) {
        free(sig);
        return SIGN_INVALIDE;
    }

    r = verify_digest(digest, sig, pub);
    free(sig);
    return r;
}

/* On calcule l'empreinte des données puis on la signe. */
int signer_octets(const uint8_t *data, size_t n, const rsaKey_t *priv, char **b64)
{
    uint8_t digest[DIGEST_SIZE];
    int r;

    if (b64 == NULL)
        return RSA_ERR_ARG;
    r = digest_octets(data, n, digest);
    if (r != RSA_OK)
        return r;
    return digest_vers_b64(digest, priv, b64);
}

/* Même principe que pour les données, mais ici on travaille
   directement avec un fichier. */
int signer_fichier(const char *chemin, const rsaKey_t *priv, char **b64)
{
    uint8_t digest[DIGEST_SIZE];
    int r;

    if (b64 == NULL)
        return RSA_ERR_ARG;
    r = digest_fichier(chemin, digest);
    if (r != RSA_OK)
        return r;
    return digest_vers_b64(digest, priv, b64);
}

/* On recalcule l'empreinte des données et on vérifie la signature. */
int verifier_octets(const uint8_t *data, size_t n, const char *b64, const rsaKey_t *pub)
{
    uint8_t digest[DIGEST_SIZE];
    int r;

    r = digest_octets(data, n, digest);
    if (r != RSA_OK)
        return r;
    return verifier_digest_b64(digest, b64, pub);
}

/* On fait la même vérification, mais cette fois avec un fichier. */
int verifier_fichier(const char *chemin, const char *b64, const rsaKey_t *pub)
{
    uint8_t digest[DIGEST_SIZE];
    int r;

    r = digest_fichier(chemin, digest);
    if (r != RSA_OK)
        return r;
    return verifier_digest_b64(digest, b64, pub);
}
