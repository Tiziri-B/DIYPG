#include "hash_hexa.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>


/* pour stocker un resultat dans 'transaction' et 'block'
il faut concertir sha-25(32 octets) en  chaine hexa de 64 */

int bytes_to_hexa(const uint8_t *bytes ,size_t longeur , char *chaine_en_hexa , size_t out_size ){
    /* (long *2 +1 ) car en hexa chaque octet s'ecrit en 2 caractere + '\0' ( +1)*/
    if(!bytes || !chaine_en_hexa || out_size < (longeur *2 +1)){
      return -1;
    }

    /* snprintf ecrit en memo au lieu d'afficher */
    /* 3 : c la taille max autorisé à ecrire ( 2 en hexa + 1 ( '\0'))*/
    /* "%02x" converti en hexa */

    for(size_t i = 0 ; i < longeur  ; i ++){
        snprintf(chaine_en_hexa + ( i*2) , 3, "%02x" , bytes[i]);
    }
    chaine_en_hexa[longeur *2 ] = '\0';
    return 0 ; 
}

static int hexa_char_en_val(char c){
    if ( c >= '0' && c<= '9') return (c -'0');
    if ( c >= 'a' && c<= 'f') return 10 +  (c -'a');
    if ( c >= 'A' && c<= 'F') return 10 + (c -'A');
    return -1;
}


/* fct inverse : transforme la chaine(en hexa)  en bytes */
int hexa_to_bytes(const char *hex , uint8_t *tab_de_bytes , size_t out_long){
    if(!hex || !tab_de_bytes){
        return -1;
    }

    /* verifie que la chaine fait le double de taille en octets */
    size_t hexa_long= strlen(hex);
    if(hexa_long != out_long * 2){
        return -1;
    }


    for (size_t i=0 ; i < out_long ; i++){

        /* grd_val : bit de poid fort*/
        int grd_val= hexa_char_en_val(hex[i*2]);

        /*ptt_val : bit de poid faible*/
        int ptt_val= hexa_char_en_val(hex[i*2 +1]);

        /*on assemble les deux en decalant les bt de pd fort de 4 octets */
        if( grd_val < 0 || ptt_val < 0 ){
            return -1;
        }  
        tab_de_bytes[i]  = (uint8_t)((grd_val << 4 ) | ptt_val);
    }
    return 0; 

}

