#ifndef BC_STORE_H
#define BC_STORE_H
#include "bc.h"

#define STORE_OK        0
#define STORE_ERR_ARG  -1   /* argument invalide */
#define STORE_ERR_FILE -2   /* impossible d'ouvrir ou d'ecrire le fichier */
#define STORE_ERR_FORM -3   /* fichier abime ou mauvais format */

// ecrit la blockchain dans un fichier texte
int bc_save(const char *path, const Blockchain *c);

// Relit un fichier ecrit par bc_save
int bc_load(const char *path, Blockchain *c);

#endif
