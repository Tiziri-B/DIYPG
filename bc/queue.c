#include "queue.h"
#include "transaction.h"
#include "block.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* initialiser la file à vide */
void tr_queue_init(TrQueue *q){
    if(!q) return ; 
    q->head = NULL;
    q->tail = NULL; 
    q->size = 0 ; 
}

/* push d'une copie de transaction  à la fin ( tail)*/
int tr_queue_push(TrQueue *q , const Transaction *tr){
    if(!q || !tr) return -1;

    /* allocation d un nv maillon */
    TrNode *node = malloc(sizeof(TrNode));
    if(!node) return -1;
    /* copie du contenu de la transaction dans le maillon*/
    node->tr = *tr;
    node->next= NULL; /* ajout à la fin donc pas de next */

    if(q->tail == NULL){
        q->head = node; 
    }else {
        q->tail->next = node; 
    }
    q->tail = node; 
    q->size++; 
    return 0 ; 
}

/*retirer un element de tete*/
int tr_queue_pop(TrQueue *q, Transaction *out_tr){
     if(!q || !q->head) return -1;

     /* sauvegarder  l adresse du 1er maillon */
     TrNode *node = q->head ; 
     if(out_tr){
        *out_tr = node->tr; 
     }
     q->head = node->next; 
     if(q->head == NULL){
        q->tail = NULL; 
     }
     free(node);
     q->size--;
     return 0 ; 
}


int tr_queue_is_empty(const TrQueue *q){
 return (!q || q->size == 0 ) ? 1 : 0 ; 
}

size_t tr_queue_size(const TrQueue *q){
    return q ? q->size : 0 ;
}

/* liberer des maillons*/
void tr_queue_clear(TrQueue *q){
    if(!q) return ; 

    /* tq qu il reste un maillon en tete */
    while(q->head != NULL){
        /* memoriser dans tmp le maillon courrant */
        TrNode *tmp = q->head; 
        q->head = tmp->next;
        free(tmp);
    }
    q->tail = NULL; 
    q->size = 0 ; 
}

/*lire le fichier txt et empile la transaction dans la fifo*/
int tr_queue_load_from_file(TrQueue *q , const char *filename){
    if(!q || !filename) return -1;

    /* ouverture du txt en lecture seule*/
    FILE *f = fopen(filename , "r");
    if(!f) return -1;

    char line[TAILLE_MAX_TR_LINE];
    int count=0;

    /* lecture ligne par ligne jusqu'a EOF*/
    while(fgets(line, sizeof(line),f)){
        /* lecture mais sauf ligne vide */
        if(line[0] == '\n' || line[0] == '\r' || line[0] == '\0'){
            continue;
        }
        Transaction tr;
         /* utiliser les 5 champs de la transaction */
        if(tr_txt_to_transaction(line, &tr) ==0 ){
           /*empiler la transaction dans la file d attente*/
            if(tr_queue_push(q , &tr) == 0 ){
                count++;
            }
        }
    }
    fclose(f);
    return count;
    }

/* preaparation du bloc pour le minage */

int block_from_queue(Block *b , const Block *prev, TrQueue *q){

    /* erreur si y a aps de transaction dans la file */
    if( !b || !prev || !q || tr_queue_is_empty(q)){
        return -1;
    }

    /* nettoie la structure Block avant de remplir*/
    memset(b , 0 , sizeof(Block));

    /* num du block = num du block i-1*/
    b->index = prev->index +1;

    /*enregistrer l heure actuelle*/
    b->timestamp = time(NULL);

    /*copie de l empreinte du bloc i-1 pour le chainage */
    snprintf(b->prev_hash , BC_HASH_HEX_LONG, "%s", prev->hash);

    /* limiter à 9 transaction */
    size_t max_tr = BC_MAX_TRANSACT_PAR_BLOC -1;
    b->nb_tr = 0 ; 


    /* depile les transactions une par une */
    while (b->nb_tr < max_tr && !tr_queue_is_empty(q)) {
        if (tr_queue_pop(q, &b->transaction[b->nb_tr]) != 0) {
            return -1;
        }
        b->nb_tr++;
    }
    return 0 ; 
}
