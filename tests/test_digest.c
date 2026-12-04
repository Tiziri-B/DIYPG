#include <stdio.h>
#include <string.h>
#include "digest.h"
#include "rsa_bytes.h"

static int nb_ok = 0, nb_ko = 0;

static void check(const char *nom, int condition)
{
    if (condition) { printf("  OK  %s\n", nom); nb_ok++; }
    else           { printf("  KO  %s\n", nom); nb_ko++; }
}

/* transforme les 32 octets en 64 caracteres hexa pour les comparer */
static void en_hex(const uint8_t *h, char *s)
{
    for (int i = 0; i < DIGEST_SIZE; i++)
        sprintf(s + 2 * i, "%02x", h[i]);
}

int main(void)
{
    uint8_t h1[DIGEST_SIZE], h2[DIGEST_SIZE];
    char s[2 * DIGEST_SIZE + 1];
    FILE *f;

    digest_octets((const uint8_t *)"abc", 3, h1);
    en_hex(h1, s);
    check("sha256(abc)", strcmp(s, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == 0);

    digest_octets((const uint8_t *)"", 0, h2);
    en_hex(h2, s);
    check("sha256(vide)", strcmp(s, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") == 0);

    digest_octets((const uint8_t *)"abd", 3, h2);
    check("abc et abd donnent des empreintes differentes", memcmp(h1, h2, DIGEST_SIZE) != 0);

    f = fopen("tmp_digest.txt", "wb");
    fputs("abc", f);
    fclose(f);
    check("digest_fichier == digest_octets", digest_fichier("tmp_digest.txt", h2) == RSA_OK && memcmp(h1, h2, DIGEST_SIZE) == 0);
    remove("tmp_digest.txt");

    check("fichier inexistant -> RSA_ERR_IO", digest_fichier("nexiste_pas.txt", h2) == RSA_ERR_IO);
    check("pointeur NULL -> RSA_ERR_ARG", digest_octets(NULL, 3, h1) == RSA_ERR_ARG);
        char hex[DIGEST_HEX_SIZE];
    check("digest_texte_hex(abc)", digest_texte_hex("abc", hex) == RSA_OK
          && strcmp(hex, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == 0);
    check("digest_texte_hex(vide)", digest_texte_hex("", hex) == RSA_OK
          && strcmp(hex, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") == 0);
    check("digest_texte_hex(A) commence par 559aead0", digest_texte_hex("A", hex) == RSA_OK
          && strncmp(hex, "559aead0", 8) == 0);
    check("digest_texte_hex : pointeur NULL", digest_texte_hex(NULL, hex) == RSA_ERR_ARG);

    printf("%d OK, %d KO\n", nb_ok, nb_ko);
    return nb_ko != 0;
}