#ifndef CAN_MSG_QUEUE_H
#define CAN_MSG_QUEUE_H

#include <stdint.h>

#define MAX_SIZE 256

typedef struct{
    uint32_t can_id;
    uint8_t dlc;
    uint8_t data[8];
}__attribute__((packed)) can_msg_t;

typedef struct{
    can_msg_t items[MAX_SIZE];
    int head;
    int tail;
}circular_queue_t;

void queue_init(circular_queue_t *queue);
int queue_is_full(circular_queue_t *queue);
int queue_is_empty(circular_queue_t *queue);
int enqueue_msg(circular_queue_t *queue, can_msg_t item);
int dequeue_msg(circular_queue_t *queue, can_msg_t *dataptr);

#endif
