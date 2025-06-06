#ifndef __QUEUE_H__
#define __QUEUE_H__

#include <stdbool.h>
#include <pthread.h>
#include "buffer.h"
#include "config.h"

typedef struct queueData Item;
struct queueData {
	struct bufferInfo *buf;
	int oc[4];
};

typedef struct renderQueue RQ;
struct renderQueue {
	pthread_mutex_t *lock;
	pthread_cond_t cond_capture;
	pthread_cond_t cond_render;
	int front;
	int tail;
	int size;
	int capacity;
	int max_cap;
	int queue_id;
	Item *data;
};

void RQResize();
void RQWakeupAll();
void RQCreate();
void RQDestroy();
RQ *RQGetById(int queue_id);
bool RQIsFull(RQ *q);
bool RQIsEmpty(RQ *q);
bool RQEnqueue(RQ *q, Item *data);
bool RQDequeue(RQ *q, Item *data);

#endif
