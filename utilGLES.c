#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include "util.h"
#include "tools.h"

#define MAX_ES_NUM	2
ESContext *esContexts[MAX_ES_NUM];

static GLuint CreateTexture2D(ESContext *esContext) __attribute__((unused));

static void Draw(ESContext *esContext, int x, int y, int w, int h)
{
	struct UserData *userData = esContext->userData;
	GLushort indices[] = {0, 1, 3, 0, 2, 3};

	glViewport(x, y, w, h);

	glUseProgram(userData->programObject);

	glBindVertexArray(userData->vaoId);

	glUniform1i(userData->samplerLoc, 0);
	
	glDrawElements(GL_TRIANGLE_FAN, 6, GL_UNSIGNED_SHORT, indices);

	glBindVertexArray(0);
}

static void Shutdown(ESContext *esContext)
{
	struct UserData *userData = esContext->userData;

	glDisableVertexAttribArray(0);
	glDeleteTextures(1, &userData->textureId);
	glDeleteProgram(userData->programObject);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glDeleteBuffers(1, &userData->vboId_vertex);
	glDeleteBuffers(1, &userData->vboId_texCoor);
	glDeleteVertexArrays(1, &userData->vaoId);

	esDestroyEGL(esContext);
}

static void UpdateFps(ESContext *esContext)
{
	struct UserData *userData = esContext->userData;

	glUseProgram(userData->fpsObject);
	glViewport(0, 0, esContext->width, esContext->height);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 2, (const void *)userData->fpsBuffer);
	glUniform4f(userData->colorLoc, 0.0, 1.0, 0.0, 1.0);
	glUniformMatrix4fv(userData->projectionLoc, 1, GL_FALSE, (GLfloat *)&userData->projection);
	glDrawArrays(GL_TRIANGLES, 0, userData->quadsCount * 6);
	glDisableVertexAttribArray(0);

}

/* Function Name: LoadShader
 * Description: 
 * 	Load a shader named(filename) and compile
 * Parameters:
 * 	type: Input. OpenGL shader type.
 * 	filename: Input. The shader src name including file path
 * Return: OpenGLES shader id
 */
GLuint LoadShader (GLenum type, const char *filename)
{
	GLuint shader;
	GLint compiled;
	const char *shaderSrc = LoadShaderSrc(filename);

	shader = glCreateShader(type);

	if (shader == 0 || !shaderSrc)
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

/* Function Name: CreateTexure2D
 * Description: 
 * 	Bind the 10bits UYVY image as the texture
 * 	This function is only used for YUV422 packed data format.
 * Parameters:
 * 	esContext: Input. Store all the information for OpenGL ES app
 * Return: OpenGLES texture id for this texture
 */
static GLuint CreateTexture2D(ESContext *esContext)
{
	GLuint textureId;

	glGenTextures(1, &textureId);
	glBindTexture(GL_TEXTURE_2D, textureId);

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16UI, 960, 1080, 0, GL_RGBA_INTEGER, GL_UNSIGNED_SHORT, esContext->imagePtr);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	return textureId;
}

static void __esRegisterCallback(ESContext *esContext, ESCallbackId id)
{
	switch(id)
	{
	case ES_CALLBACK_DRAW:
		esContext->draw = Draw;
		break;
	case ES_CALLBACK_SHUTDOWN:
		esContext->shutdown = Shutdown;
		break;
	case ES_CALLBACK_UPDATE_FPS:
		esContext->update = UpdateFps;
		break;
	default:
		printf("error: Invalid callback id\n");
		break;
	}
}

/* Function Name: esRegisterCallback
 * Description: 
 * 	Register callback function (esContext->draw, shutdown etc.) for future use
 * Parameters:
 * 	esContext: Input. Store all the information for OpenGL ES app
 * Return: No return
 */
void esRegisterCallback (ESContext *esContext)
{
	__esRegisterCallback(esContext, ES_CALLBACK_DRAW);
	__esRegisterCallback(esContext, ES_CALLBACK_SHUTDOWN);
	__esRegisterCallback(esContext, ES_CALLBACK_UPDATE_FPS);
}

/* Function Name: esUpdateTexture
 * Description: 
 * 	Update texture by EGLImage stored in each bufferInfo
 * Parameters:
 * 	esContext: Input. Store all the information for OpenGL ES app
 * 	buf: Input. Parse the dma buffer's EGLImage
 * Return: No return
 */
void esUpdateTexture(ESContext *esContext, struct bufferInfo *buf)
{
	struct UserData *userData = esContext->userData;
	EGLImageKHR eglImage = buf->eglImage;
	if (!eglImage || eglImage == EGL_NO_IMAGE_KHR)
		printf("Invalid eglImage\n");

	GLenum err;

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, userData->textureId);
	glEGLImageTargetTexture2DOES(GL_TEXTURE_2D, eglImage);

	err = glGetError();
	if (err != GL_NO_ERROR)
		fprintf(stderr, "OpenGL error: 0x%x\n", err);
	
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

/* Function Name: esBindPrimitives
 * Description: 
 * 	Create VBOs, bind data to VBOs, and record binding operation to VAO
 * Parameters:
 * 	esContext: Input. Store all the information for OpenGL ES app
 * 	vtxData: Input. Store NDC and texel coordinate of each vertex	
 * Return: No return
 */
void esBindPrimitives(ESContext *esContext, GLfloat *vtxData)
{
	struct UserData *userData = esContext->userData;

	glGenBuffers(1, &userData->vboId_vertex);
	glGenBuffers(1, &userData->vboId_texCoor);
	glBindBuffer(GL_ARRAY_BUFFER, userData->vboId_vertex);
	glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat) * 5 * 4, vtxData, GL_STATIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, userData->vboId_texCoor);
	glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat) * 5 * 4, vtxData, GL_STATIC_DRAW);

	glGenVertexArrays(1, &userData->vaoId);
	glBindVertexArray(userData->vaoId);
	
	glBindBuffer(GL_ARRAY_BUFFER, userData->vboId_vertex);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), 0);

	glBindBuffer(GL_ARRAY_BUFFER, userData->vboId_texCoor);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), (const void *)(3 * sizeof(GLfloat)));

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

/*---------------------------------------------*/

static void esAddTail(ESContext *esContext)
{
	static int idx = 0;
	if (esContext)
		esContexts[idx++] = esContext;
}

ESContext *esGetById(int displayId)
{
	ESContext *ctx;
	int count;

	for (count = 0; count < MAX_ES_NUM; count++) {
		ctx = esContexts[count];
		if (displayId == ctx->displayId)
			break;
	}

	if (count == MAX_ES_NUM)
		return NULL;

	return ctx;
}

static void esAllocId(ESContext *esContext)
{
	int id = -1;
	if (esContext) {
		id = lookup_id(CONFIG_DIS_ID);
	}

	esContext->displayId = id;

	if (id == -1)
		fprintf(stderr, "WARNING: Invalid display id\n");	
}

static int esGetCameraCount(int displayId)
{
	int ret = 0;

	for (int i = 0; i < DEVCOUNT; i++) {
		if (routing[i].display_id == displayId)
			ret++;
	}

	return ret;
}

/* Function Name: esAllocate
 * Description: 
 * 	Allocate space for esContext, userData and imagePtr
 * Parameters:
 * 	No params	
 * Return: Ptr to esContext if success, else NULL
 */
int esAllocate()
{
	struct UserData *userData;

	ESContext *esContext = (ESContext *)malloc(sizeof(*esContext));
	if (!esContext) {
		fprintf(stderr, "**ERROR: Failed to allocate esContext**\n");
		return -1;
	}
	memset(esContext, 0, sizeof(*esContext));

	esContext->userData = malloc(sizeof(struct UserData));
	if (!esContext->userData) {
		fprintf(stderr, "**ERROR: Failed to allocate userData**\n");
		goto error_alloc;
	}
	memset(esContext->userData, 0, sizeof(struct UserData));
	userData = esContext->userData;

	// TODO: move out from esContext
	userData->fpsBuffer = (char *)malloc(sizeof(char) * 5000);
	if (!userData->fpsBuffer) {
		fprintf(stderr, "**ERROR: Failed to allocate fpsBuffer**\n");
		goto error_alloc;
	}
	memset(userData->fpsBuffer, 0, sizeof(char) * 5000);

	esAllocId(esContext);
	esContext->cameraCount = esGetCameraCount(esContext->displayId);

	esContext->eglImages = (EGLImage *)malloc(esContext->cameraCount * BUFCOUNT * sizeof(EGLImage));
	if (!esContext->eglImages) {
		fprintf(stderr, "**ERROR: Failed to allocate eglImages**\n");
		goto error_alloc;
	}
	memset(esContext->eglImages, 0, esContext->cameraCount * BUFCOUNT * sizeof(EGLImage));

	//esContext->imagePtr = LoadImage("image.raw");
	//if (!esContext->imagePtr) {
	//	printf("**ERROR: Failed to Load image**\n");
	//	goto error_img;
	//}

	esAddTail(esContext);

	return esContext->displayId;

error_alloc:
	esFree(esContext);
	return -1;
}

/* Function Name: esFree
 * Description: 
 * 	Free all the resources use by this appication
 * Parameters:
 * 	esContext: Input. Store all the information for OpenGL ES app
 * Return: No return
 */
void esFree(ESContext *esContext)
{
	struct UserData *userData = esContext->userData;

	if (esContext->shutdown)
		esContext->shutdown(esContext);

	if (esContext->imagePtr)
		free(esContext->imagePtr);

	if (esContext->eglImages)
		free(esContext->eglImages);

	if (userData->fpsBuffer)
		free(userData->fpsBuffer);

	if (esContext->userData)
		free(esContext->userData);

	if (esContext)
		free(esContext);
}

void esDestroy()
{
	for (int i = 0; i < MAX_ES_NUM; i++) {
		if (!esContexts[i])
			continue;

		/* free */
		esFree(esContexts[i]);
		esContexts[i] = NULL;
	}
}

static int esInitFps (ESContext *esContext)
{
	struct UserData *userData = esContext->userData;

	GLuint vertexShader;
	GLuint fragmentShader;
	GLuint programObject;
	GLint linked;

	vertexShader = LoadShader(GL_VERTEX_SHADER, "font.vert");
	fragmentShader = LoadShader(GL_FRAGMENT_SHADER, "font.frag");

	programObject = glCreateProgram();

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
	
	userData->fpsObject = programObject;
	userData->projectionLoc = glGetUniformLocation(userData->fpsObject, "u_projection");
	userData->colorLoc = glGetUniformLocation(userData->fpsObject, "u_color");
	ortho(userData->projection, 0, esContext->width / 2, esContext->height / 2, 0);
	userData->quadsCount = 0;
	return 0;
}

/* Function Name: esInit
 * Description: 
 * 	Do all pre-setting for OpenGL ES including create program object, 
 * 	link shaders, get sampler location and bind texture.
 * Parameters:
 * 	esContext: Input. Store all the information for OpenGL ES app
 * Return: Return 0 if success, else return -1
 */
int esInit (ESContext *esContext)
{
	struct UserData *userData = esContext->userData;

	GLuint vertexShader;
	GLuint fragmentShader;
	GLuint programObject;
	GLint linked;

	vertexShader = LoadShader(GL_VERTEX_SHADER, "shader.vs");
	fragmentShader = LoadShader(GL_FRAGMENT_SHADER, "shader1.fs");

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

	//userData->textureId = CreateTexture2D(esContext);
	glGenTextures(1, &userData->textureId);
	glBindTexture(GL_TEXTURE_2D, userData->textureId);
	glClearColor(1.0f, 1.0f, 1.0f, 0.0f);

	esInitFps(esContext);	

	return 0;
}

