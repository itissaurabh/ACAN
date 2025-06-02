#include "can_msg_queue.h"
#include <stdio.h>
#include <string.h>

void queue_init(circular_queue_t *queue) 
{
    queue->head = -1;
    queue->tail = -1;
}

int queue_is_full(circular_queue_t *queue) 
{
    if ((queue->tail + 1) % MAX_SIZE == queue->head)
        return 1;
    
    return 0;
}

int queue_is_empty(circular_queue_t *queue) 
{
    return (queue->head == -1 && queue->tail == -1);
}

int enqueue_msg(circular_queue_t *queue, can_msg_t item) 
{
    if (queue_is_full(queue)) 
    {
        // printf("Queue is full. Cannot enqueue.\n");
        return 1;
    } 
    else if (queue->head == -1)
    {
        queue->head = queue->tail = 0;
    }  
    else 
    {
        queue->tail = (queue->tail+1) % MAX_SIZE;
    }

    // TODO     
    queue->items[queue->tail].can_id = item.can_id;
    queue->items[queue->tail].dlc = item.dlc;
    memcpy(queue->items[queue->tail].data, item.data, 8);

    // printf("Enqueued: a=%lu, b=%u, c[0]=%u\n", queue->items[queue->tail].can_id, queue->items[queue->tail].dlc, queue->items[queue->tail].data[0]);
    return 0;
}

int dequeue_msg(circular_queue_t *queue, can_msg_t *dataptr) 
{    
    if (queue_is_empty(queue)) 
    {
        // printf("Queue is empty. Cannot dequeue.\n");

        dataptr->can_id = 0;
        dataptr->dlc = 0;
        memset(dataptr->data, 0, 8);
        
        return 1;
    }
    else if(queue->head == queue->tail)
    {
        *dataptr = queue->items[queue->head];
        queue->head = queue->tail = -1;
    }
    else
    {   
        *dataptr = queue->items[queue->head];
        queue->head = (queue->head + 1) % MAX_SIZE;
    }

    return 0;
}

/* END OF FILE */