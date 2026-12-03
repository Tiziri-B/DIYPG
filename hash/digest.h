#ifndef DIGEST_H
#define DIGEST_H

#include <stddef.h>
#include <stdint.h>
#define DIGEST_SIZE 32
int digest_octets(const uint8_t *data, size_t n, uint8_t out[DIGEST_SIZE]);
int digest_fichier(const char *chemin, uint8_t out[DIGEST_SIZE]);
#define DIGEST_HEX_SIZE 65  
int digest_texte_hex(const char *texte, char hex[DIGEST_HEX_SIZE]);
#endif