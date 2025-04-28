#include <stdio.h>
#include <stdlib.h>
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
	GLuint	vboId;
	GLuint	vaoId;
	GLint	samplerLoc;
	GLuint	textureId;
};

typedef struct ESContext ESContext;

struct ESContext {
	void		*userData;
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

EGLint GetContextRenderableType (EGLDisplay eglDisplay)
{
#ifdef EGL_KHR_create_context
	const char *extensions = eglQueryString(eglDisplay, EGL_EXTENSIONS);

	if (extensions != NULL && strstr(extensions, "EGL_KHR_create_context"))
		return EGL_OPENGL_ES3_BIT_KHR;
#endif
	return EGL_OPENGL_ES2_BIT;
}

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

GLuint LoadShader (GLenum type, const char *shaderSrc)
{
	GLuint shader;
	GLint compiled;

	shader = glCreateShader(type);

	if (shader == 0)
		return 0;

	glShaderSource(shader, 1, &shaderSrc, NULL);
	glCompileShader(shader);

	glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);

	if (!compiled) {
		GLint infoLen = 0;

		glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLen);
		if (infoLen > 1) {
			char *infoLog = malloc(sizeof(char) * infoLen);

			glGetShaderInfoLog(shader, infoLen, NULL, infoLog);
			printf("%s\n", infoLog);

			free(infoLog);
		}

		glDeleteShader(shader);
		return 0;
	}

	return shader;
}

GLuint CreateTexture2D()
{
	GLuint textureId;

	GLubyte pixels[] = {255, 255, 0};

	glGenTextures(1, &textureId);
	glBindTexture(GL_TEXTURE_2D, textureId);

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	return textureId;
}

int Init (ESContext *esContext)
{
	struct UserData *userData = esContext->userData;
	char vertexShaderStr[] = 
		"#version 320 es				\n"
		"layout(location = 0) in vec4 a_Position;	\n"
		"layout(location = 1) in vec2 a_texCoord;	\n"
		"out vec2 v_texCoord;				\n"
		"void main()					\n"
		"{						\n"
		"  gl_Position = a_Position;			\n"
		"  v_texCoord = a_texCoord;			\n"
		"}						\n";
	char fragmentShaderStr[] = 
		"#version 320 es				\n"
		"precision mediump float;			\n"
		"in vec2 v_texCoord;				\n"
		"layout(location = 0) out vec4 outColor;	\n"
		"uniform sampler2D s_texture;			\n"
		"void main()					\n"
		"{						\n"
		"  outColor = texture(s_texture, v_texCoord);	\n"
		"}						\n";

	GLuint vertexShader;
	GLuint fragmentShader;
	GLuint programObject;
	GLint linked;

	vertexShader = LoadShader(GL_VERTEX_SHADER, vertexShaderStr);
	fragmentShader = LoadShader(GL_FRAGMENT_SHADER, fragmentShaderStr);

	printf("\t\tShaders compiled success\n");
	programObject = glCreateProgram();

	printf("\t\tCreate program object\n");
	glAttachShader(programObject, vertexShader);
	glAttachShader(programObject, fragmentShader);

	glLinkProgram(programObject);
	glGetProgramiv(programObject, GL_LINK_STATUS, &linked);

	if (!linked) {
		GLint infoLen = 0;

		glGetProgramiv(programObject, GL_INFO_LOG_LENGTH, &infoLen);
		if (infoLen > 1) {
			char *infoLog = malloc(sizeof(char) * infoLen);

			glGetProgramInfoLog(programObject, infoLen, NULL, infoLog);
			printf("Error linking program: \n%s\n", infoLog);
		
			free(infoLog);
		}
		
		glDeleteProgram(programObject);
		return -1;
	}
	
	printf("\t\tLinked shaders\n");

	userData->programObject = programObject;

	userData->samplerLoc = glGetUniformLocation(userData->programObject, "s_texture");

	userData->textureId = CreateTexture2D();
	glClearColor(1.0f, 1.0f, 1.0f, 0.0f);

	return 0;
}

void esRegisterCallback (ESContext *esContext, ESCallbackId id, void (*func)(ESContext *))
{
	switch(id)
	{
	case ES_CALLBACK_DRAW:
		esContext->draw = func;
		break;
	case ES_CALLBACK_SHUTDOWN:
		esContext->shutdown = func;
		break;
	default:
		printf("error: Invalid callback id\n");
		break;
	}
}

void bindPrimitivesWithVAO(ESContext *esContext, GLfloat *vtxData)
{
	struct UserData *userData = esContext->userData;

	glGenBuffers(1, &userData->vboId);
	glBindBuffer(GL_ARRAY_BUFFER, userData->vboId);
	glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat) * 3 * 3, vtxData, GL_STATIC_DRAW);

	glGenVertexArrays(1, &userData->vaoId);
	glBindVertexArray(userData->vaoId);
	
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);

	glBindVertexArray(0);
}

void Draw(ESContext *esContext)
{
	struct UserData *userData = esContext->userData;

	glViewport(0, 0, esContext->width, esContext->height);

	glClear(GL_COLOR_BUFFER_BIT);
	
	glUseProgram(userData->programObject);

	glBindVertexArray(userData->vaoId);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, userData->textureId);

	glUniform1i(userData->samplerLoc, 0);
	
	glDrawArrays(GL_TRIANGLES, 0, 3);

	glBindVertexArray(0);
}

void Shutdown(ESContext *esContext)
{
	struct UserData *userData = esContext->userData;

	glDisableVertexAttribArray(0);
	glDeleteTextures(1, &userData->textureId);
	glDeleteProgram(userData->programObject);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glDeleteBuffers(1, &userData->vboId);
	glDeleteVertexArrays(1, &userData->vaoId);
}

void mainLoop(ESContext *esContext)
{
	GLfloat vVertices[] = {
				0.0f, 0.5f, 0.0f,
				-0.5f, -0.5f, 0.0f,
				0.5f, -0.5f, 0.0f
			      };

	bindPrimitivesWithVAO(esContext, vVertices);

	/* Draw 200 frames and the then stop */
	for (int i = 0; i < 200; i++) {
		if (esContext->draw)
			esContext->draw(esContext);

		eglSwapBuffers(esContext->eglDisplay, esContext->eglSurface);
	}
}

int main (int argc, char *argv[])
{
	ESContext *esContext;
	
	printf("Program start\n");	

	esContext = (ESContext *)malloc(sizeof(*esContext));
	esContext->userData = malloc(sizeof(struct UserData));

	printf("\t-EGL create window\n");	
	if (!esCreateWindow(esContext, 320, 240, ES_WINDOW_RGB))
		return 1;
	
	printf("\t-OpenGL ES link shaders\n");	
	if (Init(esContext))
		return 1;

	printf("\t-Register callback\n");	
	esRegisterCallback(esContext, ES_CALLBACK_DRAW, Draw);
	esRegisterCallback(esContext, ES_CALLBACK_SHUTDOWN, Shutdown);

	printf("\t-start drawing\n");	
	mainLoop(esContext);

	printf("\t-Shutdown and deinit\n");	
	if (esContext->shutdown)
		esContext->shutdown(esContext);

	if (esContext->userData)
		free(esContext->userData);

	if (esContext)
		free(esContext);

	return 0;
}

