#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include "queue.h"

#define MAX_RQ_NUM	2

RQ *RQs[MAX_RQ_NUM];

void RQResize(RQ *q, int num)
{
	pthread_mutex_lock(q->lock);
	if (q->capacity + num < q->max_cap)
		q->capacity += num;
}

void RQWakeupAll()
{
	RQ *rq;

	for (int i = 0; i < MAX_RQ_NUM; i++) {
		rq = RQGetById(i);
		if (!rq)
			continue;

        	pthread_cond_broadcast(&rq->cond_capture);
        	pthread_cond_broadcast(&rq->cond_render);
	}
}

void RQCreate()
{
	int groupCount = (DISPLAY_MODE == 3) ? 2 : 1;
	
	memset(RQs, 0, MAX_RQ_NUM * sizeof(RQ));

	for (int i = 0; i < groupCount; i++) {
		RQ *q;
		q = malloc(sizeof(RQ));
		if (!q) {
			fprintf(stderr, "**ERROR: Failed to alloc space for RQ**\n");
			exit(1);
		}
		memset(q, 0, sizeof(RQ));
		q->lock = malloc(sizeof(pthread_mutex_t));
		pthread_mutex_init(q->lock, NULL);
		pthread_cond_init(&q->cond_capture, NULL);
		pthread_cond_init(&q->cond_render, NULL);
		q->front = 0;
		q->tail = -1;
		q->size = 0;
	
		if (DISPLAY_MODE != 3)
			q->capacity = DEVCOUNT;
		else if (DISPLAY_MODE == 3 && i == 0)
			q->capacity = 4;
		else
			q->capacity = DEVCOUNT - 4;

		q->data = malloc(q->capacity * sizeof(Item));
		if (!q->data) {
			fprintf(stderr, "**ERROR: Failed to alloc space for RQ->data**\n");
			exit(1);
		}
		q->max_cap = q->capacity;
		q->queue_id = lookup_id(CONFIG_QUE_ID);
		if (q->queue_id == -1)
			fprintf(stderr, "**WARNING: Invalid queue id**\n");
		RQs[i] = q;
	}
}

void RQDestroy()
{
	int groupCount = (DISPLAY_MODE == 3) ? 2 : 1;
	for (int i = 0; i < groupCount; i++) {
		free(RQs[i]->lock);
		free(RQs[i]);
	}
}

RQ *RQGetById(int queue_id)
{
	RQ *q;
	int i;

	for (i = 0; i < MAX_RQ_NUM; i++) {
		q = RQs[i];
		if (q && queue_id == q->queue_id)
			break;
	}

	if (i == MAX_RQ_NUM)
		return NULL;

	return q;
}

bool RQIsFull(RQ *q)
{
	bool ret = false;
	pthread_mutex_lock(q->lock);
	ret = (q->size == q->capacity);
	pthread_mutex_unlock(q->lock);

	return ret;
}

bool RQIsEmpty(RQ *q)
{
	bool ret = false;
	
	pthread_mutex_lock(q->lock);
	ret = (q->size == 0);
	pthread_mutex_unlock(q->lock);

	return ret;
}

/* Function Name: RQEnqueue
 * Description: 
 * 	Enqueue data into the queue.
 * 	Notice the function won't free the lock. User calling this function
 * 	shall manually call pthread_mutex_unlock
 * Parameters:
 * 	q: renedering queue
 * 	data: data for the queue
 * Return: Return True if the queue is not full after enqueue, else return False
 */
bool RQEnqueue(RQ *q, Item *data)
{
	pthread_mutex_lock(q->lock);
	if (q->size == q->capacity) {
		pthread_mutex_unlock(q->lock);
		return false;
	}

	q->tail = (q->tail + 1) % q->capacity;
	q->data[q->tail] = *data;
	q->size++;

	return q->size == q->capacity;
}

/* Function Name: RQDequeue
 * Description: 
 * 	Dequeue the data from queue and store in parameter data
 * 	Notice the function won't free the lock. User calling this function
 * 	shall manually call pthread_mutex_unlock
 * Parameters:
 * 	q: renedering queue
 * 	data: data popped from the queue
 * Return: Return True if the queue is not empty after dequeue, else return False
 */
bool RQDequeue(RQ *q, Item *data)
{
	pthread_mutex_lock(q->lock);

	if (q->size == 0) {
		pthread_mutex_unlock(q->lock);
		return false;
	}

	if (data) *data = q->data[q->front];
	q->front = (q->front + 1) % q->capacity;
	q->size--;

	return q->size == 0;
}
