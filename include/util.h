#ifndef __UTIL_H__
#define __UTIL_H__

#include "buffer.h"
#include "queue.h"
#include "config.h"

#define ES_WINDOW_RGB		0
#define ES_WINDOW_ALPHA		1
#define ES_WINDOW_DEPTH		2
#define ES_WINDOW_STENCIL	4
#define ES_WINDOW_MULTISAMPLE	8
#define EGL_DEFAULT_WINDOW      EGL_CAST(EGLNativeWindowType,0)

#define ES_CALLBACK_DRAW	0
#define ES_CALLBACK_SHUTDOWN	1
#define ES_CALLBACK_UPDATE_FPS	2

typedef uint32_t ESCallbackId;

struct UserData {
	/* Use for Camera Image */
	GLuint	programObject;
	GLuint	vboId_vertex;
	GLuint	vboId_texCoor;
	GLuint	vaoId;
	GLint	samplerLoc;
	GLuint	textureId;

	/* Use for FPS */
	GLuint	fpsObject;
	GLuint  projectionLoc;
	GLuint  colorLoc;
	float	projection[16];	// projection matrix from pixel coord to NDC for fps
	int	quadsCount;
	char 	*fpsBuffer;
};


typedef struct ESContext ESContext;

struct ESContext {
	GLint		displayId;	// Use to search this ctx
	void		*userData;
	char		*imagePtr; 	// For debug use
	RQ		*rq;
	GLint 		width;
	GLint		height;
	EGLDisplay	eglDisplay;
	EGLSurface	eglSurface;
	EGLContext	eglContext;
	EGLImageKHR	*eglImages;
	int		cameraCount;
	int		imageCount;

	// Callbacks
	void (*draw)(ESContext *, int, int, int, int);
	void (*shutdown)(ESContext *);
	void (*update)(ESContext *);
};


/* EGL_KHR_image_base extension function */
typedef EGLImageKHR (*EGLCREATEIMAGEKHR)(EGLDisplay display, EGLContext ctx, EGLenum target, EGLClientBuffer buffer, EGLint *attrList);
typedef EGLBoolean (*EGLDESTROYIMAGEKHR)(EGLDisplay display, EGLImageKHR image);
extern EGLCREATEIMAGEKHR eglCreateImageKHR __attribute__((unused));
extern EGLDESTROYIMAGEKHR eglDestroyImageKHR __attribute__((unused));

/* GL_OES_EGL_image_external function */
typedef void (*GLEGLIMAGETARGETRENDERBUFFERSTORAGEOES)(GLenum target, GLeglImageOES image);
extern GLEGLIMAGETARGETRENDERBUFFERSTORAGEOES glEGLImageTargetTexture2DOES __attribute__((unused));

/* EGL core function prototype */
GLboolean	esCreateWindow (ESContext *esContext, GLint width, GLint height, GLuint flags);
GLboolean	esCreateImage(ESContext *esContext, struct bufferInfo *buf);
GLboolean	esDestroyEGL(ESContext * esContext);

/* Primary function for this app */
int 		esAllocate();
ESContext 	*esGetById(int displayId);
int 		esInit (ESContext *esContext);
void		esRegisterCallback (ESContext *esContext);
void		esBindPrimitives(ESContext *esContext, GLfloat *vtxData);
void		esUpdateTexture(ESContext *esContext, struct bufferInfo *buf);
void 		esFree(ESContext *esContext);
void		esDestroy();

#endif
