#include <stdio.h>
#include <stdlib.h>
#include "util.h"
#include "tools.h"

static void Draw(ESContext *esContext)
{
	struct UserData *userData = esContext->userData;
	GLushort indices[] = {0, 1, 3, 0, 2, 3};

	glViewport(0, 0, esContext->width / 2, esContext->height / 2);

	glClear(GL_COLOR_BUFFER_BIT);
	
	glUseProgram(userData->programObject);

	glBindVertexArray(userData->vaoId);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, userData->textureId);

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
GLuint CreateTexture2D(ESContext *esContext)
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

static void __esRegisterCallback(ESContext *esContext, ESCallbackId id, void (*func)(ESContext *))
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

/* Function Name: esRegisterCallback
 * Description: 
 * 	Register callback function (esContext->draw, shutdown etc.) for future use
 * Parameters:
 * 	esContext: Input. Store all the information for OpenGL ES app
 * Return: No return
 */
void esRegisterCallback (ESContext *esContext)
{
	__esRegisterCallback(esContext, ES_CALLBACK_DRAW, Draw);
	__esRegisterCallback(esContext, ES_CALLBACK_SHUTDOWN, Shutdown);
}

/* Function Name: bindPrimitivesWithVAO
 * Description: 
 * 	Create VBOs, bind data to VBOs, and record binding operation to VAO
 * Parameters:
 * 	esContext: Input. Store all the information for OpenGL ES app
 * 	vtxData: Input. Store NDC and texel coordinate of each vertex	
 * Return: No return
 */
void bindPrimitivesWithVAO(ESContext *esContext, GLfloat *vtxData)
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

	glBindVertexArray(0);
}

