#ifndef MINER_H
#define MINER_H

#include <stdint.h>
#include "bc.h"

#define MINER_DIFF_MAX 6   /* au-dela, le minage serait trop long */

/* Tire un utilisateur au hasard (pas l'Institution).
   0 si OK, -1 si erreur ou aucun utilisateur. */
int pick_miner(const RegistreCompte *reg, char miner_id[BC_MAX_ID_LONG]);

/* Preuve de travail : on essaie nonce = 0, 1, 2... jusqu'a ce que le hash
   du bloc commence par 'difficulte' zeros. Met a jour b->nonce et b->hash.
   0 si OK, -1 si erreur. */
int mine_nonce(Block *b, uint32_t difficulte);

/* mine_block(...) sera ajoutee quand on aura la transaction de recompense */

#endif