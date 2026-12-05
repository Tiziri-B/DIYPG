#ifndef QUEUE_H
#define QUEUE_H
#include "bc.h"

/* initialiser la file à  vide */
void tr_queue_init(TrQueue *q);

/* push d'une copie de transaction  à la fin ( tail)*/
int tr_queue_push(TrQueue *q , const Transaction *tr);

/*retirer un element de tete*/
int tr_queue_pop(TrQueue *q, Transaction *out_tr);

/* verifier si  la fifo est vide*/
int tr_queue_is_empty(const TrQueue *q);

/* renvoyer le nbr de transaction dans la fifo */
size_t tr_queue_size(const TrQueue *q);

/* liberer des maillons*/
void tr_queue_clear(TrQueue *q);

/*lire le fichier txt et empile la transaction dans la fifo*/
int tr_queue_load_from_file(TrQueue *q , const char *filename);

#endif