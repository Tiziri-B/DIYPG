#include <string.h>
#include <assert.h>
#include "queue.h"
#include "block.h"
#include "transaction.h"

int main(void){
    TrQueue q;
    Transaction t1 , t2, out ; 

    /* test pour l initiation */
    tr_queue_init(&q);
    assert(tr_queue_is_empty(&q) == 1);

    tr_create_certif(&t1 ,TR_NCK , "alice" , "a@u.fr" , "PUB1" , "SIG1" , 100);
    tr_create_certif(&t2 ,TR_NSK , "bob" , "b@u.fr" , "PUB2" , "SIG2" , 200);
    tr_queue_push(&q , &t1);
    tr_queue_push(&q , &t2);
    assert(tr_queue_size(&q) == 2);

    assert(tr_queue_pop(&q , &out) == 0 );
    assert(strcmp(out.emet_id , "alice") == 0); /*  dans la FIFO alice sort en 1er  */

    /* creattion d un bloc depuis la file */
    Block gen , b1;
    block_genesis(&gen);
    assert(block_from_queue(&b1 , &gen, &q) == 0 );
    assert(b1.nb_tr == 1 && strcmp (b1.transaction[0].emet_id , "bob") == 0 );
    assert(tr_queue_is_empty(&q) == 1 );

    tr_queue_clear(&q);
    printf("OK :  les tests de la queue marchent \n");
    return 0;
}