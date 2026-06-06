#ifndef PQ_H
# define PQ_H
#include <stdlib.h>

typedef struct pq_s
{
    void                    *content;
    struct pq_s             *next;
    float                   priority;
    int                     insert_order;

} pq_t;

pq_t    *get_highest(pq_t *q);
void    *pop(pq_t **q);
void    pq_free(pq_t *pq);


#endif