#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <drm/drm_fourcc.h>
#include "util.h"

static int imageCount = 0;

/* EGL extension function pointer */
EGLCREATEIMAGEKHR eglCreateImageKHR;
EGLDESTROYIMAGEKHR eglDestroyImageKHR;
GLEGLIMAGETARGETRENDERBUFFERSTORAGEOES glEGLImageTargetTexture2DOES;

static EGLint GetContextRenderableType(EGLDisplay eglDisplay)
{
	const char *extensions = eglQueryString(eglDisplay, EGL_EXTENSIONS);

	if (extensions != NULL && strstr(extensions, "EGL_KHR_create_context"))
		return EGL_OPENGL_ES3_BIT_KHR;

	return EGL_OPENGL_ES2_BIT;
}

/* Function Name: esCreateImage
 * Description: 
 * 	Create a EGLImage linked to a dma buffer, and store the image
 * 	in both esContext and the bufferInfo
 * Parameters:
 * 	esContext: Input. Store all the information for OpenGL ES app
 * 	buf: Input. Record each dma buffers' fd, index, EGLImage, ptr,and length
 * Return: Return True if success, else return False
 */
GLboolean esCreateImage(ESContext *esContext, struct bufferInfo *buf)
{
	EGLImageKHR tmp;
	EGLint imageAttribs[] = {
					EGL_WIDTH, esContext->width,
					EGL_HEIGHT, esContext->height,
					EGL_LINUX_DRM_FOURCC_EXT, DRM_FORMAT_ARGB8888,
					EGL_DMA_BUF_PLANE0_FD_EXT, buf->dmabuf_fd,
					EGL_DMA_BUF_PLANE0_PITCH_EXT, esContext->width * 4,
					EGL_DMA_BUF_PLANE0_OFFSET_EXT, 0,
					EGL_NONE
				};

	tmp = eglCreateImageKHR(esContext->eglDisplay, EGL_NO_CONTEXT,
				EGL_LINUX_DMA_BUF_EXT, NULL, imageAttribs);

	if (!tmp || tmp == EGL_NO_IMAGE_KHR) {
		fprintf(stderr, "eglCreateImageKHR failed. %x\n", eglGetError());
		return GL_FALSE;
	}

	buf->eglImage = tmp;
	esContext->eglImages[imageCount++] = tmp;
	return GL_TRUE;
}

/* Function Name: esCreateWindow
 * Description: 
 * 	Create a window with size(width) x (height) for OpenGL ES by EGL
 * 	In rcar-v4h, We run the app on NullWS.
 * Parameters:
 * 	esContext: Input. Store all the information for OpenGL ES app
 * 	width: Input. Width of the width you wish, like ->(1920) x (1080)
 * 	height: Input. Height of the window you wish, like (1920) x (1080) <-
 * 	flags:Input. Used in attributeList to get appropriate config for egl surface
 * Return: Return True if success, else return False
 */
GLboolean esCreateWindow(ESContext *esContext, GLint width, GLint height, GLuint flags)
{
	EGLConfig config;
	EGLint majorVersion;
	EGLint minorVersion;
	EGLint contextAttribs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};

	eglCreateImageKHR = (EGLCREATEIMAGEKHR)eglGetProcAddress("eglCreateImageKHR");
	eglDestroyImageKHR = (EGLDESTROYIMAGEKHR)eglGetProcAddress("eglDestroyImageKHR");
	glEGLImageTargetTexture2DOES = (GLEGLIMAGETARGETRENDERBUFFERSTORAGEOES)eglGetProcAddress("glEGLImageTargetTexture2DOES");

	if (!glEGLImageTargetTexture2DOES)
		fprintf(stderr, "**ERROR: Don't have egl extension**\n");

	esContext->width = width;
	esContext->height = height;
	esContext->eglDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);

	if (esContext->eglDisplay == EGL_NO_DISPLAY)
		return GL_FALSE;

	if (!eglInitialize(esContext->eglDisplay, &majorVersion, &minorVersion))
		return GL_FALSE;

	{
		EGLint numConfigs = 0;
		EGLint attributeList[] = 
		{
			EGL_RED_SIZE,		5,
			EGL_GREEN_SIZE,		6,
			EGL_BLUE_SIZE,		5,
			EGL_ALPHA_SIZE,		(flags & ES_WINDOW_ALPHA) ? 8 : EGL_DONT_CARE,
			EGL_DEPTH_SIZE,		(flags & ES_WINDOW_DEPTH) ? 8 : EGL_DONT_CARE,
			EGL_STENCIL_SIZE,	(flags & ES_WINDOW_STENCIL) ? 8 : EGL_DONT_CARE,
			EGL_SAMPLE_BUFFERS,	(flags & ES_WINDOW_MULTISAMPLE) ? 1 : 0,
			EGL_RENDERABLE_TYPE,	GetContextRenderableType(esContext->eglDisplay),
			EGL_NONE
		};

		if (!eglChooseConfig(esContext->eglDisplay, attributeList, &config, 1, &numConfigs))
			return GL_FALSE;

		if (numConfigs < 1)
			return GL_FALSE;
	}

	esContext->eglSurface = eglCreateWindowSurface(esContext->eglDisplay, config,
						       EGL_DEFAULT_WINDOW, NULL);

	if (esContext->eglSurface == EGL_NO_SURFACE) {
		switch(eglGetError())
		{
		case EGL_BAD_MATCH:
			printf("\t\t-eglCreateWindowSurface error: EGL_BAD_MATCH\n");
			break;
		case EGL_BAD_CONFIG:
			printf("\t\t-eglCreateWindowSurface error: EGL_BAD_CONFIG\n");
			break;
		case EGL_BAD_NATIVE_WINDOW:
			printf("\t\t-eglCreateWindowSurface error: EGL_BAD_NATIVE_WINDOW\n");
			break;
		case EGL_BAD_ALLOC:
			printf("\t\t-eglCreateWindowSurface error: EGL_BAD_ALLOC\n");
			break;
		}
	}

	if (esContext->eglSurface == EGL_NO_SURFACE)
		return GL_FALSE;

	esContext->eglContext = eglCreateContext(esContext->eglDisplay, config,
						 EGL_NO_CONTEXT, contextAttribs);

	if (esContext->eglContext == EGL_NO_CONTEXT)
		return GL_FALSE;

	//if (!eglMakeCurrent(esContext->eglDisplay, esContext->eglSurface,
	//		    esContext->eglSurface, esContext->eglContext))
	//	return GL_FALSE;
	
	return GL_TRUE;
}

/* Function Name: esDestroyEGL
 * Description: 
 * 	Release EGL resources like Display, Surface, Context, and Images
 * Parameters:
 * 	esContext: Input. Store all the information for OpenGL ES app
 * Return: Return True if success, else return False
 */
GLboolean esDestroyEGL(ESContext *esContext)
{
	EGLDisplay	eglDisplay = esContext->eglDisplay;
	EGLSurface	eglSurface = esContext->eglSurface;
	EGLContext	eglContext = esContext->eglContext;
	EGLImage	*eglImages = esContext->eglImages;

	eglMakeCurrent(eglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE,
		       EGL_NO_CONTEXT);

	for (int i = 0; i < DEVCOUNT * BUFCOUNT; i++) {
		eglDestroyImageKHR(eglDisplay, eglImages[i]);
	}

	eglDestroyContext(eglDisplay, eglContext);
	eglDestroySurface(eglDisplay, eglSurface);
	eglTerminate(eglDisplay);	
	
	return GL_TRUE;
}
