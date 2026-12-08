#ifndef BC_SEARCH_H
#define BC_SEARCH_H

#include <stddef.h>
#include <time.h>
#include "bc.h"

// Si trouve copie son id dans 'owner' et renvoie 1, sinon 0
int bc_find_owner(const Blockchain *c, const char *pubkey, char *owner, size_t size);

// 1 si la cle a ete revoquee (RCK ou RSK), 0 sinon
int bc_is_revoked(const Blockchain *c, const char *pubkey);

// Date de creation de la cle (premiere declaration), 0 si inconnue
time_t bc_key_date(const Blockchain *c, const char *pubkey);

// Affiche toutes les cles declarees par 'user'. Renvoie leur nombre
int bc_list_keys_of(const Blockchain *c, const char *user);

#endif


