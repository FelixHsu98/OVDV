#ifndef __UTIL_H__
#define __UTIL_H__

#include <GLES3/gl3.h>
#include <EGL/egl.h>

#define ES_WINDOW_RGB		0
#define ES_WINDOW_ALPHA		1
#define ES_WINDOW_DEPTH		2
#define ES_WINDOW_STENCIL	4
#define ES_WINDOW_MULTISAMPLE	8
#define EGL_DEFAULT_WINDOW      EGL_CAST(EGLNativeWindowType,0)

#define ES_CALLBACK_DRAW	0
#define ES_CALLBACK_SHUTDOWN	1

typedef uint32_t ESCallbackId;

struct UserData {
	GLuint	programObject;
	GLuint	vboId_vertex;
	GLuint	vboId_texCoor;
	GLuint	vaoId;
	GLint	samplerLoc;
	GLuint	textureId;
};

typedef struct ESContext ESContext;

struct ESContext {
	void		*userData;
	char		*imagePtr;
	GLint 		width;
	GLint		height;
	EGLDisplay	eglDisplay;
	EGLSurface	eglSurface;
	EGLContext	eglContext;

	// Callbacks
	void (*draw)(ESContext *);
	void (*shutdown)(ESContext *);
	void (*update)(ESContext *);
};

/* EGL function prototype */
GLboolean esCreateWindow (ESContext *esContext, GLint width, GLint height, GLuint flags);

/* GLES function prototype */
GLuint LoadShader (GLenum type, const char *filename);
GLuint CreateTexture2D(ESContext *esContext);
void esRegisterCallback (ESContext *esContext);
void bindPrimitivesWithVAO(ESContext *esContext, GLfloat *vtxData);

#endif
