#ifndef BLOCK_H
#define BLOCK_H
#include "bc.h"

/* Bloc 0 : non mine, sans transaction. */
int block_genesis(Block *b);

/* Prepare un bloc non mine apres 'prev' avec des transactions prises dans la file. */
int block_from_queue(Block *b, const Block *prev, TrQueue *q);

/* Hash du header : index|timestamp|prev_hash|merkle_root|nonce  (64 caracteres hexa). */
int block_hash(const Block *b, char hash[BC_HASH_HEX_LONG]);

#endif