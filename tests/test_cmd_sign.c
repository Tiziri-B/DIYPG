// tests de signtext et verifysign (phase 4)
// Alice signe un fichier, puis on verifie la signature.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cmd_sign.h"
#include "cmd_crypto.h"
#include "keyring.h"
#include "io_utils.h"
#include "sign.h"
#include "rsa_bytes.h"
#include "contacts.h"
static int echecs = 0;

static void check(const char *nom, int condition) {
    printf("%s  %s\n", condition ? "OK   " : "ECHEC", nom);
    if (!condition) echecs++;
}

// donne des clefs connues (N > 2^32) a une clef de l'annuaire
static void imposer_cles(KeyRing *kr, const char *id, uint64_t N, uint64_t E, uint64_t D) {
    KeyEntry *e = keyring_find(kr, id);
    e->keys.pubKey.N  = N;  e->keys.pubKey.E  = E;
    e->keys.privKey.N = N;  e->keys.privKey.E = D;
}

// ecrit un texte dans un fichier
static void ecrire_texte(const char *chemin, const char *texte) {
    write_file(chemin, (const uint8_t *)texte, strlen(texte));
}

// vrai si le fichier contient exactement ce texte
static int contient(const char *chemin, const char *texte) {
    uint8_t *lu = NULL;
    size_t n = 0;
    if (read_file(chemin, &lu, &n) != 0) return 0;
    int ok = (n == strlen(texte) && memcmp(lu, texte, n) == 0);
    free(lu);
    return ok;
}

int main(void) {
    KeyRing kr;
    keyring_init(&kr);
    keyring_new(&kr, "alice", "sign");
    keyring_new(&kr, "carl", "sign");
    keyring_new(&kr, "bob", "crypt");
    imposer_cles(&kr, "alice", 1000036000099ULL, 65537ULL, 983264276609ULL);
    imposer_cles(&kr, "carl",  1000238014157ULL, 65537ULL, 702135554273ULL);
    imposer_cles(&kr, "bob",   1000238014157ULL, 65537ULL, 702135554273ULL);

    ecrire_texte("tmp.txt", "Salut Bob !");

    // --- signer puis verifier ---
    char *signer[]   = { "signtext", "tmp.txt", "alice", "tmp.sig" };
    char *verifier[] = { "verifysign", "tmp.txt", "tmp.sig", "alice" };
    check("signtext : succes", cmd_signtext(&kr, 4, signer) == CMD_OK);
    check("verifysign : signature valide", cmd_verifysign(&kr, 4, verifier) == CMD_OK);

    // --- fichier modifie ---
    ecrire_texte("tmp.txt", "Salut Bab !");
    check("fichier modifie : signature invalide", cmd_verifysign(&kr, 4, verifier) == SIGN_INVALIDE);
    ecrire_texte("tmp.txt", "Salut Bob !");

    // --- mauvaise clef ---
    char *mauvaise[] = { "verifysign", "tmp.txt", "tmp.sig", "carl" };
    check("mauvaise clef : signature invalide", cmd_verifysign(&kr, 4, mauvaise) == SIGN_INVALIDE);
    // --- verifysign avec la notation contact/clef ---
    rsaKey_t pub_alice = { 65537ULL, 1000036000099ULL };    // la clef publique d'alice
    contact_add(&kr, "zoe", "Martin", "Zoe", "");
    contact_addkey(&kr, "zoe", "signature", KEY_TYPE_SIGN, &pub_alice);
    contact_addkey(&kr, "zoe", "chiffre", KEY_TYPE_CRYPT, &pub_alice);
    char *ck_ok[]      = { "verifysign", "tmp.txt", "tmp.sig", "zoe/signature" };
    char *ck_crypt[]   = { "verifysign", "tmp.txt", "tmp.sig", "zoe/chiffre" };
    char *ck_rien[]    = { "verifysign", "tmp.txt", "tmp.sig", "zoe/rien" };
    char *ck_inconnu[] = { "verifysign", "tmp.txt", "tmp.sig", "personne/signature" };
    check("contact/clef : signature valide", cmd_verifysign(&kr, 4, ck_ok) == CMD_OK);
    check("contact/clef de type crypt refusee", cmd_verifysign(&kr, 4, ck_crypt) == KR_ERR_TYPAGE);
    check("contact/clef : clef inconnue", cmd_verifysign(&kr, 4, ck_rien) == KR_ERR_NOTFOUND);
    check("contact/clef : contact inconnu", cmd_verifysign(&kr, 4, ck_inconnu) == KR_ERR_NOTFOUND);
    // --- erreurs ---
    char *type_crypt[] = { "signtext", "tmp.txt", "bob", "autre.sig" };
    char *inconnue[]   = { "verifysign", "tmp.txt", "tmp.sig", "zoe" };
    char *absent[]     = { "verifysign", "absent.txt", "tmp.sig", "alice" };
    check("clef de type crypt refusee", cmd_signtext(&kr, 4, type_crypt) == KR_ERR_TYPAGE);
    check("clef inconnue", cmd_verifysign(&kr, 4, inconnue) == KR_ERR_NOTFOUND);
    check("fichier introuvable", cmd_verifysign(&kr, 4, absent) == RSA_ERR_IO);

    ecrire_texte("faux.sig", "ceci n'est pas une signature");
    char *fausse[] = { "verifysign", "tmp.txt", "faux.sig", "alice" };
    check("fichier de signature incorrect", cmd_verifysign(&kr, 4, fausse) == SIGN_INVALIDE);

    char *trop_court[] = { "signtext", "tmp.txt", "alice" };
    char *trop_court2[] = { "verifysign", "tmp.txt", "tmp.sig" };
    check("signtext avec 3 mots refuse", cmd_signtext(&kr, 3, trop_court) == CMD_ERR_USAGE);
    check("verifysign avec 3 mots refuse", cmd_verifysign(&kr, 3, trop_court2) == CMD_ERR_USAGE);

    // --- chiffrer, signer, verifier, dechiffrer ---
    char *crypter[]  = { "crypt", "tmp.txt", "tmp.enc", "bob" };
    char *signer2[]  = { "signtext", "tmp.enc", "alice", "tmp2.sig" };
    char *verifier2[] = { "verifysign", "tmp.enc", "tmp2.sig", "alice" };
    char *decrypter[] = { "uncrypt", "tmp.enc", "tmp.dec", "bob" };
    check("crypt", cmd_crypt(&kr, 4, crypter) == CMD_OK);
    check("signtext du fichier chiffre", cmd_signtext(&kr, 4, signer2) == CMD_OK);
    check("verifysign du fichier chiffre", cmd_verifysign(&kr, 4, verifier2) == CMD_OK);
    check("uncrypt", cmd_uncrypt(&kr, 4, decrypter) == CMD_OK);
    check("le message est retrouve", contient("tmp.dec", "Salut Bob !"));

    remove("tmp.txt");  remove("tmp.sig");  remove("faux.sig");
    remove("tmp.enc");  remove("tmp2.sig"); remove("tmp.dec");
    keyring_free(&kr);

    if (echecs == 0) printf("tous les tests passent\n");
    else printf("%d echec(s)\n", echecs);
    return echecs != 0;
}