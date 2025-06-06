#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <linux/videodev2.h>
#include "utilV4l2.h"

#define MAX_DEV_COUNT 8
static Camera *cameras[MAX_DEV_COUNT];

#define V4L2_PIX_FMT V4L2_PIX_FMT_Y10
static enum v4l2_memory st_memory_type;

static struct bufferInfo *v4l2_get_buffer(struct devInfo *dev, const uint32_t index)
{
	struct bufferInfo *target;

	for (int i = 0; i < BUFCOUNT; i++) {
		struct bufferInfo *tmp = &dev->info[i];
		if (tmp->index == index) {
			target = tmp;
			break;
		}
	}

	if (!target) {
		fprintf(stderr, "**WARNING: Cannot find matched dma buffer**\n");
		return NULL;
	}

	return target;
}

/* Function Name: v4l2_queue_buffer
 * Description: 
 * 	To push the buffer in to reuse the buffer. Since each device probably has
 *	multiple buffers, it is neccessary to specify the buffer index. The index
 *	is store in the buffer info structure and could be gotton from v4l2_dequeue_buffer
 * Parameters:
 * 	dev: Input. Structure representing each camera
 * 	index: Input. Specify which buffer should be resued
 * 	
 * Return: No return
 */
void v4l2_queue_buffer(struct devInfo *dev, uint32_t index)
{
	int fd = dev->fd;
	struct v4l2_buffer buf;
	struct bufferInfo *target = v4l2_get_buffer(dev, index);

	if (!target)
		return;

	memset(&buf, 0, sizeof(buf));
	buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	buf.memory = st_memory_type;
	buf.index = target->index;
	if (st_memory_type == V4L2_MEMORY_DMABUF)
		buf.m.fd = target->dmabuf_fd;

	if (xioctl(fd, VIDIOC_QBUF, &buf) == -1)
		fprintf(stderr, "**WARNING: V4L2 queue buffer failed**\n");
}

/* Function Name: v4l2_dequeue_buffer
 * Description: 
 * 	To pop out the data from the device to the buffer. The data 
 *	could be read from dmabuf-fd or mmap ptr
 * Parameters:
 * 	dev: Input. Structure representing each camera
 * 	
 * Return: A buffer info structure storing the data for SUCCESS, or NULL for Failed
 */
struct bufferInfo *v4l2_dequeue_buffer(struct devInfo *dev)
{
	int fd = dev->fd;
	struct v4l2_buffer buf;
	struct bufferInfo *target;

	memset(&buf, 0, sizeof(buf));

	buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	buf.memory = st_memory_type;

	if (xioctl(fd, VIDIOC_DQBUF, &buf) == -1) {
		switch(errno) {
		case EIO:
			/* EIO can be ignored */
			break;
		case EAGAIN:
			fprintf(stderr, "WARNING: No data to read from camera\n");
			break;
		default:
			fprintf(stderr, "WARNING: VIDIOC_DQBUF has something wrong\n");
		};
		return NULL;
	}

	target = v4l2_get_buffer(dev, buf.index);
	if (!target)
		return NULL;

	return target;
}

/* Function Name: v4l2_stop_capturing
 * Description: 
 * 	To stop video capturing
 * Parameters:
 * 	dev: Input. Structure representing each camera
 * 	
 * Return: No return
 */
void v4l2_stop_capturing(struct devInfo *dev)
{
	enum v4l2_buf_type type;
	int fd = dev->fd;

	type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	if (xioctl(fd, VIDIOC_STREAMOFF, &type) == -1)
		fprintf(stderr, "**WARNING: Something wrong when V4L2 stream off**\n");
}

/* Function Name: v4l2_start_capturing
 * Description: 
 * 	To enqueue the buffers of this device and start capturing
 * Parameters:
 * 	dev: Input. Structure representing each camera
 * 	
 * Return: No return
 */
void v4l2_start_capturing(struct devInfo *dev)
{
	enum v4l2_buf_type type;
	int fd = dev->fd;	

	for (uint32_t i = 0; i < BUFCOUNT; i++)
		v4l2_queue_buffer(dev, i);
	

	type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	if (xioctl(fd, VIDIOC_STREAMON, &type) == -1) {
		fprintf(stderr, "**ERROR: Failed to start V4L2 streaming**\n");
		exit(1);
	}
}

/* Function Name: v4l2_export_buffer
 * Description: 
 * 	To export the dma-buf fd and store it into each buffer's ingo structure
 *	To use this function, buffer memory type shall be V4L2_MEMORY_MMAP
 * Parameters:
 * 	dev: Input. Structure representing each camera
 * 	
 * Return: No return
 */
void v4l2_export_buffer(struct devInfo *dev)
{
	struct v4l2_exportbuffer expbuf;
	int fd = dev->fd;

	for (int i = 0; i < BUFCOUNT; i++) {
		memset(&expbuf, 0, sizeof(expbuf));
		expbuf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
		expbuf.index = dev->info[i].index;

		if (xioctl(fd, VIDIOC_EXPBUF, &expbuf) == -1) {
			fprintf(stderr, "**ERROR: Cannot export dma-buf from V4L2**\n");
			exit(1);
		}

		dev->info[i].dmabuf_fd = expbuf.fd;
	}	
}

static void v4l2_mmap_buffer(struct devInfo *dev, struct v4l2_buffer buf)
{
	int fd = dev->fd;
	int idx = buf.index;
	dev->info[idx].length = buf.length;
	if (buf.memory == V4L2_MEMORY_MMAP)
		dev->info[idx].start = mmap(NULL, buf.length, PROT_READ | PROT_WRITE,
					      MAP_SHARED, fd, buf.m.offset);

}

/* Function Name: v4l2_rel_buffer
 * Description: 
 * 	To release the buffers allocated by this device
 * Parameters:
 * 	dev: Input. Structure representing each camera
 * 	
 * Return: No return
 */
void v4l2_rel_buffer(struct devInfo *dev)
{
	struct bufferInfo *buf;
	struct v4l2_requestbuffers reqbuf = {0};
	int fd = dev->fd;
	reqbuf.count = 0;
	reqbuf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	reqbuf.memory = st_memory_type;

	for (int i = 0; i < BUFCOUNT; i++) {
		buf = &dev->info[i];
		if (buf->start)
			munmap(buf->start, buf->length);
	}

	if (xioctl(fd, VIDIOC_REQBUFS, &reqbuf) == -1)
		fprintf(stderr, "WARNING: Failed to release buffer from V4L2\n");
}

/* Function Name: v4l2_req_buffer
 * Description: 
 * 	To request buffers with specific memory type
 *	Now I only provide mmap for memory type mmap,
 *	and the type should be identical throughout all buffers and devices
 * Parameters:
 * 	dev: Input. Structure representing each camera
 *	flag: Input. Enum for buffer memory type
 * 	
 * Return: No return
 */
void v4l2_req_buffer(struct devInfo *dev, int flag)
{
	int fd = dev->fd;
	struct v4l2_requestbuffers req;
	memset(&req, 0, sizeof(req));

	req.count = (uint32_t)BUFCOUNT;
	req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

	switch(flag) {
	case V4L2_REQ_DMA:
		req.memory = V4L2_MEMORY_DMABUF;
		break;
	case V4L2_REQ_MMAP:
		req.memory = V4L2_MEMORY_MMAP;
		break;
	default:
		fprintf(stderr, "**ERROR: Unknown memory type for V4L2 request buffer**\n");
		exit(1);
	}

	st_memory_type = req.type;

	if (xioctl(fd, VIDIOC_REQBUFS, &req) == -1) {
		if (EINVAL == errno) {
			fprintf(stderr, "**ERROR: Not support this mem type buffer**\n");
			exit(1);
		} else {
			fprintf(stderr, "**WARNING: VIDIOC_REQBUFS errno %d: %s**\n",
				errno, strerror(errno));
		}
	}

	if (req.count < 2) {
		fprintf(stderr, "**ERROR: Insufficient buffer memory**\n");
		exit(1);
	}
	
	for (int i = 0; i < BUFCOUNT; i++) {
		struct v4l2_buffer buf;
		memset(&buf, 0, sizeof(buf));
	
		buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
		buf.memory = st_memory_type;
		buf.index = (uint32_t)i;

		if (xioctl(fd, VIDIOC_QUERYBUF, &buf) == -1)
			fprintf(stderr, "**WARNING: Cannot query the buffer info**\n");

		dev->info[i].index = buf.index;
		if (buf.memory == V4L2_MEMORY_MMAP)
			v4l2_mmap_buffer(dev, buf);
	}
}

/* Function Name: v4l2_init
 * Description: 
 * 	To confirm the capabilities before requesting buffers
 * Parameters:
 * 	dev: Input. Structure representing each camera
 *	width: Input. Buffer width to request later
 *	height: Input. Buffer height to request later
 * 	
 * Return: No return
 */
void v4l2_init(struct devInfo *dev, uint32_t width, uint32_t height)
{
	struct v4l2_capability cap;
	struct v4l2_cropcap cropcap;
	struct v4l2_crop crop;
	struct v4l2_format fmt;
	int fd = dev->fd;

	if (xioctl(fd, VIDIOC_QUERYCAP, &cap) == -1) {
		if (errno == EINVAL) {
			fprintf(stderr, "**ERROR: Not a V4L2 device**\n");
			exit(1);
		} else {
			fprintf(stderr, "**ERROR: VIDIOC_QUERYCAP**\n");	
		}
	}

	if (!(cap.capabilities & V4L2_CAP_VIDEO_CAPTURE)) {
		fprintf(stderr, "**ERROR: Not a video capture device**\n");
		exit(1);
	}

	if (!(cap.capabilities & V4L2_CAP_STREAMING)) {
		fprintf(stderr, "**ERROR: Not support streaming**\n");
		exit(1);
	}

	memset(&cropcap, 0, sizeof(cropcap));
	cropcap.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

	if (xioctl(fd, VIDIOC_CROPCAP, &cropcap) == 0) {
		crop.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
		crop.c = cropcap.defrect;

		if (xioctl(fd, VIDIOC_S_CROP, &crop) == -1) {
			switch(errno) {
			case EINVAL:
				fprintf(stderr, "**WARNING: Not support this crop setting**\n");
				break;
			default:
				fprintf(stderr, "**WARNING: VID_S_CROP error. Ignore the setting**\n");
				break;
			}
		}
	} else
		fprintf(stderr, "**WARNING: Not support V4L2 crop**\n");

	memset(&fmt, 0, sizeof(fmt));
	fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	if (xioctl(fd, VIDIOC_G_FMT, &fmt) == -1)
		fprintf(stderr, "**WARNING: Failed to get format from V4L2**\n");

	fmt.fmt.pix.width = width;
	fmt.fmt.pix.height = height;
	fmt.fmt.pix.pixelformat = V4L2_PIX_FMT;
	fmt.fmt.pix.field = V4L2_FIELD_ANY;

	if (xioctl(fd, VIDIOC_S_FMT, &fmt) == -1)
		fprintf(stderr, "**WARNING: Failed to set format to V4L2**\n");

	/* Get format again to ensure V4L2 didn't mess it */
	memset(&fmt, 0, sizeof(fmt));
	fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	if (xioctl(fd, VIDIOC_G_FMT, &fmt) == -1)
		fprintf(stderr, "**WARNING: Failed to get format from V4L2**\n");
}

/* Function Name: v4l2_open
 * Description: 
 * 	To open the char dev and store the fd and name in its info structure
 * Parameters:
 * 	dev: Output. Structure representing each camera
 *	dev_name: Input. Device node in sysfs
 * 	
 * Return: No return
 */
static void v4l2_open(struct devInfo *dev, const char *dev_name)
{
	struct stat st;
	int fd;

	if (stat(dev_name, &st) == -1) {
		fprintf(stderr, "**ERROR: Cannot identify '%s': %d, %s**\n",
			dev_name, errno, strerror(errno));
		exit(1);
	};

	if (!S_ISCHR(st.st_mode)) {
		fprintf(stderr, "**ERROR: %s is not device**\n", dev_name);
		exit(1);
	}

	fd = open(dev_name, O_RDWR | O_NONBLOCK, 0);
	if (fd == -1) {
		fprintf(stderr, "**ERROR: Cannot open '%s': %d, %s**\n",
			dev_name, errno, strerror(errno));
		exit(1);
	}

	dev->fd = fd;
	dev->devName = dev_name;
}

/* Function Name: v4l2_close
 * Description: 
 * 	To close the char dev
 * Parameters:
 * 	dev: Input. Structure representing each camera
 * 	
 * Return: No return
 */
static void v4l2_close(struct devInfo *dev)
{
	int fd = dev->fd;
	
	close(fd);
}

/* Resources management function */

struct devInfo *v4l2_get_dev_by_id(int devId)
{
	Camera *dev;
	int count;

	for (count = 0; count < MAX_DEV_COUNT; count++) {
		dev = cameras[count];
		if (devId == dev->devId)
			break;
	}

	if (count == MAX_DEV_COUNT)
		return NULL;

	return dev;
}

static void v4l2_add_tail(struct devInfo *dev)
{
	static int idx = 0;
	if (dev)
		cameras[idx++] = dev;
}

static void v4l2_alloc_id(struct devInfo *dev)
{
	int id = -1;

	if (dev)
		id = lookup_id(CONFIG_CAM_ID);

	dev->devId = id;

	if (id == -1)
		fprintf(stderr, "WARNING: Invalid camera id for %s\n", dev->devName);	
}

/* Function Name: v4l2_alloc
 * Description: 
 * 	To create and store a camera to the global scope Camera array for management
 * Parameters:
 * 	No param
 * 	
 * Return: No return
 */
int v4l2_create(const char *dev_name)
{
	Camera *dev;
	dev = malloc(sizeof(Camera));
	if (!dev) {
		fprintf(stderr, "**ERROR: failed to alloc space for device**\n");
		exit(1);
	}
	memset(dev, 0, sizeof(Camera));

	v4l2_open(dev, dev_name);
	v4l2_alloc_id(dev);
	v4l2_add_tail(dev);

	return dev->devId;
}

/* Function Name: v4l2_destroy
 * Description: 
 * 	To release all cameras' buffer and close the devices
 * Parameters:
 * 	No param
 * 	
 * Return: No return
 */
void v4l2_destroy()
{
	for (int i = 0; i < MAX_DEV_COUNT; i++) {
		if (!cameras[i])
			continue;

		v4l2_rel_buffer(cameras[i]);
		v4l2_close(cameras[i]);
		cameras[i] = NULL;
	}
}
