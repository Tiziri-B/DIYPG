#ifndef HASH_HEXA_H
#define HASH_HEXA_H
#include <stddef.h>
#include <stdint.h>

/* chaine_en_hexa  : chaine de caracteres où on va ecrire le resultat en hexa  */
int bytes_to_hexa(const uint8_t *bytes ,size_t longeur , char *chaine_en_hexa , size_t out_size );

/*tab_de_bytes : c un tableau d octets où on va ecrire les octets decode */
int hexa_to_bytes(const char *hex , uint8_t *tab_de_bytes , size_t out_long);

#endif 


