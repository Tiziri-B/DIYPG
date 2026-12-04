#include <assert.h>
#include <stdint.h>
#include<stdio.h>
#include <string.h>
#include "hash_hexa.h"

static void test_bytes_to_hexa(void){
    /* on a un tab de 5 element */
    uint8_t src[] = {0x00, 0xff , 0xa6, 0x4a, 0x0d };

    /* et un tab de 11 case */
    char hexa[11];

    /* on verifie si la fct donne 0 */
    assert(bytes_to_hexa(src , sizeof(src),hexa,sizeof(hexa))== 0 );
    assert(strcmp(hexa, "00ffa64a0d")== 0 );

    /* on verifie le cas d erreur : ptr null*/
    assert(bytes_to_hexa(NULL, sizeof(src), hexa, sizeof(hexa)) == -1);
     /*cas derreur :  buff trop petit*/
    assert(bytes_to_hexa(src, sizeof(src), NULL, sizeof(hexa)) == -1);
    /*cas d erreur : pas de '\0'*/
    assert(bytes_to_hexa(NULL, sizeof(src), hexa, 10) == -1);

    printf("OK : la fct bytes to hexa fonctionne\n");
}

static void test_hexa_to_bytes(void){
    uint8_t sortie[5];
    uint8_t attendu[] = {0x00, 0xff , 0xa6, 0x4a, 0x0d };

   /* erreur entre maj et min  */
    assert(hexa_to_bytes("00FFa64A0d", sortie, sizeof(sortie)) == 0);
    assert(memcmp(sortie, attendu, sizeof(attendu)) == 0);

   /* erreur : pts null*/
    assert(hexa_to_bytes(NULL, sortie, sizeof(sortie)) == -1);

    /*erreur : longeur invalide*/
    assert(hexa_to_bytes("00ff",NULL,2) == -1);
    assert(hexa_to_bytes("00ff",sortie,5) == -1);
    assert(hexa_to_bytes("00ffa",sortie,2) == -1);

    /*caractères nn hexa */
    assert(hexa_to_bytes("00zz00ffa64a",sortie,5) == -1);

    printf("OK : la fct hexa to bytes fonctionne\n");
}

static void test_aller_retour_sha256(void){
    uint8_t digest[32];
    uint8_t resultat[32];
    char hexa_sha[65];

    for(size_t i = 0 ; i < 32 ; i++){
        digest[i]= (uint8_t)(i *7 +3);
    }

    assert(bytes_to_hexa(digest, 32, hexa_sha, sizeof(hexa_sha)) == 0);
    assert(strlen(hexa_sha) == 64 );

    assert(hexa_to_bytes(hexa_sha,resultat,32) == 0);
    assert(memcmp(digest, resultat,32) == 0);

    printf("OK : le test total : aller retour fonctionne \n");
}

int main(void){
    test_bytes_to_hexa();
    test_hexa_to_bytes();
    test_aller_retour_sha256();
    printf("OK : tous les test du fichier hash_hexa fonctionne \n");
    return 0 ; 
}
