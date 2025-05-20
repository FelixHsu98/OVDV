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
pthread_cond_t cond_capture;
pthread_cond_t cond_render;
pthread_cond_t cond_terminal;
static int counter = 0;
static int MAXCAM;
static int termination = 0;

static struct renderQueue *rq;

void *captureFunc(void *arg)
{
	Camera *camera = (Camera *)arg;
	int ret, failed = 0;
	int fd = camera->fd;
	struct bufferInfo *buf;

	if (!termination)
		v4l2_start_capturing(camera);

	struct pollfd fds[] = {
		{.fd = fd, .events = POLLIN},
	};

	while (!termination) {
		ret = poll(fds, 1, 3000);
		if (termination)
			break;
		else if (ret == 0) {
			fprintf(stderr, "**WARNING: No data from %s, prune this camera off**\n", camera->devName);
			pthread_mutex_lock(&mutex);
			MAXCAM--;
			if (counter == MAXCAM)
				pthread_cond_signal(&cond_render);
			pthread_mutex_unlock(&mutex);
			failed = 1;
			break;

		} else if (fds[0].revents & POLLIN) {
			buf = v4l2_dequeue_buffer(camera);
			if (!buf) {
				fprintf(stderr, "**WARNING: Didn't get data from %s, prune this camera off**\n", camera->devName);
				break;
			}
		}

		pthread_mutex_lock(&mutex);
		rq[counter].buf = buf;
		rq[counter].oc[0] = camera->oc[0];
		rq[counter].oc[1] = camera->oc[1];
		rq[counter].oc[2] = camera->oc[2];
		rq[counter].oc[3] = camera->oc[3];
		counter++;
		if (counter == MAXCAM)
			pthread_cond_signal(&cond_render);

		pthread_cond_wait(&cond_capture, &mutex);
		pthread_mutex_unlock(&mutex);
	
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
	struct UserData *userData = (struct UserData *)esContext->userData;
	GLfloat vVertices[] = {
				/*NDC(x, y, z) Pixel(x_p, y_p)*/
				-1.0f,  1.0f, 0.0f, 0.0f, 2.0f,
				 1.0f,  1.0f, 0.0f, 1920.0f, 2.0f,
				-1.0f, -1.0f, 0.0f, 0.0f, 1020.0f, 
				 1.0f, -1.0f, 0.0f, 1920.0f, 1020.0f
			      };

	eglMakeCurrent(esContext->eglDisplay, esContext->eglSurface,
		       esContext->eglSurface, esContext->eglContext);
	esInit(esContext);
	esBindPrimitives(esContext, vVertices);

	while (!termination) {
		pthread_mutex_lock(&mutex);
		while (!termination && counter != MAXCAM)
			pthread_cond_wait(&cond_render, &mutex);

		glClear(GL_COLOR_BUFFER_BIT);

		for (int i = 0; i < counter; i++) {
			esUpdateTexture(esContext, rq[i].buf);
			if (esContext->draw)
				esContext->draw(esContext, rq[i].oc[0], rq[i].oc[1], rq[i].oc[2], rq[i].oc[3]);
		}

		calculateFps(&userData->quadsCount, userData->fpsBuffer);

		if (userData->quadsCount)
			esContext->update(esContext);

		eglSwapBuffers(esContext->eglDisplay, esContext->eglSurface);
		counter = 0;
		pthread_cond_broadcast(&cond_capture);
		pthread_mutex_unlock(&mutex);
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
        pthread_cond_broadcast(&cond_capture);
        pthread_cond_broadcast(&cond_render);
	pthread_cond_broadcast(&cond_terminal);
}

int main (int argc, char *argv[])
{
	struct sigaction action;
	pthread_t cameraThread;
	pthread_t renderThread;
	ESContext *esContext;

	parseArgs(argc, argv);

	pthread_mutex_init(&mutex, NULL);
	pthread_cond_init(&cond_capture, NULL);
	pthread_cond_init(&cond_render, NULL);
	pthread_cond_init(&cond_terminal, NULL);

	action.sa_handler = termination_handler;
	sigemptyset(&action.sa_mask);
	action.sa_flags = 0;

	set_sigaction(SIGINT, &action);
	set_sigaction(SIGTERM, &action);

	v4l2_alloc();
	for (int i = 0; i < DEVCOUNT; i++ ) {	
		v4l2_open(&cameras[i] ,default_cam_path[i]);
		v4l2_init(&cameras[i], 1920, 1080);
		v4l2_req_buffer(&cameras[i], V4L2_REQ_MMAP);
		v4l2_export_buffer(&cameras[i]);
		cameras[i].oc[0] = defaultObjCoord[i][0];
		cameras[i].oc[1] = defaultObjCoord[i][1];
		cameras[i].oc[2] = defaultObjCoord[i][2];
		cameras[i].oc[3] = defaultObjCoord[i][3];
	}

	printf("Program start\n");	
	if (!(esContext = esAllocate()))
		return 1;

	printf("\t-Register callback\n");	
	esRegisterCallback(esContext);

	printf("\t-EGL create window\n");	
	if (!esCreateWindow(esContext, 1920, 1080, ES_WINDOW_RGB))
		goto err_free_resources;

	printf("\t-EGL create image\n");
	for (int i = 0; i < DEVCOUNT; i++) {
		for (int j = 0; j < BUFCOUNT; j++) {
			if (!esCreateImage(esContext, &cameras[i].info[j]))
				goto err_free_resources;
		}
	}

	printf("\t-start drawing\n");	
	MAXCAM = DEVCOUNT;
	rq = esContext->rq;
	if (pthread_create(&renderThread, NULL, renderFunc, (void *)esContext))
		goto err_free_resources;

	for (int i = 0; i < DEVCOUNT; i++) {
		if (pthread_create(&cameraThread, NULL, captureFunc, (void *)&cameras[i]))
			goto err_free_resources;
	}

	for (int i = 0; i < DEVCOUNT; i++)
		pthread_join(cameraThread, NULL);

	pthread_join(renderThread, NULL);

	printf("\t-Shutdown and deinit\n");
	esFree(esContext);

	for (int i = 0; i < DEVCOUNT; i++) {
		v4l2_rel_buffer(&cameras[i]);
		v4l2_close(&cameras[i]);
	}
	v4l2_free();

	releaseArgs();

	return 0;

err_free_resources:
	esFree(esContext);
	for (int i = 0; i < DEVCOUNT; i++) {
		v4l2_rel_buffer(&cameras[i]);
		v4l2_close(&cameras[i]);
	}
	v4l2_free();
	
	releaseArgs();

	return 1;
}

