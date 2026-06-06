#include "pq.h"

pq_t    *get_highest(pq_t *q)
{
    pq_t    *curr;
    pq_t    *highest;


    if (!q)
        return (NULL);
    curr = q;
    highest = q;
    while (curr)
    {
        if (curr->priority < highest->priority)
        {
            highest = curr;
        }
        else if (curr->priority == highest->priority)
        {
            if (curr->insert_order < highest->insert_order)
            {
                highest = curr;
            }
        }

        curr = curr->next;
    }


    return (highest);
}


void    *pop(pq_t **q)
{
    pq_t    *curr;
    pq_t    *prev;
    pq_t    *highest;
    void            *content;

    if (!q || !*q)
    {
        return (NULL);
    }

    highest = get_highest(*q);
    curr = *q;
    prev = NULL;

    while (curr && curr != highest)
    {
        prev = curr;
        curr = curr->next;
    }
    if (highest == *q)
    {
        *q = highest->next;
    }
    else
    {
        prev->next = highest->next;
    }

    content = highest->content;
    free(highest);

    return (content);
}

pq_t    *push(pq_t *q, void *content, float priority)
{
    pq_t    *next;
    pq_t    *last_ptr;

    next = malloc(sizeof(pq_t));
    if (!next)
        return (q);

    next->content = content;
    next->priority = priority;
    next->next = NULL;

    if (!q)
    {
        next->insert_order = 1;
        return (next);
    }

    last_ptr = q;
    while (last_ptr->next)
    {
        last_ptr = last_ptr->next;
    }

    next->insert_order = last_ptr->insert_order + 1;
    last_ptr->next = next;

    return (q);
}


void    pq_free(pq_t *pq)
{
    pq_t    *current;
    pq_t    *tmp;

    if (!pq)
        return;

    current = pq;
    tmp = NULL;
    while (current)
    {
        tmp = current->next;
        free(current);
        current = tmp;
    }

}