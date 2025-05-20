#ifndef __BUFFER_H__
#define __BUFFER_H__

#include <stdint.h>
#include <GLES3/gl32.h>
#include <GLES3/gl2ext.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <EGL/eglext_REL.h>

struct bufferInfo {
	uint32_t	index;
	void		*start;
	size_t		length;
	int		dmabuf_fd;
	EGLImageKHR	eglImage;
};


#endif
