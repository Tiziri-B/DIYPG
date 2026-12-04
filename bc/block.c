#include <stdio.h>
#include <string.h>
#include <time.h>
#include "block.h"
#include "merkle.h"
#include "digest.h"

/* Hash du header : on ecrit les champs en texte, separes par '|', puis SHA-256. */
int block_hash(const Block *b, char hash[BC_HASH_HEX_LONG])
{
    char texte[256];

    if (b == NULL || hash == NULL)
        return -1;

    snprintf(texte, sizeof texte, "%u|%ld|%s|%s|%llu",
             (unsigned)b->index, (long)b->timestamp,
             b->prev_hash, b->merkle_root,
             (unsigned long long)b->nonce);

    if (digest_texte_hex(texte, hash) != 0)
        return -1;
    return 0;
}

/* Le genesis : bloc 0, sans transaction, non mine (nonce = 0). */
int block_genesis(Block *b)
{
    if (b == NULL)
        return -1;

    memset(b, 0, sizeof *b);              /* tout est a 0 (donc les '\0' de fin aussi) */
    b->index = 0;
    b->timestamp = time(NULL);
    memset(b->prev_hash, '0', 64);        /* pas de bloc avant : 64 zeros */
    merkle_root(NULL, 0, b->merkle_root); /* pas de transaction : 64 zeros */
    strcpy(b->miner_id, "GENESIS");

    return block_hash(b, b->hash);
}