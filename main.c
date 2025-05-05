#define STB_IMAGE_IMPLEMENTATION
#include <stdio.h>
#include <stdlib.h>
#include <GLES3/gl3.h>
#include <EGL/egl.h>
#include "util.h"
#include "tools.h"

int Init (ESContext *esContext)
{
	struct UserData *userData = esContext->userData;

	GLuint vertexShader;
	GLuint fragmentShader;
	GLuint programObject;
	GLint linked;

	vertexShader = LoadShader(GL_VERTEX_SHADER, "shader.vs");
	fragmentShader = LoadShader(GL_FRAGMENT_SHADER, "shader.fs");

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

	userData->textureId = CreateTexture2D(esContext);
	glClearColor(1.0f, 1.0f, 1.0f, 0.0f);

	return 0;
}

void mainLoop(ESContext *esContext)
{
	GLfloat vVertices[] = {
				/*NDC(x, y, z) Pixel(x_p, y_p)*/
				-1.0f,  1.0f, 0.0f, 0.0f, 0.0f,
				 1.0f,  1.0f, 0.0f, 1920.0f, 0.0f,
				-1.0f, -1.0f, 0.0f, 0.0f, 1020.0f, 
				 1.0f, -1.0f, 0.0f, 1920.0f, 1020.0f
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
	esContext->imagePtr = LoadImage("image.raw");

	if (!esContext->userData) {
		printf("**ERROR: failed to load image\n**");
		return 1;
	}

	printf("\t-EGL create window\n");	
	if (!esCreateWindow(esContext, 1920, 1080, ES_WINDOW_RGB))
		return 1;
	
	//uint16_t *data = (uint16_t *)esContext->imagePtr;
	//for (int i = 0; i < (1920 * 1080) / 2; i++) {
	//	data[i * 4 + 0] = 512;
	//	data[i * 4 + 1] = 16;
	//	data[i * 4 + 2] = 512;
	//	data[i * 4 + 3] = 16;
	//}
	//generateUYVY10bitColorBars(data, 1920, 1080);

	printf("\t-OpenGL ES link shaders\n");	
	if (Init(esContext))
		return 1;

	printf("\t-Register callback\n");	
	esRegisterCallback(esContext);

	printf("\t-start drawing\n");	
	mainLoop(esContext);

	printf("\t-Shutdown and deinit\n");	
	if (esContext->shutdown)
		esContext->shutdown(esContext);

	if (esContext->imagePtr)
		free(esContext->imagePtr);

	if (esContext->userData)
		free(esContext->userData);

	if (esContext)
		free(esContext);

	return 0;
}

