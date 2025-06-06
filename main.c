#define _POSIX_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <poll.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include "util.h"
#include "utilV4l2.h"
#include "tools.h"

pthread_mutex_t mutex;
pthread_cond_t cond_terminal;
static int termination = 0;

void *captureFunc(void *arg)
{
	Camera *camera = (Camera *)arg;
	int ret, failed = 0;
	int fd = camera->fd;
	struct bufferInfo *buf;
	struct queueData data;

	if (!termination)
		v4l2_start_capturing(camera);

	data.oc[0] = camera->oc[0];
	data.oc[1] = camera->oc[1];
	data.oc[2] = camera->oc[2];
	data.oc[3] = camera->oc[3];

	struct pollfd fds[] = {
		{.fd = fd, .events = POLLIN},
	};

	while (!termination) {
		ret = poll(fds, 1, 3000);
		if (termination) {
			break;
		}
		else if (ret == 0) {
			fprintf(stderr, "**WARNING: No data from %s, prune this camera off**\n", camera->devName);
			RQResize(camera->rq, -1);
			if (camera->rq->size == camera->rq->capacity)
				pthread_cond_signal(&camera->rq->cond_render);
			pthread_mutex_unlock(camera->rq->lock);
			failed = 1;
			break;

		} else if (fds[0].revents & POLLIN) {
			buf = v4l2_dequeue_buffer(camera);
			if (!buf) {
				fprintf(stderr, "**WARNING: Didn't get data from %s, prune this camera off**\n", camera->devName);
				break;
			}
		}

		data.buf = buf;
		if (RQEnqueue(camera->rq, &data))
			pthread_cond_signal(&camera->rq->cond_render);

		pthread_cond_wait(&camera->rq->cond_capture, camera->rq->lock);
		pthread_mutex_unlock(camera->rq->lock);
	
		v4l2_queue_buffer(camera, buf->index);
	}
	
	pthread_mutex_lock(&mutex);
	while (!termination && failed)
		pthread_cond_wait(&cond_terminal, &mutex);
	pthread_mutex_unlock(&mutex);

	v4l2_stop_capturing(camera);

	pthread_exit(NULL);
	return NULL;
}

void *renderFunc(void *arg)
{
	ESContext *esContext = (ESContext *)arg;
	RQ *q = esContext->rq;
	struct UserData *userData = (struct UserData *)esContext->userData;
	GLfloat vVertices[] = {
				/*NDC(x, y, z) Pixel(x_p, y_p)*/
				-1.0f,  1.0f, 0.0f, 0.0f, 2.0f,
				 1.0f,  1.0f, 0.0f, 1920.0f, 2.0f,
				-1.0f, -1.0f, 0.0f, 0.0f, 1020.0f, 
				 1.0f, -1.0f, 0.0f, 1920.0f, 1020.0f
			      };
	struct queueData data;

	eglMakeCurrent(esContext->eglDisplay, esContext->eglSurface,
		       esContext->eglSurface, esContext->eglContext);
	esInit(esContext);
	esBindPrimitives(esContext, vVertices);

	while (!termination) {
		while (!termination && !RQIsFull(q)) {
			pthread_mutex_lock(q->lock);
			pthread_cond_wait(&esContext->rq->cond_render, q->lock);
			pthread_mutex_unlock(q->lock);
		}

		glClear(GL_COLOR_BUFFER_BIT);

		while (!RQIsEmpty(q)) {
			RQDequeue(q, &data);
			esUpdateTexture(esContext, data.buf);
			if (esContext->draw)
				esContext->draw(esContext, data.oc[0], data.oc[1], data.oc[2], data.oc[3]);
			pthread_mutex_unlock(q->lock);
		}

		calculateFps(&userData->quadsCount, userData->fpsBuffer);

		if (userData->quadsCount)
			esContext->update(esContext);

		eglSwapBuffers(esContext->eglDisplay, esContext->eglSurface);

		pthread_mutex_lock(q->lock);
		pthread_cond_broadcast(&esContext->rq->cond_capture);
		pthread_mutex_unlock(q->lock);
	}

	pthread_exit(NULL);
	return NULL;
}

static void termination_handler(const int signal)
{
        switch (signal) {
                case SIGINT:
                        printf("\nSIGINT (%i) (Ctrl + c) signal caught.\n", signal);
                        break;
                case SIGTERM:
                        printf("\nSIGTERM (%i) (default 'kill' or 'killall') signal caught.\n", signal);
                        break;
                default:
                        printf("\nUnknown (%i) caught.\n", signal);
                        break;
        }

        termination = 1;
	pthread_cond_broadcast(&cond_terminal);
	RQWakeupAll();
}

int main (int argc, char *argv[])
{
	if (parseArgs(argc, argv)) {
		fprintf(stderr, "**ERROR: There are something wrong while parsing the args**\n");
		exit(1);
	}

	const int displayCount = (DISPLAY_MODE == 3)? 2: 1;

	struct sigaction action;
	pthread_t cameraThread[DEVCOUNT];
	pthread_t renderThread[displayCount];

	// TODO: determine whether this lock is still needed
	pthread_mutex_init(&mutex, NULL);
	pthread_cond_init(&cond_terminal, NULL);

	action.sa_handler = termination_handler;
	sigemptyset(&action.sa_mask);
	action.sa_flags = 0;

	set_sigaction(SIGINT, &action);
	set_sigaction(SIGTERM, &action);

	RQCreate();

	for (int i = 0; i < DEVCOUNT; i++) {	
		int camera_id = v4l2_create(default_cam_path[i]);
		Camera *camera = v4l2_get_dev_by_id(camera_id);

		v4l2_init(camera, WINDOW_WIDTH, WINDOW_HEIGHT);
		v4l2_req_buffer(camera, V4L2_REQ_MMAP);
		v4l2_export_buffer(camera);
		camera->oc[0] = defaultObjCoord[i][0];
		camera->oc[1] = defaultObjCoord[i][1];
		camera->oc[2] = defaultObjCoord[i][2];
		camera->oc[3] = defaultObjCoord[i][3];

		camera->rq = RQGetById(routing[camera_id].queue_id);
	}

	for (int i = 0; i < displayCount; i++) {
		int display_id;
		int queue_id;
		Camera *camera;
		ESContext *ctx;

		if ((display_id = esAllocate()) == -1)
			goto err_free_resources;

		if (!(ctx = esGetById(display_id)))
			goto err_free_resources;

		esRegisterCallback(ctx);
		if (!esCreateWindow(ctx, WINDOW_WIDTH, WINDOW_HEIGHT, ES_WINDOW_RGB))
			goto err_free_resources;

		queue_id = (DISPLAY_MODE == 3)? display_id: 0;
		ctx->rq = RQGetById(queue_id);
		for (int j = 0; j < DEVCOUNT; j++) {
			if (routing[j].display_id != display_id)
				continue;

			camera = v4l2_get_dev_by_id(routing[j].camera_id);
			for (int buf_index = 0; buf_index < BUFCOUNT; buf_index++) {
				esCreateImage(ctx, &camera->info[buf_index]);
			}
		}
	}

	printf("\t-start drawing\n");
	for (int i = 0; i < displayCount; i++) {
		ESContext *ctx = esGetById(i);
		if (pthread_create(&renderThread[i], NULL, renderFunc, (void *)ctx))
			goto err_free_resources;
	}

	for (int i = 0; i < DEVCOUNT; i++) {
		Camera *camera = v4l2_get_dev_by_id(routing[i].camera_id);
		if (pthread_create(&cameraThread[i], NULL, captureFunc, (void *)camera))
			goto err_free_resources;
	}

	for (int i = 0; i < DEVCOUNT; i++)
		pthread_join(cameraThread[i], NULL);

	for (int i = 0; i < displayCount; i++)
		pthread_join(renderThread[i], NULL);
	

	printf("\t-Shutdown and deinit\n");

	esDestroy();
	v4l2_destroy();
	RQDestroy();
	releaseArgs();

	return 0;

err_free_resources:
	esDestroy();
	v4l2_destroy();
	RQDestroy();
	releaseArgs();

	return 1;
}

