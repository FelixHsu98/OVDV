#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "util.h"

static EGLint GetContextRenderableType (EGLDisplay eglDisplay)
{
#ifdef EGL_KHR_create_context
	const char *extensions = eglQueryString(eglDisplay, EGL_EXTENSIONS);

	if (extensions != NULL && strstr(extensions, "EGL_KHR_create_context"))
		return EGL_OPENGL_ES3_BIT_KHR;
#endif
	return EGL_OPENGL_ES2_BIT;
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
GLboolean esCreateWindow (ESContext *esContext, GLint width, GLint height, GLuint flags)
{
	EGLConfig config;
	EGLint majorVersion;
	EGLint minorVersion;
	EGLint contextAttribs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};

	EGLint err;

	esContext->width = width;
	esContext->height = height;
	esContext->eglDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);

	if ((err = eglGetError()) != EGL_SUCCESS)
		printf("\t\t-[Line %d]There might be something wrong!! ERROR code: %d\n", __LINE__, err);

	if (esContext->eglDisplay == EGL_NO_DISPLAY)
		return GL_FALSE;

	if (!eglInitialize(esContext->eglDisplay, &majorVersion, &minorVersion))
		return GL_FALSE;

	if ((err = eglGetError()) != EGL_SUCCESS)
		printf("\t\t-[Line %d]There might be something wrong!! ERROR code: %d\n", __LINE__, err);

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

		if ((err = eglGetError()) != EGL_SUCCESS)
			printf("\t\t-[Line %d]There might be something wrong!! ERROR code: %d\n", __LINE__, err);
	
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

	if ((err = eglGetError()) != EGL_SUCCESS)
		printf("\t\t-[Line %d]There might be something wrong!! ERROR code: %d\n", __LINE__, err);

	if (!eglMakeCurrent(esContext->eglDisplay, esContext->eglSurface,
			    esContext->eglSurface, esContext->eglContext))
		return GL_FALSE;
	
	if ((err = eglGetError()) != EGL_SUCCESS)
		printf("\t\t-[Line %d]There might be something wrong!! ERROR code: %d\n", __LINE__, err);

	return GL_TRUE;
}

