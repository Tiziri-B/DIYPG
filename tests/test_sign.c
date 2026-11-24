#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sign.h"
#include "rsa_bytes.h"

static int nb_ok = 0, nb_ko = 0;

static void check(const char *nom, int condition)
{
    if (condition) { printf("  OK  %s\n", nom); nb_ok++; }
    else           { printf("  KO  %s\n", nom); nb_ko++; }
}

static void ecrire(const char *chemin, const char *texte)
{
    FILE *f = fopen(chemin, "wb");
    fputs(texte, f);
    fclose(f);
}

int main(void)
{
    /* clefs fixes : E d'abord, puis N */
    rsaKey_t bob_pub   = { 65537ULL,        1000036000099ULL };
    rsaKey_t bob_priv  = { 983264276609ULL, 1000036000099ULL };
    rsaKey_t alice_pub = { 65537ULL,        1000238014157ULL };
    rsaKey_t petite    = { 3ULL,            33ULL };

    const char *texte = "Bonjour Bob";
    const uint8_t *data = (const uint8_t *)texte;
    size_t n = strlen(texte);
    uint8_t d[DIGEST_SIZE], s[SIGN_SIZE];
    char *sig = NULL, *sig2 = NULL, *sigf = NULL;
    char copie[200];

    printf("***** Signature d'une empreinte *****\n");
    digest_octets(data, n, d);
    check("sign_digest : succes", sign_digest(d, &bob_priv, s) == RSA_OK);
    check("verify_digest : signature valide", verify_digest(d, s, &bob_pub) == RSA_OK);
    s[0] ^= 1;
    check("signature modifiee : invalide", verify_digest(d, s, &bob_pub) == SIGN_INVALIDE);
    s[0] ^= 1;
    d[0] ^= 1;
    check("empreinte modifiee : invalide", verify_digest(d, s, &bob_pub) == SIGN_INVALIDE);
    d[0] ^= 1;

    printf("***** Signature d'un texte *****\n");
    check("signer_octets : succes", signer_octets(data, n, &bob_priv, &sig) == RSA_OK && sig != NULL);
    if (sig == NULL) { printf("arret : pas de signature\n"); return 1; }
    check("la signature fait 88 caracteres", strlen(sig) == 88);
    signer_octets(data, n, &bob_priv, &sig2);
    check("meme texte, meme signature", sig2 != NULL && strcmp(sig, sig2) == 0);
    check("verifier_octets : signature valide", verifier_octets(data, n, sig, &bob_pub) == RSA_OK);
    check("texte modifie : invalide", verifier_octets((const uint8_t *)"Bonjour Bab", n, sig, &bob_pub) == SIGN_INVALIDE);
    check("mauvaise clef publique : invalide", verifier_octets(data, n, sig, &alice_pub) == SIGN_INVALIDE);

    strcpy(copie, sig);
    copie[0] = (copie[0] == 'A') ? 'B' : 'A';
    check("signature modifiee (1 caractere) : invalide", verifier_octets(data, n, copie, &bob_pub) == SIGN_INVALIDE);
    check("base64 trop court : invalide", verifier_octets(data, n, "SGk=", &bob_pub) == SIGN_INVALIDE);
    check("pas du base64 : invalide", verifier_octets(data, n, "ab!d", &bob_pub) == SIGN_INVALIDE);
    snprintf(copie, sizeof copie, "%s\n", sig);
    check("signature suivie d'un retour a la ligne : valide", verifier_octets(data, n, copie, &bob_pub) == RSA_OK);
    check("texte vide : on peut le signer", signer_octets((const uint8_t *)"", 0, &bob_priv, &sigf) == RSA_OK);
    free(sigf);
    sigf = NULL;

    printf("***** Signature d'un fichier *****\n");
    ecrire("tmp_sign.txt", texte);
    check("signer_fichier : succes", signer_fichier("tmp_sign.txt", &bob_priv, &sigf) == RSA_OK);
    check("meme signature que pour le texte", sigf != NULL && strcmp(sigf, sig) == 0);
    check("verifier_fichier : valide", verifier_fichier("tmp_sign.txt", sigf, &bob_pub) == RSA_OK);
    ecrire("tmp_sign.txt", "Bonjour Bab");
    check("fichier modifie : invalide", verifier_fichier("tmp_sign.txt", sigf, &bob_pub) == SIGN_INVALIDE);
    remove("tmp_sign.txt");
    check("fichier introuvable : RSA_ERR_IO", verifier_fichier("nexiste_pas.txt", sigf, &bob_pub) == RSA_ERR_IO);

    printf("***** Erreurs *****\n");
    check("clef trop petite : RSA_ERR_SMALL_N", signer_octets(data, n, &petite, &sig2) == RSA_ERR_SMALL_N);
    check("clef NULL : RSA_ERR_ARG", signer_octets(data, n, NULL, &sig2) == RSA_ERR_ARG);
    check("sortie NULL : RSA_ERR_ARG", signer_octets(data, n, &bob_priv, NULL) == RSA_ERR_ARG);

    free(sig);
    free(sig2);
    free(sigf);
    printf("%d OK, %d KO\n", nb_ok, nb_ko);
    return nb_ko != 0;
}