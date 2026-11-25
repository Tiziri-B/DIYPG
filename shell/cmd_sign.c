
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cmd_sign.h"
#include "cmd_crypto.h"
#include "sign.h"
#include "affichage.h"
#include "contacts.h"
#include "rsa_bytes.h"   
/* Affiche le format attendu pour la commande */
static int usage(const char *texte)
{
    aff_erreur("usage : %s\n", texte);
    return CMD_ERR_USAGE;
}

/* On cherche la cle publique dans l'annuaire ou chez un contact.
   On verifie aussi que c'est bien une cle de type sign. */
static int chercher_clef_pub(KeyRing *kr, const char *cmd, const char *keyid,
                             const rsaKey_t **cle)
{
    char identifiant[NAME_MAX_SIZE];
    char *slash;

    *cle = NULL;
    strncpy(identifiant, keyid, sizeof identifiant - 1);
    identifiant[sizeof identifiant - 1] = '\0';
    slash = strchr(identifiant, '/');

    if (slash != NULL) {
        Contact *c;
        int i;

        /* On separe le nom du contact et celui de la cle */
        *slash = '\0';
        c = contact_find(kr, identifiant);
        if (c != NULL) {
            for (i = 0; i < c->nb_cles; i++) {
                if (strcmp(c->cles[i].id, slash + 1) != 0)
                    continue;
                if (strcmp(c->cles[i].type, KEY_TYPE_SIGN) != 0) {
                    aff_erreur("%s : la clef '%s' est de type %s (il faut une clef de type sign)\n",
                               cmd, keyid, c->cles[i].type);
                    return KR_ERR_TYPAGE;
                }
                *cle = &c->cles[i].pubKey;
                return CMD_OK;
            }
        }
    } else {
        /* Si il n'y a pas de /, on cherche directement dans l'annuaire */
        KeyEntry *e = keyring_find(kr, identifiant);
        if (e != NULL) {
            if (strcmp(e->type, KEY_TYPE_SIGN) != 0) {
                aff_erreur("%s : la clef '%s' est de type %s (il faut une clef de type sign)\n",
                           cmd, keyid, e->type);
                return KR_ERR_TYPAGE;
            }
            *cle = &e->keys.pubKey;
            return CMD_OK;
        }
    }

    /* La cle n'a pas ete trouvee */
    aff_erreur("%s : clef '%s' introuvable\n", cmd, keyid);
    return KR_ERR_NOTFOUND;
}

/* signtext <fichier> <keyid> <fichier_signature> */
int cmd_signtext(KeyRing *kr, int argc, char **argv)
{
    KeyEntry *e;
    char *b64 = NULL;
    FILE *f;
    int r;

    if (kr == NULL || argv == NULL) return KR_ERR_PTR;
    if (argc != 4) return usage("signtext <fichier> <keyid> <fichier_signature>");

    /* On recupere la cle dans l'annuaire */
    e = keyring_find(kr, argv[2]);
    if (e == NULL) {
        aff_erreur("signtext : %s\n", keyring_erreur(KR_ERR_NOTFOUND));
        return KR_ERR_NOTFOUND;
    }
    if (strcmp(e->type, KEY_TYPE_SIGN) != 0) {
        aff_erreur("signtext : la clef '%s' est de type %s (il faut une clef de type sign)\n",
                   argv[2], e->type);
        return KR_ERR_TYPAGE;
    }

    /* On signe le fichier avec la cle privee */
    r = signer_fichier(argv[1], &e->keys.privKey, &b64);
    if (r != RSA_OK) {
        aff_erreur("signtext : %s\n", texte_rsa(r));
        return r;
    }

    /* On enregistre la signature dans le fichier indique */
    f = fopen(argv[3], "w");
    if (f == NULL) {
        free(b64);
        aff_erreur("signtext : impossible d'ecrire dans '%s'\n", argv[3]);
        return RSA_ERR_IO;
    }
    fprintf(f, "%s\n", b64);
    fclose(f);
    free(b64);

    aff_succes("'%s' signe avec la clef '%s' : signature dans '%s'\n", argv[1], argv[2], argv[3]);
    return CMD_OK;
}

/* verifysign <fichier> <fichier_signature> <keyid> */
int cmd_verifysign(KeyRing *kr, int argc, char **argv)
{
    const rsaKey_t *cle;
    char texte[512];
    size_t n;
    FILE *f;
    int r;

    if (kr == NULL || argv == NULL) return KR_ERR_PTR;
    if (argc != 4) return usage("verifysign <fichier> <fichier_signature> <keyid>");

    /* On cherche la cle publique qui servira a verifier la signature */
    r = chercher_clef_pub(kr, "verifysign", argv[3], &cle);
    if (r != CMD_OK)
        return r;

    /* On ouvre le fichier qui contient la signature */
    f = fopen(argv[2], "rb");
    if (f == NULL) {
        aff_erreur("verifysign : impossible de lire '%s'\n", argv[2]);
        return RSA_ERR_IO;
    }

    /* On lit le contenu du fichier */
    n = fread(texte, 1, sizeof texte - 1, f);
    fclose(f);
    if (n >= sizeof texte - 1) {
        aff_erreur("verifysign : '%s' n'est pas un fichier de signature\n", argv[2]);
        return SIGN_INVALIDE;
    }
    texte[n] = '\0';

    /* On verifie la signature avec la cle publique */
    r = verifier_fichier(argv[1], texte, cle);
    if (r == RSA_OK) {
        aff_succes("signature valide : '%s' est intact et signe par la clef '%s'\n", argv[1], argv[3]);
        return CMD_OK;
    }
    if (r == SIGN_INVALIDE) {
        aff_erreur("signature INVALIDE : '%s' a ete modifie ou la clef '%s' n'est pas la bonne\n",
                   argv[1], argv[3]);
        return SIGN_INVALIDE;
    }

    aff_erreur("verifysign : %s\n", texte_rsa(r));
    return r;
}
