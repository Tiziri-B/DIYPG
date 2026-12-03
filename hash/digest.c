#include <stdio.h>
#include "digest.h"
#include "sha256.h"
#include "rsa_bytes.h"   /* RSA_OK, RSA_ERR_ARG, RSA_ERR_IO */
#include <string.h>
#include "hash_hexa.h"
/* Definie dans sha256.c du prof mais absente de sha256.h */
void sha256_init(SHA256_CTX *ctx);

int digest_octets(const uint8_t *data, size_t n, uint8_t out[DIGEST_SIZE])
{
    SHA256_CTX ctx;

    if (out == NULL || (data == NULL && n > 0))
        return RSA_ERR_ARG;
    sha256_init(&ctx);
    sha256_update(&ctx, data, n);
    sha256_final(&ctx, out);
    return RSA_OK;
}

int digest_fichier(const char *chemin, uint8_t out[DIGEST_SIZE])
{
    SHA256_CTX ctx;
    uint8_t buf[4096];
    size_t lu;
    FILE *f;

    if (chemin == NULL || out == NULL)
        return RSA_ERR_ARG;
    f = fopen(chemin, "rb");
    if (f == NULL)
        return RSA_ERR_IO;

    sha256_init(&ctx);
    while ((lu = fread(buf, 1, sizeof buf, f)) > 0)
        sha256_update(&ctx, buf, lu);
    if (ferror(f)) {
        fclose(f);
        return RSA_ERR_IO;
    }
    fclose(f);
    sha256_final(&ctx, out);
    return RSA_OK;
}
int digest_texte_hex(const char *texte, char hex[DIGEST_HEX_SIZE])
{
    uint8_t empreinte[DIGEST_SIZE];
    int r;

    if (texte == NULL || hex == NULL)
        return RSA_ERR_ARG;

    r = digest_octets((const uint8_t *)texte, strlen(texte), empreinte);
    if (r != RSA_OK)
        return r;
    if (bytes_to_hexa(empreinte, DIGEST_SIZE, hex, DIGEST_HEX_SIZE) != 0)
        return RSA_ERR_ARG;
    return RSA_OK;
}