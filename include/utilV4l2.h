#ifndef __UTILV4L2_H__
#define __UTILV4L2_H__

#include <stdlib.h>
#include <errno.h>
#include <sys/ioctl.h>
#include "buffer.h"
#include "config.h"

#define V4L2_REQ_DMA	0
#define V4L2_REQ_MMAP	1

typedef struct devInfo Camera;
extern Camera *cameras;

struct devInfo {
	int fd;	
	const char *devName;
	struct bufferInfo info[BUFCOUNT];
	int oc[4];	// Object coordinate {x, y, w, h} from bottom left
};

inline static int xioctl(int fh, long unsigned int request, void *arg)
{
	int ret;
	
	do {
		ret = ioctl(fh, request, arg);
	} while(ret == -1 && errno == EINTR);

	return ret;
}

void v4l2_alloc();
void v4l2_free();
void v4l2_open(struct devInfo *dev, const char *dev_name);
void v4l2_close(struct devInfo *dev);
void v4l2_init(struct devInfo *dev, uint32_t width, uint32_t height);
void v4l2_req_buffer(struct devInfo *dev, int flag);
void v4l2_rel_buffer(struct devInfo *dev);
void v4l2_export_buffer(struct devInfo *dev);
void v4l2_start_capturing(struct devInfo *dev);
void v4l2_stop_capturing(struct devInfo *dev);
void v4l2_queue_buffer(struct devInfo *dev, uint32_t index);
struct bufferInfo *v4l2_dequeue_buffer(struct devInfo *dev);

#endif
