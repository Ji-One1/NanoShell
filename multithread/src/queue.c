/* queue.c */
#include "queue.h"
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

// Initializes and returns a new empty queue
struct queue *make_queue() {
    struct queue *q = malloc(sizeof(struct queue));

    q->head = NULL;
    q->tail = NULL;
    pthread_mutex_init(&q->lock, NULL);
    sem_init(&q->items, 0, 0);

    return q;
}

// Adds an item to the queue
void enqueue(struct queue *q, void *item) {
    // Initialize new_node with the given item
    queue_node_t *new_node = malloc(sizeof(queue_node_t));
    new_node->item = item;
    new_node->next = NULL;
    new_node->prev = NULL;

    pthread_mutex_lock(&q->lock);

    if (q->tail == NULL) {
        // Adding node to an empty queue
        q->head = new_node;
        q->tail = new_node;
    } else {
        // Adding node to a non-empty queue
        q->tail->next = new_node;
        new_node->prev = q->tail;
        q->tail = new_node;
    }

    pthread_mutex_unlock(&q->lock);

    sem_post(&q->items);
}

// Removes and returns an item (blocks if the queue is empty)
void *dequeue(struct queue *q) {
    // Wait if no item is available in the queue 
    sem_wait(&q->items);

    pthread_mutex_lock(&q->lock);

    queue_node_t *node_to_consume = q->head;

    void *item = node_to_consume->item;
    q->head = node_to_consume->next;
    if (q->head == NULL) {
        // Queue is empty after dequeue 
        q->tail = NULL;
    } else {
        // Queue is non-empty after dequeue
        q->head->prev = NULL;
    }

    pthread_mutex_unlock(&q->lock);

    free(node_to_consume);
    return item;
}

// Cleans up allocated memory and releases resources
void destroy_queue(struct queue *q) {
    queue_node_t *cur = q->head;
    
    while (cur) {
        queue_node_t *next = cur->next;
        free(cur);
        cur = next;
    }

    pthread_mutex_destroy(&q->lock);
    sem_destroy(&q->items);

    free(q);
}
