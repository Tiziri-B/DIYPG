#ifndef BC_PRINT_H
#define BC_PRINT_H

#include "bc.h"

// Affiche une transaction 
void bc_print_transaction(const Transaction *tr, const char *miner_id);

// Affiche un bloc : entete + ses transactions
void bc_print_block(const Block *b);

// Affiche le bloc numero 'index". 0 si ok, -1 s'il n'existe pas
int bc_print_block_number(const Blockchain *c, size_t index);

// Affiche toute la blockchain: du genesis au dernier bloc
void bc_print_chain(const Blockchain *c);

//  Affiche les soldes de tous les comptes
void bc_print_accounts(const RegistreCompte *reg);

#endif